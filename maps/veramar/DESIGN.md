# veramar: design

A tropical beach city at dusk, run by crime and lit by neon, for 6–14 players. Its mechanics rely on the behavior described in
[engine](../../docs/ENGINE.md).

## Layout

The origin is the centre of the map on its lowest floor; +Y is north, +X is east. The map is 2560 × 1984 units under a sky at z 896.
Three levels: basins and storm drains at z 0, streets, piers and boardwalks at z 192, roofs and the viaduct at z 384.

| District | Where | What is there |
| --- | --- | --- |
| Neon Strip | north-west | Boulevard with a cash van, Cafe Oro, a bus shelter and a newsstand; a catwalk above it. Club Mares, Bar Brisa and the bank, Banco Sol |
| Palma Marina | north-east | Quays and piers over a shallow basin, a fuel kiosk, a half-unloaded smuggling boat, a barge. The boat house |
| Sol Viaduct | south-east | A raised road with toll booths and a crashed getaway truck; below it the toll plaza, an impound lot and a patrol car |
| Mire Edge | west and south-west | Boardwalks over a swamp, a bait shack, a night market, an airboat. The smuggler shed |
| Centre | between them | Hotel Coralia: a lobby with a door to every side and a walled roof with a pool. The storm drains run below the bank and the hotel |

The districts form a ring round the bank and the hotel. The hotel lobby and the storm drains cut through it.

## Heat

The alarm button in the bank opens three stashes and two shortcuts, one step at a time. Nothing that is open before the alarm ever closes.
The button works again 75 s after a press.

| Time | What happens |
| --- | --- |
| 0 s | Siren, first chevron, "ALERT 1 - BOAT HOUSE AND ROOF GATE OPEN"; the boat house (RPG) and the hotel roof's north gate open |
| 15 s | Second chevron, "ALERT 2 - SMUGGLER SHED AND VIADUCT GATE OPEN"; the smuggler shed (crossbow, long jump) and the roof's south gate open |
| 30 s | Third chevron, a red light in the vault, "ALERT 3 - BANCO SOL VAULT OPEN!"; both vault doors open (gauss, both chargers) |
| 50 s | A bell, red lights at all six shutters, "SHUTTERS CLOSING: 5 SECONDS" |
| 55 s | All shutters close; anyone in a shutter frame takes 1000 damage once; siren and chevrons go off |
| 55.4 s | The shutter damage stops, the alarm lights go off, "HEAT CLEARED" |

- **The meter:** four pylons, one a district, each with three stacked chevrons: amber, coral, crimson. They face
  north (Strip), west, south and east (marina), west and east (viaduct), east and north (Mire).
- **The sequence** runs from four `multi_manager`s: `mm_heat1`, `mm_heat2`, `mm_heat3` and `mm_heat_clear`.
- **Leaving a closed stash:** each has an open way out that only leads down. The boat house drops 96 units to a dock and 96 more to the basin;
  the shed and the vault drop 128 units to a ledge in the storm drain and 64 more to its floor.

## Look

- **Light:** a low sun in the west, warm (255 165 95) on the west walls; cool sky light (95 105 155) in the shade, where pink, cyan and gold
  neon glows. It never changes.
- **Sky:** violet overhead, coral and amber toward the western horizon, the sun 14 degrees up, a low coast in the south.
- **Edges:** hotel fronts of different heights with sky between them in the north and west of the Strip, cypresses in the west of the swamp,
  open sea behind low walls in the east and south.
- **Walls:** coral, mint and cream plaster with art deco stripes; road concrete, pier timber, swamp tin, drain brick, ribbed steel shutters.
- **Water:** a floor texture, turquoise in the marina and olive in the swamp. Players walk on it.
- **Hotel roof walls:** textured on both sides from z 384 to 544, sky on both sides above.
- **Signs:**
  - Strip: BANCO SOL, CLUB MARES, BAR BRISA, CAFE ORO, SOL CARRIER on the cash van, VERAMAR and MARINA > on the bus shelter.
  - Marina: PALMA MARINA and SLIP 1 on the fuel kiosk, SLIP 2 and SLIP 3 on the hoist shed, BOAT HOUSE, CLUB MARES, LA PERLA on the
    smuggling boat.
  - Viaduct: SOL VIADUCT, TOLL 01 and TOLL 02 on the toll booth, IMPOUND 01, VPD 01 on the patrol car.
  - Mire: MIRE EDGE and VERAMAR on the billboard, TITO BAIT - ICE, NIGHT MARKET.
  - Centre: HOTEL CORALIA.
  - Heat: ALERT 1, ALERT 2 and ALERT 3 at the shutters each step opens, VAULT ! at both vault doors.
  - Ways: STRIP > on the hotel, ROOF > at the lobby stairs, DRAIN > at the drain doors, DROP > at each stash's way out.

## Rules that must hold

- **Stashes are closed without the alarm:** no walk, jump or drop from outside reaches one, its way out included.
- **Shutters are `func_wall_toggle`**, not `func_door`: they must close on time.
- **The shutter damage fills exactly the six shutter frames**, lasts 0.4 s and kills through full armour, so nobody is stuck in a shutter.
- **No place without a way back:** every basin has at least two stairs, and no gap beside a wall holds a player who falls into it.
- **No spawn in a stash or a shutter frame.**
- **Each shutter, chevron set and tree is made of its own entities:** they are far apart (the 48-leaf limit), and crossing leaves in one
  entity cut each other into many faces ([engine](../../docs/ENGINE.md), Compilers).
- **Invisible walls** stand in front of the decorated walls from z 308 up: their ledges would be steps to the roofs.
- **Detail goes into textures first:** a whole side of a kiosk, shed or van is one texture. The map is open, so every extra brush is drawn from
  far away.
- **Facades, sea walls and pylons stand at least 16 units from a sky wall** ([making a map](../../docs/MAPS.md), Rules for every map).
- **At most two switchable lights on a surface.** Only the vault doors have two.
- **Long views stay broken** by buildings, vehicles and signs. The one long view on purpose is the viaduct's north lane, looking west over the
  swamp (1600 units).
- **Stock files the map uses:** `ambience/siren.wav`, `ambience/wind2.wav`, `ambience/drips.wav`, `buttons/button3.wav`, `buttons/bell1.wav`,
  `doors/doormove2.wav`, `sprites/flare6.spr`.

## Design decisions

- The alarm opens ways and never closes a street, so the map works with six players and plays differently from aphelion.
- The fight moves from district to district with the stashes. Waiting in the bank costs the first two stashes, and the vault's south door opens
  behind whoever guards the north one.
- Chevrons are the city's own emblem for the heat.
- Dusk is fixed: it gives warm walls and glowing neon at once, and baked light cannot change.
- The marina and the swamp are shallow ground, not swimmable water: no route depends on unproven engine behavior.
- The viaduct's long lane stays as a sniper spot; the shooter can be reached from the hotel roof and the south stairs.
- No egon. The RPG, the crossbow with the long jump and the gauss are each in a stash of their own.
