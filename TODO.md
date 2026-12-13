# TODO

## Open

- [ ] Bug: a player with 100 health and more than 75 armour survives a closing shield in a doorway and can be stuck in it until the shields
  lower. The opening damage hits once for 250 and armour takes part of it (worked out from the SDK source, not seen in game). Proposed:
  raise `dmg` of `hurt_door` from 500 to 2000. Do it before the in-game check of the doorway.
- [ ] VS Code: after a window reload the C++ files show no errors. The user looks; if errors remain, the file and the message go to Claude.
- [ ] aphelion's first release, once its version is decided (User decisions): the release steps in CLAUDE.md (Git) (M3).
- [ ] The friends' server (the half-life-server repo) has no way to add a custom map yet. Adding one is that repo's work; once it can, the
  release zip goes there (M3).

## User decisions

- [ ] Version of aphelion's first release (proposed: `aphelion-v0.1.0`, a pre-release until the playtest passes).

## Hypotheses

- [ ] A multiplayer listen server prints `execing listenserver.cfg`, the sign the in-game checks use (setup below). Evidence: a single-player
  start printed `execing spserver.cfg` (`qconsole.log`, 2026-12-13), and the game's `listenserver.cfg` says it runs on a listen server at
  every level change. Confirmed or replaced by the first multiplayer run's `qconsole.log`.

## In-game checks: aphelion

Setup for every check: the last build is copied into the game ([README](README.md), Building); the copy there now is from before the
refactor. Start Half-Life with the launch options `-console -dev -condebug`, then in the console `disconnect`, `maxplayers 8`,
`deathmatch 1`, `sv_lan 1`, `map aphelion`, in this order. The map runs in multiplayer when the HUD shows health and armour and the console printed
`execing listenserver.cfg`; with `execing spserver.cfg` it runs in single player and the checks do not count. Answer each check in words.

- [ ] Loading and sky: the map loads, the console shows no missing sound, sprite or model, and the sky (stars, a nebula band, a broken moon,
  a sun) shows from the reactor bay, the upper deck skylight and the EVA without seams between its faces.
- [ ] Light: walk every area in the [design](maps/aphelion/DESIGN.md) (Layout). No area is too dark to see a player in, none washed out. The
  darkest by the BSP checker are the reactor bridges and the stairwell from the charger deck to the upper deck.
- [ ] Signs and text: the wall signs read REACTOR, LIFT, CONTROL, CHARGERS, AIRLOCK and UPPER DECK, the crates FUEL, all legible.
- [ ] Lifts: from each lower tunnel, walk into the lift. It carries you straight past the ring to the upper deck and pushes you out onto it.
  Do the same stepping in from the ring.
- [ ] Stairs: climb the three stairs (east tunnel to the ring, west tunnel to the ring, charger deck to the upper deck) without jumping. No
  snagging on any step.
- [ ] Railings: on the ring above both lower-tunnel stairs and on the upper deck above the south stairs, every railing shows from near and far
  and none flickers or vanishes while you walk past.
- [ ] Low gravity: in the pit, jumps float. Jump onto a fuel cell, then onto a bridge. Leave the bay to the ring, to a lower tunnel and to the
  upper deck: jumps are normal again in each.
- [ ] EVA: from each pier, jump to the gauss island; you land on it. Walk off a pier without jumping: you die.
- [ ] Hull breach, alone: press the button in the control gallery and run into the reactor bay. Siren, red lights and "HULL BREACH!  LEAVE
  THE REACTOR BAY"; at 5 s "SHIELDS CLOSING: 3 SECONDS"; at 8 s shields close every opening and the field closes the top; you are pulled
  up and die. At 13.5 s the siren and the wind stop; at about 14 s the shields lower and "PRESSURE RESTORED" shows. A second press within
  60 s does nothing.
- [ ] Hull breach, in a doorway: stand in a bay opening as the shields close at 8 s, once without armour and once with 100 armour from the HEV
  charger. You die both times and are not stuck in the shield.
- [ ] Hull breach, outside: stay on the ring during a breach. You hear it but take no damage.
- [ ] Chargers: on the charger deck, the health charger gives health and the HEV charger gives armour.
- [ ] Performance: `r_speeds 1` in the reactor bay shows wpoly roughly below 1500.
- [ ] With friends: on a listen server with `sv_allowdownload 1`, a friend without the map joins. They download the map and the sky, see the
  sky and the textures, and play a round with you; breach, lifts and low gravity behave for both.
