# VibeSim on WSL2 (Windows 11)

## Contents

- [What was wrong, and what this fork changes](#what-was-wrong-and-what-this-fork-changes)
- [Build and run](#build-and-run)
- [Known issues (not fixed here)](#known-issues-not-fixed-here)
- [Upstream](#upstream)

Other docs (PT-BR): [index](README.md) · [PRE-REQUISITOS.md](PRE-REQUISITOS.md) · [COMPILAR.md](COMPILAR.md)

This is a fork of [vyneves/vibesim](https://github.com/vyneves/vibesim). All of the simulator, the
design and the code are the original author's work. The fork exists for one reason: **to get VibeSim
building and running well inside WSL2 + WSLg on Windows 11**, where it did not work out of the box.

VibeSim is Linux-only (GCC 15 C++ modules, SDL3, OpenGL via `-lGL`). On Windows, WSL2 is the way to run it.

Tested on: Windows 11, WSL2 (WSLg 1.0.73), Ubuntu 26.04, GCC 15.2, SDL3 3.4.2, Mesa 26.2.

## What was wrong, and what this fork changes

| Problem on WSL2 | Cause | Fix |
|---|---|---|
| Build fails: `internal compiler error: in nonnull_arg_p` | GCC 15.2 crashes when a libc function (`memcpy`, `snprintf`, `atoi`...) is only declared through `import std` | Include `<cstdio>`, `<cstdlib>`, `<cstring>` in the global module fragment of the affected modules (code change) |
| Window larger than the screen on small displays | Default window size was a fixed 1500x900; a 1366x768 laptop screen cannot show it, so edges and controls are unreachable | Initial size is clamped to 90% of the smallest connected display (code change) |
| Window opens but is frozen / unresponsive | Mesa falls back to software OpenGL (llvmpipe) and the render loop is uncapped, so it saturates the CPU and starves WSLg | Use the GPU through Mesa's d3d12 driver (environment variable, see below). No code change |

## Build and run

```sh
sudo apt update
sudo apt install -y build-essential pkg-config libsdl3-dev libgl1-mesa-dev g++-15

make -j$(nproc) CXX=g++-15     # on Ubuntu 26.04 the default g++ is already 15.2
export GALLIUM_DRIVER=d3d12    # use the Windows GPU instead of llvmpipe (add to ~/.bashrc to keep it)
./vibesim --demo
```

Measured with `./vibesim --demo` for 8 seconds:

| Setup | CPU use |
|---|---|
| default (software GL) | about 650% |
| `GALLIUM_DRIVER=d3d12` | about 38% |

If you have more than one GPU and the wrong one is picked, set
`MESA_D3D12_DEFAULT_ADAPTER_NAME` (for example `NVIDIA` or `AMD`).

## Known issues (not fixed here)

- **Multi-monitor mouse offset.** After dragging the window to a second monitor, mouse coordinates may be
  out of sync. This was observed on a setup with two monitors of different resolutions and a vertical
  offset between them, both at 100% scaling. It looks like a WSLg (RDP backend) problem rather than a
  VibeSim one. Things to try: `SDL_VIDEODRIVER=x11 ./vibesim` (not verified), or align the monitors in
  Windows Settings so their tops line up.
- Windows-native builds are not supported.

## Upstream

Changes are kept small and separate so they can be sent upstream if the author wants them. See
[CHANGELOG.md](../CHANGELOG.md).
