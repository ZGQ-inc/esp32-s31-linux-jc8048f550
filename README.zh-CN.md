# ESP32-S31 Linux — 启明智显 Guition JC8048F550 分支移植

[English](README.md) | 简体中文

> **原始项目说明：** 本仓库 Fork 自 Marco Müller 的 [**annoyedmilk/esp32-s31-linux**](https://github.com/annoyedmilk/esp32-s31-linux)（基于 `v1.0.0-rc2`），在完整保留原版 `esp32s31`、`coreboard1`、`korvo1` 构建目标的基础上，新增对 **启明智显 Guition `JC8048F550C_I_W_Y`（5.0 寸 800×480 电容屏 ESP32-S31 开发板）** 的板级支持（`BOARD=jc8048f550`）。
>
> **开发板官方资料：** 硬件介绍与参数页面见 [Guition 5.0 寸 ESP32-S31 显示模组页面](https://www.guition.com/esp32s31-display-module-/esp32-s31-5-inch-display-module)。

在乐鑫 ESP32-S31（双核 RV32 @ 320 MHz、512 KiB HP SRAM、16 MiB PSRAM、16 MiB NOR Flash）上运行 Linux 7.3.5 与 OpenSBI 1.9：hart 1 在 PSRAM 中运行 Linux 与 Buildroot 用户空间，hart 0 运行 ESP-Hosted 无线固件（Wi-Fi、蓝牙 LE/传统蓝牙、IEEE 802.15.4 / Thread），开机即可在 800×480 RGB 屏幕上进入 `tty1` `tmux` 终端。

```text
ESP ROM -> ESP-IDF 2nd stage -> loader (hart 0) -> OpenSBI (hart 1) -> Linux (hart 1)
```

底层架构与内存映射详见上游文档 [docs/internals.md](docs/internals.md)（英文）和 [CHANGELOG.md](CHANGELOG.md)。

## 相比原版仓库的适配内容（`BOARD=jc8048f550`）

针对 `JC8048F550C_I_W_Y` 的硬件设计与引脚差异，本分支在引导程序、Linux 设备树、内核配置与根文件系统覆盖层中做了以下适配：

- **5.0 寸 RGB565 显示与背光**：支持 `800×480` 16-bit RGB565 并口屏（`ST7265` / `ST72568P`，24 MHz PCLK，`HSYNC/VSYNC` 脉宽 `4`、前后肩 `8`），高电平使能背光 `GPIO17`（MP3202 EN），并将 `disp_gpio_num` 设为 `-1`。
- **双 Type-C 并存（保留 USB Serial/JTAG）**：JC8048F550 的 LCD 引脚不占用 `GPIO33/34`。本分支在 [Makefile](Makefile) 中将 `FB_UNCACHED`（LCD）与 `USB_CONSOLE`（USB Serial/JTAG）解耦，使带屏运行时仍可同时使用 `USB3` Serial/JTAG 烧录与看串口日志，同时 `USB2` 高速 OTG 口运行在 `host` 主机模式（可接 USB 键盘、鼠标、U 盘或 USB 网卡）。
- **电容触摸（`GT911`）**：在 [board_jc8048f550.c](bootloader/main/board_jc8048f550.c) 初始化阶段对 `TOUCH_RST`（`GPIO60`）输出低/高复位脉冲以锁存 7 位 I2C 地址 `0x5d`，Linux 通过 `I2C0`（`GPIO2`/`GPIO3`）加载 `goodix,gt911` 并暴露 `/dev/input/event0`。
- **板载硬件 RTC（`RX8025`）**：启用 `CONFIG_RTC_DRV_RX8025=y`（`CONFIG_RTC_HCTOSYS` / `SYSTOHC`），在 `I2C0` 地址 `0x32` 注册 `/dev/rtc0`（配合板载 CR1220 纽扣电池座掉电走时）。
- **TF 卡根文件系统与可选 `p4` `/home` 自动挂载**：配置 `SDMMC0` 使用 IO MUX function 4（`CLK=GPIO24`、`CMD=GPIO25`、`D0..D3=GPIO20..23`，`non-removable`，板载 TF 卡座供电常开），并在根文件系统新增 [/etc/init.d/S12home.sh](br2-external/board/esp32s31/rootfs-overlay-jc8048f550/etc/init.d/S12home.sh)：大容量 TF 卡额外划分第 4 分区 `p4`（`ext4`）时自动挂载到 `/home`，无 `p4` 时按原版 3 分区正常启动。
- **裁剪非板载外设**：板载无 WS2812 RGB 灯，因此关闭 `CONFIG_NEW_LEDS` 并移除 Korvo-1 的 `GPIO39` SD 电源控制。

## 开发板硬件参数与引脚映射（`JC8048F550C_I_W_Y`）

硬件资料来源：[Guition 官方 5.0 寸 ESP32-S31 页面](https://www.guition.com/esp32s31-display-module-/esp32-s31-5-inch-display-module) 以及启明智显 `JC8048F550C_I_W_Y` 规格书与原理图（`V1.0` / `V1.2`）。

| 项目 | 硬件规格 |
| --- | --- |
| 型号 / 模组 | 启明智显 Guition `JC8048F550C_I_W_Y`（搭载 `ESP32-S31-WROOM-1`） |
| 处理器与存储 | 双核 RV32 @ 320 MHz，512 KiB HP SRAM，16 MB Flash，16 MB PSRAM |
| 显示屏 | 5.0 寸 IPS TFT LCD，800×480 像素，RGB565 16-bit 并口（`ST7265` / `ST72568P`），有效显示区 108.60×65.60 mm |
| 触摸屏 | 电容触摸 `GT911`（`I2C0` @ `0x5d`，Linux `/dev/input/event0`） |
| 实时时钟 | Epson `RX8025`（`I2C0` @ `0x32`，Linux `/dev/rtc0`）+ CR1220 电池座 |
| 存储卡 | microSD / TF 卡槽（`SDMMC0` 4-bit，存放根文件系统） |
| USB 接口 | Full-Speed Type-C（`USB3` Serial/JTAG 下载与调试口）、High-Speed Type-C（`USB2` OTG 主机口） |
| 扩展与外设 | `BOOT` 按键（`GPIO61`）、`RESET` 按键、2×6 2.54 mm `H1` 排针、`UART0`/`UART1`/`RS-485`/`SH 1.0 I2C` 接口、锂电池接口、ES8389 音频编解码与喇叭接口 |
| 供电 / 尺寸 | 5V（典型约 500 mA），133.0 × 93.0 mm |

### Linux 引脚分配（见 [esp32s31_jc8048f550.dts](linux/arch/riscv/boot/dts/espressif/esp32s31_jc8048f550.dts)）

| 功能模块 | GPIO / 说明 |
| --- | --- |
| RGB565 LCD | `B0..B4`: `36, 37, 38, 39, 46`；`G0..G5`: `7, 35, 51, 50, 49, 48`；`R0..R4`: `4, 5, 0, 1, 6`；`PCLK=40`、`DE=43`、`HSYNC=44`、`VSYNC=45`、`BL=17` |
| `I2C0`（触摸 / RTC） | `SDA=GPIO2`、`SCL=GPIO3`（400 kHz），`TOUCH_RST=GPIO60` |
| microSD（`sdmmc0`） | `D0..D3=GPIO20..23`、`CLK=GPIO24`、`CMD=GPIO25`（IO MUX func 4，`non-removable`） |
| USB Serial/JTAG | `USB_JTAG_N=GPIO33`、`USB_JTAG_P=GPIO34` |
| 用户 GPIO / 按键 | `BOOT=GPIO61`；`2×6 H1` 排针空闲引脚：`GPIO8–15`、`GPIO18–19`（可用 `pinctrl` / `libgpiod` 控制） |
| 其他板载接口 | `UART0=GPIO58/59`（MX 1.25 4P）、`UART1=GPIO52/53`、`PA_CTRL=GPIO42`、`I2S=GPIO16,47,54,55,56`、`BAT_ADC=GPIO57` *（内核未内置音频、RS-485 或电池电量驱动）* |

## 快速开始（`BOARD=jc8048f550`）

| 开发板 | 构建目标 | 根文件系统 | 发布产物 |
| --- | --- | --- | --- |
| **启明智显 JC8048F550C_I_W_Y** | `jc8048f550` | microSD 卡 | `*-jc8048f550-flash.zip`、`*-jc8048f550-sdcard.img.xz` |
| ESP32-S31-WROOM-3-N16R16V 独立模组 | `esp32s31`（默认） | Flash（`squashfs` + UBIFS） | `*-esp32s31-flash.zip` |
| ESP32-S31-Function-CoreBoard-1 | `coreboard1` | U 盘 | `*-coreboard1-flash.zip`、`*-coreboard1-usb.img.xz` |
| ESP32-S31-Korvo-1 | `korvo1` | microSD 卡 | `*-korvo1-flash.zip`、`*-korvo1-sdcard.img.xz` |

1. 从本仓库 [Releases](https://github.com/ZGQ-inc/esp32-s31-linux-jc8048f550/releases) 下载对应构建产物（`*-jc8048f550-flash.zip` 与 `*-jc8048f550-sdcard.img.xz`），或按下方步骤自行编译。
2. 安装经过测试版本的 `esptool`（见 `bootloader/esptool.version`）：
   ```sh
   pip install "esptool==5.5.0"
   ```
   > 若部分 Windows 环境下更新版 `esptool` 通过原生 USB Serial/JTAG 口遇到 `Failed to set baud rate 115200` 报错，请使用 `esptool==5.5.0` 或改用外接 USB-TTL 模块连接板载 `UART0`（`GPIO58/59`）烧录。
3. 连接开发板的 **Full-Speed Type-C（`USB3` Serial/JTAG）**，将 `flash.bin` 烧录到偏移 `0x0`：
   ```sh
   esptool --chip esp32s31 -p PORT -b 921600 --after watchdog-reset write-flash 0x0 flash.bin
   ```
   > **USB Serial/JTAG 复位提示：** ESP32-S31 通过 `USB3` Serial/JTAG 烧录时，`--after hard-reset` 不会清除下载锁存标志，且打开串口时默认拉高 `DTR/RTS` 会再次触发下载模式。建议使用 `--after watchdog-reset`（或手动按板载 `RESET` 键），串口工具打开前应关闭 `DTR/RTS`。
4. 解压 `*-jc8048f550-sdcard.img.xz` 并用 balenaEtcher / `dd` 等工具把 `.img` 写入 TF 卡（**会清空整张卡的数据**），将 TF 卡插入开发板卡槽。
5. 上电或按 `RESET` 启动：
   - 5.0 寸屏幕点亮显示企鹅 Logo 并在 `tty1` 自动免密登录进入 `tmux`（`Alt-F2` 可看内核日志）。
   - **High-Speed Type-C（`USB2`）** 可直接接 USB 键盘、鼠标、U 盘（自动挂载 `/mnt/usb`）或兼容的 USB 网卡。

### 大容量 TF 卡分区提示（可选 `/home` 挂载）

默认 `sdcard.img` 使用 `4 MiB` 对齐 MBR（磁盘签名 `0x45533331`）：
- `p1`（`0x0c` FAT32，64 MiB）：挂载于 `/mnt/sd`，可在电脑上直接拷贝 `wpa_supplicant.conf` 或 `autostart.sh`
- `p2`（`0x83` ext4，默认 512 MiB）：`/` 根文件系统（可用 `resize2fs` 无损扩容）
- `p3`（`0x82` swap，64 MiB）：每次开机由 `/etc/init.d/S05swap.sh` 初始化并挂载

由于 `/etc/default/disk` 与 `S05swap.sh` 约定 `p1`/`p2`/`p3` 分别为 FAT/根分区/swap，如需充分利用 32 GB 等大容量卡，可在扩容 `p2` 并将 `p3` 保持第 3 分区后，将剩余空间建为第 4 主分区 `p4`（ext4），[S12home.sh](br2-external/board/esp32s31/rootfs-overlay-jc8048f550/etc/init.d/S12home.sh) 会在开机时自动将其挂载到 `/home`。

### 常用外设与系统功能

- **触摸屏测试**：`evtest /dev/input/event0` 或运行 `/usr/share/examples/touch.sh`。
- **硬件 RTC**：`hwclock -r` 读取 `RX8025`（`/dev/rtc0`），连网校时后可用 `hwclock -w` 写入芯片（需装入 CR1220 电池实现断电保时）。
- **Wi-Fi / SSH / 蓝牙 / Thread / MQTT / WireGuard / 防火墙**：均沿用上游 [`annoyedmilk/esp32-s31-linux`](https://github.com/annoyedmilk/esp32-s31-linux) 体系：
  ```sh
  wpa_passphrase "<ssid>" "<passphrase>" >> /etc/wpa_supplicant.conf
  /etc/init.d/S40wifi restart
  wpa_cli status
  ```
  也可直接在电脑把 `wpa_supplicant.conf` 放进 TF 卡 `p1`（FAT32 分区）根目录。SSH（Dropbear）仅允许公钥登录（将公钥添加到 `/root/.ssh/authorized_keys`，或构建前放入 `local-overlay/root/.ssh/authorized_keys`）。

## 硬件实测与当前状态

- **已在实机（`ESP32-S31NRV16`，chip rev `v0.0`，16 MB Flash + 16 MB PSRAM）验证通过**：
  - 二级引导 PSRAM（`200 MHz`）与 Linux `320 MHz` 启动
  - `800×480` RGB565 `simple-framebuffer`（`0x50f40000`）显示输出与 `GPIO17` 背光控制
  - `GT911` 电容触摸识别（`Goodix-TS 0-005d: ID 911`，`/dev/input/event0`）
  - `RX8025` RTC 注册（`rtc-rx8025 0-0032`，`/dev/rtc0`）
  - `USB3` Serial/JTAG 烧录与启动串口输出
  - ESP-Hosted 蓝牙初始化与 `/dev/esp_rcp0` 注册
- **已修复并重编镜像（等待用户重刷板子后实机验证 TF 卡启动）**：
  - 已在 [esp32s31_jc8048f550.dts](linux/arch/riscv/boot/dts/espressif/esp32s31_jc8048f550.dts) 中补全 `&sdmmc0` 的 `pinctrl-0 = <&sd_cfg>`（`GPIO20–25` IO MUX function 4 与 CNNT 选择位）及 `non-removable`，并新增 `S12home.sh`；已用 `dtc` 反编译确认 `.dtb` 生效并完成 `flash.bin` / `sdcard.img` 构建。
- **暂未支持的外设**：
  - 板载 `ES8389` 音频编解码/喇叭（`GPIO16/42/47/54–56`）、`RS-485`、电池采样 `BAT_ADC`（`GPIO57`）默认未启用内核驱动。

## 从源码构建

### Linux / WSL2 环境

需要检出 `bootloader/esp-idf.version` 指定的 ESP-IDF 提交、执行 `scripts/patch-esp-idf.sh`、安装 `esp32s31` 工具链及 `esptool==5.5.0`，并安装 Buildroot 所需宿主依赖：

```sh
git clone --recursive https://github.com/ZGQ-inc/esp32-s31-linux-jc8048f550.git
cd esp32-s31-linux-jc8048f550

# 首次需先准备 ~/esp/esp-idf（按 bootloader/esp-idf.version）并打补丁：
# IDF_PATH=~/esp/esp-idf scripts/patch-esp-idf.sh

BOARD=jc8048f550 scripts/ci-build.sh
ESPTOOL="$HOME/.espressif/python_env/idf6.1_py3.14_env/bin/python -m esptool" \
  scripts/package-release.sh "$(make -s version)" jc8048f550
```

编译后的烧录包与 TF 卡压缩包输出到 `build/release/`，原始产物位于 `build/jc8048f550/`。

*(macOS 环境下可使用 `make check && make build BOARD=jc8048f550`，通过 `container/Containerfile` 在 Debian 容器内运行 Buildroot。)*

## 许可证与致谢

- **原始项目：** [`annoyedmilk/esp32-s31-linux`](https://github.com/annoyedmilk/esp32-s31-linux) — Copyright (c) 2026 Marco Müller `<hello@annoyedmilk.ch>`
- **JC8048F550 移植部分：** Copyright (c) 2026 ZGQ Inc. `<zgqinc@gmail.com>`
- **开源协议：** `LICENSE`（MIT）适用于构建系统、脚本与 rootfs 配置文件；`bootloader/` 与 OpenSBI 平台代码采用 `BSD-2-Clause`、`bootloader/components/esp_hosted/` 采用 `Apache-2.0`、`linux/` 驱动与设备树采用 `GPL-2.0`、`shared/esp32s31-hosted-shm.h` 采用 `GPL-2.0 OR Apache-2.0`、`tools/pinctrl/pinctrl.c` 采用 `BSD-3-Clause`（Raspberry Pi Ltd），各补丁目录沿用对应上游软件许可证。
