import os, struct
from collections import Counter

def quantize(px, n):
    cnt = Counter(tuple(min(255, max(0, int(round(v)))) for v in q) for q in px)
    boxes = [list(cnt.items())]
    def spread(b):
        return max((max(c[0][i] for c in b) - min(c[0][i] for c in b), i) for i in range(3))
    scored = [(spread(boxes[0]), boxes[0])]
    while len(scored) < n:
        k = max(range(len(scored)), key=lambda j: scored[j][0][0] * (sum(c[1] for c in scored[j][1]) ** .35))
        (sp, ax), b = scored[k]
        if sp == 0: break
        b.sort(key=lambda c: c[0][ax]); tot = sum(c[1] for c in b); acc = 0
        for m in range(1, len(b)):
            acc += b[m - 1][1]
            if acc * 2 >= tot: break
        scored[k] = (spread(b[:m]), b[:m]); scored.append((spread(b[m:]), b[m:]))
    pal, lut = [], {}
    for _, b in scored:
        tot = sum(c[1] for c in b)
        col = tuple(int(round(sum(c[0][i] * c[1] for c in b) / tot)) for i in range(3))
        for c in b: lut[c[0]] = len(pal)
        pal.append(col)
    return pal, lut

def miptex(name, t):
    n = 255 if t.mask else 256
    src = [q for i, q in enumerate(t.p) if not (t.mask and t.mask[i])]
    pal, _ = quantize(src, n)
    cache = {}
    def near(q):
        k = tuple(min(255, max(0, int(round(v)))) for v in q)
        if k not in cache:
            cache[k] = min(range(len(pal)), key=lambda i: sum((pal[i][j] - k[j]) ** 2 for j in range(3)))
        return cache[k]
    levels = []
    for m in range(4):
        s = 1 << m; out = bytearray()
        for y in range(0, t.h, s):
            for x in range(0, t.w, s):
                cells = [(yy * t.w + xx) for yy in range(y, y + s) for xx in range(x, x + s)]
                if t.mask:
                    op = [c for c in cells if not t.mask[c]]
                    if len(op) * 2 < len(cells): out.append(255); continue
                    cells = op
                out.append(near([sum(t.p[c][i] for c in cells) / len(cells) for i in range(3)]))
        levels.append(bytes(out))
    pal = pal + [(0, 0, 0)] * (256 - len(pal))
    if t.mask: pal[255] = (0, 0, 255)
    off, o = [], 40
    for l in levels: off.append(o); o += len(l)
    d = struct.pack('<16sII4I', name.encode(), t.w, t.h, *off) + b''.join(levels)
    d += struct.pack('<H', 256) + bytes(v for c in pal for v in c)
    d += b'\0' * (-len(d) % 4)
    return d, pal, levels[0]

def write_wad(T, path, rawdir):
    os.makedirs(rawdir, exist_ok=True)
    body, ents, pos = b'', [], 12
    for name, t in T.items():
        assert len(name) <= 15, name
        d, pal, l0 = miptex(name, t)
        ents.append(struct.pack('<iiibbh16s', pos, len(d), len(d), 0x43, 0, 0, name.encode()))
        body += d; pos += len(d)
        with open(os.path.join(rawdir, name.replace('~', 'T_').replace('+', 'P_').replace('{', 'M_') + '.ppm'), 'wb') as f:
            f.write(b'P6\n%d %d\n255\n' % (t.w, t.h) + bytes(v for i in l0 for v in pal[i]))
    with open(path, 'wb') as f:
        f.write(struct.pack('<4sii', b'WAD3', len(ents), pos) + body + b''.join(ents))
    return pos

