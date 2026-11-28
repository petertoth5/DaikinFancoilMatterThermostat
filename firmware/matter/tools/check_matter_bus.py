#!/usr/bin/env python3
"""Proves what the Matter image (firmware/matter) contains of the bus stack (tasks 015, 020).

  check_matter_bus.py --self-test
  check_matter_bus.py --nm <nm> --mode sim|bus|bus-write <elf>   forbidden and required symbols of the mode
  check_matter_bus.py --sources <root>                 phase-1 source scan (check_bus_access.scan_tree) on <root>

Modes (MODES): sim = the simulated source, no bus symbol at all; bus = the read-only bus image, no write
and no esp-modbus symbol, and the read path present; bus-write = the production image (task 021b): the Matter
write path present (mb_link_write, FC06 builder, write_guard_matter_step) and the phase-1 console write path
(write_guard_arm/command/step/disarm, bus_write_, mb_console_write) absent.
Symbol check: a symbol is forbidden if, after stripping leading underscores, it starts with one
of the mode's forbidden prefixes (defined or undefined); a required symbol must be defined. Limit:
C++-mangled names (_ZN...) are not matched; bus code is C.

Source scan: loads firmware/tools/check_bus_access.py read-only through importlib and calls its
scan_tree(root). That script has no root argument and never scans firmware/matter/, so this is
the only way to reuse it unmodified. Limits: it relies on an internal function of that script;
components reused from phase 1 are covered by the phase-1 lint, not here; scan_tree looks only
at <root>/main and <root>/components.
"""
import argparse
import importlib.util
import os
import re
import subprocess
import sys

SANITY_SYMBOL = "app_main"  # defined in every image of this project
MODES = {
    "sim": {
        "forbidden": ("mb_link_", "rs485_port_", "mb_rtu_", "bus_task_", "write_guard_", "bus_write_", "bus_mwrite_",
                      "mbc_", "mbm_", "mbs_"),
        "required": (),
    },
    "bus": {
        "forbidden": ("mbc_", "mbm_", "mbs_", "mb_link_write", "mb_rtu_build_fc06", "mb_rtu_parse_fc06",
                      "mb_rtu_fc06_", "write_guard_", "bus_write_", "bus_mwrite_"),
        "required": ("mb_link_hold_receive", "mb_link_read", "mb_rtu_build_fc03", "bus_task_start"),
    },
    "bus-write": {
        "forbidden": ("mbc_", "mbm_", "mbs_", "bus_write_", "mb_console_write", "write_guard_arm",
                      "write_guard_command", "write_guard_step", "write_guard_disarm"),
        "required": ("mb_link_hold_receive", "mb_link_read", "mb_rtu_build_fc03", "bus_task_start", "mb_link_write",
                     "mb_rtu_build_fc06", "write_guard_matter_step"),
    },
}
UNDEFINED_TYPES = ("U", "w", "v")
# nm lines: "<value> <type> <name>"; the value is blank for undefined symbols.
RE_NM_LINE = re.compile(r"^\s*(?:[0-9a-fA-F]+\s+)?([A-Za-z?-])\s+(\S+)\s*$")
BUS_ACCESS_SCRIPT = os.path.join(os.path.dirname(os.path.abspath(__file__)),
                                 "..", "..", "tools", "check_bus_access.py")


def parse_nm(nm_output):
    """Return (all symbol names, defined symbol names) from `nm` output."""
    names, defined = set(), set()
    for line in nm_output.splitlines():
        m = RE_NM_LINE.match(line)
        if not m:
            continue
        names.add(m.group(2))
        if m.group(1) not in UNDEFINED_TYPES:
            defined.add(m.group(2))
    return names, defined


def forbidden_symbols(names, mode):
    prefixes = MODES[mode]["forbidden"]
    return sorted(n for n in names if n.lstrip("_").startswith(prefixes))


def missing_required(defined, mode):
    present = {n.lstrip("_") for n in defined}
    return [r for r in MODES[mode]["required"] if r not in present]


def sanity_problems(defined):
    """An empty or foreign nm output proves nothing, so it fails instead of passing."""
    if not defined:
        return ["no defined symbols parsed from nm output"]
    if SANITY_SYMBOL not in defined:
        return [f"{SANITY_SYMBOL} not defined (wrong ELF or nm output format)"]
    return []


def check_nm_output(nm_output, mode):
    """Return the list of problem messages; empty means the image is as the mode requires."""
    names, defined = parse_nm(nm_output)
    problems = sanity_problems(defined)
    if problems:
        return problems
    problems = [f"forbidden symbol in {mode} image: {n}" for n in forbidden_symbols(names, mode)]
    return problems + [f"required symbol missing in {mode} image: {r}" for r in missing_required(defined, mode)]


def run_nm(nm, elf):
    """Return (nm stdout, error text); error is None on success."""
    if not os.path.isfile(elf):
        return None, f"ELF not found: {elf}"
    try:
        result = subprocess.run([nm, elf], capture_output=True, text=True, check=False)
    except OSError as e:
        return None, f"cannot run nm '{nm}': {e}"
    if result.returncode != 0:
        return None, f"nm exited with {result.returncode}: {result.stderr.strip()}"
    return result.stdout, None


def check_elf(nm, mode, elf):
    nm_output, error = run_nm(nm, elf)
    problems = [error] if error else check_nm_output(nm_output, mode)
    for problem in problems:
        print(f"check_matter_bus: FAIL: {problem}")
    if not problems:
        print(f"check_matter_bus: ok: image symbols match mode {mode}")
    return 1 if problems else 0


def load_scan_tree():
    spec = importlib.util.spec_from_file_location("check_bus_access", BUS_ACCESS_SCRIPT)
    module = importlib.util.module_from_spec(spec)
    sys.dont_write_bytecode = True  # keep firmware/tools free of __pycache__ from this import
    spec.loader.exec_module(module)
    return module.scan_tree


def check_sources(root):
    if not os.path.isdir(root):
        print(f"check_matter_bus: FAIL: source root not found: {root}")
        return 1
    violations = load_scan_tree()(root)
    for rel, line, rule, msg in violations:
        print(f"{rel}:{line}: {rule}: {msg}")
    if not violations:
        print("check_matter_bus: ok: source scan found no bus-access violations")
    return 1 if violations else 0


def _nm_text(*entries):
    return "\n".join(entries) + "\n"


def _self_test_cases():
    """(name, mode, nm output, whether the check must fail)."""
    cases = []
    for mode, spec in MODES.items():
        base = ["400d0000 T app_main", "3fc90000 D some_data"] + [f"400d0100 T {r}" for r in spec["required"]]
        cases.append((f"{mode}: clean image", mode, _nm_text(*base), False))
        for prefix in spec["forbidden"]:
            cases.append((f"{mode}: {prefix} defined", mode, _nm_text(*base, f"400d0010 T {prefix}x"), True))
            cases.append((f"{mode}: {prefix} undefined", mode, _nm_text(*base, f"         U {prefix}x"), True))
            cases.append((f"{mode}: _{prefix} leading underscore", mode, _nm_text(*base, f"400d0010 t _{prefix}x"), True))
            cases.append((f"{mode}: __{prefix} two underscores", mode, _nm_text(*base, f"400d0010 t __{prefix}x"), True))
            cases.append((f"{mode}: near miss x{prefix}", mode, _nm_text(*base, f"400d0010 T x{prefix}a"), False))
        for missing in spec["required"]:
            rest = [e for e in base if not e.endswith(f" {missing}")]
            cases.append((f"{mode}: {missing} missing", mode, _nm_text(*rest), True))
            cases.append((f"{mode}: {missing} only undefined", mode, _nm_text(*rest, f"         U {missing}"), True))
        cases += [
            (f"{mode}: empty nm output", mode, "", True),
            (f"{mode}: only blank lines", mode, "\n\n", True),
            (f"{mode}: app_main missing", mode, _nm_text(*[e for e in base if not e.endswith(" app_main")]), True),
            (f"{mode}: app_main only undefined", mode, _nm_text("         U app_main"), True),
        ]
    cases += [
        # sim forbids the whole bus stack, bus requires part of it: the same symbol decides differently.
        ("bus symbol allowed in bus mode", "bus", _nm_text("400d0000 T app_main", "400d0100 T mb_link_hold_receive",
         "400d0101 T mb_link_read", "400d0102 T mb_rtu_build_fc03", "400d0103 T bus_task_start", "400d0104 T mb_rtu_parse_fc03"), False),
        ("write path forbidden in bus mode", "bus", _nm_text("400d0000 T app_main", "400d0100 T mb_link_hold_receive",
         "400d0101 T mb_link_read", "400d0102 T mb_rtu_build_fc03", "400d0103 T bus_task_start", "400d0104 T mb_link_write_dummy"), True),
        # bus-write: the Matter policy symbols are allowed, the console policy symbols are not (prefix is not shared).
        ("matter policy allowed in bus-write mode", "bus-write", _nm_text("400d0000 T app_main",
         *[f"400d01{i:02x} T {r}" for i, r in enumerate(MODES["bus-write"]["required"])],
         "400d0200 T write_guard_matter_init", "400d0201 T write_guard_matter_check"), False),
        ("console policy forbidden in bus-write mode", "bus-write", _nm_text("400d0000 T app_main",
         *[f"400d01{i:02x} T {r}" for i, r in enumerate(MODES["bus-write"]["required"])],
         "400d0200 T write_guard_step"), True),
    ]
    return cases


def self_test():
    failures = 0
    cases = _self_test_cases()
    for name, mode, nm_output, expect_failure in cases:
        failed = bool(check_nm_output(nm_output, mode))
        if failed != expect_failure:
            print(f"self-test FAIL: {name}: expected failure={expect_failure}, got {failed}")
            failures += 1
    if failures:
        print(f"self-test: {failures} of {len(cases)} cases failed")
        return 1
    print(f"self-test: {len(cases)} cases ok")
    return 0


def main(argv):
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--self-test", action="store_true")
    parser.add_argument("--nm", metavar="NM", help="nm executable; the ELF is the positional argument")
    parser.add_argument("--mode", choices=sorted(MODES), help="image kind checked with --nm")
    parser.add_argument("--sources", metavar="ROOT")
    parser.add_argument("elf", nargs="?")
    args = parser.parse_args(argv)
    if args.self_test:
        return self_test()
    if args.nm:
        if not args.elf or not args.mode:
            parser.error("--nm needs --mode and an ELF file")
        return check_elf(args.nm, args.mode, args.elf)
    if args.sources:
        return check_sources(args.sources)
    parser.error("one of --self-test, --nm, --sources is required")


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
