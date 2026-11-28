# samp-cj

Hybrid GTA San Andreas client + SA-MP / open.mp server project for CJ appearance and body synchronization.

## Build matrix

| Target | Toolchain | Output |
|---|---|---|
| GTA SA Client Windows x86 | Visual Studio / MSVC + Plugin-SDK | `samp-cj.SA.asi` |
| Legacy SA-MP Windows x86 | MinGW GCC + CMake/Ninja | `samp-cj-legacy.dll` |
| Legacy SA-MP Windows x64 | MinGW GCC + CMake/Ninja | `samp-cj-legacy.dll` |
| Legacy SA-MP Linux x86 | GCC + CMake/Ninja | `samp-cj-legacy.so` |
| Legacy SA-MP Linux x64 | GCC + CMake/Ninja | `samp-cj-legacy.so` |
| open.mp Windows x86 | MSVC + CMake | `samp-cj-omp.dll` |
| open.mp Windows x64 | MSVC + CMake | `samp-cj-omp.dll` |
| open.mp Linux x86 | GCC + CMake/Ninja | `samp-cj-omp.so` |
| open.mp Linux x64 | GCC + CMake/Ninja | `samp-cj-omp.so` |

The client is intentionally separate from CMake server builds. Open `client/asi/samp-cj.sln` in Visual Studio. The original generated `.slnx` is retained. The generated project expects `PLUGIN_SDK_DIR` to point to the Plugin-SDK root; `GTA_SA_DIR` is optional and controls post-build copy/debug launch settings.

> Toolset note: `client/asi/samp-cj.vcxproj` is preserved from the supplied Plugin-SDK generator output and specifies MSVC toolset `v145`. Use an installed VS toolset that supports it, or change the project and SDK build consistently if targeting another Visual Studio version. The `.sln` format is the classic Visual Studio solution format; it does not itself guarantee toolset compatibility.

## Server build requirements

- CMake 3.21+
- Ninja
- MinGW-w64 GCC for the Windows legacy target
- MSVC for Windows open.mp targets because the component API crosses a C++ ABI boundary
- Native GCC/G++ for Linux targets
- Linux x86 additionally requires multilib (`gcc-multilib`, `g++-multilib`, `libc6-dev-i386`).

List presets: `cmake --list-presets` and `cmake --list-presets=build`.

Run Windows legacy presets from a shell where the matching MinGW compiler and Ninja are on `PATH`:
```sh
cmake --preset windows-x86-legacy
cmake --build --preset windows-x86-legacy
```

Run Windows open.mp presets from a Visual Studio developer shell and provide the SDK path:
```sh
cmake --preset windows-x64-omp -DOMP_SDK=/path/to/open.mp-sdk
cmake --build --preset windows-x64-omp
```

Linux presets must be configured and built on Linux, with the SDK path supplied for open.mp targets:
```sh
cmake --preset linux-x64-omp -DOMP_SDK=/path/to/open.mp-sdk
cmake --build --preset linux-x64-omp
```

The client project has no embedded SDK or game path. Supply MSBuild properties or environment variables:
```powershell
msbuild client/asi/samp-cj.vcxproj /p:Configuration="Release GTA-SA" /p:Platform=Win32 /p:PLUGIN_SDK_DIR="X:\path\to\plugin-sdk" /p:GTA_SA_DIR="X:\path\to\gta-sa"
```

## Current implementation status

The project implements server-authoritative CJ state, validated snapshot/delta serialization, monotonic revisions, legacy SA-MP and open.mp broadcast adapters, and a receive-only client ASI. The client retains authoritative state across ped stream-out and reapplies it when a CJ ped becomes available or is recreated.

Legacy x64 presets are buildable for compatibility testing, but the official SA-MP legacy server and its RakServer ABI are 32-bit. Use the native open.mp component for open.mp x86 and x64 servers.
