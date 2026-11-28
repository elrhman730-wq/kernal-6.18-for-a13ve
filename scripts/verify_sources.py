#!/usr/bin/env python3
"""Verify kernel versions from immutable upstream and A13VE source URLs."""
import re
import sys
import urllib.request

SOURCES = {
    "mainline-6.18": (
        "https://raw.githubusercontent.com/mt6768-mainline/linux/"
        "c75a6bdd2a48359f1f099e5dc26859a4e8a6613d/Makefile",
        (6, 18, 0),
    ),
    "a13ve-reference-4.19.325": (
        "https://raw.githubusercontent.com/AlfCraft07/"
        "android_kernel_samsung_mt6768-k419/"
        "27c5f42442b993197b3a52a1a549d245da68d8b0/Makefile",
        (4, 19, 325),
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
