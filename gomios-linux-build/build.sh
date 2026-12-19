#!/bin/sh
# Gomios OS 1.0 - one-command ISO build
# Usage:   sudo sh build.sh
# Result:  live-image-amd64.hybrid.iso (~2.5 GB) + .sha256 checksum
set -e
cd "$(dirname "$0")"

if [ "$(id -u)" != "0" ]; then
    echo "Run as root: sudo sh build.sh"
    exit 1
fi

echo "[1/4] Installing build tools..."
if command -v apt-get >/dev/null 2>&1; then
    apt-get update
    apt-get install -y live-build squashfs-tools dosfstools e2fsprogs
else
    echo "ERROR: only Debian/Ubuntu is supported by this script."
    exit 1
fi

echo "[2/4] Cleaning previous build..."
lb clean >/dev/null 2>&1 || true
rm -rf chroot cache .build
rm -f live-image-amd64.hybrid.iso live-image-amd64.hybrid.iso.sha256

echo "[3/4] Building ISO (this takes 30-90 minutes)..."
lb build

echo "[4/4] Checksum..."
sha256sum live-image-amd64.hybrid.iso > live-image-amd64.hybrid.iso.sha256

echo ""
echo "=== DONE ==="
ls -lh live-image-amd64.hybrid.iso
cat live-image-amd64.hybrid.iso.sha256
echo "Give testers BOTH files: the ISO and the .sha256."
