"""Host tests for dmt_mfg.py. Run in the IDF env:
    . ~/esp/esp-idf-v6.0.2/export.sh && python -m unittest production/tools/test_dmt_mfg.py

CHIP/ below = firmware/matter/managed_components/espressif__esp_matter/
connectedhomeip/connectedhomeip/src. The CHIP unit-test folders are not in the
managed component, so vectors come from CHIP headers / the project wiki.
No real data: CLI tests run in a temporary copy of the production/ tree.
"""
import base64
import csv
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path
from xml.etree import ElementTree

sys.path.insert(0, str(Path(__file__).resolve().parent))
import dmt_mfg as m

IDF = os.environ.get("IDF_PATH")
NVS_TOOL = Path(IDF or "/nonexistent") / "components/nvs_flash/nvs_partition_tool/nvs_tool.py"
needs_idf = unittest.skipUnless(IDF and m.nvs_gen_path().is_file() and NVS_TOOL.is_file(),
                                "IDF environment not exported")

# CHIP/include/platform/CHIPDeviceConfig.h:1360 and :1388-1389 (test salt, test verifier)
TEST_SALT_B64 = "U1BBS0UyUCBLZXkgU2FsdA=="
TEST_VERIFIER_B64 = ("uWFwqugDNGiEck/po7KHwwMwwqZgN10XuyBajPGuyzUEV/iree4lOrao5GuwnlQ65CJzbeUB49s31EH"
                     "+NEkg0JVI5MGCQGMMT/SRPFNRODm3wH/MBiehuFc6FJ/NH6Rmzw==")


class TestCodes(unittest.TestCase):
    def test_qr_payload_test_vector(self):
        # wiki concepts/firmware-architecture s5 (020 console 2026-11-28)
        self.assertEqual(m.qr_payload(0xFFF1, 0x8000, 0, 2, 3840, 20202021), "MT:Y.K9042C00KA0648G00")

    def test_qr_payload_rejects_bad_input(self):
        with self.assertRaises(ValueError):
            m.qr_payload(0xFFF1, 0x8000, 0, 2, 4096, 20202021)
        with self.assertRaises(ValueError):
            m.qr_payload(0xFFF1, 0x8000, 0, 2, 1, 12345678)

    def test_manual_code_test_vector(self):
        self.assertEqual(m.manual_code(3840, 20202021), "34970112332")
        self.assertEqual(m.group_manual("34970112332"), "3497-011-2332")

    def test_verhoeff(self):
        # 3497011233 -> 2 follows from the wiki manual code above.
        self.assertEqual(m.verhoeff_check("3497011233"), 2)
        # Classic vector; CHIP/lib/support/verhoeff/Verhoeff.py "generate 236" prints 2363
        # (run 2026-12-05, see report).
        self.assertEqual(m.verhoeff_check("236"), 3)

    def test_spake2p_verifier_chip_test_vector(self):
        salt = base64.b64decode(TEST_SALT_B64)
        self.assertEqual(salt, b"SPAKE2P Key Salt")
        v = m.spake2p_verifier(20202021, salt, 1000)
        self.assertEqual(len(v), 97)
        self.assertEqual(base64.b64encode(v).decode(), TEST_VERIFIER_B64)

    def test_valid_passcode(self):
        # CHIP/setup_payload/SetupPayload.cpp:83-95
        for bad in [0, 99999999, 100000000, -1, 12345678, 87654321] + [d * 11111111 for d in range(1, 9)]:
            self.assertFalse(m.valid_passcode(bad), bad)
        for good in (1, 99999998, 20202021, 12345679):
            self.assertTrue(m.valid_passcode(good), good)

    def test_random_values(self):
        for _ in range(10000):
            p, d = m.random_passcode(), m.random_discriminator()
            self.assertTrue(m.valid_passcode(p))
            self.assertNotEqual(p, 20202021)
            self.assertTrue(0 <= d < 4096)
            self.assertNotEqual(d, 3840)


class TestFctry(unittest.TestCase):
    FIELDS = {"discriminator": 1234, "iterations": 1000, "salt": b"S" * 32,
              "verifier": base64.b64decode(TEST_VERIFIER_B64)}

    def test_csv_text(self):
        lines = m.fctry_csv(self.FIELDS).splitlines()
        self.assertEqual(lines[0], "key,type,encoding,value")
        self.assertEqual(lines[1], "chip-factory,namespace,,")
        self.assertEqual([l.split(",")[0] for l in lines[2:]],
                         ["discriminator", "iteration-count", "salt", "verifier"])
        self.assertNotIn("pin-code", "\n".join(lines))

    @needs_idf
    def test_nvs_round_trip(self):
        with tempfile.TemporaryDirectory() as t:
            t = Path(t)
            (t / "f.csv").write_text(m.fctry_csv(self.FIELDS))
            m.make_fctry_bin(t / "f.csv", t / "f.bin", 0x6000)
            self.assertEqual((t / "f.bin").stat().st_size, 0x6000)
            tool = [sys.executable, str(NVS_TOOL), str(t / "f.bin")]
            js = json.loads(subprocess.run(tool + ["-f", "json", "-d", "all"], capture_output=True,
                                           text=True, check=True).stdout)
            entries = {e["key"]: e for p in js["pages"] for e in p.get("entries", [])
                       if e["state"] == "Written"}
            self.assertEqual(entries["discriminator"]["metadata"]["type"], "uint32_t")
            self.assertEqual(entries["discriminator"]["data"]["value"], 1234)
            self.assertEqual(entries["iteration-count"]["metadata"]["type"], "uint32_t")
            self.assertEqual(entries["iteration-count"]["data"]["value"], 1000)
            # string size includes the NUL; the provider buffers are 45 and 133 (ESP32FactoryDataProvider.cpp:114,134)
            self.assertEqual(entries["salt"]["metadata"]["type"], "string")
            self.assertEqual(entries["salt"]["data"]["size"], 45)
            self.assertEqual(entries["verifier"]["metadata"]["type"], "string")
            self.assertEqual(entries["verifier"]["data"]["size"], 133)
            text = subprocess.run(tool + ["-d", "minimal"], capture_output=True, text=True,
                                  check=True).stdout
            kv = dict(l.strip().split(" = ", 1) for l in text.splitlines() if " = " in l)
            self.assertEqual(kv["chip-factory:salt"].strip("\x00 "), base64.b64encode(b"S" * 32).decode())
            self.assertEqual(kv["chip-factory:verifier"].strip("\x00 "), TEST_VERIFIER_B64)
            self.assertEqual(set(entries) - {"chip-factory"},
                             {"discriminator", "iteration-count", "salt", "verifier"})


QR_SAMPLE = ('<?xml version="1.0" encoding="UTF-8"?>\n'
             '<svg width="5.8cm" height="5.8cm" viewBox="0 0 29 29" version="1.1" '
             'xmlns="http://www.w3.org/2000/svg"><g id="QRcode"><rect x="0" y="0" width="29" '
             'height="29" fill="#fff"/></g></svg>\n')


class TestLabel(unittest.TestCase):
    def test_embed_svg(self):
        out = m.embed_svg(QR_SAMPLE, 4.5, 1.2, 16)
        self.assertNotIn("<?xml", out)
        self.assertIn('<svg x="4.5" y="1.2" width="16" height="16" viewBox="0 0 29 29"', out)
        self.assertIn('<rect x="0" y="0" width="29"', out)   # inner rect untouched

    def test_fill_label(self):
        tpl = Path(m.LABEL_TEMPLATE).read_text()
        f = {"serial": "001", "fw": "1.1.0", "manual": "3497-011-2332"}
        with_qr = m.fill_label(tpl, f, QR_SAMPLE)
        self.assertNotIn("{{", with_qr)
        self.assertEqual(with_qr.count('<svg x='), 2)        # label + card
        self.assertIn("3497-011-2332", with_qr)
        no_qr = m.fill_label(tpl, f, None)
        self.assertNotIn("{{", no_qr)
        self.assertIn("no QR", no_qr)

    def assert_ids_valid(self, svg):
        """Well-formed XML, no duplicate id, every #ref resolves to an id."""
        ElementTree.fromstring(svg)
        ids = re.findall(r'\sid="([^"]+)"', svg)
        self.assertEqual(sorted({i for i in ids if ids.count(i) > 1}), [], "duplicate ids")
        refs = re.findall(r'(?:url\(#|href="#)([^")]+)', svg)
        self.assertTrue(set(refs) <= set(ids), "unresolved refs: %s" % (set(refs) - set(ids)))

    def test_prefix_ids_rewrites_ids_and_refs(self):
        svg = ('<svg xmlns="http://www.w3.org/2000/svg" xmlns:xlink="http://www.w3.org/1999/xlink">'
               '<defs><g id="Pattern"/></defs><g id="QRcode" data-id="Pattern">'
               '<use xlink:href="#Pattern"/><rect fill="url(#Pattern)" href="http://example.org/#Pattern"/></g></svg>')
        out = m.prefix_ids(svg, "p-")
        self.assertIn('id="p-Pattern"', out)
        self.assertIn('id="p-QRcode"', out)
        self.assertIn('xlink:href="#p-Pattern"', out)
        self.assertIn('fill="url(#p-Pattern)"', out)
        self.assertIn('data-id="Pattern"', out)      # not an id attribute
        self.assertIn('href="http://example.org/#Pattern"', out)   # external, untouched
        self.assert_ids_valid(out)

    def test_filled_label_has_unique_ids(self):
        tpl = Path(m.LABEL_TEMPLATE).read_text()
        f = {"serial": "001", "fw": "1.1.0", "manual": "3497-011-2332"}
        label = m.fill_label(tpl, f, QR_SAMPLE)
        self.assertEqual(label.count('id="QRcode"'), 0)
        self.assertIn('id="qr1-QRcode"', label)
        self.assertIn('id="qr2-QRcode"', label)
        self.assert_ids_valid(label)

    @unittest.skipUnless(shutil.which("qrencode"), "qrencode not installed: qr.svg step skipped")
    def test_qrencode_svg(self):
        svg = m.render_qr("MT:Y.K9042C00KA0648G00")
        self.assertIn("<svg", svg)
        self.assertIn("<svg", m.embed_svg(svg, 0, 0, 10))

    @unittest.skipUnless(shutil.which("qrencode"), "qrencode not installed: label id check skipped")
    def test_filled_label_with_real_qrencode_has_valid_ids(self):
        tpl = Path(m.LABEL_TEMPLATE).read_text()
        f = {"serial": "001", "fw": "1.1.0", "manual": "3497-011-2332"}
        label = m.fill_label(tpl, f, m.render_qr("MT:Y.K9042C00KA0648G00"))
        self.assertIn('id="qr1-Pattern"', label)
        self.assertIn('id="qr2-Pattern"', label)
        self.assert_ids_valid(label)


class TestCli(unittest.TestCase):
    """Runs dmt_mfg.py from a scratch copy of production/ (own-tree paths)."""

    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.prod = Path(self.tmp.name) / "production"
        src = Path(m.PROD)
        (self.prod / "tools").mkdir(parents=True)
        shutil.copy(src / "tools" / "dmt_mfg.py", self.prod / "tools")
        shutil.copytree(src / "labels", self.prod / "labels")
        (self.prod / "devices.csv").write_text(",".join(m.CSV_HEADER) + "\n")
        self.make_release("v9.9.9", fctry=True)
        # PATH for the child: a fake qrencode (so the suite does not depend on the real one);
        # tests set self.path = self.nobin for "qrencode missing".
        self.fakebin = Path(self.tmp.name) / "fakebin"
        self.nobin = Path(self.tmp.name) / "nobin"
        self.fakebin.mkdir()
        self.nobin.mkdir()
        fake = self.fakebin / "qrencode"
        fake.write_text("#!/bin/sh\ncat <<'EOF'\n%sEOF\n" % QR_SAMPLE)
        fake.chmod(0o755)
        self.path = "%s:%s" % (self.fakebin, os.environ["PATH"])

    def tearDown(self):
        self.tmp.cleanup()

    def make_release(self, name, fctry, board="yd-esp32-s3-n16r8"):
        rel = self.prod / "releases" / name
        for v in ("w", "ro"):
            (rel / board / v).mkdir(parents=True)
        extra = [{"name": "fctry", "type": "data", "subtype": "nvs", "offset": "0x16000", "size": "0x6000"}] if fctry else []
        parts = [{"name": "nvs", "type": "data", "subtype": "nvs", "offset": "0x9000", "size": "0xC000"}] + extra
        manifest = {"version": name[1:], "board": board,
                    "variants": {"w": {"partitions": parts}, "ro": {"partitions": parts}}}
        (rel / "manifest.json").write_text(json.dumps(manifest))

    def run_cli(self, *argv):
        args = ["--serial", "001", "--board", "yd-esp32-s3-n16r8", "--module", "max485-m",
                "--release", "v9.9.9"]
        for i in range(0, len(argv), 2):          # override or add options
            if argv[i] in args:
                args[args.index(argv[i]) + 1] = argv[i + 1]
            else:
                args += list(argv[i:i + 2])
        return subprocess.run([sys.executable, str(self.prod / "tools" / "dmt_mfg.py"), "provision"] + args,
                              capture_output=True, text=True,
                              env=dict(os.environ, PATH=self.path))

    def rows(self):
        with open(self.prod / "devices.csv", newline="") as f:
            return list(csv.DictReader(f))

    def snapshot(self):
        return sorted(str(p.relative_to(self.prod)) for p in self.prod.rglob("*")
                      if "releases" not in p.parts and "__pycache__" not in p.parts), \
            (self.prod / "devices.csv").read_text()

    def assertRefused(self, res, text, before):
        self.assertEqual(res.returncode, 1, res.stdout + res.stderr)
        self.assertIn("REFUSED", res.stderr)
        self.assertIn(text, res.stderr)
        self.assertEqual(self.snapshot(), before)         # nothing written

    @needs_idf
    def test_success_and_duplicate_refusals(self):
        res = self.run_cli()
        self.assertEqual(res.returncode, 0, res.stdout + res.stderr)
        d = self.prod / "devices" / "001"
        for name in ("fctry.csv", "fctry.bin", "codes.txt", "label.svg"):
            self.assertTrue((d / name).is_file(), name)
        self.assertEqual((d / "fctry.bin").stat().st_size, 0x6000)
        self.assertTrue((d / "qr.svg").is_file())
        self.assertEqual(oct((self.prod / "devices").stat().st_mode & 0o777), "0o700")
        rows = self.rows()
        self.assertEqual(len(rows), 1)
        row = rows[0]
        self.assertEqual((row["serial"], row["release"], row["flashed"], row["kind"], row["module"]),
                         ("001", "v9.9.9", "no", "unit", "max485-m"))
        codes = dict(l.split(": ", 1) for l in (d / "codes.txt").read_text().splitlines())
        self.assertEqual(codes["discriminator"], row["discriminator"])
        self.assertEqual(codes["manual"], m.manual_code(int(codes["discriminator"]), int(codes["passcode"])))
        self.assertEqual(codes["qr"], m.qr_payload(0xFFF1, 0x8000, 0, 2, int(codes["discriminator"]),
                                                   int(codes["passcode"])))
        import hashlib
        self.assertEqual(row["fctry_sha256"], hashlib.sha256((d / "fctry.bin").read_bytes()).hexdigest())
        csv_text = (self.prod / "devices.csv").read_text()
        for secret in (codes["passcode"], codes["qr"], codes["manual"], codes["salt_b64"]):
            self.assertNotIn(secret, csv_text)
        self.assertIn(codes["manual"][:4] + "-" + codes["manual"][4:7], (d / "label.svg").read_text())
        self.assertIn("fw 9.9.9", (d / "label.svg").read_text())
        # refusals after success
        before = self.snapshot()
        self.assertRefused(self.run_cli(), "already exists", before)
        shutil.rmtree(d)
        before = self.snapshot()
        self.assertRefused(self.run_cli(), "already in devices.csv", before)

    @needs_idf
    def test_dev_row(self):
        res = self.run_cli("--serial", "900", "--dev")
        self.assertEqual(res.returncode, 0, res.stdout + res.stderr)
        rows = self.rows()
        self.assertEqual(rows[0]["kind"], "dev")

    def test_unit_refused_without_qrencode(self):
        self.path = str(self.nobin)
        before = self.snapshot()
        self.assertRefused(self.run_cli(), "install it", before)

    @needs_idf
    def test_dev_ok_without_qrencode(self):
        self.path = str(self.nobin)
        res = self.run_cli("--serial", "901", "--dev")
        self.assertEqual(res.returncode, 0, res.stdout + res.stderr)
        self.assertIn("NO QR", res.stdout)
        self.assertFalse((self.prod / "devices" / "901" / "qr.svg").exists())

    def test_unit_serial_in_dev_range_refused(self):
        before = self.snapshot()
        self.assertRefused(self.run_cli("--serial", "900"), "dev-board range", before)
        self.assertRefused(self.run_cli("--serial", "999"), "dev-board range", before)

    @needs_idf
    def test_failure_after_fctry_rolls_back_row_and_folder(self):
        # a failing step (qrencode exits 1) must leave no device folder and no devices.csv row
        (self.fakebin / "qrencode").write_text("#!/bin/sh\nexit 1\n")
        before = (self.prod / "devices.csv").read_text()
        res = self.run_cli()
        self.assertNotEqual(res.returncode, 0)
        self.assertFalse((self.prod / "devices" / "001").exists())
        self.assertEqual((self.prod / "devices.csv").read_text(), before)

    @needs_idf
    def test_csv_append_failure_rolls_back(self):
        code = ("import sys; sys.path.insert(0, %r); import dmt_mfg as m\n"
                "def boom(row):\n"
                "    open(m.DEVICES_CSV, 'a').write('001,partial')\n"
                "    raise OSError('disk full')\n"
                "m.append_device = boom\n"
                "m.main(['provision','--serial','001','--board','yd-esp32-s3-n16r8',"
                "'--module','max485-m','--release','v9.9.9'])\n" % str(self.prod / "tools"))
        before = (self.prod / "devices.csv").read_text()
        res = subprocess.run([sys.executable, "-c", code], capture_output=True, text=True,
                             env=dict(os.environ, PATH=self.path))
        self.assertNotEqual(res.returncode, 0)
        self.assertFalse((self.prod / "devices" / "001").exists())
        self.assertEqual((self.prod / "devices.csv").read_text(), before)

    def test_malformed_manifest_is_clean_refusal(self):
        mf = self.prod / "releases" / "v9.9.9" / "manifest.json"
        before = self.snapshot()
        for text in ("{bad", "[]", '{"board": "yd-esp32-s3-n16r8", "variants": {"w": {"partitions": [1]}}}',
                     '{"board": "yd-esp32-s3-n16r8", "variants": {"w": {"partitions": [{"name": "fctry"}]}}}'):
            mf.write_text(text)
            res = self.run_cli()
            self.assertRefused(res, "manifest.json not usable", before)
            self.assertNotIn("Traceback", res.stderr)

    @needs_idf
    def test_discriminators_do_not_collide(self):
        for s in ("001", "002", "003"):
            self.assertEqual(self.run_cli("--serial", s).returncode, 0)
        discs = [r["discriminator"] for r in self.rows()]
        self.assertEqual(len(set(discs)), 3)

    def test_refusals(self):
        before = self.snapshot()
        self.assertRefused(self.run_cli("--release", "v8.8.8"), "no such release", before)
        self.make_release("v7.7.7", fctry=False)
        before = self.snapshot()
        self.assertRefused(self.run_cli("--release", "v7.7.7"), "no 'fctry' partition", before)
        self.assertRefused(self.run_cli("--board", "other-board"), "unknown board", before)
        self.assertRefused(self.run_cli("--module", "max232"), "unknown module", before)
        self.assertRefused(self.run_cli("--serial", "001", "--dev"), "--dev needs a serial", before)
        self.assertRefused(self.run_cli("--serial", "1"), "serial must be 3 digits", before)

    def test_existing_folder_and_csv_duplicate(self):
        (self.prod / "devices" / "001").mkdir(parents=True)
        before = self.snapshot()
        self.assertRefused(self.run_cli(), "already exists", before)
        (self.prod / "devices" / "001").rmdir()
        (self.prod / "devices.csv").write_text(",".join(m.CSV_HEADER) + "\n001,2026-01-01,v9.9.9,b,max485-m,1,x,no,unit\n")
        before = self.snapshot()
        self.assertRefused(self.run_cli(), "already in devices.csv", before)


if __name__ == "__main__":
    unittest.main()
