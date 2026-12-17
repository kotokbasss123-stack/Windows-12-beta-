#!/usr/bin/env python3
"""Generate one-time Gomios activation codes and the kernel hash table.

The plaintext codes are printed to stdout only; the repository receives
just the FNV-1a 64-bit hashes (kernel/promo_hashes.h), never the codes.
"""
import secrets
import sys

ALPHABET = "23456789ABCDEFGHJKMNPQRSTUVWXYZ"  # no look-alikes: 0/O/1/I/L
COUNT = 100


def fnv1a64(data: bytes) -> int:
    h = 0xCBF29CE484222325
    for b in data:
        h ^= b
        h = (h * 0x100000001B3) & 0xFFFFFFFFFFFFFFFF
    return h


def gen_code() -> str:
    body = "".join(secrets.choice(ALPHABET) for _ in range(10))
    return f"GOMIOS-{body[:5]}-{body[5:]}"


def main() -> None:
    codes = [gen_code() for _ in range(COUNT)]
    hashes = sorted({fnv1a64(c.encode()) for c in codes})
    assert len(hashes) == COUNT
    for c in codes:
        print(c)
    with open("kernel/promo_hashes.h", "w") as f:
        f.write("#pragma once\n\n")
        f.write("#define PROMO_CODE_COUNT %d\n\n" % COUNT)
        f.write("static const unsigned long long promo_hashes[PROMO_CODE_COUNT] = {\n")
        for i in range(0, COUNT, 4):
            f.write("    " + ", ".join("0x%016XULL" % h for h in hashes[i:i + 4]) + ",\n")
        f.write("};\n")
    print("wrote kernel/promo_hashes.h (%d hashes)" % len(hashes), file=sys.stderr)


if __name__ == "__main__":
    main()
