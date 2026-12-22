<div align="center">

# Inject Bhop Internal

**Hold Space. Keep moving.**

Windows x64 · C++20 · Counter-Strike 2

[Build](#build) · [Usage](#usage) · [Compatibility](#compatibility) · [License](LICENSE)

</div>

---

A minimal internal DLL focused on bunnyhop. Initialization starts automatically when loaded; hold **Space** during active gameplay to use it.

No menu, overlay, licensing system, or additional movement assists.

> **Status:** Local MSVC and CMake builds, offline tests, and formatting checks passed for the packaged revision. In-game behavior remains unverified. Compatibility is restricted to the recorded client profile.

## Features

- Grounded jump planning and collision-based landing prediction.
- Preservation of unrelated buttons and analog movement.
- Jump-event reuse when a command is rebuilt.
- Client identity and function-byte checks before callback installation.
- Text diagnostics for startup failures and runtime faults.

## Build

Requires Windows, an **MSVC-compatible x64 C++20 toolchain**, and a Windows SDK. Builds use the shared Microsoft C++ runtime (`/MD`). Zydis/Zycore is vendored; the build scripts do not download dependencies.

From the repository root:

```bat
build.cmd
checks.cmd
```

The scripts discover MSVC through `vswhere`, or use an existing **x64 Native Tools Command Prompt**.

Output: `build/Inject-Bhop-Internal.dll`.

<details>
<summary><strong>CMake build</strong></summary>

Requires CMake 3.24 or newer. From an x64 developer prompt:

```bat
cmake -S . -B build/cmake -G "NMake Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build/cmake
ctest --test-dir build/cmake --output-on-failure
```

Output: `build/cmake/Inject-Bhop-Internal.dll`.

</details>

## Usage

1. Build the DLL.
2. Load it using your existing injector.
3. Return to active gameplay and hold **Space**.

Release Space to stop bhop input. The game must have focus and its command must contain jump input. Dead players, ladders, and noclip are excluded. If server automatic bunnyhop is enabled, jump handling stays with the game.

Restart the game to unload. Registered DLLs are pinned; manually mapped images must remain allocated until game exit. A manual mapper must initialize the normal CRT entry point, imports, and TLS. No injector is included.

## Compatibility

The included client SHA-256 is:

```text
edbc26e5cc465fd161cd5cd6f83c2ad2e6b549adc82b198431d2df671108c1df
```

Initialization checks the client file identity, image size, and original bytes at required functions. A mismatch leaves bhop inactive.

| Reference | Contents |
| --- | --- |
| [Build profile](project/build_profile.hpp) | Client identity, resolved RVAs, and inherited ABI constants |
| [Static evidence](port/bhop-current-verification.json) | Resolved references and compatibility checks |

A game update requires rechecking addresses and ABI assumptions. Replacing the expected hash alone does not establish compatibility.

Prediction retains the supplied **64 Hz** timing. Vectors use float components with **Z up**; event times are fractions of a command. Missing collision data prevents predicted presses while grounded planning remains available.

## Diagnostics

Startup and runtime messages are appended to:

```text
%TEMP%/Inject-Bhop-Internal.log
```

Messages also go to `OutputDebugString`. No console or GUI is opened. Runtime exceptions stop further command editing.

For bug reports, include the log, client SHA-256, loading method, and when the failure occurs. Remove personal paths and unrelated information from logs before posting them.

## Project structure

```text
project/
├── bhop/           Jump planning, command editing, callback lifecycle
├── game/           Schema access, prediction, verification, serialization
├── platform/       Checked memory reads, handle ownership, logging
├── utilities/      Hook and protobuf support
├── external/       Vendored Zydis/Zycore
├── build_profile.hpp
├── runtime_abi.hpp
└── dllmain.cpp
port/               Static compatibility evidence
tests/              Offline tests
```

Game state is passed through an explicit context. The tests exercise the same jump-editing implementation used by the DLL.

## Verification

Offline tests cover command caching, reset behavior, pawn replacement, collision contacts, duplicate event reuse, unrelated input preservation, allocation failure, invalid event times, and CRC source bounds. Test checks remain active in Release builds.

Passing these tests does not establish in-game correctness. Gameplay verification still needs to cover hold/release Space, focus loss, death and respawn, map changes, ladders, noclip, and predicted landings.

## Attribution and license

Extracted and adapted from the supplied `Inject-Latest-Source` codebase. See [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

Licensed under the [MIT License](LICENSE). Embedded third-party notices are preserved.
