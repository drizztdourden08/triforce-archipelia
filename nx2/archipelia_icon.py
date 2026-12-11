"""(Archipelia) The game exe's icon when no hookshot.res came with the source: made from the crest, assets/triforce.png.

Upstream's tools kit carries a ready work/hookshot.res (nx2/make_icon.py, which needs Pillow); this repository and the tools
it releases do not, so Triforce.exe was linked with no icon. nx2/make_game.py calls write() before the link, and nx2/build.py
links the file it finds in the work folder. Standard library only: the PNG is decoded by nx2/logo_rgba.py.

    python -I nx2/archipelia_icon.py <work folder>
"""
import os
import struct
import sys
import zlib

import logo_rgba

SIZES = (16, 24, 32, 48, 64, 128, 256)
NAME = "hookshot.res"


def fit(w, h, rgba, size):
    """The picture fitted in a transparent size x size square: each pixel the area average of what it covers, alpha-weighted"""
    k = max(w, h) / size
    ow, oh = max(1, round(w / k)), max(1, round(h / k))
    x0, y0 = (size - ow) // 2, (size - oh) // 2
    out = bytearray(size * size * 4)
    for y in range(oh):
        sy0, sy1 = int(y * h / oh), max(int(y * h / oh) + 1, int((y + 1) * h / oh))
        for x in range(ow):
            sx0, sx1 = int(x * w / ow), max(int(x * w / ow) + 1, int((x + 1) * w / ow))
            r = g = b = a = n = 0
            for sy in range(sy0, sy1):
                row = sy * w * 4
                for sx in range(sx0, sx1):
                    i = row + sx * 4
                    pa = rgba[i + 3]
                    r += rgba[i] * pa
                    g += rgba[i + 1] * pa
                    b += rgba[i + 2] * pa
                    a += pa
                    n += 1
            o = ((y0 + y) * size + x0 + x) * 4
            if a:
                out[o:o + 4] = bytes((r // a, g // a, b // a, a // n))
    return bytes(out)


def png(size, rgba):
    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data) & 0xFFFFFFFF)
    rows = b"".join(b"\0" + rgba[y * size * 4:(y + 1) * size * 4] for y in range(size))
    ihdr = struct.pack(">IIBBBBB", size, size, 8, 6, 0, 0, 0)
    return b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", ihdr) + chunk(b"IDAT", zlib.compress(rows, 9)) + chunk(b"IEND", b"")


def res_entry(kind, name, data, flags=0x1010):
    """one entry of a .res file (as nx2/make_icon.py writes them)"""
    header = struct.pack("<II", len(data), 32) + struct.pack("<HHHH", 0xFFFF, kind, 0xFFFF, name)
    header += struct.pack("<IHHII", 0, flags, 0x0409, 0, 0)
    return header + data + b"\0" * (-len(data) & 3)


def res_bytes(png_path=logo_rgba.SOURCE):
    with open(png_path, "rb") as f:
        w, h, rgba = logo_rgba.decode(f.read())
    images = [(s, png(s, fit(w, h, rgba, s))) for s in SIZES]
    group = struct.pack("<HHH", 0, 1, len(images))
    res = res_entry(0, 0, b"", 0)   # (a .res file starts with an empty entry)
    for i, (s, data) in enumerate(images):
        group += struct.pack("<BBBBHHIH", s & 255, s & 255, 0, 0, 1, 32, len(data), i + 1)
        res += res_entry(3, i + 1, data)   # RT_ICON
    return res + res_entry(14, 1, group, 0x1030)   # RT_GROUP_ICON 1: what host/display.c's window class loads


def write(work, png_path=logo_rgba.SOURCE):
    """work/hookshot.res made from the crest unless one is there and newer than it; returns its path, or None without a crest"""
    out = os.path.join(work, NAME)
    if not os.path.isfile(png_path):
        return None
    if os.path.exists(out) and os.path.getmtime(out) >= os.path.getmtime(png_path):
        return out
    os.makedirs(work, exist_ok=True)
    with open(out + ".tmp", "wb") as f:
        f.write(res_bytes(png_path))
    os.replace(out + ".tmp", out)
    print("icon: %s made from %s" % (out, os.path.basename(png_path)), flush=True)
    return out


if __name__ == "__main__":
    write(sys.argv[1])
