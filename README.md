# samp-cj

Hybrid GTA San Andreas client + SA-MP / open.mp server project for CJ appearance and body synchronization.

## Build matrix: 9 targets

| Target | Toolchain | Output |
|---|---|---|
| GTA SA Client Windows x86 | Visual Studio / MSVC + Plugin-SDK | `samp-cj.SA.asi` |
| Legacy SA-MP Windows x86 | MinGW GCC + CMake/Ninja | `samp-cj-legacy.dll` |
| Legacy SA-MP Windows x64 | MinGW GCC + CMake/Ninja | `samp-cj-legacy.dll` |
| Legacy SA-MP Linux x86 | GCC + CMake/Ninja | `samp-cj-legacy.so` |
| Legacy SA-MP Linux x64 | GCC + CMake/Ninja | `samp-cj-legacy.so` |
| open.mp Windows x86 | MinGW GCC + CMake/Ninja | `samp-cj-omp.dll` |
| open.mp Windows x64 | MinGW GCC + CMake/Ninja | `samp-cj-omp.dll` |
| open.mp Linux x86 | GCC + CMake/Ninja | `samp-cj-omp.so` |
| open.mp Linux x64 | GCC + CMake/Ninja | `samp-cj-omp.so` |

The client is intentionally separate from CMake server builds. Open `client/asi/samp-cj.sln` in Visual Studio. The original generated `.slnx` is retained. The generated project expects `PLUGIN_SDK_DIR` to point to the Plugin-SDK root; `GTA_SA_DIR` is optional and controls post-build copy/debug launch settings.

> Toolset note: `client/asi/samp-cj.vcxproj` is preserved from the supplied Plugin-SDK generator output and specifies MSVC toolset `v145`. Use an installed VS toolset that supports it, or change the project and SDK build consistently if targeting another Visual Studio version. The `.sln` format is the classic Visual Studio solution format; it does not itself guarantee toolset compatibility.

## Server build requirements

- CMake 3.21+
- Ninja
- MinGW-w64 GCC for Windows targets
- Native GCC/G++ for Linux targets
- Linux x86 additionally requires multilib (`gcc-multilib`, `g++-multilib`, `libc6-dev-i386`).

List presets: `cmake --list-presets` and `cmake --list-presets=build`.

Example Windows x86 Legacy Plugin (MSYS2 UCRT64 terminal):
```sh
export PATH=/mingw32/bin:/ucrt64/bin:/usr/bin
cmake --preset windows-x86-legacy -DSAMP_CJ_MINGW32_BIN=C:/msys64/mingw32/bin
cmake --build --preset build-windows-x86-legacy
```

Example Windows x64 open.mp component (UCRT64):
```sh
cmake --preset windows-x64-omp
cmake --build --preset build-windows-x64-omp
```

Linux presets must be configured and built on Linux (or with a suitable Linux cross-toolchain/sysroot). Example:
```sh
cmake --preset linux-x64-omp
cmake --build --preset build-linux-x64-omp
```

## Current implementation status

This archive is a build/layout foundation, not a finished CJ appearance implementation. Shared state and server entry points are placeholders. Legacy SA-MP and open.mp adapters are separate binaries and will share the code in `shared/` and `server/core/` as those modules are implemented. Client ASI source is the generated Plugin-SDK starter supplied for this project.
