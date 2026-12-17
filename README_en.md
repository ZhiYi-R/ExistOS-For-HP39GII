# ExistOS-For-HP39GII

[中文 README](./README.md)

An open-source firmware project for the HP39GII calculator. `ZhiYi-R/ExistOS-For-HP39GII` is an experimental refactoring fork of [ExistOS-Team/ExistOS-For-HP39GII](https://github.com/ExistOS-Team/ExistOS-For-HP39GII).

> **Important**: flashing custom firmware carries the risk of data loss or bricking the device. Back up important data and keep a recovery path available.

## Current branch status

Main changes in this fork:

- Bootloader and HAL use C++20, a type-safe register model, and static driver classes;
- System code calls LLAPI through inline C++ wrapper functions;
- KhiCAS GUI is compiled from source with Chinese menu and command help text;
- Build-time scripts generate a compact CJK glyph table from GNU Unifont and embed it in `.rodata`;
- Standalone MicroPython, Emu48, LittleFS, and QuickLZ have been removed; KhiCAS is the built-in user application;
- The giac/GMP/libtommath CAS core links prebuilt static libraries (`External/KhiCAS/libcas.libcpp`, `External/GMP/libgmp.libcpp`, and `External/LibTomMath/libtommath.libcpp`).

## Feature overview

Low-level and system features:

- STMP3770 boot, clocks, interrupts, timers, RTC, and GPIO keyboard scanning;
- 256-level grayscale LCD driver;
- NAND/GPMI driver and dhara FTL;
- FatFs filesystem;
- FreeRTOS multitasking;
- MMU virtual memory and ZRAM compressed swap (experimental);
- USB CDC serial debug console and USB MSC mass-storage mode;
- LLAPI/SWI system service interface;
- KhiCAS computer-algebra application.

USB NiMH battery charging is disabled at compile time by default (see “USB charging” below).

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

Add its `bin` directory to `PATH`. CI builds with GCC ARM Embedded 10.3-2021.10, which is the validated toolchain baseline for hardware testing.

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
cmake --build build --target host-tests
```

Where:

- `reg_verify` compiles the `static_assert` checks for the typed register model;
- `check-memory-layout` verifies that `sys.elf` `.data`/`.bss` does not overlap the fixed KhiCAS range `0x02000000..0x02007FFF` and that `sys.elf` has no writable+executable (`RWX`) `LOAD` segment;
- `check-mmu-asm` verifies the OSLoader CP15 c1/c2 read-modify-write sequences and ARM926EJ-S CP15 c1 SBO bits (`[6:3]`).
- `host-tests` builds and runs host regression tests for flash bounds, FatFs initialization and formatting, VROM mappings, and UI drawing.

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

- The fixed memory layout is part of the System/KhiCAS ABI: `0x02000000..0x02007FFF` is reserved for the KhiCAS 1bpp screen buffer and giac `tab16`/`tab24`/`tab48`; System `.data`/`.bss` starts at `0x02008000`. Keep `Script/sys_ld.script.in` and `Scripts/check_memory_layout.py` aligned when changing these ranges.
- `Scripts/check_memory_layout.py` validates the ELF memory layout on the build host.
- The KhiCAS CAS core links prebuilt libraries: `External/KhiCAS/libcas.libcpp`, `External/GMP/libgmp.libcpp`, and `External/LibTomMath/libtommath.libcpp`.
- `Tests/host` contains CMake/CTest regression tests and is run with `cmake --build build --target host-tests`.
- `default.nix` and `shell.nix` declare the current build dependencies for Nix.

## Contributors

Original and upstream contributors:

<https://github.com/ExistOS-Team/ExistOS-For-HP39GII/graphs/contributors>

Special thanks to giac/Xcas author [parisseb](https://github.com/parisseb).

## License

[GPL-3.0](./LICENSE)
