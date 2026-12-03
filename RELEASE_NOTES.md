# SAMP CJ Release Notes

## v1.0.3

Server logs now report the real plugin version:

- open.mp: the `samp-cj` component reports 1.0.3 (from `kVersionMajor/Minor/Patch`).
- Legacy SA-MP: logs `[samp-cj] legacy plugin v1.0.3 (protocol 5)` on load.

Changes:

- Client ignores appearance names that are not present in the local GTA SA files (`player.img`, `gta3.img`, and loose `.txd`/`.dff` in `models\`). The ped keeps its current outfit for that update instead of rendering a missing texture or model. Custom assets installed on the player's machine are accepted.
- Name checks are cached per revision, so the client no longer re-hashes every component each frame.
- The client scans game files once at startup; the scan is local to each machine and needs no server-side list.
- Removed leftover debug logging and probe code from the client.
- Shared character sources moved to a lowercase `character/` path to match includes and the Visual Studio project.

Compatibility:

- Wire protocol is version 5. Client and server must both be v1.0.3. v1.0.2 and earlier clients will not render synchronized state from a v1.0.3 server, and v1.0.3 clients will not render state from an earlier server.

## v1.0.2

- Client sends a capability handshake (RPC 202) with its plugin and protocol versions. Server exposes it through `CJ_IsClientConnected`, `CJ_IsClientCompatible`, `CJ_GetClientVersion`, `CJ_GetClientProtocol`.
- Server broadcasts a reset (RPC 203) when a player joins, so clients drop cached state for that player ID. Fixes stale outfits after a player disconnects and rejoins.
- CJ visuals are reapplied after a ped's skin changes away from and back to CJ, or when GTA rebuilds its clothes descriptor.
- Legacy SA-MP: RakServer is resolved at initialization, reliable-ordered RPC is used, and targeted RPC delivery is removed.
- Legacy and open.mp: lifecycle refresh after spawn forces reapplication even when the revision is unchanged.

Compatibility:

- Wire protocol is version 4. Client and server must both be v1.0.2. v1.0.1 clients will not render state from a v1.0.2 server, and the reverse.

## v1.0.1

- Delays legacy RakServer resolution until the server initializes it.
- Uses the verified reliable-ordered legacy RPC value.
- Removes ABI-unsafe targeted legacy RPC delivery that could crash on player connect.
- Uses safe broadcast snapshots for legacy late-join/spawn refreshes.
- Refreshes authoritative visuals after spawn and forces client reapplication even when the revision is unchanged.
- Detects clothes/body descriptors overwritten by SA-MP and rebuilds the per-ped visual state.
- Prevents mutation natives from creating state for unknown players.
- Removes unused legacy ABI/state code and local Visual Studio user settings.

Compatibility:

- Wire protocol is version 3. Client and server v1.0.1 should be deployed together. Legacy server binaries from v1.0.0 must be replaced.

## v1.0.0

Initial release.

- Server-authoritative CJ appearance (18 component slots) and body (fat/muscle, `0.0` to `1000.0`) synchronization for SA-MP and open.mp.
- Pawn natives `CJ_SetComponent`, `CJ_ClearComponent`, `CJ_GetComponent`, `CJ_IsComponentEquipped`, `CJ_ResetAppearance`, `CJ_SetBody`, `CJ_SetFat`, `CJ_SetMuscle`, `CJ_GetBody`, `CJ_ResetBody`, `CJ_ResetCharacter`, `CJ_GetRevision`, `CJ_RefreshPlayer`, and callbacks `OnCJAppearanceChanged`, `OnCJBodyChanged`, `OnCJCharacterReset`.
- Monotonic per-player revisions, full snapshots and deltas, late-join synchronization.
- Client ASI rebuilds each streamed CJ ped; supports SA-MP 0.3.7-R1, 0.3.7-R3-1, 0.3.7-R5, and 0.3.DL-1 on Windows x86.
- Known limitation: no capability handshake, so the server cannot tell whether a player has the ASI.

## Supported clients (current)

- GTA San Andreas 1.0 US
- SA-MP 0.3.7-R1, 0.3.7-R3-1, 0.3.7-R5, 0.3.DL-1
- Windows x86 with an ASI loader

## Server binaries (current)

- open.mp: Windows and Linux, x86 and x64 (`samp-cj-omp`)
- Legacy SA-MP: Windows and Linux, x86 (`samp-cj-legacy`)

> open.mp servers must use `samp-cj-omp`. Do not load the legacy plugin through `pawn.legacy_plugins`.
>
> Linux builds require the host's `libstdc++.so.6` with the GLIBCXX version the binary was built against. Windows builds are self-contained.

Every player who needs to see synchronized CJ appearances must install `samp-cj.asi`. Players without it see skin `0` only. Replace earlier server binaries and the `samp-cj.inc` include.

You can find textures, models, and other components for CJ [in this wiki](https://wiki.multitheftauto.com/wiki/CJ_Clothes).
