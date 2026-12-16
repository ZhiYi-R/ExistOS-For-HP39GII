# ExistOS-For-HP39GII

[中文 README](./README.md)

An open-source firmware project for the HP39GII calculator. This repository is the `ZhiYi-R/ExistOS-For-HP39GII` fork, based on the original ExistOS-Team project at <https://github.com/ExistOS-Team/ExistOS-For-HP39GII>.

> **Important**: this is a research/refactoring branch, not a copy of the upstream stable line. Flashing custom firmware carries risk. Make sure you can accept data loss or a bricked device and keep a recovery path available.

## Current branch status

This fork currently focuses on:

- migrating the Bootloader/HAL towards C++20, type-safe generated registers, and static driver interfaces;
- a zero-overhead C++ LLAPI facade on the System side;
- building the KhiCAS GUI from source, including Chinese menu/help text;
- generating a compact CJK glyph table from GNU Unifont at build time instead of shipping the old complete HZK font blob;
- removal of the old standalone MicroPython app, Emu48, LittleFS, QuickLZ, and other legacy modules;
- KhiCAS as the main user application;
- the giac/GMP/libtommath CAS core is still linked from prebuilt binary libraries, so the firmware is not yet fully reproducible from source.

This document describes the **current tree only**. Old documentation about the standalone MicroPython app, Emu48, old build paths, and `sys_signer` no longer applies.

## Feature overview

Implemented low-level functionality includes:

- STMP3770 boot, clocks, interrupts, timers, RTC, and GPIO keyboard;
- 256-level grayscale LCD driver;
- NAND/GPMI driver and dhara FTL;
- FatFs filesystem;
- FreeRTOS multitasking;
- MMU virtual memory and ZRAM/compressed swap support;
- USB MSC/CDC/HID composite functionality;
- USB mass-storage mode;
- LLAPI/SWI system service interface;
- the KhiCAS computer-algebra application.

Experimental or limited functionality:

- USB NiMH battery charging: **disabled at compile time by default**; see “USB charging” below;
- memory swap/compression is still experimental;
- newer GCC versions can compile the tree, but GCC ARM Embedded 10.3 remains the recommended baseline for on-device OSLoader validation.

## Build

### Dependencies

You need:

- CMake 3.16 or newer;
- make or Ninja;
- the ARM bare-metal toolchain `arm-none-eabi-gcc` (10.3-2021.10 recommended);
- a host C/C++ compiler;
- Python 3.10+;
- [`uv`](https://docs.astral.sh/uv/) for the glyph-generation scripts;
- `pkg-config`;
- libusb 1.0 development files;
- Crypto++ development files.

Debian/Ubuntu example:

```bash
sudo apt-get update
sudo apt-get install -y cmake make g++ gcc-arm-none-eabi pkg-config \
  libusb-1.0-0-dev libcrypto++-dev python3 python3-pip wget bzip2
python3 -m pip install --user uv
```

Fedora example (package names may vary slightly by release):

```bash
sudo dnf install cmake make gcc-c++ arm-none-eabi-gcc pkgconf-pkg-config \
  libusb1-devel crypto++-devel python3 uv
```

On Windows, install ARM GCC, CMake, Ninja, and uv, and make sure they are on `PATH`. Windows builds use the prebuilt `edb.exe`, `elftosb.exe`, and `sb_loader.exe` in this repository. On non-Windows hosts, CMake builds the host-side `edb` and `sbtools` inside the build tree automatically.

Recommended GCC ARM Embedded 10.3 download:

```text
https://developer.arm.com/-/media/Files/downloads/gnu-rm/10.3-2021.10/gcc-arm-none-eabi-10.3-2021.10-x86_64-linux.tar.bz2
```

Add its `bin` directory to `PATH`. Newer `arm-none-eabi-gcc` releases usually compile the tree, but boot/MMU/bare-metal linking behavior on hardware should still be validated against the 10.3 build.

### Get the source

```bash
git clone --recursive https://github.com/ZhiYi-R/ExistOS-For-HP39GII.git
cd ExistOS-For-HP39GII
```

If the repository was cloned without submodules:

```bash
git submodule update --init --recursive
```

### Compile

Linux/macOS:

```bash
cmake -S . -B build -DEXISTOS_ENABLE_USB_CHARGING=OFF
cmake --build build --parallel
```

Windows/Ninja:

```powershell
cmake -S . -B build -G Ninja -DEXISTOS_ENABLE_USB_CHARGING=OFF
cmake --build build
```

Main output files:

```text
build/Bootloader/OSLoader.sb   # bootloader / low-level service image
build/System/ExistOS.sys       # main ExistOS image
build/Bootloader/rom.elf       # debug ELF
build/System/sys.elf           # debug ELF
```

### Build-time checks

Run these additional checks:

```bash
cmake --build build --target reg_verify
cmake --build build --target check-memory-layout
cmake --build build --target check-mmu-asm
```

Where:

- `reg_verify` compiles the static assertions for the typed register model;
- `check-memory-layout` verifies that `sys.elf` `.data/.bss` does not overlap the fixed KhiCAS memory range `0x02000000..0x02007FFF`, and that the System ELF has no RWX LOAD segment;
- `check-mmu-asm` verifies that the OSLoader CP15 c1/c2 read-modify-write sequence and the ARM926EJ-S required-one bits do not regress.

On non-Windows hosts you can also validate the host flashing tool:

```bash
cmake --build build --target edb-host
```

## Flashing/installation

The following operations modify calculator Flash memory. Back up important data first.

### Linux permissions

Most Linux systems need the udev rule:

```bash
sudo cp 99-hp39gii.rules /etc/udev/rules.d/
sudo udevadm control --reload-rules
sudo udevadm trigger
```

### ExistOS is already installed

Connect the calculator, then run:

```bash
cmake --build build --target edb_flash_loader
cmake --build build --target edb_flash_sys
```

These targets flash the new OSLoader and the main ExistOS image respectively.

### No working ExistOS on the calculator

1. Remove all batteries so the calculator is fully powered off;
2. hold `ON/C` while connecting USB;
3. the host should detect a HID device with VID:PID `066F:3770`;
4. run:

   ```bash
   cmake --build build --target flash
   ```

   This uses `sbloader` to download `OSLoader.sb` into RAM and run it;
5. after OSLoader starts, use `edb_flash_loader` and `edb_flash_sys` as above to write Flash.

## Basic use

### First boot

On the first boot, the system asks to format the Flash data area. Confirming the format erases ExistOS user data and then enters the main UI.

### System shortcuts

These shortcuts are available in most screens:

```text
ON + F5    erase data / format / recovery menu
ON + +     increase LCD contrast
ON + -     decrease LCD contrast
```

### Accessing internal storage

Hold `F2` before or immediately after power-on to enter USB MSC mode, then connect the calculator to a computer over USB. The internal storage appears as a USB drive. Always safely eject it before disconnecting to avoid filesystem corruption.

### KhiCAS

Select `KhiCAS` in the main UI and press `ENTER`. KhiCAS supports Xcas/Python-style syntax, symbolic computation, plotting, and script editing.

Examples:

```text
plot(sin(x),x)
plot(x^2-2x+1,x=-2..4)
integrate(x^2,x)
integrate(sin(x),x,0,pi)
```

In KhiCAS:

- `ON/C`: clear history;
- `SHIFT + ON/C`: save the session and exit;
- `F1`/`F2`: common command menus;
- `F4`: full command catalog;
- `F6`: file/script menu.

## USB charging

> **Danger: this feature is only for rechargeable NiMH AAAA cells. Never enable it with alkaline cells, non-rechargeable lithium cells, or any other non-rechargeable battery. Incorrect use can cause leakage, overheating, fire, or device damage.**

USB charging is now disabled at compile time by default:

```bash
-DEXISTOS_ENABLE_USB_CHARGING=OFF
```

When disabled:

- the settings UI does not show `Enable Charge`;
- a stale `enable_charge: true` in the configuration file is forced to false while loading;
- saving the configuration never writes `enable_charge: true`;
- the Bootloader charging-control API keeps the hardware in the safe charging-disabled state.

If you fully understand the risk, have confirmed that suitable NiMH cells are installed, and accept responsibility for the experiment, you can explicitly build a charging-enabled firmware:

```bash
cmake -S . -B build-charging -DEXISTOS_ENABLE_USB_CHARGING=ON
cmake --build build-charging --parallel
```

Do not distribute charging-enabled builds to users who may not understand this risk.

## Uninstalling and restoring the stock firmware

Before restoring the official firmware, the whole Flash usually needs to be erased; otherwise the vendor flashing tool may stop during formatting.

Enter the `ON + F5` menu in OSLoader or ExistOS and choose full-chip erase. **This operation is irreversible and erases all data in Flash.** Afterwards power the device on again and restore the official firmware with the vendor tool.

## Developer notes

- The fixed memory layout is part of the System/KhiCAS ABI: `0x02000000..0x02007FFF` is reserved for the KhiCAS 1bpp screen buffer and giac `tab16/tab24/tab48`; System `.data/.bss` currently starts at `0x02008000`. Do not move these ranges without updating the linker script and checks together.
- `Scripts/check_memory_layout.py` is the host-side regression check for that layout.
- The KhiCAS CAS core still uses prebuilt libraries: `External/KhiCAS/libcas.libcpp`, `External/GMP/libgmp.libcpp`, and `External/LibTomMath/libtommath.libcpp`.
- `Tests/host` still contains test sources written for the old directory layout and does not represent the current effective test coverage. Treat the CMake build, `reg_verify`, `check-memory-layout`, and `check-mmu-asm` as the minimum quality gate.
- `default.nix`/`shell.nix` have been statically updated for the current dependencies, but they have no Nix CI or local validation coverage yet; verify them separately before relying on them.

## Contributors

Original and upstream contributors:

<https://github.com/ExistOS-Team/ExistOS-For-HP39GII/graphs/contributors>

Special thanks to giac/Xcas author [parisseb](https://github.com/parisseb).

## License

[GPL-3.0](./LICENSE)
