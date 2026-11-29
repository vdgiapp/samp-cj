# SAMP CJ
[![GitHub release](https://img.shields.io/github/v/release/vdgiapp/samp-cj)](https://github.com/vdgiapp/samp-cj/releases)
[![](https://img.shields.io/github/release-date/vdgiapp/samp-cj.svg)](https://github.com/vdgiapp/samp-cj/releases)

Server-authoritative CJ appearance and body synchronization for SA-MP and open.mp.

<div align="center">
    <a href="https://youtu.be/WrRpOallYYs">
      <img src="https://markdown-videos-api.jorgenkh.no/youtube/WrRpOallYYs" alt="samp-cj test" title="samp-cj test" width="640" height="360"/>
    </a>
    <img width="640" height="360" alt="d0920cf5-b5d4-47ec-b3b4-ef611766f84e" src="https://github.com/user-attachments/assets/cccfc235-7fa0-4833-a085-ada786834325" />
    <img width="640" height="360" alt="bbceefd1-38eb-49bb-812b-05321a8d642f" src="https://github.com/user-attachments/assets/a4f8830d-0369-411c-9537-82b8f2748c20" />
</div>

## What this project does

GTA San Andreas supports a modular CJ model: clothes, accessories, tattoos, fat, and muscle can be combined instead of selecting a single fixed skin. Standard SA-MP/open.mp synchronization only sends a player skin ID, so setting skin `0` does not communicate those CJ-specific details to other players.

`samp-cj` adds that missing synchronization layer. A server script chooses the authoritative CJ outfit/body through Pawn natives. The server plugin/component stores and validates that state, then sends versioned updates to clients. The client ASI rebuilds each streamed CJ ped using the received state, so different players can use different CJ appearances at the same time.

This project does **not** replace the normal player/skin system. It only provides extra appearance data for players rendered as CJ model `0`. Non-CJ skins continue to be handled normally by SA-MP/open.mp.

## Responsibilities and trust model

### Server plugin/component

- Exposes Pawn natives and callbacks.
- Validates player IDs, component slots, GTA texture/model names, and body values.
- Owns the authoritative state and revision for every player.
- Creates full snapshots and incremental deltas.
- Synchronizes existing state to late joiners.
- Broadcasts changes using reliable ordered RPCs.
- Never reads or writes GTA client memory.

### Client ASI

- Detects a supported `samp.dll` build and registers receive-only RPC handlers.
- Validates protocol data and rejects stale revisions.
- Caches state even when the corresponding ped is not streamed.
- Resolves local and remote CJ peds when they become available.
- Builds an isolated RenderWare clothes/body clump for each ped.
- Reapplies state after ped recreation or stream-in.
- Never decides which texture/model is allowed by the server.
- Never sends clothing state, change requests, or revisions to the server.

### Pawn gamemode/filterscript

The game mode decides *when* and *why* a player's CJ appearance changes. Examples include clothing stores, saved character data, admin tools, factions, or character creation. `samp-cj` transports and renders the resulting authoritative state; it does not implement gameplay rules or persistence.

## Typical usage

```pawn
#include <samp-cj>

public OnPlayerSpawn(playerid)
{
    SetPlayerSkin(playerid, 0);

    CJ_SetComponent(playerid, CJ_COMPONENT_TORSO, "bbjersey", "sleevt");
    CJ_SetComponent(playerid, CJ_COMPONENT_LEGS, "tracktrblue", "tracktr");
    CJ_SetBody(playerid, 0.0, 1000.0);
    return 1;
}

public OnCJAppearanceChanged(playerid, E_CJ_COMPONENT_SLOT:slot)
{
    printf("CJ slot %d changed for player %d", _:slot, playerid);
    return 1;
}

public OnCJBodyChanged(playerid, Float:fat, Float:muscle)
{
    printf("CJ body changed for player %d: fat %.1f muscle %.1f", playerid, fat, muscle);
    return 1;
}
```

You can find textures, models, and other components for CJ [in this wiki](https://wiki.multitheftauto.com/wiki/CJ_Clothes).

All connected viewers need the client ASI to render the extra CJ state. A player without the ASI can still connect, but will only see the ordinary skin `0` representation because v1.0.1 does not implement a mandatory-client handshake.

## Features

- 18 synchronized appearance slots: torso, head, legs, shoes, nine tattoo layers, necklace, watch, glasses, hat, and extra.
- Float fat and muscle values from `0.0` to `1000.0`.
- Monotonic per-player revisions with validated snapshots and deltas.
- Late-join synchronization for every existing authoritative player state.
- Deferred application when a ped streams in or is recreated.
- Per-ped RenderWare clumps, allowing several CJ players to have different appearances simultaneously.
- Compatibility with SAMP Addon through isolated per-ped visual models.
- Native server adapters for official legacy SA-MP and open.mp.
- Pawn natives, callbacks, lifecycle integration, and a detailed test filterscript.

## Architecture

```text
Pawn gamemode / filterscript
        |
        | validated native mutation
        v
Authoritative server state + revision
        |
        | snapshot / delta RPC (reliable ordered)
        v
Receive-only client state cache
        |
        | ped stream/recreate detection
        v
GTA SA per-ped CJ clump
```

Only successful state changes increment the revision. Invalid or unchanged mutations return `0` and do not broadcast. The client rejects invalid and stale state.

## How synchronization works

1. A Pawn script calls a `CJ_*` mutation native.
2. The server validates the input and compares it with the current state.
3. If the state changed, the server increments its revision and broadcasts a delta.
4. A full snapshot is also available as a recovery/baseline mechanism.
5. The client accepts strictly newer deltas; equal-revision snapshots are accepted as lifecycle refreshes, while older data is rejected.
6. If the player's CJ ped is streamed, the client builds and attaches the visual model immediately; otherwise it waits until stream-in.
7. When a new player joins, the server sends the authoritative states of players who were already connected.

Appearance is stored independently from the live GTA ped. Respawn, stream-out, or ped recreation therefore does not erase the authoritative server state.

## What developers must provide

- A server-side rule for which connected players use CJ skin `0`.
- Valid GTA SA clothing texture/model names.
- Persistence if outfits must survive a server restart or reconnect; this project keeps runtime state only.
- Distribution/installation of `samp-cj.asi` to clients that should see synchronized CJ visuals.
- Avoidance of RPC ID `200`/`201` conflicts with other custom extensions.

The project intentionally does not scan client files, enforce installation, download clothing assets, or add custom models. It synchronizes names already present in the standard GTA SA CJ clothing system.

## Compatibility

### Client

- Windows x86 only.
- GTA San Andreas 1.0 US.
- An ASI loader is required.
- Exact supported multiplayer clients:
  - SA-MP 0.3.7-R1
  - SA-MP 0.3.7-R3-1
  - SA-MP 0.3.7-R5
  - SA-MP 0.3.DL-1

Unknown or modified `samp.dll` builds are not initialized because memory offsets are version-specific.

### Server

| Target | Release output |
|---|---|
| Legacy SA-MP Windows x86 | `samp-cj-legacy.dll` |
| Legacy SA-MP Linux x86 | `samp-cj-legacy.so` |
| open.mp Windows x86/x64 | `samp-cj-omp.dll` |
| open.mp Linux x86/x64 | `samp-cj-omp.so` |

Legacy x64 presets remain available for compatibility experiments, but official legacy SA-MP and its RakServer ABI are 32-bit. Do not load `samp-cj-legacy` through open.mp `pawn.legacy_plugins`; open.mp must use the native `samp-cj-omp` component.

RPC IDs `200` and `201` are project-specific and must not collide with another installed extension.

## Dependencies

- CMake 3.21+
- C++17 compiler
- Ninja
- MinGW-w64 for Windows legacy builds
- MSVC for Windows open.mp builds
- GCC/G++ for Linux builds
- Linux multilib packages for x86 builds
- Plugin-SDK for the client
- open.mp SDK for open.mp components
- Visual Studio Build Tools 2026 / toolset v145 for the supplied Windows presets and client project

Paths are not embedded. Supply `OMP_SDK`, `PLUGIN_SDK_DIR`, and optionally `GTA_SA_DIR` at build time.

## Build server adapters

List available presets:

```sh
cmake --list-presets
cmake --list-presets=build
```

Legacy Windows x86 from a shell with matching MinGW and Ninja on `PATH`:

```sh
cmake --preset windows-x86-legacy
cmake --build --preset windows-x86-legacy
```

open.mp Windows x86:

```sh
cmake --preset windows-x86-omp -DOMP_SDK=X:/path/to/open.mp-sdk
cmake --build --preset windows-x86-omp
```

open.mp Windows x64:

```sh
cmake --preset windows-x64-omp -DOMP_SDK=X:/path/to/open.mp-sdk
cmake --build --preset windows-x64-omp
```

Linux examples:

```sh
cmake --preset linux-x86-legacy
cmake --build --preset linux-x86-legacy

cmake --preset linux-x64-omp -DOMP_SDK=/path/to/open.mp-sdk
cmake --build --preset linux-x64-omp
```

Server artifacts are written under:

```text
build/artifacts/legacy/<platform>-<arch>/
build/artifacts/omp/<platform>-<arch>/
```

Visual Studio generators add a `Release/` directory.

## Build client ASI

Open `client/asi/samp-cj.slnx`, or build directly:

```powershell
msbuild client/asi/samp-cj.vcxproj /m /t:Rebuild `
  /p:Configuration="Release GTA-SA" /p:Platform=Win32 `
  /p:PLUGIN_SDK_DIR="X:\path\to\plugin-sdk" `
  /p:GTA_SA_DIR="X:\path\to\gta-sa"
```

Output:

```text
client/asi/bin/GTA-SA/Release/samp-cj.asi
```

## Install

### Client

Copy `samp-cj.asi` into the GTA SA directory or its ASI loader's `scripts` directory. Every client that must render synchronized CJ state needs this ASI.

### open.mp

Copy the matching `samp-cj-omp.dll` or `samp-cj-omp.so` into the server `components` directory. Do not also load the legacy plugin.

### Official legacy SA-MP

Copy the matching x86 `samp-cj-legacy.dll` or `samp-cj-legacy.so` into `plugins`, then add `samp-cj-legacy` to the legacy plugin list.

### Pawn

Copy `server/samp-cj.inc` into the Pawn compiler include directory and add:

```pawn
#include <samp-cj>
```

The include chains `OnPlayerConnect`, `OnPlayerSpawn`, and `OnPlayerDisconnect` to internal lifecycle natives. Spawn refreshes authoritative snapshots after SA-MP/open.mp has recreated visual peds.

## Pawn API

Mutation natives return `1` only when authoritative state actually changes. Invalid players, slots, names, body values, or unchanged values return `0`. Calling several mutation natives creates several revisions and broadcasts; applications that restore saved data should apply only the fields they need or expect one update per successful call.

```pawn
CJ_SetComponent(playerid, slot, texture[], model[])
CJ_ClearComponent(playerid, slot)
CJ_GetComponent(playerid, slot, texture[], textureSize, model[], modelSize)
CJ_IsComponentEquipped(playerid, slot)
CJ_ResetAppearance(playerid)

CJ_SetBody(playerid, Float:fat, Float:muscle)
CJ_SetFat(playerid, Float:fat)
CJ_SetMuscle(playerid, Float:muscle)
CJ_GetBody(playerid, &Float:fat, &Float:muscle)
CJ_ResetBody(playerid)

CJ_ResetCharacter(playerid)
CJ_GetRevision(playerid)
CJ_RefreshPlayer(playerid)
```

Texture/model names accept printable non-whitespace ASCII and have a maximum serialized length of 64 bytes. Body values must be finite and within `0.0..1000.0`; values are rejected rather than clamped. `CJ_GetRevision` returns `-1` for an unknown player. `CJ_RefreshPlayer` broadcasts that player's full authoritative snapshot.

Default CJ appearance:

| Slot | Texture | Model |
|---|---|---|
| Torso | `vest` | `vest` |
| Head | `player_face` | `head` |
| Legs | `jeansdenim` | `jeans` |
| Shoes | `sneakerbincblk` | `sneaker` |

`CJ_ResetAppearance` restores this outfit. `CJ_ResetCharacter` restores it and resets fat/muscle to zero.

Callbacks:

```pawn
forward OnCJAppearanceChanged(playerid, E_CJ_COMPONENT_SLOT:slot);
forward OnCJBodyChanged(playerid, Float:fat, Float:muscle);
forward OnCJCharacterReset(playerid);
```

## Test filterscript

`server/test.pwn` is a development filterscript, not required in production. Compile it with `server` and the open.mp include directory in the include path. Load it as `filterscripts/samp-cj-test`, then use `/cjhelp` for individual commands covering every component, fat, muscle, reset, clear, dump, and refresh.

## Tests

```sh
cmake -S . -B build-tests -G Ninja \
  -DSAMP_CJ_BUILD_LEGACY=OFF \
  -DSAMP_CJ_BUILD_OMP=OFF \
  -DSAMP_CJ_BUILD_TESTS=ON
cmake --build build-tests
ctest --test-dir build-tests --output-on-failure
```

The suite covers serialization, deltas, revisions, server state management/synchronization, client state management, and ped application behavior.

## Operational notes and limitations

- The feature is visible only on CJ model `0`; scripts remain responsible for calling `SetPlayerSkin(playerid, 0)` when appropriate.
- Clients without the ASI are not kicked and see normal skin `0` only.
- The server does not persist state to a database or file. Load saved state from the game mode after connect.
- Client compatibility is intentionally restricted to exact known `samp.dll` builds because the ASI resolves internal pools and peds through version-specific offsets.
- The client uses standard GTA SA clothing assets. A texture/model name that does not exist in the installed game data cannot be rendered correctly.
- Body/model rebuilding is more expensive than ordinary skin switching. Avoid changing many components every frame.
- Legacy SA-MP uses an internal RakServer ABI and is released only for x86. Its v1.0.1 lifecycle refresh is broadcast-only because targeted RakServer delivery is not ABI-safe across supported legacy builds. open.mp should use the native component.
- v1.0.1 has no capability handshake, automatic client updater, custom asset downloader, mobile client, or SampSharp wrapper.

## Troubleshooting

### Natives work, but appearance does not change

- Confirm the player's server skin is `0`.
- Confirm the viewer installed the Release `samp-cj.asi` and that an ASI loader loads it.
- Confirm the viewer uses one of the supported `samp.dll` builds.
- Confirm client and server come from the same release/protocol version.
- Verify texture and model names against GTA SA clothing data.

### New players do not see an older state

Use matching v1.0.1 client/server builds and ensure player lifecycle hooks from `samp-cj.inc` are not bypassed. The include must be compiled into the script that owns `OnPlayerConnect`, `OnPlayerSpawn`, and `OnPlayerDisconnect`.

### open.mp crashes while loading the Windows component

Build Windows open.mp components with MSVC, not MinGW. The open.mp component API crosses a C++ ABI boundary.

### Legacy plugin fails under open.mp

Do not load the legacy binary through `pawn.legacy_plugins`. Copy and use the native `samp-cj-omp` component instead.

## v1.0.1 release contents

Recommended manual release package:

```text
README.md
LICENSE
server/samp-cj.inc
server/test.pwn
client/samp-cj.asi
server/<platform>/samp-cj-omp.{dll,so}
server/<platform>/samp-cj-legacy.{dll,so}
```

Do not ship legacy x64 builds as officially supported artifacts.

## v1.0.1 release notes

### Summary

Maintenance release fixing legacy SA-MP transport and visual lifecycle synchronization discovered after v1.0.0.

### Fixes

- Delays legacy RakServer resolution until the server initializes it.
- Uses the verified reliable-ordered legacy RPC value.
- Removes ABI-unsafe targeted legacy RPC delivery that could crash on player connect.
- Uses safe broadcast snapshots for legacy late-join/spawn refreshes.
- Refreshes authoritative visuals after spawn and forces client reapplication even when the revision is unchanged.
- Detects clothes/body descriptors overwritten by SA-MP and rebuilds the per-ped visual state.
- Prevents mutation natives from creating state for unknown players.
- Removes unused legacy ABI/state code and local Visual Studio user settings.

### Compatibility

The wire protocol remains version 3. Client and server v1.0.1 should be deployed together. Legacy server binaries from v1.0.0 must be replaced.

## License

MIT. See `LICENSE`.
