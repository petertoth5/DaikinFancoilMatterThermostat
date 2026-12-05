#!/usr/bin/env python3
"""Per-device factory data for the Matter node (task 024, Part B).

Makes, for one device: fctry.bin (NVS image of the chip-factory commissioning
keys), the QR payload, the 11-digit manual code, a filled label and one
devices.csv row. Never flashes, never opens a serial port.

Run with the IDF v6.0.2 environment exported (see production/provision.sh).
Secrets (passcode, QR, manual code, salt) are written only under
production/devices/ (git-ignored), never to devices.csv.

Matter / CHIP behaviour here is external; each function cites the local CHIP
source (firmware/matter/managed_components/espressif__esp_matter/connectedhomeip/
connectedhomeip/src, written below as CHIP/).
"""
import argparse
import base64
import csv
import hashlib
import itertools
import json
import os
import re
import secrets
import shutil
import subprocess
import sys
from datetime import datetime, timezone
from pathlib import Path
from xml.sax.saxutils import escape

PROD = Path(__file__).resolve().parent.parent      # production/ (own tree, no root option)
DEVICES_DIR = PROD / "devices"
DEVICES_CSV = PROD / "devices.csv"
RELEASES_DIR = PROD / "releases"
LABEL_TEMPLATE = PROD / "labels" / "label-template.svg"

CSV_HEADER = ["serial", "utc_date", "release", "board", "module",
              "discriminator", "fctry_sha256", "flashed", "kind"]
MODULES = ("max485-m", "max3485")
TEST_PASSCODE = 20202021        # wiki firmware-architecture s5
TEST_DISCRIMINATOR = 3840       # 0xF00
VID, PID = 0xFFF1, 0x8000       # wiki productization B
FLOW_STANDARD = 0
RENDEZVOUS_BLE = 1 << 1         # CHIP/setup_payload/SetupPayload.h:103
ITERATIONS = 1000               # CHIP/include/platform/CHIPDeviceConfig.h:1348
SALT_LEN = 32                   # CHIP/crypto/CHIPCryptoPAL.h:87 (max)
DEV_SERIAL_MIN = 900            # F4

# P-256 group order n (SEC 2 / FIPS 186-4)
P256_N = 0xFFFFFFFF00000000FFFFFFFFFFFFFFFFBCE6FAADA7179E84F3B9CAC2FC632551


class Refusal(Exception):
    """A rule of the CLI stopped the run; nothing was written."""


# ---------------------------------------------------------------- passcode, discriminator

def valid_passcode(p):
    """CHIP/setup_payload/SetupPayload.cpp:83-95 (IsValidSetupPIN)."""
    if not isinstance(p, int) or p < 1 or p > 99999998:
        return False
    return p not in (11111111, 22222222, 33333333, 44444444, 55555555,
                     66666666, 77777777, 88888888, 12345678, 87654321)


def random_passcode():
    while True:
        p = secrets.randbelow(99999998) + 1
        if valid_passcode(p) and p != TEST_PASSCODE:
            return p


def random_discriminator():
    """12 bits (CHIP/include/platform/CommissionableDataProvider.h:25)."""
    while True:
        d = secrets.randbelow(4096)
        if d != TEST_DISCRIMINATOR:
            return d


# ---------------------------------------------------------------- SPAKE2+ verifier

def spake2p_verifier(passcode, salt, iterations):
    """w0 || L, 97 bytes. CHIP/crypto/CHIPCryptoPAL.cpp:575-617 (Generate, ComputeWS).

    PBKDF2-HMAC-SHA256 over the passcode as 4-byte little-endian, 80 bytes;
    w0 = first 40 bytes mod n, w1 = last 40 bytes mod n; serialised as
    w0 (32 bytes big-endian) || w1*G (65 bytes uncompressed): CHIPCryptoPAL.cpp:553-563.
    """
    from cryptography.hazmat.primitives import serialization
    from cryptography.hazmat.primitives.asymmetric import ec
    if not 16 <= len(salt) <= 32:                      # CHIPCryptoPAL.h:86-87
        raise ValueError("salt must be 16..32 bytes")
    if not 1000 <= iterations <= 100000:               # CHIPCryptoPAL.h:88-89
        raise ValueError("iterations must be 1000..100000")
    ws = hashlib.pbkdf2_hmac("sha256", passcode.to_bytes(4, "little"), salt, iterations, 80)
    w0 = int.from_bytes(ws[:40], "big") % P256_N
    w1 = int.from_bytes(ws[40:], "big") % P256_N
    point = ec.derive_private_key(w1, ec.SECP256R1()).public_key().public_bytes(
        serialization.Encoding.X962, serialization.PublicFormat.UncompressedPoint)
    return w0.to_bytes(32, "big") + point


# ---------------------------------------------------------------- QR payload, manual code

_B38 = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ-."          # CHIP/setup_payload/Base38.h:32-33
_B38_CHARS = {1: 2, 2: 4, 3: 5}                           # Base38.h:34


def base38_encode(data):
    """CHIP/setup_payload/Base38Encode.cpp:44-80: 3-byte little-endian chunks."""
    out = []
    for i in range(0, len(data), 3):
        chunk = data[i:i + 3]
        value = int.from_bytes(chunk, "little")
        for _ in range(_B38_CHARS[len(chunk)]):
            out.append(_B38[value % 38])
            value //= 38
    return "".join(out)


def qr_payload(vid, pid, flow, rendezvous, discriminator, passcode):
    """CHIP/setup_payload/QRCodeSetupPayloadGenerator.cpp:158-190 (generateBitSet).

    Fields packed LSB first: version 3, vid 16, pid 16, flow 2, rendezvous 8,
    discriminator 12, passcode 27, padding 4 = 88 bits (SetupPayload.h:39-46).
    """
    if not valid_passcode(passcode):
        raise ValueError("invalid passcode")
    if not 0 <= discriminator < 4096:
        raise ValueError("discriminator must be 12 bits")
    value, offset = 0, 0
    for field, bits in ((0, 3), (vid, 16), (pid, 16), (flow, 2), (rendezvous, 8),
                        (discriminator, 12), (passcode, 27), (0, 4)):
        if field >= 1 << bits:
            raise ValueError("field does not fit")
        value |= field << offset
        offset += bits
    return "MT:" + base38_encode(value.to_bytes(offset // 8, "little"))


_PERM10 = [1, 5, 7, 6, 2, 8, 3, 0, 9, 4]                 # CHIP/lib/support/verhoeff/Verhoeff.py:37


def _dihedral_multiply(x, y, n=5):                       # Verhoeff.py:45-62
    x, y = x % (2 * n), y % (2 * n)
    if x < n:
        return (x + y) % n if y < n else ((x + (y - n)) % n) + n
    return ((n + (x - n) - y) % n) + n if y < n else (n + (x - n) - (y - n)) % n


def _permute(val, i):                                    # Verhoeff.py:71-75
    val %= 10
    for _ in range(i):
        val = _PERM10[val]
    return val


def verhoeff_check(digits):
    """Check digit (int) for a string of decimal digits. Verhoeff.py:78-91."""
    c = 0
    for i in range(1, len(digits) + 1):
        c = _dihedral_multiply(c, _permute(int(digits[-i]), i))
    return c if c == 0 or c >= 5 else 5 - c              # DihedralInvert, n = 5


def manual_code(discriminator, passcode):
    """11-digit manual pairing code, standard flow.

    CHIP/setup_payload/ManualSetupPayloadGenerator.cpp:33-158; the discriminator
    is the short (upper 4 bits) value, constants in SetupPayload.h:51-68.
    """
    if not valid_passcode(passcode) or not 0 <= discriminator < 4096:
        raise ValueError("invalid passcode or discriminator")
    short = discriminator >> 8
    chunk1 = (short >> 2) & 0x3                          # vid/pid-present bit is 0 (standard flow)
    chunk2 = (passcode & 0x3FFF) | ((short & 0x3) << 14)
    chunk3 = (passcode >> 14) & 0x1FFF
    body = "%01d%05d%04d" % (chunk1, chunk2, chunk3)
    return body + str(verhoeff_check(body))


def group_manual(code):
    """11 digits as 4-3-4 for the label."""
    return "%s-%s-%s" % (code[:4], code[4:7], code[7:])


# ---------------------------------------------------------------- fctry NVS image

def fctry_csv(fields):
    """nvs_partition_gen.py CSV (IDF nvs_partition_generator/README.rst, "CSV File Format").

    Namespace "chip-factory" (CHIP/platform/ESP32/ESP32Config.cpp:48). Keys
    exactly as ESP32FactoryDataProvider reads them (ESP32Config.cpp:62-65,
    ESP32FactoryDataProvider.cpp:98-152): discriminator u32, iteration-count u32,
    salt and verifier as base64 *text* of type string. No pin-code key: the
    provider does not read it (ESP32FactoryDataProvider.h:53).
    """
    return "\n".join([
        "key,type,encoding,value",
        "chip-factory,namespace,,",
        "discriminator,data,u32,%d" % fields["discriminator"],
        "iteration-count,data,u32,%d" % fields["iterations"],
        "salt,data,string,%s" % base64.b64encode(fields["salt"]).decode(),
        "verifier,data,string,%s" % base64.b64encode(fields["verifier"]).decode(),
    ]) + "\n"


def nvs_gen_path():
    idf = os.environ.get("IDF_PATH")
    if not idf:
        raise Refusal("IDF_PATH not set: export the IDF environment first "
                      "(. ~/esp/esp-idf-v6.0.2/export.sh)")
    path = Path(idf) / "components/nvs_flash/nvs_partition_generator/nvs_partition_gen.py"
    if not path.is_file():
        raise Refusal("nvs_partition_gen.py not found at %s" % path)
    return path


def make_fctry_bin(csv_path, bin_path, size):
    cmd = [sys.executable, str(nvs_gen_path()), "generate", str(csv_path), str(bin_path), hex(size)]
    res = subprocess.run(cmd, capture_output=True, text=True)
    if res.returncode != 0:
        raise RuntimeError("nvs_partition_gen.py failed:\n" + res.stdout + res.stderr)


# ---------------------------------------------------------------- label

def render_qr(payload):
    """SVG text from the local qrencode, or None when it is not installed (F1)."""
    if not shutil.which("qrencode"):
        return None
    res = subprocess.run(["qrencode", "-t", "SVG", "-m", "0", "-o", "-", payload],
                         capture_output=True, text=True)
    if res.returncode != 0:
        raise RuntimeError("qrencode failed: " + res.stderr)
    return res.stdout


def prefix_ids(svg, prefix):
    """Prefix every id="X" and each local reference url(#X) / href="#X" to it.

    Two embeds of the same qrencode SVG would otherwise share ids (invalid SVG).
    """
    names = set(re.findall(r'\sid="([^"]+)"', svg))
    return re.sub(r'(\sid="|href="#|url\(#)([^")]+)(?=[")])',
                  lambda m: m.group(1) + prefix + m.group(2) if m.group(2) in names else m.group(0),
                  svg)


def embed_svg(svg, x, y, size, prefix=""):
    """Turn a stand-alone square SVG into a nested <svg> at x, y (mm), size mm.

    With a prefix, the embedded ids are made unique (see prefix_ids).
    """
    svg = re.sub(r"<\?xml.*?\?>|<!DOCTYPE.*?>", "", svg, flags=re.S)
    if prefix:
        svg = prefix_ids(svg, prefix)
    m = re.search(r"<svg\b[^>]*>", svg)
    if not m:
        raise ValueError("no <svg> element in qrencode output")
    tag = re.sub(r'\s(?:x|y|width|height)="[^"]*"', "", m.group(0))
    tag = tag.replace("<svg", '<svg x="%s" y="%s" width="%s" height="%s"' % (x, y, size, size), 1)
    return svg[:m.start()] + tag + svg[m.end():]


def fill_label(template, fields, qr_svg):
    """Replace {{SERIAL}}, {{FW}}, {{MANUAL}} and each {{QR:x,y,size}}."""
    count = itertools.count(1)

    def qr(m):
        x, y, size = m.group(1), m.group(2), m.group(3)
        if qr_svg is None:
            return ('<text x="%s" y="%s" font-size="2" font-family="sans-serif">'
                    'no QR (qrencode missing)</text>' % (x, y))
        return embed_svg(qr_svg, x, y, size, prefix="qr%d-" % next(count))
    out = re.sub(r"\{\{QR:([\d.]+),([\d.]+),([\d.]+)\}\}", qr, template)
    for key, val in (("SERIAL", fields["serial"]), ("FW", fields["fw"]),
                     ("MANUAL", fields["manual"])):
        out = out.replace("{{%s}}" % key, escape(val))
    return out


# ---------------------------------------------------------------- release, devices.csv

def load_release(release, board):
    """Check the release folder and return the fctry partition size.

    Board known = equals manifest "board" and releases/<release>/<board>/ exists
    (023 layout). Needs a "fctry" partition in every variant, all the same.
    """
    rel_dir = RELEASES_DIR / release
    manifest = rel_dir / "manifest.json"
    if not rel_dir.is_dir() or not manifest.is_file():
        raise Refusal("no such release (folder or manifest.json missing): %s" % rel_dir)
    try:
        return _fctry_size(rel_dir, manifest, release, board)
    except (ValueError, KeyError, TypeError, AttributeError, OSError) as e:
        raise Refusal("release %s: manifest.json not usable (%s: %s)" % (release, type(e).__name__, e))


def _fctry_size(rel_dir, manifest, release, board):
    data = json.loads(manifest.read_text())
    if data.get("board") != board or not (rel_dir / board).is_dir():
        raise Refusal("unknown board '%s' for release %s (manifest board: %s)"
                      % (board, release, data.get("board")))
    found = set()
    for name, var in data.get("variants", {}).items():
        part = [p for p in var.get("partitions", []) if p.get("name") == "fctry"]
        if not part:
            raise Refusal("release %s variant %s has no 'fctry' partition" % (release, name))
        found.add((int(str(part[0]["offset"]), 0), int(str(part[0]["size"]), 0)))
    if not found:
        raise Refusal("release %s has no variants" % release)
    if len(found) != 1:
        raise Refusal("release %s: variants disagree about the 'fctry' partition" % release)
    return found.pop()[1]


def read_devices():
    if not DEVICES_CSV.is_file():
        return []
    with open(DEVICES_CSV, newline="") as f:
        return list(csv.DictReader(f))


def append_device(row):
    new = not DEVICES_CSV.is_file()
    with open(DEVICES_CSV, "a", newline="") as f:
        w = csv.writer(f, lineterminator="\n")
        if new:
            w.writerow(CSV_HEADER)
        w.writerow([row[k] for k in CSV_HEADER])


# ---------------------------------------------------------------- provision

def check_args(args, rows):
    """All refusals, before anything is written. Returns the fctry partition size."""
    if not re.fullmatch(r"\d{3}", args.serial) or args.serial == "000":
        raise Refusal("serial must be 3 digits, 001..999")
    if args.dev and int(args.serial) < DEV_SERIAL_MIN:
        raise Refusal("--dev needs a serial >= %d (F4)" % DEV_SERIAL_MIN)
    if not args.dev and int(args.serial) >= DEV_SERIAL_MIN:
        raise Refusal("serial %s is in the dev-board range (>= %d, F4): use --dev, or a unit serial below %d"
                      % (args.serial, DEV_SERIAL_MIN, DEV_SERIAL_MIN))
    if args.module not in MODULES:
        raise Refusal("unknown module '%s' (known: %s)" % (args.module, ", ".join(MODULES)))
    if not re.fullmatch(r"v\d+\.\d+\.\d+", args.release):
        raise Refusal("--release must look like v1.2.3")
    if (DEVICES_DIR / args.serial).exists():
        raise Refusal("%s already exists" % (DEVICES_DIR / args.serial))
    if any(r["serial"] == args.serial for r in rows):
        raise Refusal("serial %s is already in devices.csv" % args.serial)
    size = load_release(args.release, args.board)
    nvs_gen_path()
    if not args.dev and not shutil.which("qrencode"):
        raise Refusal("qrencode not installed: install it (sudo apt install qrencode); "
                      "unit labels need the QR. (--dev boards may go without)")
    return size


def provision(args):
    rows = read_devices()
    size = check_args(args, rows)
    used = {r["discriminator"] for r in rows}
    discriminator = random_discriminator()
    while str(discriminator) in used:
        discriminator = random_discriminator()
    passcode = random_passcode()
    salt = secrets.token_bytes(SALT_LEN)
    verifier = spake2p_verifier(passcode, salt, ITERATIONS)
    qr = qr_payload(VID, PID, FLOW_STANDARD, RENDEZVOUS_BLE, discriminator, passcode)
    manual = manual_code(discriminator, passcode)

    dev_dir = DEVICES_DIR / args.serial
    DEVICES_DIR.mkdir(mode=0o700, exist_ok=True)
    dev_dir.mkdir(mode=0o700)
    csv_before = DEVICES_CSV.read_bytes() if DEVICES_CSV.is_file() else None
    try:
        (dev_dir / "fctry.csv").write_text(fctry_csv(
            {"discriminator": discriminator, "iterations": ITERATIONS,
             "salt": salt, "verifier": verifier}))
        make_fctry_bin(dev_dir / "fctry.csv", dev_dir / "fctry.bin", size)
        (dev_dir / "codes.txt").write_text(
            "serial: %s\npasscode: %08d\ndiscriminator: %d\nqr: %s\nmanual: %s\n"
            "salt_b64: %s\niterations: %d\n"
            % (args.serial, passcode, discriminator, qr, manual,
               base64.b64encode(salt).decode(), ITERATIONS))
        qr_svg = render_qr(qr)
        if qr_svg is None:
            print("NOTE: qrencode not installed: qr.svg not made, the label has NO QR "
                  "(sudo apt install qrencode)")
        else:
            (dev_dir / "qr.svg").write_text(qr_svg)
        label = fill_label(LABEL_TEMPLATE.read_text(),
                           {"serial": args.serial, "fw": args.release.lstrip("v"),
                            "manual": group_manual(manual)}, qr_svg)
        (dev_dir / "label.svg").write_text(label)
        digest = hashlib.sha256((dev_dir / "fctry.bin").read_bytes()).hexdigest()
        append_device({"serial": args.serial,
                       "utc_date": datetime.now(timezone.utc).strftime("%Y-%m-%d"),
                       "release": args.release, "board": args.board, "module": args.module,
                       "discriminator": discriminator, "fctry_sha256": digest,
                       "flashed": "no", "kind": "dev" if args.dev else "unit"})
    except BaseException:
        shutil.rmtree(dev_dir, ignore_errors=True)
        if csv_before is None:
            DEVICES_CSV.unlink(missing_ok=True)
        else:
            DEVICES_CSV.write_bytes(csv_before)
        raise
    print("provisioned %s: %s (fctry.bin %d bytes, discriminator %d)"
          % (args.serial, dev_dir, (dev_dir / "fctry.bin").stat().st_size, discriminator))
    print("flash: production/flash.sh --release %s --board %s --variant w --update "
          "--fctry %s --port <dev>" % (args.release, args.board, dev_dir / "fctry.bin"))


def build_parser():
    p = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    sub = p.add_subparsers(dest="cmd", required=True)
    pr = sub.add_parser("provision", help="make fctry.bin, codes, label and devices.csv row for one device")
    pr.add_argument("--serial", required=True, help="NNN, local id; dev boards from 900")
    pr.add_argument("--board", required=True, help="board id, e.g. yd-esp32-s3-n16r8")
    pr.add_argument("--module", required=True, help="|".join(MODULES))
    pr.add_argument("--release", required=True, help="vX.Y.Z, folder under production/releases/")
    pr.add_argument("--dev", action="store_true", help="mark as dev board (serial >= 900)")
    return p


def main(argv=None):
    args = build_parser().parse_args(argv)
    try:
        provision(args)
    except Refusal as e:
        print("REFUSED: %s" % e, file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
