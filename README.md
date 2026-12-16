# ExistOS-For-HP39GII

[English README](./README_en.md)

一个面向 HP39GII 的开源固件项目。本仓库是 `ZhiYi-R/ExistOS-For-HP39GII` fork，基于 ExistOS-Team 原项目继续实验；上游项目地址为 <https://github.com/ExistOS-Team/ExistOS-For-HP39GII>。

> **重要提示**：这是一个研究/重构分支，不是上游稳定版本的简单复制。刷写自定义固件有风险，请先确认自己能够承受设备变砖、数据丢失等后果，并保留恢复手段。

## 当前分支状态

本 fork 当前的主要特点是：

- Bootloader/HAL 正在向 C++20、类型安全寄存器模型和静态驱动接口迁移；
- System 侧使用零开销 C++ LLAPI facade；
- KhiCAS GUI 从源码编译，并包含中文菜单/帮助文本；
- CJK 字形不再依赖旧的完整 HZK 字库二进制，而是在构建时从 GNU Unifont 生成压缩字形表；
- MicroPython 独立应用、Emu48、LittleFS、QuickLZ 等旧模块已经移除；
- 目前系统应用主要是 KhiCAS；
- giac/GMP/libtommath 的 CAS 核心仍以预编译二进制库形式链接，尚不能完全从源码复现。

因此，本文档只描述**当前仓库的真实状态**。旧版本 README 中关于 MicroPython 独立应用、Emu48、旧构建目录和 sys_signer 的内容已不再适用。

## 功能概览

已实现的主要底层功能包括：

- STMP3770 启动、时钟、中断、定时器、RTC 和 GPIO 键盘；
- 256 级灰度 LCD 驱动；
- NAND/GPMI 驱动和 dhara FTL；
- FatFs 文件系统；
- FreeRTOS 多任务；
- MMU 虚拟内存、ZRAM/压缩交换支持；
- USB MSC/CDC/HID 复合功能；
- USB 大容量存储模式；
- LLAPI/SWI 系统服务接口；
- KhiCAS 代数计算应用。

实验性/受限功能：

- USB 镍氢电池充电：**默认编译为关闭**，详见下文“USB 充电”；
- 内存交换/压缩：仍属于实验性功能；
- 新版 GCC 可以完成编译，但 OSLoader 实机运行仍建议以 GCC ARM Embedded 10.3 为基准验证。

## 构建

### 依赖

需要准备：

- CMake 3.16 或更高版本；
- make 或 Ninja；
- ARM 裸机工具链 `arm-none-eabi-gcc`（推荐 10.3-2021.10）；
- 主机 C/C++ 编译器；
- Python 3.10+；
- [`uv`](https://docs.astral.sh/uv/)，用于运行字形生成脚本；
- `pkg-config`；
- libusb 1.0 开发文件；
- Crypto++ 开发文件。

Debian/Ubuntu 示例：

```bash
sudo apt-get update
sudo apt-get install -y cmake make g++ gcc-arm-none-eabi pkg-config \
  libusb-1.0-0-dev libcrypto++-dev python3 python3-pip wget bzip2
python3 -m pip install --user uv
```

Fedora 示例（包名可能随版本略有差异）：

```bash
sudo dnf install cmake make gcc-c++ arm-none-eabi-gcc pkgconf-pkg-config \
  libusb1-devel crypto++-devel python3 uv
```

Windows 需要安装 ARM GCC、CMake、Ninja 和 uv，并确保它们在 `PATH` 中。Windows 下使用仓库内预编译的 `edb.exe`、`elftosb.exe` 和 `sb_loader.exe`；非 Windows 平台会在构建目录中自动编译主机侧 `edb` 和 `sbtools`。

推荐下载并解压 GCC ARM Embedded 10.3：

```text
https://developer.arm.com/-/media/Files/downloads/gnu-rm/10.3-2021.10/gcc-arm-none-eabi-10.3-2021.10-x86_64-linux.tar.bz2
```

然后将其 `bin` 目录加入 `PATH`。新版 `arm-none-eabi-gcc` 通常也能完成编译，但启动/MMU/裸机链接相关的实机行为仍应以 10.3 构建为准。

### 获取源码

```bash
git clone --recursive https://github.com/ZhiYi-R/ExistOS-For-HP39GII.git
cd ExistOS-For-HP39GII
```

如果已经克隆但没有初始化子模块：

```bash
git submodule update --init --recursive
```

### 编译

Linux/macOS：

```bash
cmake -S . -B build -DEXISTOS_ENABLE_USB_CHARGING=OFF
cmake --build build --parallel
```

Windows/Ninja：

```powershell
cmake -S . -B build -G Ninja -DEXISTOS_ENABLE_USB_CHARGING=OFF
cmake --build build
```

主要输出文件：

```text
build/Bootloader/OSLoader.sb   # 引导程序/底层服务镜像
build/System/ExistOS.sys       # ExistOS 主系统镜像
build/Bootloader/rom.elf       # 调试用 ELF
build/System/sys.elf           # 调试用 ELF
```

### 构建时检查

可执行以下额外检查：

```bash
cmake --build build --target reg_verify
cmake --build build --target check-memory-layout
cmake --build build --target check-mmu-asm
```

其中：

- `reg_verify` 编译类型化寄存器模型的静态断言；
- `check-memory-layout` 检查 `sys.elf` 的 `.data/.bss` 不与 KhiCAS 固定内存区 `0x02000000..0x02007FFF` 重叠，并检查 System ELF 不存在 RWX LOAD 段；
- `check-mmu-asm` 检查 OSLoader 中 CP15 c1/c2 的读-改-写序列和 ARM926EJ-S 必需保留位没有回归。

非 Windows 平台还可以单独验证主机刷写工具：

```bash
cmake --build build --target edb-host
```

## 刷写/安装

以下操作会修改计算器 Flash。请先备份重要数据。

### Linux 权限

大多数 Linux 系统需要安装 udev 规则：

```bash
sudo cp 99-hp39gii.rules /etc/udev/rules.d/
sudo udevadm control --reload-rules
sudo udevadm trigger
```

### 已经安装过 ExistOS

连接计算器后：

```bash
cmake --build build --target edb_flash_loader
cmake --build build --target edb_flash_sys
```

这会分别刷入新的 OSLoader 和 ExistOS 主系统。

### 计算器上没有可运行的 ExistOS

1. 卸下所有电池，使计算器完全断电；
2. 按住 `ON/C` 不放，同时连接 USB；
3. 电脑应能识别 VID:PID 为 `066F:3770` 的 HID 设备；
4. 执行：

   ```bash
   cmake --build build --target flash
   ```

   该命令通过 `sbloader` 把 `OSLoader.sb` 下载到 RAM 中运行；
5. OSLoader 启动后，再用上面的 `edb_flash_loader` 和 `edb_flash_sys` 写入 Flash。

## 基本使用

### 初次启动

首次启动时系统会提示格式化 Flash 数据区。确认后进入主界面。文件系统格式化会清除计算器中的 ExistOS 用户数据。

### 系统快捷键

以下快捷键在多数界面可用：

```text
ON + F5    清除数据/格式化/恢复菜单
ON + +     增加屏幕对比度
ON + -     降低屏幕对比度
```

### 访问内部存储

在开机前或开机后立即按住 `F2`，进入 USB MSC Mode，然后通过 USB 连接电脑。此时电脑会把计算器内部存储识别为 U 盘。操作完成后务必安全弹出，避免文件系统损坏。

### KhiCAS

主界面选择 `KhiCAS` 并按 `ENTER` 启动。KhiCAS 支持 Xcas/Python 风格语法、符号计算、绘图和脚本编辑。

常用示例：

```text
plot(sin(x),x)
plot(x^2-2x+1,x=-2..4)
integrate(x^2,x)
integrate(sin(x),x,0,pi)
```

在 KhiCAS 中：

- `ON/C`：清除历史记录；
- `SHIFT + ON/C`：保存会话并退出；
- `F1`/`F2`：常用命令菜单；
- `F4`：完整命令目录；
- `F6`：文件/脚本相关菜单。

## USB 充电

> **危险：此功能只适用于可充电镍氢 AAAA 电池。绝不能在安装碱性电池、一次性锂电池或其他不可充电电池时启用。错误使用可能导致漏液、过热、起火或设备损坏。**

当前版本默认在编译期彻底关闭 USB 充电：

```bash
-DEXISTOS_ENABLE_USB_CHARGING=OFF
```

关闭时：

- 设置界面不会显示 `Enable Charge`；
- 即使配置文件里残留 `enable_charge: true`，加载后也会被强制视为关闭；
- 保存配置时不会写入 `enable_charge: true`；
- Bootloader 中的充电控制 API 会把硬件保持在关闭充电的安全状态。

如果完全理解风险、确认使用的是合适镍氢电池，并且愿意自行承担后果，可以显式构建实验版本：

```bash
cmake -S . -B build-charging -DEXISTOS_ENABLE_USB_CHARGING=ON
cmake --build build-charging --parallel
```

请不要把充电版固件分发给不了解风险的最终用户。

## 卸载并刷回原生系统

刷回原厂系统前通常需要擦除整片 Flash，否则原厂刷机工具可能卡在格式化阶段。

在 OSLoader 或 ExistOS 中进入 `ON + F5` 菜单，选择全盘擦除。**该操作不可撤销，Flash 中全部数据都会丢失。**完成后重新上电，并使用原厂工具恢复官方固件。

## 开发者说明

- 固定内存布局是 System/KhiCAS 的 ABI 约束：`0x02000000..0x02007FFF` 保留给 KhiCAS 1bpp 屏幕缓冲和 giac `tab16/tab24/tab48`，System `.data/.bss` 当前从 `0x02008000` 开始；不要在不检查链接脚本的情况下移动这些区域。
- `Scripts/check_memory_layout.py` 是防止该布局回归的 host-side 检查。
- KhiCAS CAS 核心目前仍使用预编译库：`External/KhiCAS/libcas.libcpp`、`External/GMP/libgmp.libcpp` 和 `External/LibTomMath/libtommath.libcpp`。
- `Tests/host` 中仍存在一些面向旧目录结构的测试源码，不能代表当前树的有效测试状态；请以当前 CMake 构建、`reg_verify`、`check-memory-layout` 和 `check-mmu-asm` 为最低质量门。
- `default.nix`/`shell.nix` 已按当前依赖做静态修正，但当前没有 Nix CI 或本机验证记录；正式使用前请在 Nix 环境中单独验证。

## 贡献者

原项目及上游贡献者见：

<https://github.com/ExistOS-Team/ExistOS-For-HP39GII/graphs/contributors>

特别感谢 giac/Xcas 作者 [parisseb](https://github.com/parisseb)。

## 许可协议

[GPL-3.0](./LICENSE)
