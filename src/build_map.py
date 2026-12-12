"""aphelion - Half-Life deathmatch map generator (Valve 220 .map). Pure standard library.

Coordinates: origin = reactor pit floor centre, +Y = north (control gallery / EVA).
Storeys: pit/lower spines z=0, main ring z=192, upper deck z=384.
"""
import sys, bisect
from itertools import product

# ------------------------------------------------------------------ geometry
def sub(a, b): return tuple(x - y for x, y in zip(a, b))
def dot(a, b): return sum(x * y for x, y in zip(a, b))
def cross(a, b): return (a[1]*b[2]-a[2]*b[1], a[2]*b[0]-a[0]*b[2], a[0]*b[1]-a[1]*b[0])
def unit(a):
    l = dot(a, a) ** .5
    return tuple(x / l for x in a)

TEXSIZE = {}          # name -> (w, h), filled from the texture set
class Tex:
    """fit: stretch over the face (signs, buttons); top: world z of the texture's top row."""
    def __init__(s, name, fit=False, top=0, scale=1.0): s.name, s.fit, s.top, s.scale = name, fit, top, scale
def T(t): return t if isinstance(t, Tex) else Tex(t)

def face_line(verts, n, tex):
    """verts: >=3 face vertices, n: outward normal."""
    a, b, c = verts[:3]
    # hlcsg: normal = cross(p0-p1, p2-p1)
    if dot(cross(sub(a, b), sub(c, b)), n) < 0: a, c = c, a
    tex = T(tex); n = unit(n)
    if abs(n[2]) > .75: u, v = (1, 0, 0), (0, -1, 0)
    else: u, v = unit(cross(sub((0, 0, 0), n), (0, 0, 1))), (0, 0, -1)
    if tex.name == 'NULL' or tex.name not in TEXSIZE: su = sv = 1; ou = ov = 0
    elif tex.fit:
        w, h = TEXSIZE[tex.name]
        us, vs = [dot(p, u) for p in verts], [dot(p, v) for p in verts]
        su, sv = (max(us) - min(us)) / w, (max(vs) - min(vs)) / h
        ou, ov = -min(us) / su, -min(vs) / sv
    else:
        su = sv = tex.scale; ou = 0; ov = (tex.top / sv) if abs(n[2]) <= .75 else 0
        ov %= TEXSIZE[tex.name][1]
    f = lambda x: f'{x:.6f}'.rstrip('0').rstrip('.') if x != int(x) else str(int(x))
    P = ' '.join('( %s )' % ' '.join(f(x) for x in p) for p in (a, b, c))
    return f'{P} {tex.name} [ {" ".join(f(x) for x in u)} {f(ou)} ] [ {" ".join(f(x) for x in v)} {f(ov)} ] 0 {f(su)} {f(sv)}'

DIRS = {'+x': (1,0,0), '-x': (-1,0,0), '+y': (0,1,0), '-y': (0,-1,0), '+z': (0,0,1), '-z': (0,0,-1)}
def pick(tex, d):
    if not isinstance(tex, dict): return tex
    return tex.get(d, tex.get('side' if d[1] != 'z' else '*', tex.get('*', 'ap_trim')))

def box(x0, y0, z0, x1, y1, z1, tex):
    x0, x1 = sorted((x0, x1)); y0, y1 = sorted((y0, y1)); z0, z1 = sorted((z0, z1))
    assert x1 > x0 and y1 > y0 and z1 > z0
    X, Y, Z = (x0, x1), (y0, y1), (z0, z1); out = []
    for d, n in DIRS.items():
        ax = 'xyz'.index(d[1]); s = d[0] == '+'
        vs = []
        for i, j in ((0, 0), (1, 0), (1, 1), (0, 1)):
            r = [i, j]; r.insert(ax, int(s)); vs.append((X[r[0]], Y[r[1]], Z[r[2]]))
        out.append(face_line(vs, n, pick(tex, d)))
    return out

def prism(pts, axis, a0, a1, tex):
    """Convex polygon extruded along an axis. pts are the two other coordinates in xyz order."""
    ax = 'xyz'.index(axis)
    def P(p, a):
        r = list(p); r.insert(ax, a); return tuple(r)
    cen = tuple(sum(c) / len(pts) for c in zip(*pts)); C = P(cen, (a0 + a1) / 2); out = []
    for a, s in ((a0, -1), (a1, 1)):
        n = [0, 0, 0]; n[ax] = s
        out.append(face_line([P(p, a) for p in pts], tuple(n), pick(tex, ('+' if s > 0 else '-') + axis)))
    for i, p in enumerate(pts):
        q = pts[(i + 1) % len(pts)]; vs = [P(p, a0), P(q, a0), P(q, a1), P(p, a1)]
        n = cross(sub(vs[1], vs[0]), sub(vs[3], vs[0]))
        if dot(n, sub(vs[0], C)) < 0: n = tuple(-v for v in n)
        u = unit(n); d = next((k for k, v in DIRS.items() if dot(v, u) > .99), '+z' if u[2] > .3 else '-z' if u[2] < -.3 else 'side')
        out.append(face_line(vs, n, pick(tex, d)))
    return out

def octagon(r, c): return [(r, -r+c), (r, r-c), (r-c, r), (-r+c, r), (-r, r-c), (-r, -r+c), (-r+c, -r), (r-c, -r)]

# ------------------------------------------------------------------ carved shell
ops = []
def air(b, theme): ops.append(('air', b, theme))
def solid(b, tex): ops.append(('solid', b, tex))

def room(zone, z0, h=144, floor='ap_floor', vent=False):
    return {'side': Tex(('ap_wallv_' if vent else 'ap_wall_') + zone, top=z0 + h), '+z': floor, '-z': 'ap_ceil'}

def carve():
    cs = [sorted({v for _, b, _ in ops for v in (b[i], b[i+3])}) for i in range(3)]
    cs = [[c[0] - 32, c[0] - 16] + c[0:] + [c[-1] + 16, c[-1] + 32] for c in cs]
    N = [len(c) - 1 for c in cs]; cell = {}
    for kind, b, t in ops:
        r = [range(bisect.bisect_left(cs[i], b[i]), bisect.bisect_left(cs[i], b[i+3])) for i in range(3)]
        for k in product(*r): cell[k] = (kind, t)
    # leak test: the void must not touch air
    isair = lambda k: cell.get(k, ('void',))[0] == 'air'
    allk = list(product(*(range(n) for n in N)))
    for k in allk:
        if isair(k): assert all(0 < k[i] < N[i] - 1 for i in range(3)), 'air reaches the outside'
    sig = {}
    for k in allk:
        if isair(k): continue
        f = {}
        for d, n in DIRS.items():
            q = tuple(a + b for a, b in zip(k, n))
            if isair(q): f[d] = pick(cell[k][1] if k in cell else cell[q][1], d)
        if not f and not any(isair(tuple(a + b for a, b in zip(k, o))) for o in product((-1, 0, 1), repeat=3)): continue
        names = {T(t).name for t in f.values()}
        sky = 'sky' in names
        assert not (sky and len(names) > 1), ('sky and wall on one cell', [cs[i][k[i]] for i in range(3)], names)
        sig[k] = (sky, f)
    used, brushes = set(), []
    key = lambda t: (T(t).name, T(t).top, T(t).scale)
    def merge(A, B):
        (s, a), (r, b) = A, B
        if s != r: return None
        for d in a.keys() & b.keys():
            if key(a[d]) != key(b[d]): return None
        return (s, {**a, **b})
    for k in sorted(sig, key=lambda k: (k[2], k[1], k[0])):
        if k in used: continue
        lo, hi, S = list(k), [a + 1 for a in k], sig[k]
        grown = True
        while grown:
            grown = False
            for ax in (0, 1, 2):
                if hi[ax] >= N[ax]: continue
                r = [range(lo[i], hi[i]) for i in range(3)]; r[ax] = range(hi[ax], hi[ax] + 1); M = S
                for q in product(*r):
                    M = None if q in used or q not in sig else merge(M, sig[q])
                    if M is None: break
                if M is not None: S = M; hi[ax] += 1; grown = True
        for q in product(*(range(lo[i], hi[i]) for i in range(3))): used.add(q)
        bb = [cs[i][lo[i]] for i in range(3)] + [cs[i][hi[i]] for i in range(3)]
        brushes.append(box(*bb, 'sky' if S[0] else {'*': 'NULL', 'side': 'NULL', **S[1]}))
    return brushes

# ------------------------------------------------------------------ entities
world, detail, ents = [], [], []
def ent(cls, brushes=None, /, **kv): ents.append((cls, kv, brushes or []))
def point(cls, px, py, pz, /, **kv): ent(cls, origin=f'{px} {py} {pz}', **kv)
def light(x, y, z, c, i, **kv): point('light', x, y, z, _light=f'{c[0]} {c[1]} {c[2]} {i}', **kv)

WARM, COOL, CY, REDL = (255, 186, 116), (196, 220, 255), (60, 200, 255), (255, 36, 24)
VIOL, GREEN = (200, 150, 255), (170, 255, 205)
rotz = lambda b: (-b[3], -b[4], b[2], -b[0], -b[1], b[5])       # 180 deg rotation: east -> west
mirx = lambda b: (-b[3], b[1], b[2], -b[0], b[4], b[5])
def both(f, b): return (b, f(b))

DOOR = {'side': 'ap_trim', '+z': 'ap_hazard', '-z': 'ap_trim'}
LIFT = {'side': Tex('ap_hull', top=192), '+z': 'ap_hazard', '-z': '~ap_white'}

def shell():
    air((-320,-320,0, 320,320,640), {'side': Tex('ap_hull', top=192), '+z': 'ap_floor', '-z': 'sky'})
    # ring, z 192..336
    air((-320,352,192, 320,608,336), room('n', 192, vent=True))
    air((-320,-608,192, 320,-352,336), room('s', 192, vent=True))
    air((352,-608,192, 544,608,336), room('e', 192)); air((-544,-608,192, -352,608,336), room('w', 192))
    for b in ((320,416,192, 352,544,320), (320,-544,192, 352,-416,320)):
        for q in both(mirx, b): air(q, DOOR)
    # lower spines and the stairs up to the ring (west is the east one rotated)
    for f, z in ((lambda b: b, 'e'), (rotz, 'w')):
        air(f((352,-288,0, 544,224,144)), room(z, 0, vent=True))
        air(f((448,-304,0, 544,-288,144)), room(z, 0)); air(f((448,-544,0, 544,-304,192)), room(z, 0))
    # upper deck, z 384..528, with a skylight
    air((-544,-608,384, 544,-352,528), room('w', 384, floor='ap_tile'))
    for q in both(mirx, (352,-352,384, 544,112,528)): air(q, room('w', 384, floor='ap_tile'))
    air((-160,-512,528, 160,-416,560), {'side': 'ap_trim', '*': 'sky', '+z': 'ap_tile', '-z': 'sky'})
    air((-128,-608,336, 96,-528,384), room('s', 192))                         # stairwell
    # lift shafts: the floor is sunk 32 units so players are airborne as they step in
    for q in both(mirx, (544,-48,-32, 640,48,544)): air(q, LIFT)
    # openings to the bay
    for b in BAY_OPENINGS: air(b, DOOR)
    # EVA
    air((-544,640,-192, 544,1056,640), {'+y': 'ap_ext', '*': 'sky', 'side': 'sky'})
    for q in both(mirx, (144,608,192, 240,640,320)): air(q, DOOR)
    air((-80,608,240, 80,640,304), DOOR)
    # sight-line breakers in the ring
    for f, z in ((lambda b: b, 'e'), (rotz, 'w')):
        for b in ((352,160,192, 400,192,336), (496,-192,192, 544,-160,336), (496,272,192, 544,304,336)):
            solid(f(b), {'*': 'ap_trim', 'side': Tex('ap_wallv_' + z, top=336)})

BAY_OPENINGS = [
    (320,-64,192, 352,64,320), (-352,-64,192, -320,64,320), (-64,320,192, 64,352,320), (-64,-352,192, 64,-320,320),
    (320,-64,0, 352,64,128), (-352,-64,0, -320,64,128),
    (104,320,240, 208,352,304), (-208,320,240, -104,352,304), (104,-352,240, 208,-320,304), (-208,-352,240, -104,-320,304),
    (-208,-352,384, -72,-320,512), (-56,-352,384, 56,-320,512), (72,-352,384, 208,-320,512),
    (320,-64,384, 352,64,512), (-352,-64,384, -320,64,512)]

def stairs(x, y, z, dx, dy, w, n=16, rise=12, run=16):
    """Solid stairs from (x, y) heading (dx, dy); w extends to the +other axis. Adds a smoothing clip ramp."""
    for i in range(n):
        a, b = i * run, (i + 1) * run
        t = {'*': 'ap_trim', '+z': 'ap_deck', 'side': 'ap_trim'}
        if dx: detail.append(box(x + dx*a, y, z, x + dx*b, y + w, z + rise*(i+1), t))
        else: detail.append(box(x, y + dy*a, z, x + w, y + dy*b, z + rise*(i+1), t))
    L, H = n * run, n * rise; d = dx or dy; o = x if dx else y
    prof = [(o - d*run, z), (o + d*(L - run), z + H), (o + d*L, z + H), (o + d*L, z)]
    world.append(prism(prof, 'y' if dx else 'x', y if dx else x, (y if dx else x) + w, 'CLIP'))

def rail(x0, y0, x1, y1, z):
    """32-unit see-through railing along an axis."""
    if x0 == x1: b = box(x0 - 1, y0, z, x0 + 1, y1, z + 32, {'*': 'ap_trim', 'side': 'NULL', '+x': Tex('{ap_rail', top=z+32), '-x': Tex('{ap_rail', top=z+32)})
    else: b = box(x0, y0 - 1, z, x1, y0 + 1, z + 32, {'*': 'ap_trim', 'side': 'NULL', '+y': Tex('{ap_rail', top=z+32), '-y': Tex('{ap_rail', top=z+32)})
    RAILS.append(b)
RAILS = []

def sign(tex, x, y, z, d, w=96, h=24):
    """Wall sign centred on (x, y, z); d = the direction it faces."""
    t = {'*': 'ap_trim', 'side': 'ap_trim', d: Tex(tex, fit=True)}; s = 4 if d[0] == '+' else -4
    if d[1] == 'x': detail.append(box(x, y - w//2, z - h//2, x + s, y + w//2, z + h//2, t))
    else: detail.append(box(x - w//2, y, z - h//2, x + w//2, y + s, z + h//2, t))

def lamp(x, y, z, c, i, tex='~ap_amber', sx=32, sy=16, drop=28):
    """Ceiling fixture with a glowing underside plus the point light doing the real work."""
    detail.append(box(x - sx, y - sy, z - 6, x + sx, y + sy, z, {'*': 'ap_trim', 'side': 'ap_trim', '-z': tex}))
    light(x, y, z - drop, c, i)

def crate(x, y, z, s=48):
    detail.append(box(x - s//2, y - s//2, z, x + s//2, y + s//2, z + s, {k: Tex('ap_crate', fit=True) for k in DIRS}))

def decor():
    # --- central bay
    for sx, sy in product((1, -1), repeat=2):                       # chamfered corners with light columns
        world.append(prism([(sx*320, sy*320), (sx*320, sy*224), (sx*224, sy*320)], 'z', 0, 640, {'*': Tex('ap_hull', top=192), 'side': Tex('ap_hull', top=192)}))
        a, b = 224, 320                                             # slim emissive strip on the chamfer face
        m = 272; t = {'*': 'ap_trim', 'side': '~ap_cyan'}
        detail.append(prism([(sx*(m-8), sy*(m+8)), (sx*(m+8), sy*(m-8)), (sx*(m+4), sy*(m-12)), (sx*(m-12), sy*(m+4))], 'z', 48, 336, t))
        light(sx*232, sy*232, 96, CY, 90); light(sx*232, sy*232, 270, CY, 70)
        # fuel cells: the low-g stepping stones from the pit up to the bridges
        detail.append(prism([(sx*p, sy*q) for p, q in ((136,152),(152,136),(192,136),(208,152),(208,192),(192,208),(152,208),(136,192))], 'z', 0, 64,
                            {'*': 'ap_hazard', 'side': Tex('ap_crate', top=64), '+z': 'ap_deck'}))
    world.append(prism(octagon(64, 24), 'z', 0, 304, {'*': 'ap_trim', 'side': '~ap_core'}))
    for r, z0, z1 in ((80, 0, 24), (72, 96, 108), (72, 264, 276), (80, 296, 320)):
        detail.append(prism(octagon(r, 28), 'z', z0, z1, {'*': 'ap_trim', 'side': 'ap_trim'}))
    detail.append(prism(octagon(40, 14), 'z', 320, 328, {'*': '~ap_cyan', 'side': '~ap_cyan'}))
    # lip round the pylon + four bridges
    deck = {'*': 'ap_ceil', 'side': 'ap_trim', '+z': 'ap_deck'}; edge = {'*': 'ap_trim', 'side': 'ap_trim', '+z': 'ap_hazard'}
    detail.append(prism(octagon(128, 52), 'z', 176, 192, deck))
    for s in (1, -1):
        detail.append(box(s*128, -52, 176, s*320, 52, 192, deck)); detail.append(box(-52, s*128, 176, 52, s*320, 192, deck))
        for e in (1, -1):
            detail.append(box(s*128, e*52, 176, s*320, e*64, 192, edge)); detail.append(box(e*52, s*128, 176, e*64, s*320, 192, edge))
        light(s*200, 0, 150, WARM, 70); light(0, s*200, 150, WARM, 70)
        detail.append(box(s*184, -16, 172, s*216, 16, 176, {'*': 'ap_trim', '-z': '~ap_amber'}))
        detail.append(box(-16, s*184, 172, 16, s*216, 176, {'*': 'ap_trim', '-z': '~ap_amber'}))
    # upper lips over the bay
    lip = {'*': 'ap_ceil', 'side': 'ap_hazard', '+z': 'ap_tile'}
    detail.append(box(-208, -320, 368, 208, -256, 384, lip))
    for s in (1, -1): detail.append(box(s*256, -80, 368, s*320, 80, 384, lip))
    # ring frame that carries the containment field
    for s in (1, -1):
        detail.append(box(-224, s*304, 604, 224, s*320, 620, 'ap_trim')); detail.append(box(s*304, -224, 604, s*320, 224, 620, 'ap_trim'))

    # --- stairs
    stairs(448, -288, 0, 0, -1, 96); stairs(-544, 288, 0, 0, 1, 96)
    stairs(128, -608, 192, -1, 0, 80)
    rail(448, -544, 448, -304, 192); rail(-448, 304, -448, 544, 192)
    rail(448, -304, 544, -304, 192); rail(-544, 304, -448, 304, 192)
    rail(-128, -528, 96, -528, 384); rail(96, -608, 96, -528, 384)

    # --- control gallery (north)
    detail.append(box(-56, 448, 192, 56, 480, 232, {'*': 'ap_trim', 'side': 'ap_wallv_n', '-y': 'ap_hazard', '+z': 'ap_tile'}))
    for s in (1, -1): detail.append(box(s*20, 452, 232, s*52, 460, 256, {'*': 'ap_trim', 'side': 'ap_trim', '+y': Tex('~ap_screen', fit=True), '-y': 'ap_trim'}))
    for s in (1, -1):
        detail.append(box(s*88, 600, 232, s*136, 608, 280, {'*': 'ap_trim', '-y': Tex('~ap_screen', fit=True), 'side': 'ap_trim'}))
        lamp(s*200, 480, 336, COOL, 150, '~ap_white'); lamp(s*72, 544, 336, COOL, 110, '~ap_white')
        sign('ap_sg_uzay', s*192, 608, 328 - 0, '-y', 64, 16)
        sign('ap_sg_kont', s*352, 384, 288, '+x' if s > 0 else '-x', 56, 16)
        crate(s*288, 384, 192)
    light(0, 464, 290, WARM, 80)

    # --- charger deck (south)
    for s in (1, -1):
        lamp(s*216, -480, 336, GREEN, 130, '~ap_white'); crate(s*288, -576, 192); crate(s*288, -576, 240, 32)
        sign('ap_sg_gunc', s*352, -384, 288, '+x' if s > 0 else '-x', 56, 16)
    lamp(0, -440, 336, GREEN, 130, '~ap_white')
    light(200, -580, 250, WARM, 60); light(-200, -580, 250, WARM, 60)

    # --- spines, lower tunnels, lifts (east, then rotated west)
    for s, d in ((1, '-x'), (-1, '+x')):
        for y in (-448, -256, 96, 448):
            lamp(s*448 if abs(y) < 400 else s*400, s*y, 336, WARM, 140, sx=16, sy=40)
        for y in (-176, 0, 160): lamp(s*448, s*y, 144, WARM, 120, sx=16, sy=32)
        light(s*496, -s*340, 110, WARM, 80); light(s*496, -s*480, 280, WARM, 90)
        sign('ap_sg_reak', s*352, 104, 288, '+x' if s > 0 else '-x', 64, 16); sign('ap_sg_reak', s*352, 104, 104, '+x' if s > 0 else '-x', 64, 16)
        for z in (104, 296, 488): sign('ap_sg_lift', s*544, 88, z, d, 64, 16)
        crate(s*520, s*184, 0); crate(s*376, -s*248, 0); crate(s*376, -s*248, 48, 32)
        # lift: glowing corner strips
        for y in (-48, 48):
            e = 4 if y < 0 else -4
            detail.append(box(s*636, y, -32, s*640, y + e, 544, {'*': '~ap_cyan', 'side': '~ap_cyan'}))
        for z in (20, 150, 360, 500): light(s*612, 0, z, CY, 90)

    # --- upper deck
    for x in (-448, -300, 300, 448): lamp(x, -480, 528, VIOL, 130, '~ap_white')
    for s in (1, -1):
        lamp(s*448, -224, 528, VIOL, 130, '~ap_white', 16, 32); lamp(s*448, 32, 528, VIOL, 120, '~ap_white', 16, 32)
        crate(s*512, -320, 384); crate(s*240, -576, 384)
    light(0, -464, 500, COOL, 110)
    sign('ap_sg_ust', 176, -608, 296, '+y', 80, 20)
    detail.append(box(-160, -470, 528, 160, -458, 536, 'ap_trim'))

    # --- EVA: two piers and the gauss island, 64-unit jumps between them
    hull = {'*': 'ap_ext', 'side': 'ap_trim', '+z': 'ap_deck'}; warn = {'*': 'ap_ext', 'side': 'ap_hazard', '+z': 'ap_hazard'}
    for s in (1, -1):
        detail.append(box(s*136, 640, 176, s*248, 880, 192, hull)); detail.append(box(s*128, 640, 176, s*136, 880, 192, warn)); detail.append(box(s*248, 640, 176, s*256, 880, 192, warn))
        detail.append(box(s*184, 640, 152, s*200, 872, 176, 'ap_trim'))
        detail.append(box(s*144, 640, 320, s*240, 648, 328, '~ap_white')); light(s*192, 680, 300, COOL, 140); light(s*192, 840, 250, CY, 60)
        # solar wings
        detail.append(box(s*352, 690, 296, s*528, 978, 302, {'*': 'ap_trim', '+z': 'ap_solar', '-z': 'ap_solar'}))
        detail.append(box(s*432, 640, 284, s*448, 978, 296, 'ap_trim'))
        detail.append(box(s*280, 640, 60, s*312, 664, 420, 'ap_trim')); detail.append(box(s*400, 640, 80, s*480, 656, 180, 'ap_hull'))
    detail.append(box(-56, 768, 176, 56, 880, 192, hull))
    for s in (1, -1): detail.append(box(s*56, 768, 176, s*64, 880, 192, warn))
    detail.append(box(-12, 812, 120, 12, 836, 176, 'ap_trim'))
    detail.append(box(-8, 640, 96, 8, 836, 120, 'ap_trim'))
    detail.append(box(-100, 640, 336, 100, 660, 352, 'ap_trim')); detail.append(box(-100, 656, 340, 100, 661, 348, '~ap_cyan'))
    detail.append(box(-4, 640, 440, 4, 648, 632, 'ap_trim')); light(0, 824, 290, CY, 110)

def entities():
    ent('func_detail', detail, zhlt_detaillevel='1')
    ent('func_wall', RAILS, rendermode='4', renderamt='255')
    ent('func_wall', [box(-80, 622, 240, 80, 626, 304, {'*': 'NULL', 'side': 'NULL', '+y': 'ap_glass', '-y': 'ap_glass'})], rendermode='2', renderamt='70')
    ent('func_wall', [box(-160, -512, 536, 160, -416, 540, {'*': 'ap_glass', 'side': 'NULL'})], rendermode='2', renderamt='50')
    # glowing air curtains at the two EVA exits (walk-through)
    for q in both(mirx, (144,622,192, 240,626,320)):
        ent('func_illusionary', [box(*q, {'*': 'NULL', 'side': 'NULL', '+y': 'ap_field', '-y': 'ap_field'})], rendermode='5', renderamt='60')

    # --- chargers and console button
    ent('func_healthcharger', [box(-216, -608, 224, -184, -600, 272, {'*': 'ap_trim', 'side': 'ap_trim', '+y': Tex('+0ap_hp', fit=True)})], dmdelay='1')
    ent('func_recharge', [box(184, -608, 224, 216, -600, 272, {'*': 'ap_trim', 'side': 'ap_trim', '+y': Tex('+0ap_hev', fit=True)})], dmdelay='1')
    ent('func_button', [box(-14, 450, 232, 14, 478, 238, {'*': 'ap_trim', 'side': 'ap_hazard', '+z': Tex('+0ap_btn', fit=True)})],
        target='mm_breach', spawnflags='1', wait='60', sounds='9', speed='5', angles='0 0 0')

    # --- HULL BREACH
    groups = {'n': [], 's': [], 'e': [], 'w': [], 'u': []}
    for b in BAY_OPENINGS:
        g = 'u' if b[2] == 384 else 'n' if b[1] >= 320 else 's' if b[4] <= -320 else 'e' if b[0] > 0 else 'w'
        groups[g].append(b)
    def thin(b, t):           # centre slab of the wall opening, t thick
        x0, y0, z0, x1, y1, z1 = b
        if x1 - x0 == 32: c = (x0 + x1) // 2; return (c - t//2, y0, z0, c + t//2, y1, z1)
        c = (y0 + y1) // 2; return (x0, c - t//2, z0, x1, c + t//2, z1)
    for g in groups.values():
        ent('func_wall_toggle', [box(*thin(b, 16), 'ap_shield') for b in g], targetname='shield_bay', spawnflags='1', rendermode='5', renderamt='190')
        ent('trigger_hurt', [box(*thin(b, 16), 'AAATRIGGER') for b in g], targetname='hurt_door', spawnflags='2', dmg='500', damagetype='0')
    ent('func_wall_toggle', [prism(octagon(304, 92), 'z', 612, 616, {'*': 'ap_field', 'side': 'NULL'})], targetname='field_top', rendermode='5', renderamt='50')
    bay = lambda: [box(-320, -320, 0, 320, 320, 640, 'AAATRIGGER')]
    ent('trigger_push', bay(), targetname='push_breach', spawnflags='2', speed='1500', angles='-90 0 0')
    ent('trigger_hurt', bay(), targetname='hurt_breach', spawnflags='2', dmg='150', damagetype='0')
    # multi_manager holds 16 targets at most, so the all-clear lives in a second one
    ent('multi_manager', targetname='mm_breach', origin='0 560 300', **{
        'snd_siren': '0', 'lt_alarm': '0', 'txt_warn': '0', 'txt_warn2': '5',
        'shield_bay': '8', 'field_top': '8', 'hurt_door': '8', 'snd_vent': '8', 'shake': '8',
        'hurt_door#1': '8.4', 'push_breach': '8.4', 'hurt_breach': '9.2', 'mm_clear': '13.5'})
    ent('multi_manager', targetname='mm_clear', origin='32 560 300', **{
        'push_breach': '0', 'hurt_breach': '0', 'snd_vent': '0.1', 'snd_siren': '0.1',
        'field_top': '0.3', 'shield_bay': '0.6', 'lt_alarm': '0.6', 'txt_clear': '0.6'})
    point('ambient_generic', 0, 0, 400, targetname='snd_siren', message='ambience/siren.wav', spawnflags='17', health='7', pitch='100')
    point('ambient_generic', 0, 0, 300, targetname='snd_vent', message='ambience/wind2.wav', spawnflags='17', health='10', pitch='130')
    point('env_shake', 0, 0, 200, targetname='shake', spawnflags='1', amplitude='8', duration='5', frequency='40', radius='1')
    txt = dict(x='-1', effect='0', fadein='0.2', fadeout='0.6', spawnflags='1')
    point('game_text', 64, 560, 300, targetname='txt_warn', message='GOVDE DELINIYOR!  REAKTOR BOLMESINI TERK EDIN', y='0.22', holdtime='4.5', color='255 60 30', channel='1', **txt)
    point('game_text', 96, 560, 300, targetname='txt_warn2', message='KALKANLAR KAPANIYOR: 3 SANIYE', y='0.22', holdtime='2.6', color='255 160 20', channel='1', **txt)
    point('game_text', 128, 560, 300, targetname='txt_clear', message='BASINC NORMALE DONDU', y='0.22', holdtime='2.5', color='60 210 255', channel='1', **txt)
    for x, y, z in ((0, 208, 420), (0, -208, 340), (208, 0, 340), (-208, 0, 340), (0, 400, 300), (0, -420, 300), (400, 0, 300), (-400, 0, 300), (400, 0, 110), (-400, 0, 110)):
        light(x, y, z, REDL, 170, targetname='lt_alarm', spawnflags='1')

    # --- gravity: low only in the pit; everywhere else resets it (stock trigger_gravity is sticky).
    ent('trigger_gravity', [box(-224, -224, 0, 224, 224, 288, 'AAATRIGGER')], gravity='0.3')
    for b in ((352,-608,192, 544,608,336), (-544,-608,192, -352,608,336), (-320,352,192, 320,608,336), (-320,-608,192, 320,-352,336),
              (352,-288,0, 544,224,144), (-544,-224,0, -352,288,144), (448,-544,0, 544,-288,190), (-544,288,0, -448,544,190),
              (-544,-608,384, 544,-352,528), (352,-352,384, 544,112,528), (-544,-352,384, -352,112,528),
              (-208,-320,384, 208,-256,512), (256,-80,384, 320,80,512), (-320,-80,384, -256,80,512),
              (-256,640,192, 256,880,400)):
        ent('trigger_gravity', [box(*b, 'AAATRIGGER')], gravity='1')
    # --- lifts. In the air a vertical push is an acceleration fighting gravity (800), so it must exceed it.
    for q in both(mirx, (544,-48,-32, 640,48,400)):
        ent('trigger_push', [box(*q, 'AAATRIGGER')], speed='1060', angles='-90 0 0')
    # Air control alone is capped near 30 u/s, so a second push at the top carries riders onto the deck.
    # It starts 72 units above the deck: a standing player only touches it once their feet clear the floor.
    for s in (1, -1):
        ent('trigger_push', [box(s*544, -48, 460, s*640, 48, 544, 'AAATRIGGER')], speed='230', angles='0 180 0' if s > 0 else '0 0 0')
    ent('trigger_hurt', [box(-544, 640, -192, 544, 1056, -96, 'AAATRIGGER')], dmg='1000', damagetype='32')

    # --- atmosphere
    point('light_environment', 0, 0, 560, _light='214 226 255 150', _diffuse_light='70 90 150 40', pitch='-55', angles='0 142 0')
    ent('info_texlights', origin='0 0 600', **{'~ap_cyan': '60 200 255 900', '~ap_amber': '255 180 100 900', '~ap_white': '205 225 255 900', '~ap_core': '50 190 255 500', '~ap_screen': '50 170 220 200'})
    point('info_target', 0, 0, 330, targetname='core_a'); point('info_target', 0, 0, 608, targetname='core_b')
    point('env_beam', 0, 0, 340, targetname='core_beam', LightningStart='core_a', LightningEnd='core_b', texture='sprites/laserbeam.spr', life='0', BoltWidth='70',
          NoiseAmplitude='4', TextureScroll='35', rendercolor='60 210 255', renderamt='170', spawnflags='1')
    point('ambient_generic', 0, 0, 120, message='ambience/labdrone2.wav', spawnflags='4', health='4', pitch='80')
    for s in (1, -1): point('ambient_generic', s*592, 0, 200, message='ambience/labdrone2.wav', spawnflags='2', health='4', pitch='150')
    point('env_glow', 0, 644, 634, model='sprites/flare6.spr', rendermode='3', renderamt='200', rendercolor='255 40 30', scale='0.6')

    # --- items (z is snapped to the floor by the game)
    I = lambda c, x, y, z: point(c, x, y, z + 16)
    I('weapon_gauss', 0, 824, 192); I('ammo_gaussclip', 192, 850, 192); I('ammo_gaussclip', -192, 850, 192)
    I('weapon_crossbow', 0, -288, 384); I('ammo_crossbow', 450, -100, 384); I('ammo_crossbow', -450, -100, 384); I('item_healthkit', 180, -288, 384); I('item_healthkit', -180, -288, 384)
    I('weapon_rpg', 0, -224, 192); I('ammo_rpgclip', 0, 224, 192)
    I('item_longjump', 0, 108, 0); I('item_battery', 108, 0, 0); I('item_battery', -108, 0, 0)
    I('weapon_357', 400, -150, 0); I('ammo_357', 520, 120, 0); I('ammo_buckshot', 376, 190, 0)
    I('weapon_shotgun', -400, 150, 0); I('ammo_buckshot', -520, -120, 0); I('weapon_satchel', -376, -190, 0)
    for s in (1, -1):
        I('weapon_shotgun', s*500, s*400, 192); I('weapon_9mmAR', s*400, -s*300, 192)
        I('ammo_9mmAR', s*400, s*100, 192); I('ammo_buckshot', s*520, s*200, 192); I('ammo_ARgrenades', s*400, -s*570, 192)
    I('weapon_handgrenade', 384, 570, 192); I('weapon_9mmAR', 0, 576, 192); I('item_battery', -270, 576, 192); I('weapon_tripmine', 270, 576, 192)
    I('weapon_handgrenade', -270, -400, 192); I('ammo_357', 270, -400, 192); I('ammo_9mmAR', 0, -400, 192)
    I('weapon_hornetgun', 448, -560, 384); I('weapon_snark', -448, -560, 384); I('ammo_9mmAR', 0, -380, 384)
    point('info_player_start', 440, 240, 229, angles='0 270 0')
    for x, y, z, a in ((440, 340, 192, 270), (440, -70, 192, 180), (400, -560, 192, 90), (-440, -340, 192, 90), (-440, 70, 192, 0), (-400, 560, 192, 270),
                       (450, 190, 0, 270), (440, -130, 0, 90), (-450, -190, 0, 90), (-440, 130, 0, 270),
                       (256, 520, 192, 180), (-256, -500, 192, 0), (200, -520, 384, 90), (-448, -400, 384, 45)):
        point('info_player_deathmatch', x, y, z + 37, angles=f'0 {a} 0')

def emit(path):
    shell(); decor(); entities(); shellb = carve()
    with open(path, 'w', encoding='ascii', newline='\n') as f:   # same bytes on every OS
        def block(kv, brushes):
            f.write('{\n' + ''.join(f'"{k}" "{v}"\n' for k, v in kv.items()))
            for b in brushes: f.write('{\n' + '\n'.join(b) + '\n}\n')
            f.write('}\n')
        block({'classname': 'worldspawn', 'mapversion': '220', 'wad': 'aphelion.wad', 'message': 'Aphelion', 'skyname': 'aphelion', 'MaxRange': '4096'}, shellb + world)
        for c, kv, b in ents: block({'classname': c, **kv}, b)
    print(f'{len(shellb)} shell + {len(world)} world + {len(detail)} detail brushes, {len(ents)} entities -> {path}')

if __name__ == '__main__':
    import textures
    for n, t in textures.build_set().items(): TEXSIZE[n] = (t.w, t.h)
    emit(sys.argv[1])
