class MapFile:
    def __init__(s): s.worldspawn, s.world, s.ents = {}, [], []
    def ent(s, cls, brushes=None, /, **kv): s.ents.append((cls, kv, brushes or []))
    def point(s, cls, px, py, pz, /, **kv): s.ent(cls, origin=f'{px} {py} {pz}', **kv)
    def light(s, x, y, z, c, i, **kv): s.point('light', x, y, z, _light=f'{c[0]} {c[1]} {c[2]} {i}', **kv)

    def write(s, path):
        with open(path, 'w', encoding='ascii', newline='\n') as f:
            def block(kv, brushes):
                f.write('{\n' + ''.join(f'"{k}" "{v}"\n' for k, v in kv.items()))
                for b in brushes: f.write('{\n' + '\n'.join(b) + '\n}\n')
                f.write('}\n')
            block({'classname': 'worldspawn', 'mapversion': '220', **s.worldspawn}, s.world)
            for c, kv, b in s.ents: block({'classname': c, **kv}, b)
