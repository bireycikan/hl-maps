# Plan: Refactor (M1)

Goal: one project that builds any number of maps, all in C++. Shared code lives once, each map in its own folder.

## Decisions (2026-12-13)

- All code is C++23 (ISO/IEC 14882:2024, the latest published standard), built with CMake and Ninja from MSYS2's clang64 and split
  into `.cpp` and `.h` files. Python goes. It ran the simple work fast enough, but its sky took 47 s on 8 cores against 3 s in C++,
  and one language lets the generators and the checks share their code.
- The previews are rendered in every build with one sample a pixel and no indirect light: 2.7 s for all nine, nearly the same look as
  the old 5-minute settings. `-Previews` goes. They stay in git, in each map's folder.
- Layout:
  - `lib/`: the shared code: vectors, geometry, the room carver, the `.map` writer and reader, texture drawing, the WAD writer, the sky
    base, the BSP reader, brushes and traces.
  - `tools/`: the helper programs: the movement checker, the BSP checker, the preview renderer.
  - `maps/<map>/`: one map: its layout and entities, textures and sky (C++, built into one program per map), movement routes, preview
    cameras and light probes (data files), `.res` and `.txt`, previews, design and changelog.
- Versions are per map: tag `<map>-vX.Y.Z`, one changelog per map.

## Steps

Each step is one commit and passes the build before the next starts. Its check proves nothing changed: the outputs are byte for byte the
same as before.

3. **CMake and Ninja.** The C++ code as it is builds as C++23 with CMake and Ninja; `build.ps1` runs CMake instead of clang++. Check:
   the sky and the movement report are the same.
4. **Shared library and split.** The shared C++ goes into `lib/`; the sky, the movement checker and the preview renderer become
   separate, readable programs. Aphelion's sky goes into its map folder. Previews render in every build. Check: the sky and the movement
   report are the same.
5. **Textures in C++.** The texture drawing and the WAD writer go into `lib/`, aphelion's textures into its folder. Check: the `.wad`
   and the texture files are the same.
6. **Map generator in C++.** Geometry, the room carver and the `.map` writer go into `lib/`, aphelion's layout into its folder. Check:
   the `.map` is the same.
7. **BSP checker in C++.** It moves into `tools/` and reads the game install only. Check: the same report.
8. **Map data out of the code.** The routes, cameras and light probes are read from data files in the map folder; the previews are
   written into `maps/aphelion/previews/`. Check: the same outputs.
9. **Build per map.** `build.ps1 <map>` writes `build\<map>\` and `dist\<map>\valve\` and prints where each file goes in the game. The
   release zip is written from a `<map>-vX.Y.Z` tag.
10. **Docs.** README: setup without Python, build, where the files go. CLAUDE.md: rules only. Engine behavior shared by all maps in
    `docs/`; aphelion's design and changelog in its folder. The project's Claude skills follow the new layout.
