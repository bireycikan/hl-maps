import os, struct, sys

LUMPS = 'entities planes textures vertexes visibility nodes texinfo faces lighting clipnodes leafs marksurfaces edges surfedges models'.split()

LIMITS = dict(models=(64, 512), planes=(20, 32767), vertexes=(12, 65535), nodes=(24, 32767), texinfo=(40, 8192),
              faces=(20, 65535), clipnodes=(8, 32767), leafs=(28, 8192), marksurfaces=(2, 65535), edges=(4, 256000), surfedges=(4, 512000))
CONTENTS_EMPTY, CONTENTS_SOLID = -1, -2
HULL_STAND, HULL_CROUCH = 1, 3                    
errors = []
def err(m): errors.append(m); print('  ERROR', m)

class BSP:
    def __init__(s, path):
        d = open(path, 'rb').read()
        ver, = struct.unpack_from('<i', d)
        assert ver == 30, f'not a Half-Life bsp (version {ver})'
        s.lump = {n: d[o:o + l] for n, (o, l) in zip(LUMPS, (struct.unpack_from('<ii', d, 4 + 8 * i) for i in range(15)))}
        U = lambda n, f: list(struct.iter_unpack(f, s.lump[n]))
        s.planes = U('planes', '<4fi')
        s.nodes = U('nodes', '<i2h6h2H')
        s.clip = U('clipnodes', '<i2h')
        s.leafs = U('leafs', '<ii6h2H4B')
        s.texinfo = U('texinfo', '<8f2i')
        s.faces = U('faces', '<2hih h4Bi'.replace(' ', ''))
        s.verts = U('vertexes', '<3f')
        s.edges = U('edges', '<2H')
        s.surfedges = [e for e, in U('surfedges', '<i')]
        s.models = U('models', '<9f4i3i')
        s.light = s.lump['lighting']
        s.ents = parse_ents(s.lump['entities'].rstrip(b'\0').decode('latin-1'))
        s.extent = {}

    
    def contents(s, p, hull=HULL_STAND, model=0):
        n = s.models[model][9 + hull]
        if hull == 0:
            while n >= 0:
                pl, (c0, c1) = s.planes[s.nodes[n][0]], s.nodes[n][1:3]
                n = c0 if dot(pl, p) >= 0 else c1
            return s.leafs[-n - 1][0]
        while n >= 0:
            pl, c0, c1 = s.planes[s.clip[n][0]], s.clip[n][1], s.clip[n][2]
            n = c0 if dot(pl, p) >= 0 else c1
        return n

    def solid(s, p, hull, models):
        return any(s.contents(p, hull, m) == CONTENTS_SOLID for m in models)

    
    def face_extents(s, f):
        if f not in s.extent:
            pn, side, fe, ne, ti, *_ = s.faces[f]; v = s.texinfo[ti]
            st = [[], []]
            for e in s.surfedges[fe:fe + ne]:
                p = s.verts[s.edges[abs(e)][0 if e >= 0 else 1]]
                for j in range(2): st[j].append(p[0] * v[j*4] + p[1] * v[j*4+1] + p[2] * v[j*4+2] + v[j*4+3])
            import math
            mins = [math.floor(min(a) / 16) for a in st]; maxs = [math.ceil(max(a) / 16) for a in st]
            s.extent[f] = ([m * 16 for m in mins], [(b - a) * 16 for a, b in zip(mins, maxs)])
        return s.extent[f]

    def light_point(s, p):
        return s._rlp(s.models[0][9], p, (p[0], p[1], p[2] - 2048))

    def _rlp(s, n, a, b):
        if n < 0: return None
        pl = s.planes[s.nodes[n][0]]; c = s.nodes[n][1:3]
        fa, fb = dot(pl, a), dot(pl, b); side = fa < 0
        if (fb < 0) == side: return s._rlp(c[side], a, b)
        t = fa / (fa - fb); mid = tuple(x + (y - x) * t for x, y in zip(a, b))
        r = s._rlp(c[side], a, mid)
        if r is not None: return r
        ff, nf = s.nodes[n][9], s.nodes[n][10]
        for f in range(ff, ff + nf):
            ti, lofs = s.faces[f][4], s.faces[f][9]
            v = s.texinfo[ti]
            if v[9] & 1: continue                                   
            mins, ext = s.face_extents(f)
            ds = mid[0] * v[0] + mid[1] * v[1] + mid[2] * v[2] + v[3] - mins[0]
            dt = mid[0] * v[4] + mid[1] * v[5] + mid[2] * v[6] + v[7] - mins[1]
            if ds < 0 or dt < 0 or ds > ext[0] or dt > ext[1]: continue
            if lofs < 0: return (0, 0, 0)
            o = lofs + (int(dt) // 16 * (ext[0] // 16 + 1) + int(ds) // 16) * 3
            return tuple(s.light[o:o + 3])
        return s._rlp(c[not side], mid, b)

def dot(pl, p):
    return pl[0] * p[0] + pl[1] * p[1] + pl[2] * p[2] - pl[3]

def parse_ents(text):
    out, cur = [], None
    for line in text.splitlines():
        line = line.strip()
        if line == '{': cur = {}
        elif line == '}': out.append(cur)
        elif line.startswith('"'):
            k, _, v = line[1:-1].partition('" "'); cur[k] = v
    return out

def vec(s): return tuple(float(x) for x in s.split())


def limits(b):
    print('limits (engine):')
    worst = []
    for n, (size, mx) in LIMITS.items():
        cnt = len(b.lump[n]) // size; worst.append((cnt / mx, n, cnt, mx))
        if cnt > mx: err(f'{n}: {cnt} > {mx}')
    worst.sort(reverse=True)
    print('  ' + ', '.join(f'{n} {c}/{m} ({100*r:.1f}%)' for r, n, c, m in worst[:4]))
    print(f'  lightdata {len(b.light)//1024} KiB, entdata {len(b.lump["entities"])} bytes')

def textures(b):
    t = b.lump['textures']; n, = struct.unpack_from('<i', t); missing = []
    for o in struct.unpack_from(f'<{n}i', t, 4):
        if o < 0: missing.append('?'); continue
        name = t[o:o + 16].split(b'\0')[0].decode(); w, h, d0 = struct.unpack_from('<3I', t, o + 16)
        if d0 == 0: missing.append(name)
    print(f'textures: {n} in the bsp', 'all embedded' if not missing else '')
    if missing: err('textures not embedded (players would need the .wad): ' + ', '.join(missing))

def links(b):
    names = {e['targetname'] for e in b.ents if 'targetname' in e}
    for e in b.ents:
        tg = [e['target']] if 'target' in e else []
        if e.get('classname') == 'multi_manager':
            keys = [k for k in e if k not in ('classname', 'targetname', 'origin')]
            if len(keys) > 16: err(f'multi_manager {e.get("targetname")} has {len(keys)} targets (max 16)')
            tg += [k.split('#')[0] for k in keys]
        for t in ('LightningStart', 'LightningEnd'):
            if t in e: tg.append(e[t])
        for t in tg:
            if t not in names: err(f'{e["classname"]} targets unknown "{t}"')
        m = e.get('model', '')
        if m.startswith('*') and not 0 < int(m[1:]) < len(b.models): err(f'{e["classname"]} uses missing model {m}')
    print(f'entities: {len(b.ents)}, {len(names)} names, links ok' if not errors else '')

def placement(b):
    
    solids = [0] + [int(e['model'][1:]) for e in b.ents if e.get('model', '').startswith('*') and e['classname'] in
                    ('func_wall', 'func_button', 'func_healthcharger', 'func_recharge', 'func_door', 'func_breakable')
                    or (e.get('classname') == 'func_wall_toggle' and e.get('model', '').startswith('*') and not int(e.get('spawnflags', 0)) & 1)]
    print('spawns and pickups (compiled hulls):')
    spawns = [e for e in b.ents if e['classname'] in ('info_player_deathmatch', 'info_player_start')]
    items = [e for e in b.ents if e['classname'].split('_')[0] in ('weapon', 'ammo', 'item')]
    for e in spawns:
        o = vec(e['origin']); o = (o[0], o[1], o[2] + 1)
        if b.solid(o, HULL_STAND, solids): err(f'{e["classname"]} at {e["origin"]} is stuck in a wall'); continue
        if not any(b.solid((o[0], o[1], o[2] - z), HULL_STAND, solids) for z in range(1, 19)):
            err(f'{e["classname"]} at {e["origin"]} is floating')
    for e in items:
        o = vec(e['origin'])
        
        hull, off = (0, 0) if e['classname'].startswith('weapon_') else (HULL_CROUCH, 18)
        p = (o[0], o[1], o[2] + off)
        if b.solid(p, hull, solids): err(f'{e["classname"]} at {e["origin"]} starts in a wall and will be removed'); continue
        if not any(b.solid((p[0], p[1], p[2] - z), hull, solids) for z in range(1, 257)):
            err(f'{e["classname"]} at {e["origin"]} has no floor below')
    sp = [vec(e['origin']) for e in spawns if e['classname'] == 'info_player_deathmatch']
    close = [(a, c) for i, a in enumerate(sp) for c in sp[i + 1:] if sum((x - y) ** 2 for x, y in zip(a, c)) < 100 ** 2]
    for a, c in close: err(f'spawns closer than 100 units: {a} / {c}')
    print(f'  {len(spawns)} spawns, {len(items)} pickups checked')

ROOMS = [('reactor pit', (0, -150, 40)), ('reactor bridge', (200, 0, 230)), ('control gallery', (0, 520, 230)),
         ('charger deck', (0, -480, 230)), ('ring east', (450, 0, 230)), ('ring west', (-450, 0, 230)),
         ('lower tunnel east', (450, 0, 40)), ('lower tunnel west', (-450, 0, 40)), ('upper deck', (0, -480, 420)),
         ('upper balcony east', (450, -200, 420)), ('EVA pier', (192, 760, 230)), ('gauss island', (0, 824, 230)),
         ('lift east', (592, 0, 200)), ('stairwell', (0, -570, 380))]

def lighting(b):
    
    print('light level (what a player model standing there is lit with):')
    pts = [(n, p) for n, p in ROOMS] + [(e['classname'], vec(e['origin'])) for e in b.ents
                                        if e['classname'] in ('info_player_deathmatch', 'info_player_start')]
    dark, res = [], []
    for n, p in pts:
        c = b.light_point((p[0], p[1], p[2] + 8))
        v = sum(c) / 3 if c else -1; res.append((n, p, v, c))
        if 0 <= v < 12: dark.append(n)
    w = max(len(n) for n, *_ in res)
    for n, p, v, c in res:
        bar = '#' * int(v / 8) if v >= 0 else 'no floor'
        print(f'  {n:<{w}} {"%5d %5d %4d" % tuple(map(int, p))}  {v:5.0f}  {bar}')
    vals = []
    for f, fc in enumerate(b.faces):
        if fc[9] < 0: continue
        ext = b.face_extents(f)[1]; lm = b.light[fc[9]:fc[9] + 3 * (ext[0] // 16 + 1) * (ext[1] // 16 + 1)]
        vals += [sum(lm[i:i + 3]) / 3 for i in range(0, len(lm), 3)]
    blk = sum(v < 6 for v in vals) / len(vals); hot = sum(v > 250 for v in vals) / len(vals)
    print(f'  whole map: mean {sum(vals)/len(vals):.0f}, {100*blk:.1f}% near black, {100*hot:.1f}% blown out')
    for n in dark: err(f'{n} is close to pitch black')

def resources(b, game):
    
    need = set()
    for e in b.ents:
        c = e['classname']
        if c == 'ambient_generic' and 'message' in e: need.add('sound/' + e['message'])
        if c == 'env_beam' and 'texture' in e: need.add(e['texture'])
        if c in ('env_glow', 'env_sprite') and 'model' in e: need.add(e['model'])
        for k in ('noise', 'noise1', 'noise2', 'noise3'):
            if k in e and '.' in e[k]: need.add('sound/' + e[k])
    sky = next(e for e in b.ents if e['classname'] == 'worldspawn').get('skyname')
    where = [game, os.path.join(os.path.dirname(os.path.abspath(sys.argv[1])), '..'),
             os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'dist', 'valve')]
    miss = []
    for f in sorted(need):
        if not os.path.isfile(os.path.join(game, f)): miss.append(f)
    for s in 'up dn lf rt ft bk'.split():
        f = f'gfx/env/{sky}{s}.tga'
        if not any(os.path.isfile(os.path.join(w, f)) for w in where): miss.append(f)
    print(f'resources: {len(need)} files + 6 sky faces', 'found' if not miss else '')
    for f in miss: err(f'missing file {f}')

if __name__ == '__main__':
    b = BSP(sys.argv[1])
    print(f'{sys.argv[1]}: {len(b.models)} models, {len(b.ents)} entities')
    limits(b); textures(b); links(b); placement(b); lighting(b)
    if len(sys.argv) > 2: resources(b, sys.argv[2])
    print(f'{len(errors)} ERRORS' if errors else 'all checks passed')
    sys.exit(1 if errors else 0)
