#!/usr/bin/env python3
"""Build gomios-dual.img: a USB image with two boot entries.

Partition 1 (FAT16, syslinux): Linux kernel (vmlinuz) + tiny initramfs
  -> "Gomios/Linux", plus chain.c32 entry that boots partition 2.
Partition 2: the Gomios OS image itself (stage1 VBR patched with the
  partition LBA so it loads stage2/kernel relative to its partition).
"""
import argparse
import struct
import subprocess
import sys
import os

OS_DIR = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
BUILD = os.path.join(OS_DIR, "build")
OUT = os.path.join(OS_DIR, "gomios-dual.img")

SECT = 512
P1_LBA = 2048
P1_SECTORS = 48195          # 3 * 255 * 63, ~23.5 MiB
P2_LBA = P1_LBA + P1_SECTORS
P2_SECTORS = 2048           # 1 MiB for the 40 KiB Gomios image
TOTAL_LBA = P2_LBA + P2_SECTORS

SYSLINUX_MBR = "/usr/lib/syslinux/mbr/mbr.bin"
SYSLINUX_MODULES = "/usr/lib/syslinux/modules/bios"


def build_fs(linux_kernel: str, initrd: str, workdir: str, plus_windows: bool) -> bytes:
    fs = os.path.join(workdir, "fs.img")
    subprocess.run(["mformat", "-i", fs, "-C", "-T", str(P1_SECTORS),
                    "-h", "255", "-s", "63"], check=True)
    cfg = (
        "SERIAL 0 115200\n"
        "DEFAULT gomioslinux\n"
        "PROMPT 1\n"
        "TIMEOUT 300\n"
        "\n"
        "LABEL gomioslinux\n"
        "  MENU LABEL Gomios/Linux\n"
        "  KERNEL /vmlinuz\n"
        "  APPEND initrd=/initrd.gz console=tty0 console=ttyS0,115200n8 quiet\n"
        "\n"
        "LABEL gomios\n"
        "  MENU LABEL Gomios (own kernel)\n"
        "  KERNEL chain.c32\n"
        "  APPEND hd0 2\n"
    )
    if plus_windows:
        cfg += (
            "\n"
            "LABEL windows\n"
            "  MENU LABEL Windows (installed on this PC)\n"
            "  KERNEL chain.c32\n"
            "  APPEND hd1\n"
        )
    with open(os.path.join(workdir, "syslinux.cfg"), "w") as f:
        f.write(cfg)
    for src, dst in [
        (linux_kernel, "vmlinuz"),
        (initrd, "initrd.gz"),
        (os.path.join(SYSLINUX_MODULES, "ldlinux.c32"), "ldlinux.c32"),
        (os.path.join(SYSLINUX_MODULES, "chain.c32"), "chain.c32"),
        (os.path.join(SYSLINUX_MODULES, "libcom32.c32"), "libcom32.c32"),
        (os.path.join(SYSLINUX_MODULES, "libutil.c32"), "libutil.c32"),
        (os.path.join(workdir, "syslinux.cfg"), "syslinux.cfg"),
    ]:
        subprocess.run(["mcopy", "-i", fs, "-n", "-o", src, f"::{dst}"], check=True)
    subprocess.run(["syslinux", "--install", "-i", fs], check=True)
    with open(fs, "rb") as f:
        return f.read()


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("linux_kernel")
    ap.add_argument("initrd")
    ap.add_argument("--workdir", default="/tmp/dualwork")
    ap.add_argument("--plus-windows", action="store_true",
                    help="add a menu entry chainloading the installed Windows (hd1)")
    ap.add_argument("--out", default=None)
    args = ap.parse_args()
    linux_kernel = args.linux_kernel
    initrd = args.initrd
    workdir = args.workdir
    out = args.out or OUT
    os.makedirs(workdir, exist_ok=True)

    with open(os.path.join(BUILD, "stage1.bin"), "rb") as f:
        stage1 = bytearray(f.read())
    assert len(stage1) == 512 and stage1[510:512] == b"\x55\xaa"
    struct.pack_into("<I", stage1, 24, P2_LBA)   # part_off

    with open(os.path.join(OS_DIR, "gomios.img"), "rb") as f:
        gomios = f.read()
    assert len(gomios) == 40960

    img = bytearray(TOTAL_LBA * SECT)
    with open(SYSLINUX_MBR, "rb") as f:
        mbr = f.read()
    assert len(mbr) == 440
    img[0:440] = mbr

    def entry(active, ptype, first, count):
        return struct.pack("<B3sB3sII", 0x80 if active else 0,
                           b"\xfe\xff\xff", ptype, b"\xfe\xff\xff", first, count)

    table = (entry(True, 0x0E, P1_LBA, P1_SECTORS)
             + entry(False, 0x83, P2_LBA, P2_SECTORS)
             + b"\x00" * 16 + b"\x00" * 16)
    img[446:510] = table
    img[510:512] = b"\x55\xaa"

    fs = build_fs(linux_kernel, initrd, workdir, args.plus_windows)
    assert len(fs) == P1_SECTORS * SECT
    img[P1_LBA * SECT:(P1_LBA + P1_SECTORS) * SECT] = fs

    part2 = bytearray(P2_SECTORS * SECT)
    part2[0:len(stage1)] = stage1
    part2[SECT:SECT + len(gomios) - SECT] = gomios[SECT:]
    img[P2_LBA * SECT:(P2_LBA + P2_SECTORS) * SECT] = part2

    with open(out, "wb") as f:
        f.write(img)
    entries = "gomioslinux (default), gomios (chain->part2 @LBA %d)" % P2_LBA
    if args.plus_windows:
        entries += ", windows (chain->hd1)"
    print("wrote", out, len(img), "bytes; entries:", entries)


if __name__ == "__main__":
    main()
