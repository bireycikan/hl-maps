import importlib, struct, sys
from . import geometry

def texture_sizes(wad_path):
    data = open(wad_path, 'rb').read()
    count, directory = struct.unpack_from('<ii', data, 4)
    sizes = {}
    for i in range(count):
        pos = struct.unpack_from('<i', data, directory + 32 * i)[0]
        name = data[directory + 32 * i + 16:directory + 32 * i + 32].split(b'\0')[0].decode()
        sizes[name] = struct.unpack_from('<II', data, pos + 16)
    return sizes

def main(command, name, wad_path, map_path):
    if command != 'map': sys.exit(f'unknown command {command}: map')
    geometry.TEXSIZE.update(texture_sizes(wad_path))
    m = importlib.import_module(f'maps.{name}.layout').build()
    m.write(map_path)
    print(f'{len(m.world)} world brushes, {len(m.ents)} entities ->', map_path)

if __name__ == '__main__':
    if len(sys.argv) != 5: sys.exit('usage: py -m hlmap map <map> <textures.wad> <out.map>')
    main(*sys.argv[1:])
