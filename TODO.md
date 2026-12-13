# TODO

## Open

- [ ] The friends' server (the half-life-server repo) has no way to add a custom map yet. Adding one is that repo's work; once it can, the
  release zip goes there (M3).
- [ ] veramar, step 1 (M4): the layout with simple placeholder textures and sky, the heat, spawns, items, routes, light probes and preview
  cameras, from the [design](maps/veramar/DESIGN.md). The coordinates passed a throwaway script (openings, spawns, items, closed stashes,
  ways back), not yet the movement checker or the compilers.
- [ ] veramar, step 2 (M4): the performance check below, before any work on the look. If it fails, the layout goes back to Gemini
  (`/gemini`).
- [ ] veramar, step 3 (M4): the look: facades, neon, signs, palms, vehicles, the dusk sky.
- [ ] Movement checker: two checks the routes cannot give, both rules of veramar. With every shutter closed, no walk, jump, crouch-jump or drop
  from a spawn reaches a stash; and every place a player can reach has a way back to the spawns. The throwaway script did it by flooding a
  16-unit grid with the player's hull, with running jumps in 32 directions from every edge.
- [ ] Movement checker: crouching in the air. veramar's boat deck (gauss ammo) and the crates beside it are 48 units high, above a plain jump.

## User decisions

- [ ] Start veramar's step 1.
- [ ] How friends get aphelion: the repository is private, so they cannot open the release page the README names. Proposed: send them the
  release zip. The other ways are a public repository or adding them to it.

## In-game checks: aphelion

Setup for every check: the last build is copied into the game ([README](README.md), Building). Start Half-Life with the launch options
`-console -dev -condebug`, then in the console `disconnect`, `maxplayers 8`, `deathmatch 1`, `sv_lan 1`, `map aphelion`, in this order. The map
runs in multiplayer when the HUD shows health and armour and the console printed `execing listenserver.cfg`; with `execing spserver.cfg` it
runs in single player and the checks do not count. Answer each check in words.

- [ ] Performance: `r_speeds 1` in the reactor bay shows wpoly roughly below 1500.
- [ ] With friends: on a listen server with `sv_allowdownload 1`, a friend without the map joins. They download the map and the sky, see the
  sky and the textures, and play a round with you; breach, lifts and low gravity behave for both.

## In-game checks: veramar

Possible once the map is built. Setup as for aphelion, with `map veramar`. The places are in the [design](maps/veramar/DESIGN.md).

- [ ] Performance: `r_speeds 1` shows wpoly roughly below 1500 from the top of the viaduct's east stairs looking west, from the marina's
  north-west quay looking south-east, and from the north-west corner of the Strip looking east.
- [ ] Heat: press the alarm in the bank. The boat house and the roof's north gate open at once, the smuggler shed and the roof's south gate at
  15 s, both vault doors at 30 s. Bell and red door lights at 50 s, everything closes at 55 s. A second press before 75 s does nothing.
- [ ] Shutters: stand in a shutter frame at 55 s, once without armour and once with 100 armour. You die both times and are not stuck.
- [ ] Ways out: stay in each stash until it closes, then leave by its drop. You take no damage and find the way back up.
- [ ] Closed stashes: without the alarm, try to get into the boat house, the shed and the vault from outside. You cannot.
- [ ] Chevrons: in each district you can tell the heat level from its pylon without searching for it.
- [ ] Hotel roof: from the streets round it the hotel ends cleanly against the sky, and its gates do not look like holes in the sky.
- [ ] Water: the marina and the swamp read as shallow water, and walking on it does not look wrong.
- [ ] Viaduct: the long lane to the west is a good sniper spot, not one that rules the map.
