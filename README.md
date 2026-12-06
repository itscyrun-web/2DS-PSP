# 2DS-PSP

An experimental C++ homebrew project exploring whether PSP software can be supported on the New Nintendo 2DS XL.

> **Status:** Early development. The app builds as a native 3DS homebrew program, browses PSP files, and can inspect the basic header of selected PBP files. It does not run PSP games yet, and it is not a PPSSPP port.

## Current milestones

- [x] Create a native 3DS `.3dsx` application shell
- [x] Build automatically with GitHub Actions
- [x] Add an SD-card PSP file browser for `.iso`, `.cso`, and `.pbp` files
- [x] Read and validate the basic header and section-offset table of a selected PBP file
- [x] Create a starter list of free PSP homebrew test titles
- [x] Scan the standard PSP/GAME homebrew folder layout
- [ ] Research PSP CPU (MIPS) emulation on the 3DS ARM11
- [ ] Research graphics and audio translation
- [ ] Prototype a tiny PSP homebrew test program

## Try the file browser and PBP inspector

1. Create a folder named `roms/psp` at the root of your 2DS SD card.
2. Put PSP files you are legally allowed to use in that folder, or place homebrew apps in `PSP/GAME/<game>/EBOOT.PBP`.
3. Launch `2DS-PSP.3dsx` from the Homebrew Launcher.
4. Use **Up/Down** to select a file, **A** to inspect a selected PBP file, and **Y** to rescan.

The browser recognizes `.iso`, `.cso`, and `.pbp` files in `/roms/psp`, and detects homebrew apps with `PSP/GAME/<game>/EBOOT.PBP`. The PBP inspector checks the PBP magic value, reads the version and eight section offsets, and reports whether the offsets appear to be in range and ordered. It does not extract, load, or emulate the game yet. See [HOMEBREW_GAMES.md](HOMEBREW_GAMES.md) for a starter list of free PSP homebrew projects to investigate. Game files are not bundled.

## Hardware reality check

The New Nintendo 2DS XL uses an ARM11 processor and a PICA200 GPU, while PSP software targets different hardware. A general-purpose PSP emulator is a large engineering project, and full-speed compatibility is not promised. This repository will measure what is practical rather than claim that standard PPSSPP already works on the 2DS XL.

## Build

The project uses the official devkitPro **devkitARM + libctru** toolchain.

1. Install devkitPro and its 3DS development packages: https://devkitpro.org/wiki/Getting_Started
2. Open a devkitPro terminal.
3. Run `make` in this repository.

The build produces `2DS-PSP.3dsx` and `2DS-PSP.smdh`. The GitHub Actions workflow also publishes them as a downloadable build artifact.

## Run on your 2DS XL

Copy the generated `.3dsx` file to a folder on your SD card, for example `/3ds/2DS-PSP/2DS-PSP.3dsx`, then launch it from the Homebrew Launcher.

## Project layout

- `source/main.cpp` — app entry point, PSP file browser, and PBP header inspector
- `HOMEBREW_GAMES.md` — curated free homebrew starter list
- `Makefile` — devkitPro 3DS build configuration
- `.github/workflows/build.yml` — automated build

## Credits

This project uses the devkitPro 3DS toolchain and libctru. See https://github.com/devkitPro/libctru and https://github.com/devkitPro/3ds-examples for upstream documentation and examples.
