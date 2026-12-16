use std::env;
use std::fs;
use std::process;

const SECTOR: usize = 512;
const STAGE2_SECTORS: usize = 8;
const KERNEL_SECTORS: usize = 64;
const KERNEL_LBA: usize = 16;

fn read_padded(path: &str, size: usize, what: &str) -> Vec<u8> {
    let data = fs::read(path).unwrap_or_else(|e| {
        eprintln!("mkimg: cannot read {what} from {path}: {e}");
        process::exit(1);
    });
    if data.len() > size {
        eprintln!(
            "mkimg: {what} is {} bytes, exceeds {}-byte slot",
            data.len(),
            size
        );
        process::exit(1);
    }
    let mut out = vec![0u8; size];
    out[..data.len()].copy_from_slice(&data);
    out
}

fn main() {
    let args: Vec<String> = env::args().collect();
    if args.len() != 5 {
        eprintln!("usage: mkimg <stage1.bin> <stage2.bin> <kernel.bin> <out.img>");
        process::exit(2);
    }

    let stage1 = read_padded(&args[1], SECTOR, "stage1");
    let stage2 = read_padded(&args[2], STAGE2_SECTORS * SECTOR, "stage2");
    let kernel = read_padded(&args[3], KERNEL_SECTORS * SECTOR, "kernel");

    if &stage1[510..512] != &[0x55, 0xAA] {
        eprintln!("mkimg: stage1 has no boot signature 0xAA55");
        process::exit(1);
    }

    let total = (KERNEL_LBA + KERNEL_SECTORS) * SECTOR;
    let mut image = vec![0u8; total];

    let at = |lba: usize| lba * SECTOR;
    image[at(0)..at(1)].copy_from_slice(&stage1);
    image[at(1)..at(1 + STAGE2_SECTORS)].copy_from_slice(&stage2);
    image[at(KERNEL_LBA)..at(KERNEL_LBA + KERNEL_SECTORS)].copy_from_slice(&kernel);

    fs::write(&args[4], &image).unwrap_or_else(|e| {
        eprintln!("mkimg: cannot write {}: {e}", args[4]);
        process::exit(1);
    });
    println!(
        "mkimg: wrote {} ({total} bytes, {} KiB)",
        args[4],
        total / 1024
    );
}
