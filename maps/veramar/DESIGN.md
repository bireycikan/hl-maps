# veramar: design

A tropical beach city at dusk, run by crime and lit by neon, for 6–14 players. The city, its businesses and its emblems are invented for this
map. Its mechanics rely on the behavior described in [engine](../../docs/ENGINE.md).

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

- **The meter:** four pylons, one a district, each with three stacked chevrons: amber, coral, crimson.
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
- **Signs:** VERAMAR, BANCO SOL, HOTEL CORALIA, CLUB MARES, BAR BRISA, CAFE ORO, PALMA MARINA, BOAT HOUSE, SLIP 1, SLIP 2, SLIP 3, LA PERLA,
  SOL VIADUCT, TOLL 01, TOLL 02, IMPOUND 01, MIRE EDGE, TITO BAIT - ICE, NIGHT MARKET, SOL CARRIER, VPD 01, ALERT 1, ALERT 2, ALERT 3, VAULT !,
  MARINA >, STRIP >, ROOF >, DRAIN >, DROP >.

## Rules that must hold

- **Stashes are closed without the alarm:** no walk, jump or drop from outside reaches one, its way out included.
- **Shutters are `func_wall_toggle`**, not `func_door`: they must close on time.
- **The shutter damage fills exactly the six shutter frames** and lasts 0.4 s, so nobody is stuck in a closed shutter.
- **No place without a way back:** every basin has at least two stairs, and no gap beside a wall holds a player who falls into it.
- **No spawn in a stash or a shutter frame.**
- **Each shutter, chevron set, railing, palm and group of piles is its own entity:** they are far apart (the 48-leaf limit).
- **Facades, sea walls and pylons stand at least 16 units from a sky wall:** one piece of wall cannot show sky and a texture.
- **At most two switchable lights on a surface.** Only the vault doors have two.
- **Long views stay broken** by buildings, vehicles and signs. The one long view on purpose is the viaduct's north lane, looking west over the
  swamp (1600 units).
- **Stock files the map uses:** `ambience/siren.wav`, `ambience/wind2.wav`, `ambience/drips.wav`, `buttons/button3.wav`, `buttons/bell1.wav`,
  `doors/doormove2.wav`, `sprites/flare6.spr`, `sprites/glow01.spr`.

## Design decisions

- The alarm opens ways and never closes a street, so the map works with six players and plays differently from aphelion.
- The fight moves from district to district with the stashes. Waiting in the bank costs the first two stashes, and the vault's south door opens
  behind whoever guards the north one.
- Chevrons are the city's own emblem for the heat.
- Dusk is fixed: it gives warm walls and glowing neon at once, and baked light cannot change.
- The marina and the swamp are shallow ground, not swimmable water: no route depends on unproven engine behavior.
- The viaduct's long lane stays as a sniper spot; the shooter can be reached from the hotel roof and the south stairs.
- No egon. The RPG, the crossbow with the long jump and the gauss are each in a stash of their own.

## Geometry

Boxes are `x0 y0 z0 x1 y1 z1`, places `x y z` of the floor. These tables go once the layout code holds them.

### Rooms and outdoor spaces

| Name | Box | Kind | What is there |
| --- | --- | --- | --- |
| `strip_plaza` | `-1280 320 192 128 992 896` | sky | Neon Strip boulevard, Banco Sol frontage, `SOL CARRIER` van, `CAFE ORO` pavilion, bus shelter, newsstand, elevated catwalk, north/west skyline facades |
| `strip_marina_link` | `128 320 192 384 576 896` | sky | Short coastal avenue with overhead roof-gate balcony |
| `club_mares` | `144 592 192 368 976 384` | indoor | Neon beachfront lounge (`CLUB MARES`) with glowing bar and low DJ stage |
| `marina_bay` | `384 -128 0 1280 992 896` | sky | Palma Marina shallow basin, piers and quays, Fuel Kiosk + East Chevron Pylon, boat-hoist shed, speedboat `LA PERLA`, cargo barge, low seawalls |
| `marina_causeway_link` | `896 -320 192 1280 -128 896` | sky | East coastal road with customs gatehouse chicane |
| `causeway_south` | `-192 -992 192 1280 -320 896` | sky | Lower toll plaza with impound office, shelter, `VPD 01` cruiser, coral sedan, viaduct piers; elevated Sol Viaduct with center toll booth, South Chevron Pylon, getaway wreckage, skybridge spur |
| `mire_south` | `-1280 -992 0 -256 -320 896` | sky | Mire Edge south swamp basin, airboat, stilt boardwalks, `TITO BAIT - ICE` + West Chevron Pylon, `NIGHT MARKET` stall, highway billboard, viaduct landing |
| `mire_north` | `-1280 -320 0 -640 128 896` | sky | Mire Edge north swamp basin and stilt boardwalk |
| `bar_brisa` | `-1264 144 192 -656 304 368` | indoor | Pastel Art Deco corner cafe (`BAR BRISA`) with offset doors and counter |
| `banco_lobby` | `-624 -64 192 -16 304 448` | indoor | Banco Sol banking hall, teller counter, Heist Alarm button (`btn_heist`) at `(-320, 96, 240)` |
| `banco_vault` | `-448 -304 192 -96 -80 368` | indoor | Alert 3 stash: Gauss, ammo, HEV and health chargers, dual shutters (north and south), permanent floor chute into `storm_drain_main` |
| `coralia_lobby` | `0 -304 192 368 304 368` | indoor | Hotel Coralia marble lobby linking all four quadrants, interior staircase up to `coralia_roof` |
| `coralia_roof` | `0 -304 384 368 304 544` | sky | Hotel Coralia walled Art Deco rooftop courtyard, pavilion, glowing cyan pool, East Overlook drop, shuttered north/south express gates |
| `coralia_roof_sky` | `0 -304 544 368 304 896` | sky | Open dusk sky directly above Hotel Coralia's `z=544` courtyard parapet; the hotel walls change from texture to sky here |
| `boathouse_stash` | `464 -304 192 784 -144 352` | indoor | Alert 1 stash (`BOAT HOUSE`): RPG, rockets, armour, permanent north one-way drop into dry slip |
| `smuggler_shed` | `-624 -304 192 -464 -80 352` | indoor | Alert 2 stash: Long Jump, Crossbow, permanent floor drop chute into `storm_drain_main` |
| `storm_drain_main` | `-576 -304 0 -192 640 160` | indoor | Main culvert under Banco Sol, Smuggler Shed, and Strip Plaza; twin chute catch-ledges; stair up to Strip |
| `storm_drain_east` | `-192 64 0 368 192 160` | indoor | East culvert under Hotel Coralia out to Palma Marina basin |
| `sky_banco_roof` | `-624 64 480 -16 320 896` | sky | Unreachable recessed sky over Banco Sol roof; holds North Alert Chevron Pylon |
| `sky_bar_north` | `-1280 224 416 -640 320 896` | sky | Unreachable recessed sky giving Bar Brisa a 2-storey roofline from Strip |
| `sky_bar_south` | `-1280 128 416 -640 192 896` | sky | Unreachable recessed sky giving Bar Brisa a 2-storey roofline from Mire Edge |
| `sky_club_west` | `128 592 432 240 992 896` | sky | Unreachable recessed sky giving Club Mares a 2-storey roofline from Strip |
| `sky_club_east` | `272 592 432 384 992 896` | sky | Unreachable recessed sky giving Club Mares a 2-storey roofline from Marina |
| `sky_boathouse_n` | `384 -208 464 896 -128 896` | sky | Unreachable recessed sky giving Boathouse a coastal roofline from Marina |
| `sky_boathouse_s` | `384 -320 464 896 -240 896` | sky | Unreachable recessed sky giving Customs Wall a low roofline from Causeway |
| `sky_shed_roof` | `-640 -320 464 -256 -192 896` | sky | Unreachable recessed sky over Smuggler Shed & west vault roof |
| `sky_vault_s` | `-192 -320 464 -16 -192 896` | sky | Unreachable recessed sky over east vault roof |

### Openings

| Name | Box | Connects | State |
| --- | --- | --- | --- |
| `open_club_west` | `128 640 192 144 768 304` | `strip_plaza` ↔ `club_mares` | always open |
| `open_club_east` | `368 816 192 384 944 304` | `club_mares` ↔ `marina_bay` | always open |
| `open_bar_north` | `-1152 304 192 -1024 320 304` | `strip_plaza` ↔ `bar_brisa` | always open |
| `open_bar_south` | `-896 128 192 -768 144 304` | `bar_brisa` ↔ `mire_north` | always open |
| `open_banco_front` | `-384 304 192 -256 320 320` | `strip_plaza` ↔ `banco_lobby` | always open |
| `open_banco_west` | `-640 -32 192 -624 64 304` | `mire_north` ↔ `banco_lobby` | always open |
| `open_banco_coralia` | `-16 64 192 0 192 304` | `banco_lobby` ↔ `coralia_lobby` | always open |
| `open_coralia_north` | `144 304 192 272 320 304` | `strip_marina_link` ↔ `coralia_lobby` | always open |
| `open_coralia_east` | `368 -32 192 384 64 304` | `coralia_lobby` ↔ `marina_bay` | always open |
| `open_coralia_south` | `144 -320 192 272 -304 304` | `causeway_south` ↔ `coralia_lobby` | always open |
| `open_coralia_stairwell` | `16 -208 368 112 -16 384` | `coralia_lobby` ↔ `coralia_roof` | always open |
| `open_roof_gate` | `160 304 384 256 320 512` | `coralia_roof` ↔ `strip_marina_link` | `shutter_roof` |
| `open_express_gate` | `160 -320 384 256 -304 512` | `coralia_roof` ↔ `causeway_south` | `shutter_express` |
| `open_roof_east_overlook` | `368 112 384 384 208 512` | `coralia_roof` ↔ `marina_bay` | always open |
| `open_boathouse_shutter` | `528 -144 192 624 -128 304` | `marina_bay` ↔ `boathouse_stash` | `shutter_boathouse` |
| `open_boathouse_exit` | `688 -144 192 752 -128 304` | `boathouse_stash` ↔ `marina_bay` | always open |
| `open_shed_shutter` | `-640 -240 192 -624 -144 304` | `mire_north` ↔ `smuggler_shed` | `shutter_shed` |
| `open_shed_chute` | `-544 -288 160 -480 -224 192` | `smuggler_shed` ↔ `storm_drain_main` | always open |
| `open_vault_shutter` | `-336 -80 192 -240 -64 304` | `banco_lobby` ↔ `banco_vault` | `shutter_vault` |
| `open_vault_south` | `-176 -320 192 -112 -304 304` | `banco_vault` ↔ `causeway_south` | `shutter_vault` |
| `open_vault_chute` | `-320 -272 160 -256 -208 192` | `banco_vault` ↔ `storm_drain_main` | always open |
| `open_drain_north_stair` | `-448 448 160 -320 640 192` | `storm_drain_main` ↔ `strip_plaza` | always open |
| `open_drain_south` | `-448 -320 0 -320 -304 128` | `storm_drain_main` ↔ `mire_south` | always open |
| `open_drain_east` | `368 64 0 384 192 128` | `storm_drain_east` ↔ `marina_bay` | always open |
| `open_viaduct_west` | `-256 -640 384 -192 -512 512` | `causeway_south` ↔ `mire_south` | always open |
| `open_causeway_swamp` | `-256 -896 192 -192 -768 320` | `causeway_south` ↔ `mire_south` | always open |

### Solids

| Name | In | Box | Role |
| --- | --- | --- | --- |
| `strip_catwalk` | `strip_plaza` | `-384 320 368 128 416 384` | Elevated walkway across Banco Sol frontage; 176 headroom underneath |
| `catwalk_fin` | `strip_plaza` | `-160 368 384 -144 416 512` | Neon Art Deco marquee fin on north edge of `strip_catwalk`; breaks high catwalk sightline |
| `link_balcony` | `strip_marina_link` | `128 320 368 320 416 384` | Balcony flush with `strip_catwalk` and `open_roof_gate` |
| `link_sign_fin` | `strip_marina_link` | `128 320 384 144 368 512` | Staggered neon marquee fin on south edge of `link_balcony`; completes high catwalk chicane |
| `armored_van` | `strip_plaza` | `-912 672 192 -704 768 304` | Armored cash carrier (`SOL CARRIER`); blocks eye-height street rays |
| `cash_crates_strip` | `strip_plaza` | `-976 672 192 -912 736 240` | Spilled heist cash crates flush with `armored_van` |
| `cafe_oro_pavilion` | `strip_plaza` | `-960 416 192 -768 608 480` | Two-storey Art Deco espresso pavilion (`CAFE ORO`); breaks west Strip sightlines at both `z=192` and `z=384` |
| `strip_bus_shelter` | `strip_plaza` | `-128 416 192 0 592 368` | Glowing neon transit shelter (`VERAMAR` / `MARINA >`); breaks east Strip↔Marina sightline |
| `strip_newsstand` | `strip_plaza` | `-512 768 192 -384 896 352` | Pastel corner newsstand and payphone booth breaking north avenue rays |
| `strip_planter_w` | `strip_plaza` | `-1120 480 192 -1024 608 224` | Palm planter box (octagonal palm trunk rises above) |
| `strip_planter_n` | `strip_plaza` | `-224 784 192 -128 880 224` | Palm planter box near Club Mares |
| `strip_drain_guard_w` | `strip_plaza` | `-464 448 192 -448 640 224` | Concrete kerb along west edge of drain stairwell |
| `strip_drain_guard_e` | `strip_plaza` | `-320 448 192 -304 640 224` | Concrete kerb along east edge of drain stairwell |
| `skyline_strip_n1` | `strip_plaza` | `-1184 928 192 -800 976 544` | Decorative north beachfront hotel facade |
| `skyline_strip_n2` | `strip_plaza` | `-704 928 192 -352 976 672` | Decorative stepped Deco tower facade |
| `skyline_strip_n3` | `strip_plaza` | `-256 928 192 64 976 496` | Decorative coral boutique hotel facade |
| `skyline_strip_w1` | `strip_plaza` | `-1264 416 192 -1216 704 576` | Decorative west sunset hotel facade |
| `skyline_strip_w2` | `strip_plaza` | `-1264 768 192 -1216 912 480` | Decorative NW Art Deco corner tower |
| `pylon_chevron_n` | `sky_banco_roof` | `-256 80 480 -128 256 768` | North Alert Chevron Pylon crowning Banco Sol; holds recessed Alert 1–3 chevrons on north face |
| `club_bar` | `club_mares` | `224 720 192 288 848 232` | Neon bar counter splitting sightline between west and east doors |
| `club_stage` | `club_mares` | `288 592 192 352 672 208` | Low glowing DJ podium flush with south wall |
| `bar_counter` | `bar_brisa` | `-1024 192 192 -928 256 232` | Pastel cafe counter offsetting north and south doors |
| `banco_teller` | `banco_lobby` | `-448 112 192 -192 144 232` | Waist-high marble teller desk; alarm pedestal sits south at `(-320, 96)` |
| `coralia_roof_pavilion` | `coralia_roof` | `192 -80 384 304 80 512` | Central rooftop cabana cutting cross-roof sightlines |
| `coralia_pool_rim` | `coralia_roof` | `160 128 384 320 240 400` | Walkable glowing cyan Art Deco rooftop pool deck |
| `coralia_stair_rail` | `coralia_roof` | `112 -208 384 128 -16 416` | Parapet guarding east side of `open_coralia_stairwell` |
| `marina_quay_nw` | `marina_bay` | `384 320 0 640 992 192` | Concrete west promenade flush with `strip_marina_link` and `club_mares` |
| `marina_pier_w` | `marina_bay` | `384 -128 176 576 320 192` | Elevated west timber pier; open underneath for `open_drain_east` |
| `marina_pier_s` | `marina_bay` | `384 -128 0 624 0 192` | Solid south pier outside `open_boathouse_shutter` |
| `marina_boathouse_fin_w` | `marina_bay` | `624 -128 0 640 64 384` | Tall divider wall isolating `open_boathouse_exit` from south pier |
| `marina_boathouse_fin_e` | `marina_bay` | `784 -128 0 800 64 384` | Tall east fin wall isolating `open_boathouse_exit` from east quay |
| `marina_catch_dock` | `marina_bay` | `640 -128 0 784 -32 96` | Timber dry-slip catch platform under `open_boathouse_exit` |
| `marina_quay_center` | `marina_bay` | `768 320 0 1024 672 192` | Central marina pier island |
| `marina_kiosk` | `marina_bay` | `768 320 192 960 592 480` | Pastel harbormaster & fuel kiosk (`PALMA MARINA` / `SLIP 1`) blocking `y:320..576` rays from `strip_marina_link` and `link_balcony` |
| `pylon_chevron_e` | `marina_bay` | `800 400 480 928 528 736` | East Alert Chevron Pylon rising atop `marina_kiosk`; chevrons on west, south, and east faces |
| `marina_bridge_n` | `marina_bay` | `640 592 176 768 672 192` | Timber bridge linking west quay to central quay north of `marina_kiosk` |
| `marina_quay_e` | `marina_bay` | `896 -128 0 1280 320 192` | East marina quay flush with `marina_causeway_link` |
| `marina_hoist_shed` | `marina_bay` | `896 128 192 1072 240 368` | Boat-hoist shed on west half of `marina_quay_e`; north half of Marina–Causeway chicane |
| `marina_landing_ne` | `marina_bay` | `1024 320 0 1280 384 192` | Top landing deck for `stair_marina_north` |
| `marina_speedboat` | `marina_bay` | `640 160 0 768 288 48` | Half-unloaded smuggling boat (`LA PERLA`, prism bow); walkable deck at `z=48` |
| `marina_crates_basin` | `marina_bay` | `800 160 0 848 224 48` | Contraband cargo crates beside `LA PERLA` |
| `marina_barge` | `marina_bay` | `928 688 0 1088 784 64` | Low timber cargo barge in NE shallow basin |
| `marina_seawall_e` | `marina_bay` | `1248 -128 0 1264 976 240` | Low east seawall parapet |
| `marina_seawall_n` | `marina_bay` | `384 960 0 1248 976 240` | Low north bay seawall parapet |
| `link_seawall_e` | `marina_causeway_link` | `1248 -320 192 1264 -128 240` | Continuation of low east seawall parapet |
| `customs_gatehouse` | `marina_causeway_link` | `1040 -256 192 1248 -192 368` | Customs checkpoint flush with `link_seawall_e`; completes Marina–Causeway chicane |
| `viaduct_deck` | `causeway_south` | `-192 -672 368 896 -480 384` | Elevated Sol Viaduct roadway; 176 headroom underneath |
| `viaduct_skybridge` | `causeway_south` | `128 -480 368 288 -320 384` | Spur linking `viaduct_deck` to `open_express_gate` |
| `toll_booth_center` | `causeway_south` | `480 -608 384 544 -544 496` | Center toll island (`TOLL 01` / `TOLL 02`) flanked by two 64-wide lanes |
| `toll_gantry` | `causeway_south` | `480 -672 496 544 -480 544` | Overhead sign beam |
| `pylon_chevron_s` | `causeway_south` | `480 -640 544 544 -512 768` | South Alert Chevron Pylon rising atop `toll_gantry`; chevrons on west and east faces |
| `viaduct_truck` | `causeway_south` | `192 -672 384 320 -592 480` | Jackknifed getaway truck blocking south viaduct lane sightline |
| `viaduct_van_e` | `causeway_south` | `608 -560 384 736 -480 480` | Abandoned pastel van blocking north viaduct lane east of toll booth |
| `viaduct_pier_w` | `causeway_south` | `0 -608 192 64 -544 368` | West concrete highway support pier |
| `viaduct_pier_c` | `causeway_south` | `480 -608 192 544 -544 368` | Center concrete highway support pier |
| `viaduct_pier_e` | `causeway_south` | `784 -608 192 848 -544 368` | East concrete highway support pier |
| `causeway_impound_office` | `causeway_south` | `64 -976 192 224 -736 352` | Veramar Impound office (`IMPOUND 01`) cutting east rays from `open_causeway_swamp` |
| `causeway_impound_shelter` | `causeway_south` | `640 -976 192 832 -768 352` | Corrugated impound bay breaking lower east road |
| `patrol_cruiser_se` | `causeway_south` | `928 -864 192 1088 -768 272` | Parked white-and-teal Veramar cruiser (`VPD 01`) |
| `impound_sedan` | `causeway_south` | `160 -624 192 320 -544 256` | Pastel coral getaway sedan under the viaduct |
| `causeway_rail_sw` | `causeway_south` | `-192 -976 192 64 -960 240` | Low south highway guardrail |
| `causeway_rail_se` | `causeway_south` | `832 -976 192 1248 -960 240` | Low SE highway guardrail |
| `causeway_rail_e` | `causeway_south` | `1248 -976 192 1264 -320 240` | Low east seawall guardrail |
| `mire_boardwalk_n` | `mire_north` | `-1024 -320 176 -640 128 192` | Elevated north stilt boardwalk; open underneath |
| `mire_spur_nw` | `mire_north` | `-1264 0 176 -1024 128 192` | Top landing deck for `stair_mire_north` |
| `mire_dock_crates` | `mire_north` | `-976 -160 0 -912 -96 48` | Smuggler crates beneath `mire_boardwalk_n` |
| `skyline_mire_w2` | `mire_north` | `-1264 -160 0 -1232 -32 304` | Decorative swamp cypress silhouette |
| `mire_boardwalk_w` | `mire_south` | `-1024 -992 176 -640 -320 192` | Elevated west spine boardwalk |
| `mire_spur_sw` | `mire_south` | `-1264 -992 0 -1024 -896 192` | Top landing deck for `stair_mire_west` |
| `mire_boardwalk_s` | `mire_south` | `-640 -896 176 -256 -736 192` | Elevated south cross-boardwalk linking to `open_causeway_swamp` |
| `mire_viaduct_landing` | `mire_south` | `-384 -672 368 -256 -480 384` | Elevated deck outside `open_viaduct_west` |
| `mire_highway_billboard` | `mire_south` | `-1024 -672 192 -992 -496 512` | Neon highway billboard (`VERAMAR` / `MIRE EDGE`) on west edge of `mire_boardwalk_w`; caps westbound viaduct sightline |
| `tito_bait_shack` | `mire_south` | `-1248 -512 0 -1088 -320 320` | Corrugated tin swamp landmark (`TITO BAIT - ICE`) |
| `pylon_chevron_w` | `mire_south` | `-1232 -480 320 -1104 -352 576` | West Alert Chevron Pylon rising atop `tito_bait_shack`; chevrons on east and north faces |
| `mire_market_stall` | `mire_south` | `-960 -896 192 -832 -768 336` | Neon illicit night-market stall (`NIGHT MARKET`) breaking Mire↔Causeway sightlines |
| `mire_airboat` | `mire_south` | `-832 -480 0 -704 -384 48` | Flat-bottomed prism swamp airboat in shallow basin |
| `mire_barrel_stack` | `mire_south` | `-512 -704 0 -448 -640 64` | Oil drum cover stack in east swamp basin |
| `skyline_mire_w1` | `mire_south` | `-1264 -864 0 -1232 -736 320` | Decorative south swamp cypress silhouette |
| `vault_chute_catch` | `storm_drain_main` | `-336 -304 0 -240 -192 64` | Concrete catch ledge flush with south wall under `open_vault_chute` |
| `shed_chute_catch` | `storm_drain_main` | `-576 -304 0 -464 -208 64` | Concrete catch ledge flush with west and south walls under `open_shed_chute` |
| `drain_pillar_n` | `storm_drain_main` | `-416 256 0 -352 320 160` | Culvert support column breaking north drain sightline |
| `drain_pillar_e` | `storm_drain_east` | `64 112 0 96 144 160` | Culvert support column |

### Stairs

Every stair has 16 steps, 12 up and 16 forward each.

| Name | Foot | Direction | Width | Top z |
| --- | --- | --- | --- | --- |
| `stair_drain_strip` | `-384 384 0` | `+Y` | 128 | 192 |
| `stair_strip_balcony` | `-640 368 192` | `+X` | 96 | 384 |
| `stair_coralia_roof` | `64 48 192` | `-Y` | 96 | 384 |
| `stair_marina_north` | `1088 640 0` | `-Y` | 128 | 192 |
| `stair_marina_west` | `896 864 0` | `-X` | 96 | 192 |
| `stair_viaduct_east` | `1152 -576 192` | `-X` | 192 | 384 |
| `stair_viaduct_south` | `352 -928 192` | `+Y` | 128 | 384 |
| `stair_mire_viaduct` | `-640 -576 192` | `+X` | 128 | 384 |
| `stair_mire_west` | `-1120 -640 0` | `-Y` | 128 | 192 |
| `stair_mire_north` | `-1120 -256 0` | `+Y` | 128 | 192 |
| `stair_mire_drain` | `-384 -944 0` | `-X` | 96 | 192 |

### Spawns

Facing is the yaw in degrees: 0 east, 90 north.

| # | Floor | Facing | Area |
| --- | --- | --- | --- |
| 1 | `-1088 768 192` | 0 (E) | `strip_plaza` (NW plaza) |
| 2 | `-768 864 192` | 270 (S) | `strip_plaza` (north boulevard) |
| 3 | `-32 752 192` | 225 (SW) | `strip_plaza` (outside Club Mares) |
| 4 | `192 896 192` | 270 (S) | `club_mares` (north lounge) |
| 5 | `512 832 192` | 270 (S) | `marina_bay` (`marina_quay_nw` north) |
| 6 | `512 448 192` | 0 (E) | `marina_bay` (`marina_quay_nw` south) |
| 7 | `1152 128 192` | 180 (W) | `marina_bay` (`marina_quay_e`) |
| 8 | `960 -224 192` | 270 (S) | `marina_causeway_link` (west lane past customs) |
| 9 | `928 -912 192` | 180 (W) | `causeway_south` (SE road south of cruiser) |
| 10 | `-64 -832 192` | 90 (N) | `causeway_south` (SW toll plaza) |
| 11 | `624 -640 384` | 180 (W) | `causeway_south` (`viaduct_deck` east) |
| 12 | `-736 -832 192` | 0 (E) | `mire_south` (`mire_boardwalk_w` south) |
| 13 | `-832 -384 192` | 90 (N) | `mire_south` (`mire_boardwalk_w` north) |
| 14 | `-1088 224 192` | 0 (E) | `bar_brisa` (west seating) |
| 15 | `-512 192 192` | 0 (E) | `banco_lobby` (west hall) |
| 16 | `256 0 192` | 180 (W) | `coralia_lobby` (east hall) |

### Weapons and items

| Class | Floor | Area |
| --- | --- | --- |
| `weapon_rpg` | `624 -224 192` | `boathouse_stash` (Alert 1) |
| `ammo_rpgclip` | `544 -224 192` | `boathouse_stash` (Alert 1) |
| `item_battery` | `704 -224 192` | `boathouse_stash` (Alert 1) |
| `item_longjump` | `-544 -128 192` | `smuggler_shed` (Alert 2) |
| `weapon_crossbow` | `-576 -176 192` | `smuggler_shed` (Alert 2) |
| `ammo_crossbow` | `-496 -144 192` | `smuggler_shed` (Alert 2) |
| `weapon_gauss` | `-288 -144 192` | `banco_vault` (Alert 3) |
| `ammo_gaussclip` | `-208 -144 192` | `banco_vault` (Alert 3) |
| `func_recharge` | `-112 -144 192` | `banco_vault` (mounted on east wall `x=-96`) |
| `func_healthcharger` | `-432 -224 192` | `banco_vault` (mounted on west wall `x=-448`) |
| `weapon_shotgun` | `-1024 672 192` | `strip_plaza` |
| `ammo_buckshot` | `-1024 736 192` | `strip_plaza` |
| `weapon_9mmAR` | `-640 800 192` | `strip_plaza` |
| `ammo_9mmAR` | `-576 800 192` | `strip_plaza` |
| `ammo_357` | `-1120 864 192` | `strip_plaza` |
| `weapon_handgrenade` | `-224 368 384` | `strip_plaza` (`strip_catwalk`) |
| `item_healthkit` | `-864 368 192` | `strip_plaza` |
| `item_battery` | `-224 544 192` | `strip_plaza` |
| `weapon_9mmAR` | `224 656 192` | `club_mares` |
| `ammo_9mmAR` | `192 656 192` | `club_mares` |
| `ammo_ARgrenades` | `192 768 192` | `club_mares` |
| `item_healthkit` | `-832 224 192` | `bar_brisa` |
| `item_battery` | `-720 224 192` | `bar_brisa` |
| `ammo_buckshot` | `-128 224 192` | `banco_lobby` |
| `item_healthkit` | `-544 48 192` | `banco_lobby` |
| `weapon_tripmine` | `192 -192 192` | `coralia_lobby` |
| `item_battery` | `288 192 192` | `coralia_lobby` |
| `weapon_357` | `80 176 384` | `coralia_roof` |
| `ammo_357` | `80 240 384` | `coralia_roof` |
| `item_battery` | `224 -192 384` | `coralia_roof` |
| `item_healthkit` | `320 -192 384` | `coralia_roof` |
| `weapon_handgrenade` | `1088 -64 192` | `marina_bay` (`marina_quay_e`) |
| `item_battery` | `1152 256 192` | `marina_bay` (`marina_quay_e`) |
| `item_healthkit` | `992 624 192` | `marina_bay` (`marina_quay_center`) |
| `ammo_9mmAR` | `480 640 192` | `marina_bay` (`marina_quay_nw`) |
| `ammo_gaussclip` | `704 224 48` | `marina_bay` (`marina_speedboat` deck) |
| `weapon_shotgun` | `832 96 0` | `marina_bay` (shallow basin) |
| `ammo_buckshot` | `832 32 0` | `marina_bay` (shallow basin) |
| `item_battery` | `992 896 0` | `marina_bay` (shallow basin) |
| `item_healthkit` | `1152 768 0` | `marina_bay` (shallow basin) |
| `weapon_shotgun` | `848 -624 384` | `causeway_south` (`viaduct_deck`) |
| `ammo_buckshot` | `784 -624 384` | `causeway_south` (`viaduct_deck`) |
| `ammo_rpgclip` | `128 -576 384` | `causeway_south` (`viaduct_deck`) |
| `item_battery` | `384 -544 384` | `causeway_south` (`viaduct_deck`) |
| `weapon_357` | `480 -832 192` | `causeway_south` (lower toll plaza) |
| `ammo_357` | `544 -832 192` | `causeway_south` (lower toll plaza) |
| `weapon_9mmAR` | `48 -416 192` | `causeway_south` (lower north plaza) |
| `ammo_9mmAR` | `-16 -416 192` | `causeway_south` (lower north plaza) |
| `item_healthkit` | `992 -416 192` | `causeway_south` (east approach) |
| `item_battery` | `1184 -832 192` | `causeway_south` (SE corner) |
| `weapon_9mmAR` | `-832 -160 192` | `mire_north` (`mire_boardwalk_n`) |
| `ammo_9mmAR` | `-768 -160 192` | `mire_north` (`mire_boardwalk_n`) |
| `weapon_hornetgun` | `-512 -832 192` | `mire_south` (`mire_boardwalk_s`) |
| `item_battery` | `-832 -640 192` | `mire_south` (`mire_boardwalk_w`) |
| `weapon_shotgun` | `-768 -560 0` | `mire_south` (swamp basin) |
| `ammo_buckshot` | `-704 -560 0` | `mire_south` (swamp basin) |
| `item_healthkit` | `-384 -448 0` | `mire_south` (swamp basin) |
| `item_battery` | `-960 0 0` | `mire_north` (swamp basin) |
| `weapon_satchel` | `-384 128 0` | `storm_drain_main` |
| `item_healthkit` | `-496 320 0` | `storm_drain_main` |
| `item_battery` | `-32 128 0` | `storm_drain_east` |
| `ammo_crossbow` | `224 128 0` | `storm_drain_east` |
