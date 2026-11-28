# samp-cj v1.0.0

Server-authoritative CJ appearance and body synchronization for SA-MP and open.mp.

The server owns every accepted texture, model, body value, revision, snapshot, and delta. The client ASI is receive-only: it stores authoritative state and applies it to streamed GTA San Andreas CJ peds. It never requests clothing changes, submits arbitrary CJ state, increments revisions, or broadcasts appearance.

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

The include chains `OnPlayerConnect` and `OnPlayerDisconnect` to internal lifecycle natives.

## Pawn API

Mutation natives return `1` only when authoritative state actually changes. Invalid players, slots, names, body values, or unchanged values return `0`.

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

## v1.0.0 release contents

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

## v1.0.0 release notes

### Summary

Initial stable release of server-authoritative CJ appearance and body synchronization for SA-MP/open.mp.

### Highlights

- Complete 18-slot CJ appearance synchronization.
- Fat and muscle synchronization using float values.
- Reliable ordered snapshot/delta protocol with revision validation.
- Late join, reconnect, ped recreation, and stream-in handling.
- Per-ped RenderWare appearance isolation for multiple CJ players.
- SAMP Addon compatibility.
- Official legacy SA-MP and native open.mp server adapters.
- Pawn natives, callbacks, default CJ restoration, and detailed test filterscript.

### Upgrade requirement

Client and server v1.0.0 must be deployed together because the current wire protocol is version 3.

## License

MIT. See `LICENSE`.
