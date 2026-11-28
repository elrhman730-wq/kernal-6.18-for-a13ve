#!/usr/bin/env python3
"""Fail-closed release gate. It does not claim hardware compatibility."""
import json
import sys
from pathlib import Path

MANIFEST = Path("audit/compatibility.json")
ALLOWED = {"pass"}
def main() -> int:
    data = json.loads(MANIFEST.read_text())
    gates = data.get("critical_gates", {})
    failed = []
    for name, status in gates.items():
        if status not in ALLOWED:
            failed.append((name, status))
    if data.get("release_allowed") is not True:
        failed.append(("release_allowed", data.get("release_allowed")))
    if failed:
        print("COMPATIBILITY GATE: BLOCKED")
        for name, status in failed:
            print(f" - {name}: {status}")
        print("No build artifact or flashable package may be published.")
        return 2
    print("COMPATIBILITY GATE: PASSED (manifest sign-off only; inspect evidence)")
    return 0

if __name__ == "__main__":
    sys.exit(main())
