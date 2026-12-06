# 2DS-PSP

An experimental C++ homebrew project exploring whether PSP software can be supported on the New Nintendo 2DS XL.

> **Status:** Early development. This first milestone is only a 3DS homebrew shell. It does not run PSP games yet, and it is not a PPSSPP port.

## Current milestone

- [x] Create a native 3DS `.3dsx` application shell
- [ ] Build automatically with GitHub Actions
- [ ] Add SD-card file browsing
- [ ] Research PSP CPU (MIPS) emulation on the 3DS ARM11
- [ ] Research graphics and audio translation
- [ ] Prototype a tiny PSP homebrew test program

## Hardware reality check

The New Nintendo 2DS XL uses an ARM11 processor and a PICA200 GPU, while PSP software targets different hardware. A general-purpose PSP emulator is a large engineering project, and full-speed compatibility is not promised. This repository will measure what is practical rather than claim that standard PPSSPP already works on the 2DS XL.

## Build

The project uses the official devkitPro **devkitARM + libctru** toolchain.

1. Install devkitPro and its 3DS development packages: https://devkitpro.org/wiki/Getting_Started
2. Open a devkitPro terminal.
3. Run `make` in this repository.

The build should produce `2DS-PSP.3dsx` and `2DS-PSP.smdh`.

## Run on your 2DS XL

Copy the generated `.3dsx` file to a folder on your SD card, for example `/3ds/2DS-PSP/2DS-PSP.3dsx`, then launch it from the Homebrew Launcher.

## Project layout

- `source/main.cpp` — initial app entry point and on-device status screen
- `Makefile` — devkitPro 3DS build configuration
- `.github/workflows/build.yml` — automated build

## Credits

This project uses the devkitPro 3DS toolchain and libctru. See https://github.com/devkitPro/libctru and https://github.com/devkitPro/3ds-examples for upstream documentation and examples.
