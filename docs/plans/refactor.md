# Plan: Refactor (M1)

Goal: one project that builds any number of maps, all in C++. Shared code lives once, each map in its own folder.

## Decisions (2026-12-13)

- Layout:
  - `lib/`: the shared code: vectors, geometry, the room carver, the `.map` writer and reader, texture drawing, the WAD writer, the sky
    base, the BSP reader, brushes and traces.
  - `tools/`: the helper programs: the movement checker, the BSP checker, the preview renderer.
  - `maps/<map>/`: one map: its layout and entities, textures and sky (built into one program per map), movement routes, preview
    cameras and light probes (data files), `.res` and `.txt`, previews, design and changelog.
- One changelog per map.

## Steps

Each step is one commit and passes the build before the next starts.

10. **Docs.** README: setup, build, where the files go. CLAUDE.md: rules only. Engine behavior shared by all maps in
    `docs/`; aphelion's design and changelog in its folder. The project's Claude skills follow the new layout.
