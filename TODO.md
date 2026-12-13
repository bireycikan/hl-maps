# TODO

## Open

- [ ] The friends' server (the half-life-server repo) has no way to add a custom map yet. Adding one is that repo's work; once it can, the
  release zip goes there (M3).
- [ ] veramar (M4): its first release, once its in-game checks passed.

## User decisions

- [ ] How friends get aphelion: the repository is private, so they cannot open the release page the README names. Proposed: send them the
  release zip. The other ways are a public repository or adding them to it.
- [ ] aphelion's containment field: the [design](maps/aphelion/DESIGN.md) says it closes the top of the reactor bay during a breach. In the map it
  is there from the start and goes away during the breach. Which one is right?

## In-game checks: aphelion

Setup for every check: the last build is copied into the game ([README](README.md), Building). Start Half-Life with the launch options
`-console -dev -condebug`, then in the console `disconnect`, `maxplayers 8`, `deathmatch 1`, `sv_lan 1`, `map aphelion`, in this order. The map
runs in multiplayer when the HUD shows health and armour and the console printed `execing listenserver.cfg`; with `execing spserver.cfg` it
runs in single player and the checks do not count. Answer each check in words.

- [ ] Performance: `r_speeds 1` in the reactor bay shows wpoly roughly below 1500.
- [ ] With friends: on a listen server with `sv_allowdownload 1`, a friend without the map joins. They download the map and the sky, see the
  sky and the textures, and play a round with you; breach, lifts and low gravity behave for both.

## In-game checks: veramar

Setup as for aphelion, with `map veramar`. The places are in the [design](maps/veramar/DESIGN.md).

- [ ] Look: walk once through every district. Signs read the right way round, palm and cypress leaves have clean edges, no surface flickers, no
  place is too dark to see a player, and the sea, the coast and the sun meet without seams in the sky.
- [ ] Performance with the look: `r_speeds 1` shows wpoly roughly below 1500 from the top of the viaduct's east stairs looking west, from the
  marina's north-west quay looking south-east, and from the north-west corner of the Strip looking east.
- [ ] Shutters: stand in a shutter frame at 55 s, once without armour and once with 100 armour. You die both times and are not stuck.
- [ ] Ways out: stay in each stash until it closes, then leave by its drop. You take no damage and find the way back up.
- [ ] Closed stashes: without the alarm, try to get into the boat house, the shed and the vault from outside. You cannot.
- [ ] Chevrons: in each district you can tell the heat level from its pylon without searching for it.
- [ ] Hotel roof: from the streets round it the hotel ends cleanly against the sky, and its gates do not look like holes in the sky.
- [ ] Water: the marina and the swamp read as shallow water, and walking on it does not look wrong.
- [ ] Viaduct: the long lane to the west is a good sniper spot, not one that rules the map.
