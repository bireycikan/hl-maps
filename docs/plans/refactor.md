# Plan: Refactor (M1)

Goal: one project that builds any number of maps. Shared code lives once, each map in its own folder, all tools in Python, nothing is
written to the game install, and compiled files live only in releases.

## Decisions (2026-12-13)

- The previews stay in git, in each map's folder.
- All code is Python with the standard library. The C++ checks and MSYS2's clang go. Python's speed is measured against the C++ tools
  before they are deleted.
- Layout:
  - `hlmap/`: the main tools, shared by every map: geometry, the `.map` writer, the WAD writer, texture and sky generation, the compile.
  - `tools/`: the helper tools: the movement checker, the preview renderer, the BSP checker, the release zip.
  - `maps/<map>/`: one map: its layout and entities, textures, sky settings, movement routes, preview cameras, light probes, `.res` and
    `.txt`, previews, design and changelog.
- Versions are per map: tag `<map>-vX.Y.Z`, one changelog per map.

## Steps

Each step is one commit and passes its check and the build before the next starts.

2. **Shared library and map folder.** Split the map and texture generators into `hlmap/` and `maps/aphelion/`. Check: the generated
   `.map` and `.wad` are byte for byte the same as before.
3. **Sky in Python.** Check: the sky faces match the C++ generator's, or the largest pixel difference is reported. Both run times are
   measured.
4. **Movement checker in Python.** The aphelion routes (lifts, stairs, EVA, low gravity, breach) go into the map folder. Check: every
   route ends where the C++ checker's does. Both run times are measured.
5. **Preview renderer in Python.** Runs on every core. The cameras go into the map folder, the renders into `maps/aphelion/previews/`.
   Check: the renders look like the C++ ones; both run times are measured. If Python is too slow, the resolution or sampling is the
   user's decision. Then the C++ code and clang go.
6. **BSP checker for any map.** The light probes go into the map folder. It reads the game install only.
7. **Build per map.** `build.ps1 <map>` writes `build\<map>\` and `dist\<map>\valve\` and prints where each file goes in the game. The
   release zip is written from a `<map>-vX.Y.Z` tag.
8. **Docs.** README: setup, build, where the files go. CLAUDE.md: rules only. Engine behavior shared by all maps in `docs/`; aphelion's
   design and changelog in its folder. The project's Claude skills follow the new layout.
