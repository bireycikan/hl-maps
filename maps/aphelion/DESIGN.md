# aphelion: design

A station orbiting a shattered moon, for 2–10 players. Its mechanics rely on the behavior described in [engine](../../docs/ENGINE.md).

## Layout

The origin is the centre of the reactor pit floor; +Y is north, towards the control gallery and the EVA.
One storey is 192 units: the pit and the lower tunnels are at z 0, the main ring at z 192, the upper deck at z 384.

| Area | Floor z | What is there |
| --- | --- | --- |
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
| --- | --- |
| 0 s | Siren, red alarm lights, "HULL BREACH!  LEAVE THE REACTOR BAY" |
| 5 s | "SHIELDS CLOSING: 3 SECONDS" |
| 8 s | Shields close every opening of the bay and the containment field closes its top; a wind sound and a screen shake start; anyone in an opening takes 1000 damage once |
| 8.4 s | The opening damage stops; everyone in the bay is pushed up towards the field at 1500 |
| 9.2 s | Everyone in the bay takes 75 damage every half second |
| 13.5 s | The push and the damage stop; siren and wind stop |
| 14.1 s | Shields lower, alarm lights go out, "PRESSURE RESTORED" |

The sequence runs from two `multi_manager`s, `mm_breach` and `mm_clear`.

## Gravity

Low gravity (0.3) fills the reactor bay from the pit floor to 96 units above the bridges, so the bridges are low-gravity too.
Every way out of the bay (ring, lower tunnels, upper deck and its lips, EVA piers) has a gravity 1 volume.

## Lifts

A player walks into the shaft and is carried straight to the upper deck, then pushed out onto it.

## Rules that must hold

- **Lift push:** the vertical push is 1060, above `sv_gravity` 800. A server with a higher `sv_gravity` breaks the lifts.
- **Lift floor 32 units deep:** the sunk floor leaves players in the air as they step in, so the push lifts them.
- **Horizontal push at the top of the lift:** speed 230, starting 72 units above the deck so a standing player touches it only once their feet
  clear the floor. Air control is too little to step onto the deck.
- **Gravity 1 on every way out of the bay:** these volumes never touch the low-gravity volume.
- **Shields are `func_wall_toggle`**, not `func_door`: they must close on time.
- **The opening damage kills through full armour** (at least 300 in one hit): a survivor would be stuck in the shield.
- **The breach push and damage volumes stay whole:** split, they would push and hurt a player twice where two meet.
- **Each railing is its own `func_wall`:** together they spread over half the map and pass the 48-leaf limit.
- **No spawn in the reactor bay:** a player spawning during a breach dies at once.
- **Stock files the map uses:** `ambience/siren.wav`, `ambience/wind2.wav` and `ambience/labdrone2.wav` (all three loop),
  `sprites/laserbeam.spr` and `sprites/flare6.spr`.

## Design decisions

- One map-wide mechanic, the hull breach, instead of a small airlock trap.
- Low gravity only in the reactor bay. Outside it would throw players into space at every hit.
- Gauss at the riskiest spot, outside. No egon: too strong on a small map.
- Strong items spread out: crossbow up, 357 down, long jump in the pit, RPG on a bridge.
- The lifts skip the ring and go straight to the upper deck; the ring is reached by the stairs.
