"""Procedural textures for aphelion -> WAD3. Pure standard library."""
import random, struct, math, os, sys

class Img:
    def __init__(s, w, h, c=(0, 0, 0)):
        assert w % 16 == 0 and h % 16 == 0
        s.w, s.h = w, h
        s.p = [list(c) for _ in range(w * h)]
        s.mask = None
    def rect(s, x0, y0, x1, y1, c, a=1.0):
        for y in range(max(0, int(y0)), min(s.h, int(y1))):
            for x in range(max(0, int(x0)), min(s.w, int(x1))):
                q = s.p[y * s.w + x]
                for i in range(3): q[i] += (c[i] - q[i]) * a
    def shade(s, x0, y0, x1, y1, k):
        for y in range(max(0, int(y0)), min(s.h, int(y1))):
            for x in range(max(0, int(x0)), min(s.w, int(x1))):
                q = s.p[y * s.w + x]
                for i in range(3): q[i] *= k
    def bevel(s, x0, y0, x1, y1, hi=1.35, lo=0.6):
        s.shade(x0, y0, x1, y0 + 1, hi); s.shade(x0, y0 + 1, x0 + 1, y1, hi)
        s.shade(x0, y1 - 1, x1, y1, lo); s.shade(x1 - 1, y0, x1, y1 - 1, lo)
    def plate(s, x0, y0, x1, y1, c, rivets=True, inset=False):
        s.rect(x0, y0, x1, y1, c)
        s.bevel(x0, y0, x1, y1, *((0.6, 1.35) if inset else (1.35, 0.6)))
        if rivets and x1 - x0 > 20 and y1 - y0 > 20:
            for x in (x0 + 4, x1 - 6):
                for y in (y0 + 4, y1 - 6):
                    s.shade(x, y, x + 2, y + 2, 1.5); s.shade(x + 1, y + 1, x + 2, y + 2, 0.45)
    def grime(s, seed, amt=0.10, streaks=10):
        r = random.Random(seed)
        # tileable value noise in two octaves + fine grain
        grids = []
        for n in (4, 8, 16):
            grids.append((n, [[r.random() for _ in range(n)] for _ in range(n)]))
        for y in range(s.h):
            for x in range(s.w):
                v = 0
                for k, (n, g) in enumerate(grids):
                    fx, fy = x / s.w * n, y / s.h * n
                    ix, iy = int(fx), int(fy); tx, ty = fx - ix, fy - iy
                    tx = tx * tx * (3 - 2 * tx); ty = ty * ty * (3 - 2 * ty)
                    a = g[iy % n][ix % n]; b = g[iy % n][(ix + 1) % n]
                    c = g[(iy + 1) % n][ix % n]; d = g[(iy + 1) % n][(ix + 1) % n]
                    v += ((a + (b - a) * tx) * (1 - ty) + (c + (d - c) * tx) * ty - .5) / (k + 1)
                f = 1 + v * amt * 2 + (r.random() - .5) * amt * .7
                q = s.p[y * s.w + x]
                for i in range(3): q[i] *= f
        for _ in range(streaks):
            x = r.randrange(s.w); y = r.randrange(s.h); L = r.randrange(10, 50)
            for k in range(L):
                if y + k < s.h:
                    q = s.p[(y + k) * s.w + x]
                    f = 1 - .18 * (1 - k / L)
                    for i in range(3): q[i] *= f
    def glow(s, cx, cy, rad, c, a=1.0):
        for y in range(s.h):
            for x in range(s.w):
                d = math.hypot(x - cx, y - cy) / rad
                if d < 1:
                    k = (1 - d) ** 2 * a; q = s.p[y * s.w + x]
                    for i in range(3): q[i] += c[i] * k
    def text(s, x, y, t, c, sc=2):
        for ch in t:
            for r, row in enumerate(FONT[ch]):
                for b in range(5):
                    if row >> (4 - b) & 1:
                        s.rect(x + b * sc, y + r * sc, x + (b + 1) * sc, y + (r + 1) * sc, c)
            x += 6 * sc

FONT = {k: v for k, v in {
 ' ': (0,)*7, 'A': (14,17,17,31,17,17,17), 'E': (31,16,16,30,16,16,31), 'H': (17,17,17,31,17,17,17),
 'I': (14,4,4,4,4,4,14), 'K': (17,18,20,24,20,18,17), 'L': (16,16,16,16,16,16,31), 'M': (17,27,21,21,17,17,17),
 'N': (17,25,21,19,17,17,17), 'O': (14,17,17,17,17,17,14), 'P': (30,17,17,30,16,16,16), 'R': (30,17,17,30,20,18,17),
 'S': (15,16,16,14,1,1,30), 'T': (31,4,4,4,4,4,4), 'U': (17,17,17,17,17,17,14), 'V': (17,17,17,17,17,10,4),
 'Y': (17,17,10,4,4,4,4), 'C': (14,17,16,16,16,17,14), 'D': (30,17,17,17,17,17,30), 'G': (14,17,16,23,17,17,14),
 'B': (30,17,17,30,17,17,30), 'F': (31,16,16,30,16,16,16), 'J': (7,2,2,2,2,18,12), 'Z': (31,1,2,4,8,16,31), '0': (14,17,19,21,25,17,14),
 '1': (4,12,4,4,4,4,14), '2': (14,17,1,6,8,16,31), '3': (30,1,1,14,1,1,30), '-': (0,0,0,31,0,0,0),
 '>': (8,4,2,1,2,4,8), '!': (4,4,4,4,4,0,4)}.items()}

# palette shared by the whole map
SLATE, SLATE2, TITAN = (62, 74, 92), (46, 55, 70), (128, 140, 156)
DARK, AMBER, CYAN, RED = (24, 28, 36), (236, 132, 34), (40, 214, 255), (255, 48, 44)
ZONES = {'n': (40, 170, 230), 's': (70, 200, 120), 'e': (236, 132, 34), 'w': (176, 92, 230)}

def tex_wall(zone, seed, vent=False):
    """128 wide x 144 tall: exactly one storey (floor at the bottom row)."""
    t = Img(128, 144, DARK); c = ZONES[zone]
    for i in (0, 64):
        t.plate(i + 1, 10, i + 63, 62, SLATE)
        t.plate(i + 1, 76, i + 63, 124, SLATE2)
    t.rect(0, 0, 128, 9, TITAN); t.bevel(0, 0, 128, 9)
    t.rect(0, 64, 128, 74, DARK); t.rect(0, 66, 128, 72, c); t.shade(0, 70, 128, 72, .65)
    for x in range(0, 128, 32): t.rect(x, 66, x + 3, 72, DARK)
    t.rect(0, 126, 128, 144, (36, 40, 48)); t.bevel(0, 126, 128, 144)
    for x in range(6, 128, 16): t.shade(x, 131, x + 8, 139, .55)
    if vent:
        t.plate(72, 82, 120, 118, SLATE2, False, True)
        for y in range(86, 116, 5): t.shade(75, y, 117, y + 3, .4)
        t.plate(10, 18, 54, 54, DARK, False, True)
        for k, cc in enumerate((CYAN, AMBER, (90, 230, 120))):
            t.rect(15, 24 + k * 9, 24 + k * 8, 28 + k * 9, cc)
        t.rect(44, 24, 49, 48, (70, 84, 100))
    t.grime(seed, .13, 14)
    return t

def tex_hull(seed):
    t = Img(128, 192, (34, 41, 52))
    t.plate(0, 0, 128, 16, TITAN, False); t.shade(0, 12, 128, 15, .7)
    t.plate(1, 18, 80, 92, SLATE); t.plate(82, 18, 127, 60, SLATE2); t.plate(82, 62, 127, 128, SLATE)
    t.plate(1, 94, 48, 190, SLATE2); t.plate(50, 94, 80, 190, SLATE); t.plate(82, 130, 127, 190, SLATE2)
    for y in range(138, 182, 7): t.shade(90, y, 119, y + 4, .5)
    t.rect(8, 100, 12, 184, (70, 84, 100)); t.rect(84, 76, 125, 79, AMBER, .8)
    t.grime(seed, .15, 24)
    return t

def tex_ext(seed):
    t = Img(128, 128, (70, 78, 88))
    for (x0, y0, x1, y1, k) in ((0,0,64,40,1),(64,0,128,64,.88),(0,40,64,128,.94),(64,64,96,128,1.04),(96,64,128,128,.84)):
        t.plate(x0, y0, x1 - 1, y1 - 1, tuple(v * k for v in (118, 126, 136)))
    t.rect(8, 60, 56, 63, AMBER, .75); t.rect(8, 66, 34, 68, (60, 66, 74))
    for x in range(72, 124, 8): t.shade(x, 12, x + 4, 30, .6)
    t.grime(seed, .10, 10)
    return t

def tex_floor(seed, base=(58, 64, 74)):
    t = Img(64, 64, base)
    for y in range(64):
        for x in range(64):
            u, v = x % 16, y % 16
            a = abs((u - 4) - (v - 4)) <= 1 and 1 <= u <= 7 and 1 <= v <= 7
            b = abs((u - 12) + (v - 12)) <= 1 and 9 <= u <= 15 and 9 <= v <= 15
            if a or b:
                q = t.p[y * 64 + x]
                for i in range(3): q[i] *= 1.28
    t.bevel(0, 0, 64, 64, 1.15, .6); t.grime(seed, .12, 0)
    return t

def tex_deck(seed):
    t = Img(64, 64, (40, 45, 54))
    for x in range(2, 64, 8): t.rect(x, 2, x + 5, 62, (84, 93, 106)); t.shade(x + 4, 2, x + 5, 62, .6)
    t.rect(0, 30, 64, 34, (66, 74, 86)); t.grime(seed, .10, 0)
    return t

def tex_tile(seed):
    t = Img(128, 128, (40, 46, 56))
    for y in (0, 64):
        for x in (0, 64):
            k = 1.0 if (x + y) % 128 else .86
            t.plate(x + 1, y + 1, x + 63, y + 63, tuple(v * k for v in (84, 92, 104)), False)
            t.plate(x + 12, y + 12, x + 52, y + 52, tuple(v * k * .9 for v in (84, 92, 104)), False)
    t.grime(seed, .10, 0)
    return t

def tex_ceil(seed):
    t = Img(128, 128, (30, 35, 43))
    t.plate(1, 1, 127, 62, (52, 60, 72), False); t.plate(1, 65, 127, 127, (46, 53, 64), False)
    for x in range(10, 120, 12): t.shade(x, 74, x + 6, 118, .55)
    t.rect(0, 30, 128, 36, (80, 88, 98)); t.shade(0, 35, 128, 36, .5)
    t.grime(seed, .12, 0)
    return t

def tex_hazard():
    t = Img(64, 64)
    for y in range(64):
        for x in range(64):
            t.p[y * 64 + x] = list((232, 150, 28) if (x + y) % 32 < 16 else (28, 28, 30))
    t.grime(5, .16, 8)
    return t

def tex_trim():
    t = Img(64, 16, TITAN); t.bevel(0, 0, 64, 16); t.shade(0, 6, 64, 10, .72)
    for x in (4, 36): t.shade(x, 7, x + 3, 9, .4)
    t.grime(6, .08, 0)
    return t

def tex_light(c, w=32, h=32):
    t = Img(w, h, tuple(min(255, v * .55 + 110) for v in c))
    t.rect(0, 0, w, h, c, .35); t.rect(3, 3, w - 3, h - 3, tuple(min(255, v * .45 + 150) for v in c))
    t.bevel(0, 0, w, h, .5, .4)
    return t

def tex_core():
    t = Img(160, 64, (30, 36, 46))
    for x in range(0, 160, 32):
        t.plate(x + 1, 0, x + 31, 64, SLATE2, False)
        t.rect(x + 11, 0, x + 21, 64, (16, 90, 120)); t.rect(x + 13, 0, x + 19, 64, CYAN)
        t.rect(x + 15, 0, x + 17, 64, (225, 252, 255))
    for x in range(0, 160, 32): t.rect(x + 2, 28, x + 30, 36, TITAN); t.bevel(x + 2, 28, x + 30, 36)
    t.grime(7, .06, 0)
    return t

def tex_shield(c):
    t = Img(64, 64, tuple(v * .16 for v in c)); s = 16 / math.sqrt(3)
    for y in range(64):
        for x in range(64):
            best = sorted(math.hypot((x - cx + 32) % 64 - 32, (y - cy + 32) % 64 - 32)
                          for j in range(4) for i in range(4)
                          for cx, cy in (((i * 16 + (j % 2) * 8), j * 16),))
            e = best[1] - best[0]
            if e < 2.4:
                k = 1 - e / 2.4; q = t.p[y * 64 + x]
                for i in range(3): q[i] = min(255, q[i] + c[i] * k)
    return t

def tex_glass():
    t = Img(64, 64, (70, 110, 130))
    for y in range(64):
        for x in range(64):
            if (x + y) % 64 in range(8, 16): t.p[y * 64 + x] = [110, 150, 170]
    return t

def tex_crate():
    t = Img(64, 64, (70, 78, 90)); t.plate(0, 0, 64, 64, (84, 94, 108), False)
    t.plate(6, 6, 58, 58, (54, 62, 74), False, True); t.rect(6, 28, 58, 38, AMBER)
    t.text(14, 30, 'YAKIT', DARK, 1)
    for x in (12, 46): t.plate(x, 11, x + 6, 25, TITAN, False); t.plate(x, 41, x + 6, 55, TITAN, False)
    t.grime(8, .14, 6)
    return t

def tex_button(on):
    c = RED if on else AMBER
    t = Img(64, 64, (50, 56, 66)); t.plate(0, 0, 64, 64, (72, 80, 92), False)
    for y in range(64):
        for x in range(64):
            d = math.hypot(x - 31.5, y - 31.5)
            if d < 24: t.p[y * 64 + x] = [22, 24, 28]
            if d < 20:
                k = 1.15 - d / 40; t.p[y * 64 + x] = [min(255, v * k + (50 if on else 18)) for v in c]
    return t

def tex_screen():
    t = Img(128, 64, (8, 18, 26)); r = random.Random(3)
    t.plate(0, 0, 128, 64, (44, 50, 60), False); t.rect(4, 4, 124, 60, (6, 22, 34))
    for y in range(9, 56, 5):
        x = 8
        while x < 58:
            n = r.randrange(3, 14); t.rect(x, y, min(60, x + n), y + 2, CYAN if r.random() < .75 else AMBER, .8); x += n + 3
    for y in range(64):
        for x in range(64, 124):
            d = math.hypot(x - 94, y - 32)
            if abs(d - 22) < .8 or abs(d - 12) < .7: t.p[y * 128 + x] = [40, 200, 235]
            if d < 5: t.p[y * 128 + x] = [255, 120, 60]
    return t

def tex_solar():
    t = Img(64, 64, (14, 22, 52))
    for y in range(64):
        for x in range(64):
            k = .8 + .5 * ((x + y) % 64) / 64
            t.p[y * 64 + x] = [v * k for v in ((22, 38, 92) if x % 16 and y % 16 else (130, 140, 160))]
    return t

def tex_sign(txt, c):
    t = Img(128, 32, DARK); t.plate(0, 0, 128, 32, (22, 26, 34), False)
    t.rect(3, 3, 125, 5, c); t.rect(3, 27, 125, 29, c)
    w = len(txt) * 12 - 2; t.text((128 - w) // 2, 9, txt, tuple(min(255, v * .7 + 80) for v in c), 2)
    return t

def tex_charger(kind, on):
    c = (RED if kind == 'hp' else AMBER); t = Img(32, 48, (60, 68, 80)); t.plate(0, 0, 32, 48, (96, 106, 120), False)
    t.rect(4, 4, 28, 28, (14, 18, 24))
    cc = c if on else tuple(v * .25 for v in c)
    if kind == 'hp': t.rect(13, 7, 19, 25, cc); t.rect(7, 13, 25, 19, cc)
    else:
        for i in range(9): t.rect(18 - i, 6 + i, 22 - i, 7 + i, cc); t.rect(20 - i, 15 + i, 24 - i, 16 + i, cc)
        t.rect(10, 14, 22, 17, cc)
    for y in range(32, 44, 4): t.rect(6, y, 26, y + 2, (90, 230, 130) if on else (40, 50, 44))
    return t

def tex_rail():
    t = Img(64, 32); t.mask = [True] * (64 * 32)
    def r(x0, y0, x1, y1, c):
        t.rect(x0, y0, x1, y1, c)
        for y in range(y0, y1):
            for x in range(x0, x1): t.mask[y * 64 + x] = False
    r(0, 0, 64, 5, (196, 130, 34)); r(0, 16, 64, 19, (110, 120, 134)); r(0, 0, 4, 32, (110, 120, 134)); r(32, 0, 36, 32, (110, 120, 134))
    t.shade(0, 4, 64, 5, .6)
    return t

def flat(c, n=16):
    t = Img(n, n, c)
    return t

def build_set():
    T = {}
    for i, z in enumerate('nsew'):
        T['ap_wall_' + z] = tex_wall(z, 10 + i); T['ap_wallv_' + z] = tex_wall(z, 20 + i, True)
    T.update({
        'ap_hull': tex_hull(1), 'ap_ext': tex_ext(2), 'ap_floor': tex_floor(3), 'ap_deck': tex_deck(4),
        'ap_tile': tex_tile(9), 'ap_ceil': tex_ceil(11), 'ap_hazard': tex_hazard(), 'ap_trim': tex_trim(),
        '~ap_cyan': tex_light(CYAN), '~ap_amber': tex_light((255, 176, 88)), '~ap_white': tex_light((205, 228, 255), 64, 32),
        '~ap_red': tex_light(RED), '~ap_core': tex_core(), 'ap_shield': tex_shield((255, 120, 40)),
        'ap_field': tex_shield(CYAN), 'ap_glass': tex_glass(), 'ap_crate': tex_crate(),
        '+0ap_btn': tex_button(False), '+Aap_btn': tex_button(True), '~ap_screen': tex_screen(), 'ap_solar': tex_solar(),
        '+0ap_hp': tex_charger('hp', True), '+Aap_hp': tex_charger('hp', False),
        '+0ap_hev': tex_charger('hev', True), '+Aap_hev': tex_charger('hev', False),
        '{ap_rail': tex_rail(),
        'ap_sg_reak': tex_sign('REAKTOR', CYAN), 'ap_sg_uzay': tex_sign('UZAY', (230, 240, 255)),
        'ap_sg_lift': tex_sign('ASANSOR', ZONES['e']), 'ap_sg_kont': tex_sign('KONTROL', ZONES['n']),
        'ap_sg_gunc': tex_sign('SARJ', ZONES['s']), 'ap_sg_ust': tex_sign('UST KAT', ZONES['w']),
        # tool textures, so that no other wad is needed
        'sky': flat((60, 120, 200)), 'NULL': flat((255, 0, 255)), 'AAATRIGGER': flat((220, 120, 20)),
        'CLIP': flat((200, 40, 40)),
    })
    return T

# ---------- palette quantisation + WAD3 ----------
def quantize(px, n):
    from collections import Counter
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

if __name__ == '__main__':
    T = build_set(); n = write_wad(T, sys.argv[1], sys.argv[2])
    print(f'{len(T)} textures, {n / 1024:.0f} KiB ->', sys.argv[1])
