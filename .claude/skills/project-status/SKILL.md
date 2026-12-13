---
name: project-status
description: Session-start review of the Half-Life maps project; reports the current milestone or plan step, the build and install state, the work ahead and open gaps, without writing code.
disable-model-invocation: true
---

Read CLAUDE.md in the project root in full and adopt its rules: the critical rules (Windows only, no game files in git, nothing written to the game install, generated files never edited by hand, in-game checks for me), the code rules and the Testing gates. Then read README.md, ROADMAP.md, TODO.md, the active milestone plan under `docs/plans/` if there is one, `docs/MAPS.md`, `docs/ENGINE.md`, and the DESIGN.md and CHANGELOG.md of the map the work is about. Review the code the current step touches. If one of the docs CLAUDE.md lists does not exist yet, report it as a gap; do not create it without my approval.

Check the git state: the branch (`main`, the only one), uncommitted changes, local `main` against `origin/main`, and the recent commits. Make sure no game file is tracked or staged: nothing copied from the Half-Life install (`.wav`, `.spr`, `.mdl`, stock `.wad` or `.bsp`), nothing from `build/`, `dist/` or `sdhlt/`.

Check the build state:

- the tools: `clang++.exe`, `cmake.exe` and `ninja.exe` in `C:\msys64\clang64\bin`, the SDHLT compilers in `sdhlt\sdhlt-v1.3.1\tools\Win64\`, and the Half-Life install the build finds through Steam;
- whether `dist/<map>/valve`, the generated map source and textures in `build/<map>/` and the compiled C++ programs in `build/cpp/` are older than the code under `lib/` and `tools/`, the map's files under `maps/`, or the build script;
- whether the map in the game's `valve` folder is the same as `dist/<map>/valve` (compare the files' hashes, read only);
- logs: `build\<map>\<map>.log` from the last compile, and `qconsole.log` in the Half-Life folder if I played with `-condebug`. Read them and name their errors and warnings.

Determine the current project state: which milestone or plan step we are in, the last completed step and the next one.

Before writing any code, briefly report the work ahead and the open gaps:

- incomplete acceptance criteria;
- unrun gates from CLAUDE.md: `build.ps1`, C++ warnings, comments the diff adds outside the comment rule;
- docs out of sync with the code, and hypotheses the current step relies on;
- code that breaks the CLAUDE.md code rules: comments, non-English text, a generator that no longer writes the same bytes on every run, hand edits to generated files;
- in-game checks waiting for me;
- open user decisions.

Do not move to the next stage without my approval.
