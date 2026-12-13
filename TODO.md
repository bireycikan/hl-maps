# TODO

## Open

- [ ] The friends' server (the half-life-server repo) has no way to add a custom map yet. Adding one is that repo's work; once it can, the
  release zips go there (M3).

## User decisions

- [ ] How friends get the maps: the repository is private, so they cannot open the release page the README names. Proposed: send them the
  release zips. The other ways are a public repository or adding them to it.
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

- [ ] With friends: a friend without the map joins as for aphelion, downloads it and plays a round with you. The heat behaves the same for both,
  and the viaduct's long lane to the west is a good sniper spot, not one that rules the map.
