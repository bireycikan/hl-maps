# Making a map

A map is a folder in `maps/`. The build finds it by itself; the folder's name is the map's name in the game.

## The design

A map is an original place: its names, signs, emblems and landmarks are invented for it. A topic that names a game, a film or a brand gives
the mood only.

Gemini makes the overall design of a map and Claude audits it; the user approves it before any code. In Claude Code: `/gemini <topic>`. The
result is the map's `DESIGN.md`. The build skips a folder that has no layout yet.

## The folder

| File | What it holds |
| --- | --- |
| `layout.cpp` | Rooms, details and entities: `build_map()` |
| `textures.cpp` | The map's textures: `map_textures()` |
| `sky.cpp` | The color of the sky in a direction: `sky_shade()` |
| `routes.txt` | Routes the movement checker walks |
| `probes.txt` | Places where the BSP checker measures the light |
| `previews.txt` | Cameras of the preview renderer |
| `<map>.res` | Files players download with the map: the six sky faces |
| `<map>.txt` | The map's description in the game |
| `DESIGN.md`, `CHANGELOG.md` | The map's design, and the changes a player notices |
| `previews/` | Renders of the map, written by the build |

To add a map, make the folder with these files and run `build.ps1 <map>`. In the layout's `worldspawn`, `wad` is `<map>.wad` and `skyname`
is `<map>`.

## Rules for every map

- Every texture, the tool textures (`sky`, `NULL`, `CLIP`, `AAATRIGGER`) included, is generated and embedded in the `.bsp`, so players need
  nothing but the `.bsp` and the sky.
- Sounds, sprites and models are stock game files, used by name.
- One face of an outdoor space has one texture, and a piece of wall between two spaces cannot show sky on one side and a texture on the
  other. Building tops and facades are solids of their own, at least 16 units from a sky wall.
- The sign font has the letters except Q, W and X, the digits 0–3, and `-`, `>`, `!`.

## The checks

- **Movement checker:** reads the generated `.map` and moves a player through it with the GoldSrc movement rules (friction, air control,
  step-up, gravity, the trigger volumes). It walks the routes and checks spawns, pickups and every target link. It crouches only in the
  air. If the routes file names closed places, it also finds every place a player can reach from the spawns by walking, jumping,
  crouch-jumping and dropping: none may be in a closed place, and each must have a way back to a spawn. This search knows no triggers, long
  jumps or weapon boosts.
- **Compile:** a leak or a compiler warning stops the build, except the 48-leaf warning for triggers ([engine](ENGINE.md), Visibility).
- **BSP checker:** reads the compiled `.bsp` the way the engine does: engine limits, embedded textures, links, spawns and pickups against
  the compiled hulls, the light at every spawn and probe, the sky faces and, read from the game folder, every sound and sprite. Alone:
  `build\cpp\check_bsp.exe <map.bsp> <probes.txt> [<Half-Life valve folder>]`.
- **Preview renderer:** draws the previews from the generated `.map`, its textures and the sky. Its light is an estimate from the `light`
  entities, the sun and the open sky, not the game's lightmaps: the previews show layout and textures, not in-game light.

## Data files

One record a line. Positions are in map units.

The tools know one switch, `breach`. While it is on, each `func_wall_toggle` changes from how it starts, every `trigger_push` with a
name pushes the player, and in the previews every `light` with a name is lit.

**`probes.txt`:** `probe <x> <y> <z> <name>`

**`previews.txt`:**

- `camera <name> <eye x y z> <target x y z> <field of view> <breach 0|1>`
- `glow <texture>`: draws the texture at full brightness, like the light textures, whose names start with `~`.

**`routes.txt`:** a route starts with `check <name>` (its `expect` must hold at the end) or `report <name>` (prints where it ends).
A line `closed <x0 y0 z0> <x1 y1 z1> <name>` is a box no player reaches while the switch is off.

| Line | Meaning |
| --- | --- |
| `start <x> <y> <z>` | The player's origin, 36 units above the feet |
| `time <seconds>` | How long the route runs, 4 by default |
| `breach` | Runs with the switch on |
| `move stand` | Stands still |
| `move walk <dx> <dy>` | Walks in a direction |
| `move toward <x> <y>` | Walks to a point |
| `jump when <conditions>` | Jumps while the conditions hold |
| `crouch when <conditions>` | Crouches in the air, and stays crouched on the ground while the conditions hold |
| `stage <from> <to> when <conditions>` | Goes to another stage; a route starts in stage 0 |
| `expect <conditions>` | What must hold at the end |

A `move` can end with `when <conditions>`; every frame the first one whose conditions hold is used. Conditions: `ground`, `air`, `alive`,
`dead`, `stage=N`, `t>V`, `x>V`, `x<V`, `y>V`, `y<V`, `z>V`, `z<V`, `z~V` (within 3 units).
