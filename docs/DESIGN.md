# Design

How aphelion is laid out, how its mechanics work, the engine behavior they rely on, and why it is built this way.

## Layout

The origin is the centre of the reactor pit floor; +Y is north, towards the control gallery and the EVA.
One storey is 192 units: the pit and the lower tunnels are at z 0, the main ring at z 192, the upper deck at z 384.

| Area | Floor z | What is there |
|---|---|---|
| Reactor bay, pit | 0 | Low gravity, long jump, two batteries. Four fuel cells (64 high) are the steps up to the bridges |
| Reactor bay, bridges | 192 | Four bridges round the reactor pylon. RPG on the south bridge, its ammo on the north one |
| Lower tunnels, east and west | 0 | 357 (east), shotgun and satchel (west). Stairs up to the ring, a lift up to the upper deck |
| Main ring | 192 | Control gallery in the north with the breach button, charger deck in the south with the health and HEV chargers |
| Upper deck | 384 | Crossbow on the balcony over the bay, hornet gun, snarks. A skylight in the ceiling |
| EVA, outside north | 192 | Two piers and the gauss island between them, 64-unit jumps apart. A fall is fatal |
| Lifts, east and west | −32 to 384 | Express: from the lower tunnel or the ring straight to the upper deck |

Spawns: 15, on the ring, in the lower tunnels, in the control gallery, on the charger deck and on the upper deck. None in the reactor bay.

## Hull breach

The button in the control gallery opens the reactor bay to space. It works again 60 s after a press.

| Time | What happens |
|---|---|
| 0 s | Siren, red alarm lights, "HULL BREACH!  LEAVE THE REACTOR BAY" |
| 5 s | "SHIELDS CLOSING: 3 SECONDS" |
| 8 s | Shields close every opening of the bay and the containment field closes its top; a wind sound and a screen shake start; anyone in an opening takes 500 damage |
| 8.4 s | The opening damage stops; everyone in the bay is pushed up towards the field at 1500 |
| 9.2 s | Everyone in the bay takes 150 damage until it ends |
| 13.5 s | The push and the damage stop; siren and wind stop |
| 14.1 s | Shields lower, alarm lights go out, "PRESSURE RESTORED" |

The sequence runs from two multi_managers, `mm_breach` and `mm_clear`, because one holds 16 targets at most.

## Gravity

Low gravity (0.3) fills the reactor bay from the pit floor to 96 units above the bridges, so the bridges are low-gravity too.
Every way out of the bay (ring, lower tunnels, upper deck and its lips, EVA piers) has a gravity 1 volume.

## Lifts

A player walks into the shaft and is carried straight to the upper deck, then pushed out onto it.

## Rules that must hold

- **Lift push above gravity:** the vertical push is 1060. In the air a vertical `trigger_push` works as an acceleration against `sv_gravity`
  (800), so it must stay above it. A server with a higher `sv_gravity` breaks the lifts.
- **Lift floor 32 units deep:** a vertical push does not lift a player standing on the ground. The sunk floor leaves players in the air as
  they step in.
- **Horizontal push at the top of the lift:** speed 230, starting 72 units above the deck so a standing player touches it only once their feet
  clear the floor. Air control alone gives about 30 units/s, too little to step onto the deck.
- **Gravity resets on every way out:** `trigger_gravity` keeps its value after a player leaves it. A gravity 1 volume must never touch the
  low-gravity volume: a player touching both gets either value.
- **No `func_door` as a shield:** a door with `wait` 0 or more opens again when someone blocks it, which breaks the timing. Shields are
  `func_wall_toggle`.
- **No spawn in the reactor bay:** a player spawning during a breach dies at once.
- **A multi_manager holds 16 targets at most:** `mm_breach` has 13.
- **No other WAD:** every texture, the tool textures (`sky`, `NULL`, `CLIP`, `AAATRIGGER`) included, is generated and embedded in the
  `.bsp`, so players need nothing but the `.bsp` and the sky.
- **Sign text:** the sign font has no W, Q or X.
- **Only stock game files by name:** the map uses `ambience/siren.wav`, `ambience/wind2.wav` and `ambience/labdrone2.wav` (all three loop, they
  hold a `cue` chunk), `sprites/laserbeam.spr` and `sprites/flare6.spr` from the game itself.

## Engine behavior

- The map is played in multiplayer only. With `maxplayers 1` the game runs in single player: the player starts without the HEV suit
  (deathmatch gives it at every spawn, and the map has no `item_suit`), so there is no HUD, the number keys do not select weapons, the HEV
  charger does nothing and a death loads the autosave. `maxplayers` changes only while no map is running.
- A player spawns 1 unit above the spawn point, in the standing hull (32×32×72).
- A weapon falls to the floor as a point. Ammo and items fall as a 32×32×16 box, which the engine moves in the crouching hull (32×32×36)
  centred 18 units up. An item that starts inside a wall is removed ("fell out of level").
- A model is lit with the floor lightmap straight below it (style 0). The alarm lights keep their own lightmaps, black where they do not reach.
- `Can't init info_texlights` in the console is harmless: `info_texlights` sets the light of glowing textures at compile time and the game skips it.
- The engine keeps at most 48 leaves an entity touches; past that it tests the entity's visibility more coarsely and sends it to players who
  cannot see it. So each railing is its own `func_wall`. The compiler gives this warning for four large triggers too (breach push and damage,
  two gravity volumes): harmless, because triggers are invisible (`EF_NODRAW`) and the game skips them before the visibility test. They
  stay whole: a player touching two `trigger_push` volumes gets both pushes.

## How the checks work

- **Movement checker:** reads the generated `.map`, rebuilds the brushes and moves a player through the map with the GoldSrc movement rules
  (friction, air control, step-up, gravity, the trigger volumes). It walks the routes in `maps/aphelion/routes.txt` (lifts, stairs, EVA
  jumps, the low-gravity route, the breach) and checks spawns, pickups and every target link.
- **Route file:** a route starts with `check <name>` (its `expect` must hold at the end) or `report <name>` (prints where it ends). Then
  `start x y z` (the player's origin, 36 units above the feet), `time <seconds>` (default 4), `breach`, `stage <from> <to> when ...`,
  `move stand|walk dx dy|toward x y [when ...]` (every frame the first move whose conditions hold), `jump when ...` and `expect ...`.
  Conditions: `ground`, `air`, `alive`, `dead`, `stage=N`, `t>V`, `x>V`, `x<V`, `y>V`, `y<V`, `z>V`, `z<V`, `z~V` (within 3 units).
- **Preview renderer:** draws `maps/aphelion/previews/` from the generated `.map`, its textures and the sky, one ray a pixel, from the
  cameras in `maps/aphelion/previews.txt`: `camera <name> <eye x y z> <target x y z> <fov> <breach 0|1>`, and `glow <texture>` for a
  texture drawn at full brightness like the `~` light textures. Light is its own estimate from the `light` entities and the sun, not
  the game's lightmaps, so the renders show layout and textures, not in-game light.
- **BSP checker:** reads the compiled `.bsp` the way the engine does: engine limits, embedded textures, links, spawns and pickups against the
  compiled hulls, the light level at every spawn and at the rooms in `maps/aphelion/probes.txt` (`probe <x> <y> <z> <name>`), every
  sky face beside the map and, read from the game folder, every sound and sprite.

## Design decisions

The design came from a two-round debate between Claude and Gemini (Neon High):

- One map-wide mechanic, the hull breach, instead of a small airlock trap.
- Low gravity only in the reactor bay. Outside it would throw players into space at every hit.
- Gauss at the riskiest spot, outside. No egon: too strong on a small map.
- Strong items spread out: crossbow up, 357 down, long jump in the pit, RPG on a bridge.
- The lifts skip the ring and go straight to the upper deck; the ring is reached by the stairs.
- In-game text and signs are English, like the rest of the project.
