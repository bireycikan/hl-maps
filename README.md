# aphelion

A Half-Life Deathmatch map for 2–10 players: a station orbiting a shattered moon. A button in the control gallery
opens the reactor bay to space, and whoever is still inside eight seconds later dies.

![The reactor bay](maps/aphelion/previews/1_reactor.jpg)

The images in `maps/aphelion/previews/` are renders from the build, not game screenshots. Layout, mechanics and design:
[DESIGN](docs/DESIGN.md).

## Playing

1. Download `aphelion-<version>.zip` from the [releases](https://github.com/bireycikan/hl-maps/releases) and unzip it into the Half-Life
   folder (`...\Steam\steamapps\common\Half-Life`): it holds a `valve` folder that merges with the game's own.
2. Start a server from the game's menu (Create Server, map `aphelion`), or start Half-Life with the launch option `-console` and type in
   the console, in this order:

       disconnect
       maxplayers 8
       deathmatch 1
       map aphelion

   With `maxplayers 1` the map runs in single player, without the HUD and without number-key weapon selection.

## On a server

1. Put the zip's `valve` folder into the server's `valve` folder.
2. Add `aphelion` to `mapcycle.txt`, or run `changelevel aphelion` in the server console.
3. Keep `sv_allowdownload 1` in `server.cfg` so players without the map download it when they join. The textures are inside the `.bsp`;
   `aphelion.res` makes them download the sky.
4. Keep `sv_gravity 800`: the lifts do not work with a higher value.

## Setup (development)

Windows only. The project is built, checked and played on Windows.

- **MSYS2** in `C:\msys64` from [msys2.org](https://www.msys2.org/), with clang, CMake and Ninja, which build the project's C++: in the MSYS2
  shell, `pacman -S mingw-w64-clang-x86_64-clang mingw-w64-clang-x86_64-cmake mingw-w64-clang-x86_64-ninja`.
- **SDHLT 1.3.1**, the map compilers: unzip `sdhlt-v1.3.1.zip` from its
  [release](https://github.com/seedee/SDHLT/releases/tag/v1.3.1) into `sdhlt\` in the repo, so that
  `sdhlt\sdhlt-v1.3.1\tools\Win64\sdHLCSG_x64.exe` exists.
- **Half-Life** from Steam. The build finds it through Steam.
- **VS Code** (optional): `.vscode/` points its C/C++ extension to the build's compiler settings. Run `build.ps1` once first.

## Building

In the repo folder:

    powershell -ExecutionPolicy Bypass -File build.ps1

This generates the textures, the sky and the map, runs the movement checks, compiles the map, checks the compiled `.bsp`
and writes `dist\aphelion\valve`. Any failed check stops the build before `dist\` changes. The build reads the Half-Life folder to check the
game's sounds and sprites the map uses, and writes nothing there.

To play the build, copy everything in `dist\aphelion\valve` into the game's `valve` folder (`...\Steam\steamapps\common\Half-Life\valve`),
then start the map as in Playing.

Options:

- `<map>`: builds only that map, e.g. `build.ps1 aphelion`. Without it every map in `maps\` is built.
- `-Package`: builds and writes `build\<map>-<version>.zip` when the commit is tagged `<map>-vX.Y.Z` and nothing is
  uncommitted.
- `-Tools <folder>`, `-Clang <folder>`, `-Game <valve folder>`: where SDHLT, MSYS2's clang64 tools and Half-Life are when they are not in the default places.

The build log of a map is `build\<map>\<map>.log`.

## Files

- `maps/aphelion/`: the map: its layout, entities, textures and sky, the data its checks read, its download list and description, and
  its previews.
- `lib/`, `tools/`: the C++ code every map shares (generators and readers) and the helper programs (movement checker, BSP checker,
  preview renderer).
- `dist/<map>/valve/`: what goes into the game's or the server's `valve` folder. Written by the build, not in git.
- `build/`: the build output, the generated map source (Valve 220) and textures included. Not in git.
- `sdhlt/`: the compilers. Not in git.
