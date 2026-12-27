# tt-umd on Windows

tt-umd is the library between a program and the driver of a Tenstorrent card. tt-metal, TT-NN and tt-exalens are built on it.

This branch is the port of **tt-umd 0.9.17 to Windows 11, for the [tt-wind](https://github.com/luxlith/tt-wind) driver**,
which takes the place of Linux's tt-kmd. A community project, not made or supported by Tenstorrent. [한국어](README.ko.md)

- [Versions that belong together](#versions-that-belong-together)
- [Python module](#python-module)
- [Build the C++ library](#build-the-c-library)
- [How it is wired](#how-it-is-wired)
- [What has been tested](#what-has-been-tested)
- [Not supported on Windows](#not-supported-on-windows)
- [Where it comes from, and licences](#where-it-comes-from-and-licences)

## Versions that belong together

| Part | Version |
|---|---|
| Driver | [tt-wind](https://github.com/luxlith/tt-wind) 100.4.8.0 |
| **tt-umd, this branch** | **0.9.17**, as a wheel 0.9.17+windows1 |
| [tt-exalens](https://github.com/luxlith/tt-exalens) | 0.4.4+windows1. It asks for exactly tt-umd 0.9.17 |
| [tt-metal](https://github.com/luxlith/tt-metal/tree/p150-windows/windows) | has its own copy of tt-umd built in (0.9.13, the version that upstream's tt-metal names) and does not use this one |

`+windows1` marks the port. A requirement such as `tt-umd==0.9.17` accepts it
([PEP 440](https://peps.python.org/pep-0440/#version-matching)).

## Python module

The wheel is for Python 3.13, 64 bit, and does not load in another version (`py -0p` lists the ones on the PC). Get it from the [releases](../../../releases), or build it with Visual Studio 2022
Build Tools:

```bat
git clone -b p100-p150 https://github.com/luxlith/tt-umd.git
cd tt-umd
windows\build-python.cmd "C:\Program Files\Python313\python.exe"
"C:\Program Files\Python313\python.exe" windows\make_wheel.py wheels
pip install wheels\tt_umd-0.9.17+windows1-cp313-cp313-win_amd64.whl
```

`pip install tt-umd` alone looks at PyPI, which has the Linux package only.

The lock that keeps two programs from using one card is part of the module. tt-metal and TT-NN hold it while a card is
open. A program that talks to the card in its own way should take it too:

```python
import tt_umd

with tt_umd.RobustMutex("CHIP_IN_USE_0_PCIe"):   # waits until card 0 is free
    ...
```

## Build the C++ library

Requirements: Visual Studio 2022 Build Tools (C++ workload; its bundled CMake 3.31 and Ninja), and the
tt-wind driver to talk to a device. From a "x64 Native Tools" prompt:

```powershell
cmake -S . -B .build/windows-msvc -G Ninja -C windows/cmake/msvc-cache.cmake -DTT_UMD_BUILD_TESTS=ON
cmake --build .build/windows-msvc
.build\windows-msvc\test\umd\misc\umd_misc_tests.exe
.build\windows-msvc\test\umd\baremetal\baremetal_tests.exe
```

A parent project that adds UMD with `add_subdirectory()` (any generator, including Visual Studio) sets
`CMAKE_PROJECT_umd_INCLUDE=<umd>/windows/cmake/umd_windows.cmake` and `TT_UMD_BUILD_TOOLS=OFF` (plus
`TT_UMD_BUILD_STATIC=ON`, `TT_UMD_BUILD_SIMULATION=OFF`) instead of using the whole initial cache, which
would also set `CMAKE_BUILD_TYPE` for the parent. The overlay only changes UMD's own directory tree and
targets; consumers of `umd::tt-umd` get no `<windows.h>` and none of its macros.

## How it is wired

| Piece | What it does |
|---|---|
| `cmake/msvc-cache.cmake` | Initial cache: build options, and `CMAKE_PROJECT_umd_INCLUDE` pointing at the overlay. |
| `cmake/umd_windows.cmake` | Runs right after `project(umd)`: directory-level MSVC flags, defers the target fix-ups. |
| `cmake/umd_windows_targets.cmake` | Runs when all targets exist: swaps Linux-only sources of `tt-kmd-lib`, `tt-umd-utils` and `tt-umd-base` for `windows/**/*_windows.*`, drops Linux libraries (hwloc, rt, pthread) and GCC-only flags (`-W...`, `-fno-omit-frame-pointer`), adds include paths and forced includes to `tt-umd-utils`, `tt-umd-base` and `tt-umd`, filters fork / POSIX-signal / `/proc` tests. Every upstream name it relies on is checked; drift is a configure `FATAL_ERROR`. |
| `include/tt_umd_windows_prelude.h` | Forced include (`/FI`, INTERFACE, so consumers get it): `pid_t`, `__atomic_always_lock_free`. Includes nothing. |
| `private/tt_umd_windows_private_prelude.h` | Forced include for UMD's own sources (PRIVATE) and tests: the public prelude, then `windows.h` plus `#undef IGNORE`/`STRICT`/`ERROR` (they collide with upstream enumerators). |
| `private/tt_umd_windows_{gnu_attributes,sigbus}.h` | Per-file forced includes for `tlb_window.cpp` / `silicon_tlb_window.cpp`. |
| `include/tt-umd/driver_atomics.hpp` | Shadow of the upstream header (MSVC intrinsics). Its upstream original is hash-checked at configure time. |
| `private/shadow/simulation/simulator_paths.hpp` | Private shadow of an upstream header (explicit `path.string()` conversions), hash-checked the same way. |
| `tt-umd-utils/src/` | Windows `RobustMutex` (named kernel mutex) and the `execinfo.h` stack-trace backend. |
| `compat/public`, `compat/private` | POSIX stand-in headers (`dlfcn.h`, `execinfo.h`, `cxxabi.h`, `pthread.h`; `unistd.h`, `sys/mman.h`) with backends in `compat/posix_compat_windows.cpp`. Each supports only the documented subset and aborts otherwise. |
| `tests/` | Test prelude (`setenv`, `fcntl` stub), test-only `sys/wait.h`, `gtest_exclude.txt`. |

## What has been tested

On one PC with one p150a (firmware 19.18, 120 cores, tt-wind 100.4.8.0):

- The tests of tt-umd, without the ones that restart the card or change its power limit: 262 on the card and 437 without
  it passed, none failed, 44 skipped themselves on this card.
- tt-metal and TT-NN on top of it, for several hours of calculations in all.
- The Python module: the lock, and all that tt-exalens and the tests of TT-LLK use of it.

Not tested: Wormhole, p300, and more than one card.

## Not supported on Windows

JTAG library loading is untested, IOMMU/DMA buffers, dma-buf export, simulation, UBB warm reset, and the
multi-process warm-reset notification sockets. SIGBUS-style recovery from failed device accesses is not
implemented (accesses are not guarded).

## Where it comes from, and licences

tt-umd is Tenstorrent's. Most of the port to Windows was written by [InputNamePlz](https://github.com/InputNamePlz/tt-umd).
This fork adds the error numbers of a missing or resting card, the reports of direction and load to tt-wind, the build of
the Python module, and these pages. All of it is under the [Apache License 2.0](../LICENSE). See also
[LICENSE_understanding.txt](../LICENSE_understanding.txt).

The wheel contains these libraries, unchanged, with their licences in its `dist-info/licenses` folder: fmt (MIT), spdlog
(MIT), tt-logger (Apache 2.0), yaml-cpp (MIT), nanobind (BSD 3-Clause) and robin-map (MIT).
