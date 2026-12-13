#!/usr/bin/env python3
"""Check that every backend reproduces the serial reference.

usage: check_consistency.py <reference_exe> <other_exe> [<other_exe> ...]

Runs each executable on the same small problem and compares final energies.
Positions can differ in the last bits between backends, so a relative tolerance is used.
"""
import json
import subprocess
import sys

ARGS = ["--n", "512", "--steps", "5", "--seed", "7"]
REL_TOL = 1e-5


def run(exe: str) -> dict:
    out = subprocess.run([exe, *ARGS], check=True, capture_output=True, text=True).stdout
    return json.loads(out.strip().splitlines()[-1])


def main() -> int:
    if len(sys.argv) < 3:
        print(__doc__)
        return 2
    ref = run(sys.argv[1])
    failed = False
    for exe in sys.argv[2:]:
        res = run(exe)
        denom = max(abs(ref["energy_final"]), 1e-30)
        rel = abs(res["energy_final"] - ref["energy_final"]) / denom
        status = "OK " if rel <= REL_TOL else "FAIL"
        print(f"{status} {res['backend']:<10} rel. energy diff vs {ref['backend']}: {rel:.3e} (tol {REL_TOL:.0e})")
        failed |= rel > REL_TOL
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
