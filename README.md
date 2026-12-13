# hl-maps

Half-Life Deathmatch maps generated from code: C++ writes the layout, the textures and the sky, SDHLT compiles them, and checks test every
map before it is played.

| Map | Players | What it is |
| --- | --- | --- |
| [aphelion](maps/aphelion/DESIGN.md) | 2–10 | A station orbiting a shattered moon. A button opens the reactor bay to space, and whoever is still inside eight seconds later dies |
| [veramar](maps/veramar/DESIGN.md) | 6–14 | A neon beach city at dusk. An alarm in the bank opens the stashes one after another, until the shutters close |

![aphelion, the reactor bay](maps/aphelion/previews/1_reactor.jpg)

![veramar, the bank during the heat](maps/veramar/previews/18_heat.jpg)

The images are renders from the build, not game screenshots.

## Playing

1. Download `<map>-<version>.zip` from the [releases](https://github.com/bireycikan/hl-maps/releases) and unzip it into the Half-Life folder
   (`...\Steam\steamapps\common\Half-Life`): it holds a `valve` folder that merges with the game's own.
2. Start a server from the game's menu (Create Server), or start Half-Life with the launch option `-console` and type in the console, in
   this order:

       disconnect
       maxplayers 8
       deathmatch 1
       map aphelion

The maps are for multiplayer: with `maxplayers 1` there is no HUD.

## On a server

1. Put the zip's `valve` folder into the server's `valve` folder.
2. Add the map to `mapcycle.txt`, or run `changelevel <map>` in the server console.
3. Keep `sv_allowdownload 1` in `server.cfg` so players without the map download it when they join.
4. Keep `sv_gravity 800`: aphelion's lifts do not work with a higher value.

## Setup (development)

Windows only.

- **MSYS2** in `C:\msys64` from [msys2.org](https://www.msys2.org/). Then in the MSYS2 shell:
  `pacman -S mingw-w64-clang-x86_64-clang mingw-w64-clang-x86_64-cmake mingw-w64-clang-x86_64-ninja`.
- **SDHLT 1.3.1**, the map compilers: unzip `sdhlt-v1.3.1.zip` from its
  [release](https://github.com/seedee/SDHLT/releases/tag/v1.3.1) into `sdhlt\`, so that `sdhlt\sdhlt-v1.3.1\tools\Win64\` exists.
- **Half-Life** from Steam. The build only reads it, to check the game's sounds and sprites the maps use.
- **Antigravity CLI** (optional), for designing maps with Gemini: install it from [antigravity.google](https://antigravity.google/), then run `agy`
  once and sign in.
- **VS Code** (optional): `.vscode\` gives its C/C++ extension the build's compiler settings. Run the build once first.

## Building

In the repo folder:

    powershell -ExecutionPolicy Bypass -File build.ps1 aphelion

Without a name every map is built. The build generates the map, checks it, compiles it, checks the result and renders the previews. A failed
check leaves the last good files in `dist\` as they were.

To play the result, copy everything in `dist\aphelion\valve` into the game's `valve` folder. The build prints both paths.

- `-Package`: also writes `build\<map>-<version>.zip`. The commit must be tagged `<map>-vX.Y.Z` and have no uncommitted changes.
- `-Tools <folder>`, `-Clang <folder>`, `-Game <valve folder>`: where SDHLT, clang and Half-Life are, if not in the default places.

## Files

- `maps/<map>/`: one map. What is in it and how to add one: [making a map](docs/MAPS.md).
- `lib/`: the C++ code the maps and the tools share.
- `tools/`: the movement checker, the BSP checker and the preview renderer. They know no map by name.
- `docs/`: [making a map](docs/MAPS.md) and [engine behavior](docs/ENGINE.md).
- `dist/<map>/valve/`: what goes into the game. Written by the build, not in git.
- `build/`: the build's own files: each map's source, textures and log (`build\<map>\<map>.log`), and the compiled C++ programs. Not in git.
- `sdhlt/`: the map compilers. Not in git.
