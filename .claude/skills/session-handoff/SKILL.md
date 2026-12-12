---
name: session-handoff
description: Session-end wrap-up for the aphelion Half-Life map; saves engine findings and scratch work where they last, checks the session's work against the docs, runs the build gates and prepares the next steps and in-game checks for a new session.
disable-model-invocation: true
---

Run this at the end of a session, before I switch to a new one. The goal: a new session started with `/project-status` finds everything it needs in the repo, not in this conversation and not in a temporary folder.

1. **Collect what changed.** Review this conversation and the git state: uncommitted changes, and commits on `main` that are not on `origin/main`. List the decisions taken in the conversation (including ones that changed or reversed a plan), new rules, deferred items and open questions. List every engine or compiler finding as well: how an entity, a trigger, player movement, lighting or the dedicated server behaves, and what the compilers do. Give each one its evidence (a log line, a check's output, a value read from the compiled map, the SDK source) and mark it confirmed or hypothesis.

2. **Save work that lives only in temporary places.** Scripts, notes and results from the scratchpad or another temp folder that are still needed go to `src/` or the docs; one-off experiments are dropped. Nothing copied from the Half-Life install goes into the repo.

3. **Check the docs against it.** Follow the Docs rules in CLAUDE.md: each fact lives in exactly one place, and stale lines are updated or deleted instead of appended to.
   - `docs/DESIGN.md`: layout, mechanics and timings that changed; each confirmed finding the map relies on, under the rules that must hold or the engine behavior; design decisions and their reasons.
   - Checks: each confirmed finding that a check can test is tested by one.
   - Active plan in `docs/plans/`, if there is one: Status line (last done step, next step), step text and acceptance criteria that changed, decisions.
   - `TODO.md`: delete what was done; add new open items, user decisions, unverified acceptance criteria, hypotheses with their evidence and the in-game checks waiting for me.
   - `ROADMAP.md`: milestone rows and their status.
   - `CHANGELOG.md` (`[Unreleased]`): changes a player would notice.
   - `CLAUDE.md`: new or changed binding rules (folders, critical rules, commands, gates).
   - `README.md`: playing, server setup, development setup and building; lines touched are brought to the CLAUDE.md doc rules.
   - Code written in the session follows the CLAUDE.md code rules; run the comment check and the file-name check from the Docs rules.

4. **Run the gates** from CLAUDE.md and report failures as they are; do not hide them. Run `build.ps1 -Install` and name every check that failed and every new compiler warning, the C++ checks included. If what players see changed, render the previews again with `-Previews`. If the map did not change, drop the rebuilt `.bsp` (`git checkout dist/valve/maps/aphelion.bsp`). Add an in-game check to TODO.md for what the new map should show.

5. **Prepare the next session.** Make sure the roadmap, or the active plan if there is one, states the next step and what it depends on: in-game checks I have to run, user decisions, hypotheses still to confirm. Every open item goes to `TODO.md`, never to a plan.

6. **Report** briefly: what was updated, gate results, uncommitted work, the in-game checks waiting for me and the exact next step for the new session. Propose commit messages following CLAUDE.md, but do not commit or push without my approval.
