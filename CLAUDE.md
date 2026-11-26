# Aliens versus Predator Classic: web port

A C/C++ source port of AvP Gold (based on the icculus Linux port). Emscripten compiles it to WebAssembly so it runs in the browser. Multiplayer goes over a WebSocket relay.

## Layout

- `src/`: engine (`main2.c` is the main loop used by the web build; `main.c` is native only)
- `src/avp/`: gameplay. NPC behaviours are `bh_*.c`, the game loop is `game.c`, strategy blocks are `stratdef.c`.
- `src/avp/win95/pldnet.c`: multiplayer game logic, including messages, scoring, spawning and AI sync
- `src/avp/win95/pldghost.c`: "ghosts", the local copies of objects owned by another machine
- `src/avp/win95/frontend/`: menus (`avp_menus.c`), level tables (`avp_envinfo.c`) and the multiplayer level lists (`avp_mp_config.cpp`)
- `src/net_websocket.c` with `web-multiplayer/client.js`: the browser WebSocket transport that replaces DirectPlay
- `web-multiplayer/`: the build script, relay, static server and tests. `WEB_MULTIPLAYER.md` documents them.
- `web-multiplayer/{avp_rifs,avp_huds,fastfile,Text,...}`: the user's own game data. It isn't tracked in git, so never commit it.

## Build and run (Linux)

```sh
# Emscripten from pacman: /usr/lib/emscripten
python3 web-multiplayer/build-game.py --emcc /usr/lib/emscripten/emcc.py web-multiplayer   # -> build-web/
./build-web.sh [--test] [--serve]                                # wraps the build (and tests / server)
node web-multiplayer/serve.js [address]                          # game + relay on :8788 (also runs under bun)
```

- `serve.js` serves the game and the relay (WebSocket at `/avp`) on one port. The page connects to `/avp` on its own host and port.
- For LAN play, run `serve.js 0.0.0.0` (or the LAN IP). `relay.js` still runs standalone (:8080) for a separate relay; `serve.js` reuses it via `relay.attach(server)`.
- Tests: `npm --prefix web-multiplayer test` (relay) and `python3 web-multiplayer/test-engine.py` (session).
- Headless testing works with playwright-core and Chromium (`--use-angle=swiftshader`). Skirmish mode runs the co-op network code offline, so it's the quickest way to test co-op changes.

## Multiplayer architecture notes

- In co-op (`NGT_Coop`) the host is the AI server (`AvP.NetworkAIServer`). Only the host simulates AI. Other machines show it as ghosts.
- Only **aliens** (including predalien and praetorian) are networked. Network games remove marine, predator, xenoborg, queen, facehugger and sentry-gun NPCs in their init functions (`RemoveBehaviourStrategy` when `AvP.Network != I_No_Network`).
- Network games give each placed alien a new SB name (`AssignNewSBName`), because the name doubles as its network GUID.
- Switches with trigger volumes (`bh_binsw.c`) already react to player ghosts as well as the local player.

## Changes: singleplayer campaign co-op

- **Campaign levels in co-op.** `CooperativeEpisodes[]` now appends the Marine (11), Predator (11) and Alien (10) campaigns after the 13 standard co-op maps. Related changes:
  - `MAX_NO_OF_STANDARD_COOPERATIVE_EPISODES` is 13.
  - `MAX_NO_OF_COOPERATIVE_EPISODES` is the total.
  - Menu names are built as `"<Species>: <level name>"`.
  - Custom levels still come after all of these.
- **Dormant ("cocoon") aliens wake again.** The network rename broke switch and trigger targets that address aliens by their level-file name. Fixes:
  - `STRATEGYBLOCK` has a new `SBToolName` field, cleared in `CreateActiveStrategyBlock`.
  - The alien keeps its original name there before the rename.
  - In network games, `FindSBWithName` also matches `SBToolName`.
- **Spawning without multiplayer start points.** `PlaceNetPlayerWithoutStartPositions` in `pldnet.c`:
  - At the start of a game, players spawn at the level's singleplayer start (`PlayerStartLocation`/`PlayerStartMat`).
  - On respawn, a player appears at a living teammate's last known position.
- **Level completion in network games** (`game.c`):
  - The host ends the round with `TransmitEndOfGameNetMsg` and shows "LEVEL COMPLETE".
  - Other machines clear `AvP.LevelCompleted` and wait for the host, instead of freezing on the stats screen.
- **Build script fixes for Emscripten newer than Unity's copy.** `build-game.py` now:
  - adds `-I<sdk>/system/include/AL` (the code includes `"al.h"`);
  - defines `-DEMSCRIPTEN=1` (the code checks `#if EMSCRIPTEN`).

## Known limitations / TODO

- Non-alien NPCs don't exist in network games. As a result:
  - Hangar (the queen fight) can't be completed.
  - Predator levels lose their human enemies.
  - Alien levels are mostly empty. Co-op doesn't allow playing as an Alien.
  - Fixing this needs ghost sync for each of those NPC types: model, animation, death and weapon effects.
- There's no automatic move to the next campaign level. The host has to host it manually.
- Players share the singleplayer start point, and a teammate-position respawn can put someone in an awkward spot.
