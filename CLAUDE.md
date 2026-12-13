# CLAUDE.md

Half-Life (GoldSrc) Deathmatch maps for the user and their friends, generated from code. What the project is, its folders, setup and build: [README](README.md).

## Language

- Talk to the user in **Turkish**.
- Everything in the project is **English**: code, in-game text and signs, file names, commit messages, docs.

## Critical rules

1. **Windows only.** The project is built, checked and played on Windows. A result from another system counts as unchecked, and nothing in the repo serves another system.
2. **No game files in git or a release:** nothing copied from the Half-Life install (sounds, sprites, models, WADs, maps). A map uses stock game files by name only; every texture and sky is generated.
3. **Nothing is written to the game install.** The build only reads it. The user copies the files into the game; Claude says where they go. Other repositories are never changed from here, the friends' server (half-life-server) included.
4. **Generated files are never edited by hand:** the `.map`, the `.wad`, the `.bsp`, the sky and the previews come from the build; a change goes into the code.
5. **Claude cannot play the game.** Anything that must be seen, heard or felt in game is an in-game check in the TODO and is not done until the user confirms it. Each check names where in the map to go (the areas in the map's design), the console setup and what should happen, so the user can answer in words. After a run Claude reads `qconsole.log` in the Half-Life folder.

## Git

- Commit messages are one subject line (≤72 chars, imperative, Conventional Commits, e.g. `fix: keep the east lift pushing riders onto the deck`): no body, no trailers, no `Co-Authored-By`.
- **Never** commit or push without the user's approval of that change: show the files and the subject, then wait. Every commit and every push needs its own approval.
- The only remote is `origin` (bireycikan/hl-maps): nothing is merged from or sent to any other repository.
- One branch, `main`: work is committed on it directly, and each approved commit is followed by its approved push.
- Build output (`build/`, `dist/`) is never committed: a compiled map and its sky reach players only through release zips. The previews are committed.
- Each map has its own version. A release moves the `[Unreleased]` entries of the map's changelog under `[X.Y.Z] — <date>`, tags `main` with an annotated `<map>-vX.Y.Z`, writes the zip from that tag (`build.ps1 <map> -Package`) and uploads it to the tag's GitHub release, marked a pre-release unless the user says otherwise.

## Docs

Each fact lives in one place; other docs link to it instead of repeating it:

- [README](README.md): playing, server setup, development setup, building, folders
- [making a map](docs/MAPS.md): a map's folder, its data files, the checks
- [engine](docs/ENGINE.md): engine and compiler behavior the maps rely on
- `maps/<map>/DESIGN.md`: the map's layout, mechanics, rules that must hold, design decisions
- `maps/<map>/CHANGELOG.md`: changes a player notices, one short line each, in the player's words
- [ROADMAP](ROADMAP.md): milestones. `docs/plans/`: the goal, steps and decisions of a milestone that needs a plan
- [TODO](TODO.md): everything left to do, user decisions, hypotheses, in-game checks

How they are written:

- Short, plain sentences. Say a thing once, without filler or history. Lists; tables only for lookups. A new doc only when none of the above fits.
- Name code by what it does (the movement checker, the BSP checker), not by file or function name. Exceptions: folders, the files of a map folder, commands the user runs, files the build writes, and the game's own files, settings, entities and keys. Before every commit, `git diff HEAD -- '*.md' | grep '^+' | grep -oE '[A-Za-z0-9_./\\-]+\.(cpp|h|ps1|exe)\b' | sort -u` lists the file names the diff adds.
- A change updates the docs it affects in the same step. A correction replaces the old text. A done to-do or plan step is deleted, and a plan with nothing left is deleted.
- A user decision goes into the doc it belongs to, never into Claude's memory.
- An engine behavior that is not proven yet is a hypothesis in the TODO, with its evidence. Once proven it moves to the engine doc and, where it can be, into a check; once disproven it is deleted.

## Testing

A step is done when:

- `build.ps1` passes for every map.
- What it changes in game is an in-game check in the TODO.

## Code

- C++23, built with CMake and Ninja from MSYS2's clang64, statically linked, `-Wall` warnings as errors. PowerShell 5.1 for the build. A new dependency or tool needs the user's approval.
- The code follows how GoldSrc really behaves: Valve's Half-Life SDK source for entities and movement, SDHLT's documentation for the compilers. What is not documented is measured before a map relies on it.
- `lib/` and `tools/` know no map by name; what belongs to one map lives in its folder.
- The generators write the same bytes on every run.
- 4-space indents, one statement a line.
- **Comments:** none by default, in every file kind; names say what code does. Only a one-line *why* where code looks wrong or removable but exists for an engine or compiler constraint that no doc gives. Before every commit, `git diff HEAD -- '*.cpp' '*.h' '*.ps1' '*CMakeLists.txt' | grep -E '^\+\s*(#|//|/\*|<#)' | grep -vE '^\+\s*#(include|pragma)'` lists the comments the diff adds; delete each one that is not such a *why*.
