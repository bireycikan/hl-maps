# Engine behavior

How GoldSrc, the Half-Life game code and the SDHLT compilers behave where a map or its checks rely on it.

## Playing

- The maps are for multiplayer. With `maxplayers 1` the game runs in single player: the player starts without the HEV suit (deathmatch
  gives it at every spawn), so there is no HUD, the number keys do not select weapons, the HEV charger does nothing and a death loads the
  autosave. `maxplayers` changes only while no map is running.
- At map start the console prints `execing listenserver.cfg` on a multiplayer listen server and `execing spserver.cfg` in single player.

## Movement and triggers

- In the air a vertical `trigger_push` works as an acceleration against `sv_gravity` (800 by default). It lifts only if its speed is higher.
- A vertical push does not lift a player standing on the ground.
- A player touching two `trigger_push` volumes gets both pushes.
- A `trigger_hurt` deals half its `dmg` every half second, the first half at the first touch. Two of them touching a player both hurt.
- Armour takes 80% of a hit, one point for every two of damage, until it runs out. Fall (32) and drown damage ignore it.
- Air control alone gives about 30 units/s.
- `trigger_gravity` keeps its value after a player leaves it, so every way out needs a volume that sets it back. A player touching two
  volumes with different values gets either one.
- A `func_door` with `wait` 0 or more opens again when someone blocks it. A wall that must close on time is a `func_wall_toggle`.
- A `multi_manager` holds 16 targets at most. A longer sequence continues in a second one.

## Spawns and items

- A player spawns 1 unit above the spawn point, in the standing hull (32×32×72).
- A weapon falls to the floor as a point. Ammo and items fall as a 32×32×16 box, which the engine moves in the crouching hull (32×32×36)
  centred 18 units up. An item that starts inside a wall is removed ("fell out of level").

## Light

- A model is lit with the floor lightmap straight below it (style 0). Lights with a name keep their own lightmaps, black where they do not
  reach.
- `info_texlights` sets the light of glowing textures at compile time. The game skips it and prints `Can't init info_texlights`: harmless.

## Visibility

- The engine keeps at most 48 leaves an entity touches. Past that it tests the entity's visibility more coarsely and sends it to players
  who cannot see it. So brushes far apart are separate entities.
- The compiler warns about this limit for large triggers too. Harmless: triggers are invisible (`EF_NODRAW`) and the game skips them before
  the visibility test.

## Compilers

- The same map source does not compile to the same `.bsp` bytes twice; the leaf count changes a little too. Different hashes do not mean a
  different map: compare the entities, or the generated `.map`.

## Sounds

- A stock sound loops when its file holds a `cue` chunk.
