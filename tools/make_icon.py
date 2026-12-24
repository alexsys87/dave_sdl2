#!/usr/bin/env python3
"""Generate Dangerous Dave's red cap application icon (side/profile view, facing right).

Outputs:
  assets/dave.ico         multi-resolution Windows icon (16..256 px)
  assets/dave_icon.png    256x256 preview/source PNG
  src/icon_data.c         64x64 RGBA pixels for SDL_SetWindowIcon
  docs/icon.png           256x256 icon for README

The artwork is drawn procedurally with hard shapes, a dark cartoon outline and
the game's red/pink cap palette, supersampled for smooth small sizes.
No third-party Python modules are required.
"""
from __future__ import annotations

import math
import os
import struct
import zlib

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

# Palette (sRGB, alpha 255).
OUTLINE = (43, 7, 7, 255)
RED_MAIN = (212, 26, 26, 255)
RED_HI = (246, 78, 62, 255)
RED_SEAM = (255, 164, 148, 255)
RED_SHADE = (160, 15, 15, 255)
RED_DARK = (118, 8, 8, 255)
BILL_MAIN = (202, 22, 22, 255)

# Profile geometry in normalized icon coordinates (0..1), cap facing right.
XSHIFT = -0.017
YSHIFT = -0.030

# Crown: upper half of an ellipse standing on the band.
CROWN_CX, CROWN_CY = 0.600, 0.680 + YSHIFT
CROWN_RX, CROWN_RY = 0.330, 0.400

# Band around the head (rounded rectangle beneath the crown).
BAND_X0, BAND_X1 = 0.270, 0.930
BAND_Y0, BAND_Y1 = 0.640 + YSHIFT, 0.770 + YSHIFT
BAND_R = 0.045

# Visor/brim sticking out to the left; tapered (thicker at the root).
BILL_CX, BILL_CY = 0.200, 0.725 + YSHIFT
BILL_RX, BILL_RY = 0.165, 0.056
BILL_ANGLE = math.radians(-8.0)
BILL_COS, BILL_SIN = math.cos(BILL_ANGLE), math.sin(BILL_ANGLE)

OUTLINE_T = 0.028


def round_rect(x: float, y: float, x0: float, y0: float, x1: float, y1: float, r: float) -> bool:
    if x < x0 or x > x1 or y < y0 or y > y1:
        return False
    dx = x - x0
    if x1 - x < dx:
        dx = x1 - x
    dy = y - y0
    if y1 - y < dy:
        dy = y1 - y
    if dx >= r or dy >= r:
        return True
    qx = r - dx
    qy = r - dy
    return qx * qx + qy * qy <= r * r


def seam_y(x: float) -> float:
    t = (x - (CROWN_CX - CROWN_RX)) / (2.0 * CROWN_RX)
    if t < 0.0:
        t = 0.0
    elif t > 1.0:
        t = 1.0
    return 0.640 + YSHIFT + 0.012 * math.sin(math.pi * t)


def sample(x: float, y: float, detail: bool):
    # Draw the profile facing left, mirrored horizontally to face right.
    x = 1.0 - x + XSHIFT

    # --- visor/brim (tilted, tapered ellipse) ---
    dx = x - BILL_CX
    dy = y - BILL_CY
    u = dx * BILL_COS + dy * BILL_SIN
    v = -dx * BILL_SIN + dy * BILL_COS
    taper = 1.0 + 0.30 * (u / BILL_RX)
    if taper < 0.55:
        taper = 0.55
    half = BILL_RY * taper
    bq = (u / BILL_RX) ** 2 + (v / half) ** 2
    in_bill = bq <= 1.0
    boq = (u / (BILL_RX + OUTLINE_T)) ** 2 + (v / (half + OUTLINE_T)) ** 2
    in_bill_out = boq <= 1.0

    # --- crown + band ---
    edx = (x - CROWN_CX) / CROWN_RX
    edy = (y - CROWN_CY) / CROWN_RY
    in_crown = (y <= CROWN_CY) and (edx * edx + edy * edy <= 1.0)
    in_band = round_rect(x, y, BAND_X0, BAND_Y0, BAND_X1, BAND_Y1, BAND_R)
    in_dome = in_crown or in_band

    odx = (x - CROWN_CX) / (CROWN_RX + OUTLINE_T)
    ody = (y - CROWN_CY) / (CROWN_RY + OUTLINE_T)
    in_crown_out = (y <= CROWN_CY) and (odx * odx + ody * ody <= 1.0)
    in_band_out = round_rect(x, y, BAND_X0 - OUTLINE_T, BAND_Y0 - OUTLINE_T,
                             BAND_X1 + OUTLINE_T, BAND_Y1 + OUTLINE_T, BAND_R + OUTLINE_T)

    if in_dome:
        sy = seam_y(x)
        if detail and abs(y - sy) <= 0.0115 and CROWN_CX - CROWN_RX <= x <= CROWN_CX + CROWN_RX:
            return RED_SEAM
        if y > sy:
            return RED_SHADE
        # Highlight crescent on the upper-left curve (tapers naturally).
        hx = (x - (CROWN_CX + 0.055)) / (CROWN_RX - 0.035)
        hy = (y - (CROWN_CY + 0.040)) / (CROWN_RY - 0.030)
        if hx * hx + hy * hy > 1.0:
            return RED_HI
        return RED_MAIN

    if in_bill:
        if v > 0.62 * half:
            return RED_DARK
        if v > 0.20 * half:
            return RED_SHADE
        if v < -0.42 * half:
            return RED_HI
        return BILL_MAIN

    if in_crown_out or in_band_out or in_bill_out:
        return OUTLINE
    return (0, 0, 0, 0)


def render(size: int, samples: int = 4):
    """Render RGBA bytes of the cap at size x size."""
    detail = size >= 40
    ss = size * samples
    buf = bytearray(ss * ss * 4)
    inv = 1.0 / ss
    for sy in range(ss):
        y = (sy + 0.5) * inv
        row = sy * ss * 4
        for sx in range(ss):
            x = (sx + 0.5) * inv
            r, g, b, a = sample(x, y, detail)
            p = row + sx * 4
            buf[p] = r
            buf[p + 1] = g
            buf[p + 2] = b
            buf[p + 3] = a
    # Box-filter down to the target resolution (premultiplied alpha).
    out = bytearray(size * size * 4)
    inv_n = 1.0 / (samples * samples)
    for py in range(size):
        for px in range(size):
            sr = sg = sb = sa = 0
            for j in range(samples):
                base = ((py * samples + j) * ss + px * samples) * 4
                for i in range(samples):
                    p = base + i * 4
                    a = buf[p + 3]
                    if a:
                        sr += buf[p] * a
                        sg += buf[p + 1] * a
                        sb += buf[p + 2] * a
                    sa += a
            o = (py * size + px) * 4
            if sa:
                out[o] = int(round(sr / sa))
                out[o + 1] = int(round(sg / sa))
                out[o + 2] = int(round(sb / sa))
                out[o + 3] = int(round(sa * inv_n))
    return bytes(out)


def png_encode(width: int, height: int, rgba: bytes) -> bytes:
    def chunk(tag: bytes, data: bytes) -> bytes:
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)

    raw = bytearray()
    stride = width * 4
    for y in range(height):
        raw.append(0)
        raw.extend(rgba[y * stride:(y + 1) * stride])
    ihdr = struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0)
    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", ihdr) +
            chunk(b"IDAT", zlib.compress(bytes(raw), 9)) + chunk(b"IEND", b""))


def write_ico(path: str, images):
    count = len(images)
    header = struct.pack("<HHH", 0, 1, count)
    offset = 6 + 16 * count
    entries = bytearray()
    payload = bytearray()
    for size, data in images:
        w = 0 if size >= 256 else size
        entries += struct.pack("<BBBBHHII", w, w, 0, 0, 1, 32, len(data), offset)
        payload += data
        offset += len(data)
    with open(path, "wb") as f:
        f.write(header + entries + payload)


def write_icon_c(path: str, rgba: bytes, size: int = 64):
    with open(path, "w", encoding="ascii", newline="\n") as f:
        f.write("/* Generated by tools/make_icon.py: Dave's red cap (64x64 RGBA, row-major). */\n")
        f.write("#include <stdint.h>\n\n")
        f.write(f"const uint8_t app_icon_rgba[{size * size * 4}] = {{\n")
        vals = [f"0x{b:02x}" for b in rgba]
        for i in range(0, len(vals), 16):
            line = ", ".join(vals[i:i + 16])
            comma = "," if i + 16 < len(vals) else ""
            f.write("    " + line + comma + "\n")
        f.write("};\n")


def main():
    sizes = [256, 128, 64, 48, 32, 24, 16]
    rendered = {}
    for s in sizes:
        print(f"render {s}x{s} ...")
        rendered[s] = render(s)

    ico_images = [(s, png_encode(s, s, rendered[s])) for s in sizes]
    assets = os.path.join(ROOT, "assets")
    src = os.path.join(ROOT, "src")
    docs = os.path.join(ROOT, "docs")
    os.makedirs(assets, exist_ok=True)
    os.makedirs(src, exist_ok=True)

    write_ico(os.path.join(assets, "dave.ico"), ico_images)
    with open(os.path.join(assets, "dave_icon.png"), "wb") as f:
        f.write(png_encode(256, 256, rendered[256]))
    with open(os.path.join(docs, "icon.png"), "wb") as f:
        f.write(png_encode(256, 256, rendered[256]))
    write_icon_c(os.path.join(src, "icon_data.c"), rendered[64], 64)
    print("wrote assets/dave.ico, assets/dave_icon.png, docs/icon.png, src/icon_data.c")


if __name__ == "__main__":
    main()
