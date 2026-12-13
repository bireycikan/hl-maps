import importlib, sys
from . import geometry, wad

def main(command, name, *out):
    textures = importlib.import_module(f'maps.{name}.textures').textures()
    if command == 'textures':
        size = wad.write_wad(textures, out[0], out[1])
        print(f'{len(textures)} textures, {size / 1024:.0f} KiB ->', out[0])
    elif command == 'map':
        geometry.TEXSIZE.update({n: (t.w, t.h) for n, t in textures.items()})
        m = importlib.import_module(f'maps.{name}.layout').build()
        m.write(out[0])
        print(f'{len(m.world)} world brushes, {len(m.ents)} entities ->', out[0])
    else:
        sys.exit(f'unknown command {command}: textures or map')

if __name__ == '__main__':
    if len(sys.argv) < 4: sys.exit('usage: py -m hlmap textures <map> <out.wad> <texture folder> | map <map> <out.map>')
    main(*sys.argv[1:])
