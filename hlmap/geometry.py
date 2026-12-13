def sub(a, b): return tuple(x - y for x, y in zip(a, b))
def dot(a, b): return sum(x * y for x, y in zip(a, b))
def cross(a, b): return (a[1]*b[2]-a[2]*b[1], a[2]*b[0]-a[0]*b[2], a[0]*b[1]-a[1]*b[0])
def unit(a):
    l = dot(a, a) ** .5
    return tuple(x / l for x in a)

TEXSIZE = {}

class Tex:
    def __init__(s, name, fit=False, top=0, scale=1.0): s.name, s.fit, s.top, s.scale = name, fit, top, scale
def T(t): return t if isinstance(t, Tex) else Tex(t)

def face_line(verts, n, tex):
    a, b, c = verts[:3]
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
    if d in tex: return tex[d]
    k = 'side' if d[1] != 'z' else '*'
    return tex[k] if k in tex else tex['*']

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

rotz = lambda b: (-b[3], -b[4], b[2], -b[0], -b[1], b[5])
mirx = lambda b: (-b[3], b[1], b[2], -b[0], b[4], b[5])
def both(f, b): return (b, f(b))

def stairs(x, y, z, dx, dy, w, tex, n=16, rise=12, run=16):
    steps = []
    for i in range(n):
        a, b = i * run, (i + 1) * run
        if dx: steps.append(box(x + dx*a, y, z, x + dx*b, y + w, z + rise*(i+1), tex))
        else: steps.append(box(x, y + dy*a, z, x + w, y + dy*b, z + rise*(i+1), tex))
    L, H = n * run, n * rise; d = dx or dy; o = x if dx else y
    prof = [(o - d*run, z), (o + d*(L - run), z + H), (o + d*L, z + H), (o + d*L, z)]
    return steps, prism(prof, 'y' if dx else 'x', y if dx else x, (y if dx else x) + w, 'CLIP')
