#!/bin/bash
# aphelion: haritayi uretir, kontrol eder, derler ve dist/ klasorunu hazirlar.
# Kullanim: ./derle.sh <derleyici_klasoru>   (sdHLCSG, sdHLBSP, sdHLVIS, sdHLRAD icermeli)
# Klasor verilmezse yalnizca uretim ve kontrol yapilir.
set -euo pipefail
cd "$(dirname "$0")"
TOOLS=${1:+$(cd "$1" && pwd)}
mkdir -p build/tex dist/valve/maps dist/valve/gfx/env
python3 src/textures.py build/aphelion.wad build/tex
python3 src/build_map.py build/aphelion.map
clang++ -O2 -std=c++17 -o build/sky src/sky.cpp && ./build/sky dist/valve/gfx/env/aphelion
clang++ -O3 -std=c++17 -o build/check src/check.cpp && ./build/check build/aphelion.map build/tex
cp build/aphelion.map build/aphelion.wad .
[ -n "$TOOLS" ] || { echo "Derleyici klasoru verilmedi: .bsp uretilmedi."; exit 0; }
cd build
"$TOOLS/sdHLCSG" -wadinclude aphelion.wad aphelion
"$TOOLS/sdHLBSP" aphelion
"$TOOLS/sdHLVIS" -full aphelion
"$TOOLS/sdHLRAD" -extra -bounce 8 -compress 0 -rgbcompress 0 aphelion
[ ! -s aphelion.pts ] && [ ! -s aphelion.lin ] || { echo "HATA: harita siziyor (leak)"; exit 1; }
cp aphelion.bsp ../dist/valve/maps/
ls -la ../dist/valve/maps
