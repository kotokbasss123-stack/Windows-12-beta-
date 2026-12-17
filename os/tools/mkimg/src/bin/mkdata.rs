use std::env;
use std::process;

const SEC: usize = 512;
const SPC: u16 = 4;
const RESERVED: u16 = 1;
const NFATS: u16 = 2;
const ROOT_ENTRIES: u16 = 32;
const SPF: u16 = 8;
const TOTAL: u16 = 2048;

fn put16(buf: &mut [u8], off: usize, v: u16) {
    buf[off] = v as u8;
    buf[off + 1] = (v >> 8) as u8;
}

fn put32(buf: &mut [u8], off: usize, v: u32) {
    for i in 0..4 {
        buf[off + i] = (v >> (8 * i)) as u8;
    }
}

fn name83(name: &str) -> [u8; 11] {
    let mut out = [b' '; 11];
    let (base, ext) = match name.split_once('.') {
        Some((b, e)) => (b, Some(e)),
        None => (name, None),
    };
    for (i, c) in base.chars().take(8).enumerate() {
        out[i] = c.to_ascii_uppercase() as u8;
    }
    if let Some(e) = ext {
        for (i, c) in e.chars().take(3).enumerate() {
            out[8 + i] = c.to_ascii_uppercase() as u8;
        }
    }
    out
}

fn main() {
    let args: Vec<String> = env::args().collect();
    if args.len() < 4 || args.len() % 2 != 0 {
        eprintln!("usage: mkdata <out.img> <name83> <text> [<name83> <text> ...]");
        process::exit(2);
    }

    let mut image = vec![0u8; TOTAL as usize * SEC];

    let bp = &mut image[..SEC];
    put16(bp, 11, SEC as u16);
    bp[13] = SPC as u8;
    put16(bp, 14, RESERVED);
    bp[16] = NFATS as u8;
    put16(bp, 17, ROOT_ENTRIES);
    put16(bp, 19, TOTAL);
    bp[21] = 0xF8;
    put16(bp, 22, SPF);
    put16(bp, 24, 63);
    put16(bp, 26, 16);
    put32(bp, 28, 0);
    bp[36] = 0x80;
    bp[38] = 0x29;
    put32(bp, 39, 0x57313200);
    bp[43..54].copy_from_slice(b"GOMIOSDATA ");
    bp[54..62].copy_from_slice(b"FAT16   ");
    bp[510] = 0x55;
    bp[511] = 0xAA;

    let fat_lba = RESERVED as usize;
    let root_lba = (RESERVED + NFATS * SPF) as usize;
    let data_lba = root_lba + ROOT_ENTRIES as usize * 32 / SEC;
    let max_cluster = ((TOTAL as usize - data_lba) / SPC as usize) as u16;

    let mut next_free: u16 = 2;
    let mut root_off = 0usize;

    for pair in args[2..].chunks(2) {
        let name = &pair[0];
        let text = &pair[1];
        if next_free >= max_cluster {
            eprintln!("mkdata: out of clusters for {name}");
            process::exit(1);
        }

        let bytes = text.as_bytes();
        let clusters = (bytes.len() + SPC as usize * SEC - 1) / (SPC as usize * SEC);
        let first = next_free;

        for c in 0..clusters {
            let cur = next_free;
            next_free += 1;
            let value = if c + 1 == clusters {
                0xFFFF
            } else {
                next_free
            };
            let fat_off = fat_lba * SEC + cur as usize * 2;
            if fat_off + 1 >= root_lba * SEC {
                eprintln!("mkdata: FAT overflow for {name}");
                process::exit(1);
            }
            image[fat_off] = value as u8;
            image[fat_off + 1] = (value >> 8) as u8;

            let start = c * SPC as usize * SEC;
            let end = ((c + 1) * SPC as usize * SEC).min(bytes.len());
            let dst = data_lba * SEC + (cur - 2) as usize * SPC as usize * SEC;
            image[dst..dst + (end - start)].copy_from_slice(&bytes[start..end]);
        }

        let entry = &mut image[root_lba * SEC + root_off..root_lba * SEC + root_off + 32];
        entry[..11].copy_from_slice(&name83(name));
        entry[11] = 0x20;
        put16(entry, 26, first);
        put32(entry, 28, bytes.len() as u32);
        root_off += 32;

        if root_off >= ROOT_ENTRIES as usize * 32 {
            eprintln!("mkdata: root directory full");
            process::exit(1);
        }
    }

    let fat1 = fat_lba * SEC;
    let fat2 = (RESERVED as usize + SPF as usize) * SEC;
    let fat_len = SPF as usize * SEC;
    image.copy_within(fat1..fat1 + fat_len, fat2);

    std::fs::write(&args[1], &image).unwrap_or_else(|e| {
        eprintln!("mkdata: cannot write {}: {e}", args[1]);
        process::exit(1);
    });
    println!(
        "mkdata: wrote {} ({} KiB, {} files)",
        args[1],
        image.len() / 1024,
        args.len() / 2
    );
}
