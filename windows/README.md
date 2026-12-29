# tt-umd on Windows

tt-umd is the library between a program and the driver of a Tenstorrent card. tt-metal, TT-NN and tt-exalens are built on it.

This branch is the port of **tt-umd 0.9.20 to Windows 11, for the [tt-wind](https://github.com/SoakLab/tt-wind) driver**,
which takes the place of Linux's tt-kmd. A community project, not made or supported by Tenstorrent. [한국어](README.ko.md)

**Packages:** the Python module is in the [releases](https://github.com/SoakLab/tt-umd/releases), so it does not have to be
built. The port of [tt-exalens](https://github.com/SoakLab/tt-exalens), which needs it, has its own.

- [Versions that belong together](#versions-that-belong-together)
- [What this fork changed](#what-this-fork-changed)
- [Python module](#python-module)
- [Build the C++ library](#build-the-c-library)
- [How it is wired](#how-it-is-wired)
- [What has been tested](#what-has-been-tested)
- [Not supported on Windows](#not-supported-on-windows)
- [Where it comes from, and licences](#where-it-comes-from-and-licences)

## Versions that belong together

[Which parts you need](https://github.com/SoakLab/tt-wind/blob/p100-p150/docs/which.md) shows how all the Windows ports fit together.

| Part | Version |
|---|---|
| Driver | [tt-wind](https://github.com/SoakLab/tt-wind) 100.4.11.0 |
| **tt-umd, this branch** | **0.9.20**, as a wheel 0.9.20+windows1 |
| [tt-exalens](https://github.com/SoakLab/tt-exalens) | 0.4.6+windows1. It asks for exactly tt-umd 0.9.20 |
| [tt-metal](https://github.com/SoakLab/tt-metal/tree/p150-windows/windows) | has its own copy of tt-umd built in and does not use this wheel. In tt-metal 0.86 it is this branch, in 0.81 it is 0.9.13 |

`+windows1` marks the port. A requirement such as `tt-umd==0.9.20` accepts it
([PEP 440](https://peps.python.org/pep-0440/#version-matching)).

## What this fork changed

| | From | What it added |
|---|---|---|
| 1 | [Tenstorrent](https://github.com/tenstorrent/tt-umd), 18 December 2026 (0.9.20) | tt-umd for Linux |
| 2 | [InputNamePlz](https://github.com/InputNamePlz/tt-umd), 16 commits up to 3 December 2026 | most of the port to Windows |
| 3 | **This fork**, since 26 December 2026 | what follows |

To see the whole port: `git diff 4d4139a3 p100-p150`.

| Commit | What it does |
|---|---|
| `5538a2a7` | [Errors that say what is wrong with the card](#errors-that-say-what-is-wrong) |
| `217b8a02` | [Reads and writes on separate channels](#reads-and-writes-on-separate-channels), as on Linux |
| `49ed69f2` | [Load and memory of the card](#load-and-memory-of-the-card) for Task Manager |
| `27421e01`, `a9fb3a77` | The Python module on Windows, its package with all licences, and this guide |
| `06b3d382`, `c5876abd` | The port on tt-umd 0.9.20 |
| `97ce02c4` | A change of Tenstorrent from 24 December, after 0.9.20 ([#4370](https://github.com/tenstorrent/tt-umd/pull/4370)): if the firmware answers a message only after the program gave up, the late answer is thrown away. Before, the next message took it for its own |
| `80b8f6a5` | [The card reads and writes the memory of a program itself](#the-memory-of-a-program-itself) |
| `a88c040f` | [A card that has stopped answering](#a-card-that-has-stopped-answering) is reported to the driver |

The branch `p100-p150-v2` has the first three on tt-umd 0.9.13, for the tt-metal 0.81 of this port. Its tt-metal 0.86 uses the branch `p100-p150`.

### Errors that say what is wrong

These states were all "input/output error" before. A program could not tell a card that is gone from one that is still starting.
Now each state has the error number that tt-kmd uses on Linux, so programs written for Linux do the right thing:

| State | Error |
|---|---|
| The card is off the bus, was reset, or lost its power while the PC slept | `ENODEV`: open it again |
| The card hangs or is being reset | `ENODEV`: finish the reset, then open it again |
| Its firmware is still starting, up to a minute after power-on | `EAGAIN`: try again |
| The firmware did not answer in time | `ETIMEDOUT` |

### Reads and writes on separate channels

A program reaches the card through windows: pieces of the PC's address space, each of which leads to a place on the chip. With a
*static channel* all accesses of a window take the same way through the network of the chip and stay in order. If reads and
writes share one static channel, the PC can crash (tt-umd issue 2735). On Linux tt-umd gives them separate ones.

The Windows port told the driver only that a static channel is wanted, not which, so both had the same. Now
`tt_windows_configure_tlb()` also passes what the window is for: reads, writes, or both. The driver chooses the channel from
that. If the driver is too old to know directions, the static channel is switched off, and the card chooses a channel for
each access.

### Load and memory of the card

Programs give out the memory of the card and start its cores without the driver, so only they know how much is in use.
`tt_windows_report_use()` sends both to tt-wind: the allocated bytes, and the share of time in which cores were at work, in
thousandths. Task Manager and `ttwind-info` show them. It is to be called about once a second. The driver forgets the load
after three seconds, and everything when the program closes the card, so a program that crashed leaves nothing behind. With
a driver before 100.4.7.0 it returns an error and does nothing.

### The memory of a program itself

Normally a program copies its data into a buffer of the driver, and the card fetches it from there. With
`SystemMemoryAllocator::map_user_buffer()` and `allocate_buffer()` the card reads and writes the memory of the program
directly, as on Linux with an IOMMU. This saves the copy, which costs time of the processor and can be slower than a fast PCIe
link. Lending itself took about 0.5 seconds per GB here, so it is for memory that is used for many transfers. It needs
all of this:

- tt-wind 100.4.11.0 or newer. Its INF asks Windows to put the card behind the IOMMU ("DMA remapping").
- Windows 11 24H2 or newer.
- An IOMMU that is on in the BIOS ("IOMMU" or "AMD-Vi" with AMD, "VT-d" with Intel).

If one of them is missing, `is_user_buffer_mapping_supported()` says no, and programs such as tt-metal copy as before. The IOMMU is
not only what makes the addresses fit. It also keeps the card away from memory that is no longer lent to it: a program can
crash in the middle of a transfer, and Windows then gives its memory to others while the card is still writing.

Different from Linux: memory lent with `bind_to_noc` has the same address with and without it, and never takes the address of the
1 GiB buffer. The number of host memory channels stays one.

### A card that has stopped answering

Each further read of a hung card can stop the whole PC. When the hang check of tt-umd finds one, `tt_windows_report_hang()` now
tells tt-wind (100.4.11.0 or newer). The driver takes the card away from every program until it has been reset, or the PC has
been switched off and on again. The program gets an error or ends, and the PC goes on working.

These methods are free to use, change and improve, for other drivers and systems too: the direction of a window can as well be
found from its first access, or be fixed for a whole group of windows, and the load can be sent for each core, each link or
each program.

## Python module

The wheel is for Python 3.13, 64 bit, and does not load in another version (`py -0p` lists the ones on the PC). Get it from the [releases](../../../releases), or build it with Visual Studio 2022
Build Tools:

```bat
git clone -b p100-p150 https://github.com/SoakLab/tt-umd.git
cd tt-umd
windows\build-python.cmd "C:\Program Files\Python313\python.exe"
"C:\Program Files\Python313\python.exe" windows\make_wheel.py wheels
pip install wheels\tt_umd-0.9.20+windows1-cp313-cp313-win_amd64.whl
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
| `include/tt-umd/simulation/simulator_paths.hpp` | Shadow of the upstream header (explicit `path.string()` conversions), hash-checked the same way. |
| `tt-umd-utils/src/` | Windows `RobustMutex` (named kernel mutex) and the `execinfo.h` stack-trace backend. |
| `compat/public`, `compat/private` | POSIX stand-in headers (`dlfcn.h`, `execinfo.h`, `cxxabi.h`, `pthread.h`; `unistd.h`, `sys/mman.h`) with backends in `compat/posix_compat_windows.cpp`. Each supports only the documented subset and aborts otherwise. |
| `tests/` | Test prelude (`setenv`, `fcntl` stub), test-only `sys/wait.h`, `gtest_exclude.txt`. |

## What has been tested

On one PC with one p150a (firmware 19.18, 120 cores, tt-wind 100.4.11.0, Windows 11 26H2, PCIe 4.0 x4, AMD IOMMU):

- The tests of tt-umd, without the ones that restart the card, change its power limit or need something that only Linux
  has: 346 on the card and 563 without it passed, none failed, 121 skipped themselves on this card.
- Memory lent to the card, with eight cores copying 14 GB/s through it: the program was killed in the middle, and the memory
  was taken back in the middle 40 times. Windows went on, no value changed after the memory had been taken back, and the card
  calculated right afterwards.
- tt-metal and TT-NN on top of it, for several hours of calculations in all.
- The Python module: the lock, and all that tt-exalens and the tests of TT-LLK use of it.

Not tested: Wormhole, p300, more than one card, lent memory with an Intel IOMMU, and how much faster it is on a PCIe 5.0 x16 link.

## Not supported on Windows

The DMA engine of the card itself (the cores of the card move the data), dma-buf export, simulation, UBB warm reset, and the
multi-process warm-reset notification sockets. JTAG library loading is untested. SIGBUS-style recovery from failed device accesses is not
implemented (accesses are not guarded).

## Questions and problems

Please [open an issue](https://github.com/SoakLab/tt-umd/issues) in this repository, in English or Korean. Tenstorrent does not support this port. It helps to give
the command, the whole error text and the versions of Windows, of the driver and of the packages.

## Where it comes from, and licences

tt-umd is Tenstorrent's. Most of the port to Windows was written by [InputNamePlz](https://github.com/InputNamePlz/tt-umd).
This fork adds the error numbers of a missing or resting card, the reports of direction and load to tt-wind, the build of
the Python module, and these pages. All of it is under the [Apache License 2.0](../LICENSE). See also
[LICENSE_understanding.txt](../LICENSE_understanding.txt).

The wheel contains these libraries, unchanged, with their licences in its `dist-info/licenses` folder: fmt (MIT), spdlog
(MIT), tt-logger (Apache 2.0), yaml-cpp (MIT), nanobind (BSD 3-Clause) and robin-map (MIT).
