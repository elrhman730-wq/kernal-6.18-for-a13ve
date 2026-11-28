#!/usr/bin/env python3
"""Verify source Makefiles from immutable/raw GitHub URLs without cloning huge trees."""
import re
import sys
import urllib.request

SOURCES = {
    "mainline": (
        "https://raw.githubusercontent.com/mt6768-mainline/linux/"
        "c75a6bdd2a48359f1f099e5dc26859a4e8a6613d/Makefile",
        (6, 18, 0),
    ),
    "a13ve-reference": (
        "https://raw.githubusercontent.com/SavedByLight-WIP/"
        "android_kernel_samsung_a13ve_mt6768/a4a0eb7c1b6c84f614ac2671f1bb4da6828de6ad/kernel/Makefile",
        (4, 19, 191),
    ),
}

def version(text):
    fields = {}
    for key in ("VERSION", "PATCHLEVEL", "SUBLEVEL"):
        match = re.search(rf"^{key}\s*=\s*(\d+)", text, re.M)
        if not match:
            raise ValueError(f"Missing {key} in Makefile")
        fields[key] = int(match.group(1))
    return fields["VERSION"], fields["PATCHLEVEL"], fields["SUBLEVEL"]

def main():
    errors = []
    for name, (url, expected) in SOURCES.items():
        try:
            req = urllib.request.Request(url, headers={"User-Agent": "A13VE-Kernel-Source-Audit"})
            with urllib.request.urlopen(req, timeout=30) as response:
                actual = version(response.read().decode("utf-8", "replace"))
            print(f"{name}: found {'.'.join(map(str, actual))}; expected {'.'.join(map(str, expected))}")
            if actual != expected:
                errors.append(f"{name}: version mismatch")
        except Exception as exc:
            errors.append(f"{name}: {exc}")
    if errors:
        print("SOURCE CHECK FAILED:")
        print("\n".join(f" - {e}" for e in errors))
        return 1
    print("SOURCE CHECK PASSED")
    return 0

if __name__ == "__main__":
    sys.exit(main())
