import math, random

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

def flat(c, n=16): return Img(n, n, c)

def tool_textures():
    return {'sky': flat((60, 120, 200)), 'NULL': flat((255, 0, 255)), 'AAATRIGGER': flat((220, 120, 20)), 'CLIP': flat((200, 40, 40))}
