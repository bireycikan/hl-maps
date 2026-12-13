# CLAUDE.md

## Language

- Talk to the user in **Turkish**.
- Everything in the project is **English**: code, in-game text and signs, file names, commit messages, docs.

## Git

- Commit messages are one subject line (≤72 chars, imperative, Conventional Commits, e.g. `fix: keep the east lift pushing riders onto the deck`): no body, no trailers, no `Co-Authored-By`.
- **Never** commit or push without the user's approval of that change: show the files and the subject, then wait. Every commit and every push needs its own approval.
- The only remote is `origin` (bireycikan/hl-maps): nothing is merged from or sent to any other repository.
- One branch, `main`: work is committed on it directly. Local `main` and `origin/main` are kept in sync: each approved commit is followed by its push once that is approved too.
- Build output (`build/`, `dist/`) is never committed: the compiled map and its sky reach players only through release zips.
- A release moves the CHANGELOG's `[Unreleased]` entries under `[X.Y.Z] — <date>`, tags `main` with an annotated `<map>-vX.Y.Z` (each map has its own version), then writes the release zip from that tag (Commands) and uploads it to the tag's GitHub release, marked a pre-release unless the user says otherwise.

## Project

aphelion: a Half-Life (GoldSrc) Deathmatch map for the user and their friends, generated from code. Generators write the textures, the sky and the map source; SDHLT compiles the map; checks test the map source and the compiled map before it goes to the game or a server. The friends' server lives in its own repository (half-life-server).

Folders:

- `maps/aphelion/`: one map: its layout and entities, textures and sky in C++; the data the checks and the preview renderer read (routes, light probes, cameras); the hand-written files that go into the game with it (download list and description); `previews/`, renders of the map made by the preview renderer, not game screenshots.
- `lib/`: the C++ code every map and tool shares: vectors, geometry, the room carver, the `.map` writer and reader, noise, random numbers, image files, texture drawing, the WAD writer, player-hull traces, the sky box, the `.bsp` reader.
- `tools/`: the C++ helper programs: the movement checker, the BSP checker and the preview renderer. They know no map by name; each reads its data from the map's folder.
- `dist/<map>/valve/`: what the user copies into the game's or a server's `valve` folder: the compiled map, its sky, its download list and description. Written by the build. Not in git.
- `docs/`: docs beyond the root files (Docs).
- `.vscode/`: VS Code settings that give its C/C++ extension the build's compiler, C++ version and include folders.
- `sdhlt/`: the SDHLT compilers, unzipped by the user. Not in git.
- `build/`: the build. `build/<map>/`: the generated map source and textures, intermediate files, `<map>.log`, the files for `dist/` until the checks pass, render frames. `build/cpp/`: the compiled C++ programs. Release zips. Not in git.

## Critical rules

1. **Windows only.** The project is built, checked and played on Windows. A result from another system counts as unchecked, and nothing in the repo serves another system.
2. **No game files in git or a release:** nothing copied from the Half-Life install (sounds, sprites, models, WADs, maps). The map uses stock game files by name only; every texture and the sky are generated.
3. **Nothing is written to the game install.** The build only reads it, to check the stock sounds and sprites the map uses. The user copies `dist/<map>/valve` into the game; Claude says where the files go. Other repositories are never changed from here.
4. **Generated files are never edited by hand:** the `.map`, the `.wad`, the `.bsp`, the sky and the previews come from the build; a change goes into the generators.
5. **Claude cannot play the game.** Anything that must be seen, heard or felt in game is an in-game check in the TODO for the user and is not done until the user confirms it. A step is done once its checks in code pass (Testing); its in-game checks wait in the TODO. Each check names where in the map to go (the areas in the [design](docs/DESIGN.md)), the console setup (players, `deathmatch`, cheats) and what should happen, so the user can answer in words. After a run Claude reads `qconsole.log` in the Half-Life folder.

## Docs

Each fact lives in one place; other docs link to it instead of repeating it:

- binding rules → this file · playing, server setup, development setup and building → [README](README.md) · layout, mechanics, the rules the map must keep, engine behavior the map and its checks rely on, design decisions → [design](docs/DESIGN.md) · milestones → [ROADMAP](ROADMAP.md) · goals, steps and decisions of a milestone that needs a plan → `docs/plans/` · everything left to do, in-game checks, user decisions and hypotheses to confirm → [TODO](TODO.md) · changes a player notices → [CHANGELOG](CHANGELOG.md)

How docs are written:

- Short, plain sentences. Say a thing once, without filler, history or restating another doc. Lists; tables only for lookups (areas, timings).
- Name code by what it does (the map generator, the movement checker, the BSP checker), never by path, file name or function name. Allowed: the folders above, the commands the user runs (`build.ps1` and its options), the files the build writes, the game's own files and settings (`server.cfg`, `mapcycle.txt`, `qconsole.log`, `sv_gravity`), entity classes, keys and names in the map (`trigger_push`, `wait`, `mm_breach`), console commands and links between docs.
- An engine behavior that is not proven yet is a hypothesis in the TODO, with its evidence (a log line, a measurement, a value from the compiled map). Once proven it goes into the [design](docs/DESIGN.md) and, where it can be, into a check; once disproven it is deleted.
- Add a new doc only when none of the above fits.

Docs stay this way through every change, so they never need a separate clean-up:

- A change updates the docs it affects in the same step. A correction replaces the old text, never sits beside it.
- A user decision or correction goes into the doc it belongs to in the same step, never into Claude's memory (`~/.claude/projects/<project>/memory/`), not even a preference. Only plans date decisions.
- A done to-do is deleted. A finished plan step is deleted from its plan; open work moves to the TODO; a rule that reaches this file leaves the plan. A plan with nothing of its own left is deleted, and its roadmap row keeps only the status.
- A CHANGELOG entry is one short line per change a player notices, in the player's words.
- Before every commit, `git diff HEAD -- '*.md' | grep '^+' | grep -oE '[A-Za-z0-9_./\\-]+\.(py|cpp|ps1)\b' | sort -u` lists the file names the diff adds to docs; replace each that is not part of a command the user runs with what the file does.

## Commands

All from the repo root in PowerShell (or `powershell -ExecutionPolicy Bypass -File build.ps1 ...` from elsewhere):

- Build and check: `build.ps1` for every map, `build.ps1 <map>` for one. For each map it generates the textures, the sky and the map source, runs the movement checks, compiles with SDHLT, runs the BSP checks, then writes `dist/<map>/valve` and the previews and prints where the files go in the game. A failed check leaves that map's `dist/` files and previews as they were.
- Release zip: `build.ps1 -Package` on a commit tagged `<map>-vX.Y.Z` with nothing uncommitted builds that map and writes `build/<map>-X.Y.Z.zip` from `dist/<map>/valve`.
- BSP check alone: `build\cpp\check_bsp.exe <map.bsp> <light probes file> [<Half-Life valve folder>]`.
- The C++ programs build with CMake and Ninja from MSYS2's clang64 (`C:\msys64\clang64\bin`); `build.ps1` builds what changed, and a warning stops the build.

## Testing

Every step passes these gates:

- `build.ps1` passes: the movement checks, a compile without a leak or a warning (the leaf warning for triggers excepted, [design](docs/DESIGN.md), Engine behavior) and the BSP checks.
- The comments the diff adds keep the comment rule (Code rules).
- What the change does in game is an in-game check in the TODO (critical rule 5).

## Following the docs

The map follows how GoldSrc and the Half-Life SDK actually behave: Valve's Half-Life SDK source for entities and player movement, SDHLT's documentation for the compilers. Where the behavior is not documented, it is measured (a check, the game's console log) before the map relies on it, and recorded in the [design](docs/DESIGN.md). PowerShell and .NET code follows Microsoft's docs for Windows PowerShell 5.1.

## Code rules

- C++23 built with CMake and Ninja from MSYS2's clang64, statically linked, `-Wall` warnings as errors. PowerShell for the build. A new dependency or tool needs the user's approval.
- The generators write the same bytes on every run: a change in the generated `.map` or `.wad` comes only from a change in the generators.
- Style: 4-space indents in C++, one statement a line.
- **Comments:** none by default, in every file kind; names say what code does. Only a one-line *why* where code looks wrong or removable but exists for an engine or compiler constraint (e.g. a value a compiler needs that looks arbitrary), unless the [design](docs/DESIGN.md) (Rules that must hold) already gives it. Before every commit, `git diff HEAD -- '*.cpp' '*.h' '*.ps1' '*CMakeLists.txt' | grep -E '^\+\s*(#|//|/\*|<#)' | grep -vE '^\+\s*#(include|pragma)'` lists the comments the diff adds; delete each one that is not such a *why*.
