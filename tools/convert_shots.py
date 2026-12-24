#!/usr/bin/env python3
"""Convert the port's 320x200 PPM captures into 3x nearest-neighbour PNGs.

Usage:
    python tools/convert_shots.py [raw_dir] [out_dir]

Default: docs/screenshots/raw -> docs/screenshots
"""
from pathlib import Path
import struct
import sys
import zlib

ROOT = Path(__file__).resolve().parent.parent
RAW = Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / "docs" / "screenshots" / "raw"
OUT = Path(sys.argv[2]) if len(sys.argv) > 2 else ROOT / "docs" / "screenshots"
SCALE = 3

MAP = {
    "title.ppm": "02_title.png",
    "map1.ppm": "03_map_level01.png",
    "play1.ppm": "04_play_level01.png",
    "jump.ppm": "05_play_level01_jump.png",
    "level2.ppm": "06_play_level02.png",
    "level5.ppm": "07_play_level05.png",
    "level8.ppm": "08_play_level08.png",
    "scroll.ppm": "09_play_level01_scroll.png",
    "end.ppm": "10_the_end.png",
}


def read_ppm(path: Path):
    data = path.read_bytes()
    if not data.startswith(b"P6"):
        raise ValueError(f"{path}: not a binary PPM")
    i = 2
    size = len(data)
    tokens = []
    while len(tokens) < 3:
        while i < size and data[i] in b" \t\r\n":
            i += 1
        if i < size and data[i] == ord("#"):
            while i < size and data[i] not in b"\r\n":
                i += 1
            continue
        j = i
        while j < size and data[j] not in b" \t\r\n":
            j += 1
        tokens.append(int(data[i:j]))
        i = j
    while i < size and data[i] in b" \t\r\n":
        i += 1
    w, h, maxval = tokens
    if maxval != 255:
        raise ValueError(f"{path}: unsupported maxval {maxval}")
    pixels = data[i:i + w * h * 3]
    if len(pixels) != w * h * 3:
        raise ValueError(f"{path}: truncated pixel data")
    return w, h, pixels


def write_png(path: Path, w: int, h: int, rows):
    raw = b"".join(b"\x00" + row for row in rows)

    def chunk(kind, body):
        return (struct.pack(">I", len(body)) + kind + body +
                struct.pack(">I", zlib.crc32(kind + body) & 0xFFFFFFFF))

    hdr = struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0)
    path.write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", hdr) +
                     chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))


def convert(path: Path, dst: Path):
    w, h, pixels = read_ppm(path)
    rows = []
    for y in range(h):
        line = bytearray()
        base = y * w * 3
        for x in range(w):
            px = pixels[base + x * 3:base + x * 3 + 3]
            line += px * SCALE
        for _ in range(SCALE):
            rows.append(bytes(line))
    write_png(dst, w * SCALE, h * SCALE, rows)
    print(f"{path.name} -> {dst.relative_to(ROOT)} ({w * SCALE}x{h * SCALE})")


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    for src_name, dst_name in MAP.items():
        src = RAW / src_name
        if src.exists():
            convert(src, OUT / dst_name)
        else:
            print(f"skip missing {src}")


if __name__ == "__main__":
    main()
