# CLAUDE.md

## Language

- Talk to the user in **Turkish**.
- Everything in the project is **English**: code, in-game text and signs, file names, commit messages, docs.

## Git

- Commit messages are one subject line (≤72 chars, imperative, Conventional Commits, e.g. `fix: keep the east lift pushing riders onto the deck`): no body, no trailers, no `Co-Authored-By`.
- **Never** commit or push without the user's approval of that change: show the files and the subject, then wait. Every commit and every push needs its own approval.
- The only remote is `origin` (bireycikan/hl-maps): nothing is merged from or sent to any other repository.
- One branch, `main`: work is committed on it directly. Local `main` and `origin/main` are kept in sync: each approved commit is followed by its push once that is approved too.
- A release moves the CHANGELOG's `[Unreleased]` entries under `[X.Y.Z] — <date>`, tags `main` with an annotated `vX.Y.Z`, then writes the release zip from that tag (Commands) and uploads it to the tag's GitHub release, marked a pre-release unless the user says otherwise.

## Project

aphelion: a Half-Life (GoldSrc) Deathmatch map for the user and their friends, generated from code. Generators write the textures, the sky and the map source; SDHLT compiles the map; checks test the map source and the compiled map before it goes to the game or a server. The friends' server lives in its own repository (half-life-server).

Folders:

- `src/`: the generators (textures, map, sky) and the checks (movement, compiled map, comments).
- `dist/valve/`: what goes into the game's or a server's `valve` folder: the compiled map, its sky, its download list and description.
- `previews/`: renders of the map made by the movement checker, not game screenshots.
- `docs/`: docs beyond the root files (Docs).
- `sdhlt/`: the SDHLT compilers, unzipped by the user. Not in git.
- `build/`: the build: intermediate files, the compiled checks, `aphelion.log`, render frames, release zips. Not in git.
- The repo root holds the generated map source and textures (`aphelion.map`, `aphelion.wad`) for map editors.

## Critical rules

1. **Windows only.** The project is built, checked and played on Windows. A result from another system counts as unchecked, and nothing in the repo serves another system.
2. **No game files in git or a release:** nothing copied from the Half-Life install (sounds, sprites, models, WADs, maps). The map uses stock game files by name only; every texture and the sky are generated.
3. **The game install is written only by `build.ps1 -Install`:** it copies `dist/valve` into the game's `valve` folder, runs the game's dedicated server for the load test, stops it and puts back `qconsole.log` as it was before. Nothing else there is changed. Other repositories are never changed from here.
4. **Generated files are never edited by hand:** `aphelion.map`, `aphelion.wad`, the `.bsp`, the sky and `previews/` come from the build; a change goes into the generators.
5. **Claude cannot play the game.** Anything that must be seen, heard or felt in game is an in-game check in the TODO for the user and is not done until the user confirms it. A step is done once its checks in code pass (Testing); its in-game checks wait in the TODO. Each check names where in the map to go (the areas in the [design](docs/DESIGN.md)), the console setup (players, `deathmatch`, cheats) and what should happen, so the user can answer in words. After a run Claude reads `qconsole.log` in the Half-Life folder.

## Docs

Each fact lives in one place; other docs link to it instead of repeating it:

- binding rules → this file · playing, server setup, development setup and building → [README](README.md) · layout, mechanics, the rules the map must keep, engine behavior the map and its checks rely on, design decisions → [design](docs/DESIGN.md) · milestones → [ROADMAP](ROADMAP.md) · goals, steps and decisions of a milestone that needs a plan → `docs/plans/` · everything left to do, in-game checks, user decisions and hypotheses to confirm → [TODO](TODO.md) · changes a player notices → [CHANGELOG](CHANGELOG.md)

How docs are written:

- Short, plain sentences. Say a thing once, without filler, history or restating another doc. Lists; tables only for lookups (areas, timings).
- Name code by what it does (the map generator, the movement checker, the BSP checker, the comment check), never by path, file name or function name. Allowed: the folders above, the commands the user runs (`build.ps1` and its options), the files the build writes, the game's own files and settings (`server.cfg`, `mapcycle.txt`, `qconsole.log`, `sv_gravity`), entity classes, keys and names in the map (`trigger_push`, `wait`, `mm_breach`), console commands and links between docs.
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

- Build and check: `build.ps1`. Generates the textures and the map, runs the movement checks, compiles with SDHLT, runs the BSP checks and copies the `.bsp` into `dist/valve/maps/`.
- Install and load test: `build.ps1 -Install`. Also copies `dist/valve` into the game and loads the map on the game's dedicated server.
- Previews: `build.ps1 -Previews` (about 5 minutes). Sky: `build.ps1 -Sky`.
- Release zip: `build.ps1 -Package` on a commit tagged `vX.Y.Z` with nothing uncommitted writes `build/aphelion-X.Y.Z.zip` from `dist/valve` without building.
- Comment check: `py src/check_comments.py` lists every comment in the code and fails if there is one; `--apply` removes them.
- BSP check alone: `py src/check_bsp.py <map.bsp> [<Half-Life valve folder>]`.
- The C++ checks build with MSYS2's clang (`C:\msys64\clang64\bin`); `build.ps1` builds them when their source changed.

## Testing

Every step passes these gates:

- `build.ps1 -Install` passes: the movement checks, a compile without a leak, the BSP checks and the server load test.
- The C++ checks build without warnings (`-Wall`).
- `py src/check_comments.py` reports no comments.
- A step that changes what players see (geometry, textures, light) renders the previews again with `-Previews`; one that changes the sky runs `-Sky`.
- The compilers do not give the same bytes twice: when a step did not change the map, its rebuilt `.bsp` is dropped (`git checkout dist/valve/maps/aphelion.bsp`), not committed.
- What the change does in game is an in-game check in the TODO (critical rule 5).

## Following the docs

The map follows how GoldSrc and the Half-Life SDK actually behave: Valve's Half-Life SDK source for entities and player movement, SDHLT's documentation for the compilers. Where the behavior is not documented, it is measured (a check, the server's console log) before the map relies on it, and recorded in the [design](docs/DESIGN.md). PowerShell and .NET code follows Microsoft's docs for Windows PowerShell 5.1.

## Code rules

- Python 3 with the standard library only. C++17 built with MSYS2's clang, statically linked. PowerShell for the build. A new dependency or tool needs the user's approval.
- The generators write the same bytes on every run: a change in the generated `.map` or `.wad` comes only from a change in the generators.
- Style: 4-space indents in Python and C++; the existing compact style of each file is kept.
- **Comments:** none, in every file kind (Python comments and docstrings, C++, PowerShell); names say what code does, and the reasons behind the map's numbers live in the [design](docs/DESIGN.md) (Rules that must hold). `py src/check_comments.py` must report nothing before every commit.
