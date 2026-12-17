#!/usr/bin/env python3
"""Generate Gomios activation codes and the kernel key material.

Two schemes:

1. Tag scheme (any scale, default): a code is valid iff
       fnv1a64(SECRET + BODY) & TAG_MASK == TAG
   where BODY is the 10-char code body (no dashes). The kernel stores
   only the secret and the tag — the number of issued codes is
   unbounded (millions to billions).

2. Legacy hash list (first 100 gift-card codes): kept for backwards
   compatibility in kernel/promo_hashes.h.

Plaintext codes are written to files under a directory given with
--out-dir (or stdout with --stdout); the repository receives only
key material (kernel/promo_keys.h), never the codes.
"""
import argparse
import os
import secrets
import sys

ALPHABET = "23456789ABCDEFGHJKMNPQRSTUVWXYZ"  # no look-alikes: 0/O/1/I/L
ALPHABETrev = {c: i for i, c in enumerate(ALPHABET)}


def fnv1a64(data: bytes) -> int:
    h = 0xCBF29CE484222325
    for b in data:
        h ^= b
        h = (h * 0x100000001B3) & 0xFFFFFFFFFFFFFFFF
    return h


def load_secret(os_dir: str) -> tuple[str, str]:
    path = os.path.join(os_dir, "kernel", "promo_keys.h")
    secret = None
    with open(path) as f:
        for line in f:
            if line.startswith("#define PROMO_SECRET"):
                secret = line.split('"')[1]
    if not secret:
        raise SystemExit("promo_keys.h has no PROMO_SECRET; run with --rotate first")
    return secret, path


def gen_code(secret: str) -> str:
    payload = "".join(secrets.choice(ALPHABET) for _ in range(7))
    mac = (fnv1a64((secret + payload).encode()) & 0xFFFFFFFF) % 29791
    tag = (ALPHABET[mac % 31] + ALPHABET[(mac // 31) % 31] + ALPHABET[(mac // 961) % 31])
    body = payload + tag
    return f"GOMIOS-{body[:5]}-{body[5:]}"


def write_keys_h(secret: str, tag: int, path: str) -> None:
    with open(path, "w") as f:
        f.write("#pragma once\n\n")
        f.write("/* Tag-based promo validation: a code body is valid iff\n")
        f.write(" * fnv1a64(PROMO_SECRET body) & PROMO_TAG_MASK == PROMO_TAG.\n")
        f.write(" * Rotate by regenerating with tools/promos/gen_promos.py. */\n")
        f.write('#define PROMO_SECRET "%s"\n' % secret)
        f.write("#define PROMO_TAG 0x%06XULL\n" % tag)
        f.write("#define PROMO_TAG_MASK 0xFFFFFFULL\n")
    print("wrote %s (secret + tag 0x%06X)" % (path, tag), file=sys.stderr)


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("--count", type=int, default=100, help="codes to generate")
    ap.add_argument("--group-size", type=int, default=100000,
                    help="codes per output file")
    ap.add_argument("--out-dir", default=None, help="write code files here")
    ap.add_argument("--stdout", action="store_true", help="print codes to stdout")
    ap.add_argument("--rotate", action="store_true",
                    help="generate a new secret and rewrite kernel/promo_keys.h")
    ap.add_argument("--legacy-100", action="store_true",
                    help="regenerate the legacy 100-code hash list (kills old codes)")
    args = ap.parse_args()

    os_dir = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

    if args.rotate:
        secret = "".join(secrets.choice(ALPHABET) for _ in range(16))
        tag = fnv1a64(secret.encode()) & 0xFFFFFF
        write_keys_h(secret, tag, os.path.join(os_dir, "kernel", "promo_keys.h"))

    if args.legacy_100:
        secret, _ = load_secret(os_dir)
        codes = [gen_code(secret) for _ in range(100)]
        hashes = sorted({fnv1a64(c.encode()) for c in codes})
        assert len(hashes) == 100
        with open(os.path.join(os_dir, "kernel", "promo_hashes.h"), "w") as f:
            f.write("#pragma once\n\n")
            f.write("/* Legacy scheme: first gift-card batch (100 codes).\n")
            f.write(" * New batches use the tag scheme in promo_keys.h. */\n")
            f.write("#define PROMO_CODE_COUNT %d\n\n" % len(hashes))
            f.write("static const unsigned long long promo_hashes[PROMO_CODE_COUNT] = {\n")
            for i in range(0, len(hashes), 4):
                f.write("    " + ", ".join("0x%016XULL" % h for h in hashes[i:i + 4]) + ",\n")
            f.write("};\n")
        if args.stdout:
            for c in codes:
                print(c)
        print("wrote kernel/promo_hashes.h (%d hashes)" % len(hashes), file=sys.stderr)
        return

    if args.count <= 0:
        return
    secret, _ = load_secret(os_dir)
    codes = [gen_code(secret) for _ in range(args.count)]
    if args.stdout:
        for c in codes:
            print(c)
    if args.out_dir:
        os.makedirs(args.out_dir, exist_ok=True)
        per = max(1, args.group_size)
        n = 0
        for start in range(0, len(codes), per):
            n += 1
            path = os.path.join(args.out_dir, "gomios-codes-%02d.txt" % n)
            with open(path, "w") as f:
                f.write("\n".join(codes[start:start + per]) + "\n")
        print("wrote %d code files (%d codes) to %s" % (n, len(codes), args.out_dir),
              file=sys.stderr)


if __name__ == "__main__":
    main()
