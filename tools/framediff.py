"""Compares consecutive captured frames analysis/<name>-<t>.png and lists the 40x40 blocks that changed.

usage: framediff.py <name> [threshold]     (mean absolute difference per channel sum, default 25)
"""
import glob, os, struct, sys, zlib


def load(p):
    d = open(p, "rb").read()
    pos, idat, w, h, ct = 8, b"", 0, 0, 2
    while pos < len(d):
        n, t = struct.unpack(">I4s", d[pos:pos + 8])
        body = d[pos + 8:pos + 8 + n]
        pos += 12 + n
        if t == b"IHDR":
            w, h, _bd, ct = struct.unpack(">IIBB", body[:10])
        elif t == b"IDAT":
            idat += body
    raw, bpp = zlib.decompress(idat), 3 if ct == 2 else 4
    stride, out, prev, i = w * bpp, [], bytearray(w * bpp), 0
    for _y in range(h):
        f, line = raw[i], bytearray(raw[i + 1:i + 1 + stride])
        i += 1 + stride
        for x in range(stride):
            a = line[x - bpp] if x >= bpp else 0
            b = prev[x]
            c = prev[x - bpp] if x >= bpp else 0
            if f == 1: line[x] = (line[x] + a) & 255
            elif f == 2: line[x] = (line[x] + b) & 255
            elif f == 3: line[x] = (line[x] + ((a + b) >> 1)) & 255
            elif f == 4:
                pp = a + b - c
                pa, pb, pc = abs(pp - a), abs(pp - b), abs(pp - c)
                line[x] = (line[x] + (a if pa <= pb and pa <= pc else b if pb <= pc else c)) & 255
        out.append(line)
        prev = line
    return w, h, bpp, out


name = sys.argv[1]
thr = float(sys.argv[2]) if len(sys.argv) > 2 else 25
root = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "analysis")
fs = sorted((p for p in glob.glob(os.path.join(root, name + "-*.png")) if p[:-4].split("-")[-1].replace(".", "").isdigit()),
            key=lambda p: float(p[:-4].split("-")[-1]))
imgs = [load(f) for f in fs]
B = 40
for k in range(1, len(imgs)):
    w, h, bpp, a = imgs[k - 1]
    b = imgs[k][3]
    hot = []
    for by in range(0, h, B):
        for bx in range(0, w, B):
            s = n = 0
            for y in range(by, min(by + B, h), 4):
                for x in range(bx, min(bx + B, w), 4):
                    o = x * bpp
                    s += abs(a[y][o] - b[y][o]) + abs(a[y][o + 1] - b[y][o + 1]) + abs(a[y][o + 2] - b[y][o + 2])
                    n += 1
            if s / n > thr:
                hot.append((bx, by, int(s / n)))
    print(os.path.basename(fs[k - 1]), "->", os.path.basename(fs[k]), len(hot), "blocks:", hot[:16])
