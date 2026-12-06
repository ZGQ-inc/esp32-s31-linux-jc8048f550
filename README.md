# ESP32-S31 Linux — Guition JC8048F550 Fork

English | [简体中文](README.zh-CN.md)

> **Upstream Project:** This repository is a fork of [**annoyedmilk/esp32-s31-linux**](https://github.com/annoyedmilk/esp32-s31-linux) by Marco Müller (based on `v1.0.0-rc2`), adding dedicated board support (`BOARD=jc8048f550`) for the **Guition JC8048F550C_I_W_Y** 5.0" smart display module while preserving the original `esp32s31`, `coreboard1`, and `korvo1` targets.
>
> **Board Documentation:** Official product information for the **Guition 5.0-inch ESP32-S31 Display Module (`JC8048F550C_I_W_Y`)** is on the [Guition product page](https://www.guition.com/esp32s31-display-module-/esp32-s31-5-inch-display-module).

Linux 7.3.5 and OpenSBI 1.9 on the Espressif ESP32-S31 (two RV32 harts at 320 MHz, 512 KiB SRAM, 16 MiB PSRAM, 16 MiB NOR flash). Linux runs on hart 1 in PSRAM while hart 0 runs the ESP-Hosted radio firmware for Wi-Fi, Bluetooth LE/BR/EDR, and IEEE 802.15.4 / Thread, booting a Buildroot userspace (`tmux` on the 800×480 RGB panel, `wpa_supplicant`, BlueZ, Dropbear SSH, WireGuard, OpenThread, MicroPython, Lua, and more).

```text
ESP ROM -> ESP-IDF 2nd stage -> loader (hart 0) -> OpenSBI (hart 1) -> Linux (hart 1)
```

For architecture and memory-map details from upstream, see [docs/internals.md](docs/internals.md) and [CHANGELOG.md](CHANGELOG.md).

## What this fork adds for JC8048F550

Compared with the upstream `korvo1` target, `BOARD=jc8048f550` adapts the bootloader, Linux Device Tree, kernel config, and Buildroot overlay for the Guition `JC8048F550C_I_W_Y`:

- **Display (`simple-framebuffer` + `gpio-backlight`)**: `800×480` 16-bit RGB565 panel (`ST7265` / `ST72568P`) driven at 24 MHz PCLK (`HSYNC/VSYNC` pulse `4`, back/front porch `8`), active-high backlight enable on `GPIO17` (`MP3202 EN`), without Korvo-1's shared-pin conflict on `GPIO33/34`.
- **Dual Type-C USB preserved**: Keeps `USB3` USB Serial/JTAG (`GPIO33/34`) active alongside the LCD framebuffer (`FB_UNCACHED=1` + `USB_CONSOLE=1` decoupled in [Makefile](Makefile)), while `USB2` High-Speed OTG runs in `host` mode (`usb0`, `dr_mode = "host"`).
- **Capacitive Touch (`GT911`)**: Pulses `TOUCH_RST` (`GPIO60`) in [board_jc8048f550.c](bootloader/main/board_jc8048f550.c) so `GT911` latches 7-bit I2C address `0x5d` on `I2C0` (`GPIO2`/`GPIO3`), exposing `/dev/input/event0` (`goodix,gt911`).
- **Onboard Hardware RTC (`RX8025`)**: Enables `CONFIG_RTC_DRV_RX8025=y` with `hctosys`/`systohc` at `0x32` on `I2C0` (`/dev/rtc0`, backed by the CR1220 coin-cell holder).
- **microSD Rootfs & Optional `/home` Partition**: Configures `SDMMC0` on IO MUX function 4 (`CLK=GPIO24`, `CMD=GPIO25`, `D0..D3=GPIO20..23`, `non-removable`), plus [/etc/init.d/S12home.sh](br2-external/board/esp32s31/rootfs-overlay-jc8048f550/etc/init.d/S12home.sh) which automatically mounts partition `p4` (`ext4`) to `/home` when present while remaining compatible with standard 3-partition `sdcard.img` layouts.
- **No Korvo-1 LED/power assumptions**: Disables `CONFIG_NEW_LEDS` (no WS2812 on board) and drops Korvo-1's `GPIO39` SD power hog (`TF_VCC` is enabled on-board).

## Hardware overview & pinout (`JC8048F550C_I_W_Y`)

Reference: [Guition 5.0-inch ESP32-S31 Module](https://www.guition.com/esp32s31-display-module-/esp32-s31-5-inch-display-module) and Guition `JC8048F550C_I_W_Y` datasheet/schematic (`V1.0` / `V1.2`).

| Parameter | Specification |
| --- | --- |
| SKU / Module | Guition `JC8048F550C_I_W_Y` (`ESP32-S31-WROOM-1`) |
| CPU / Memory | Dual-core RV32 @ 320 MHz, 512 KiB HP SRAM, 16 MB Flash, 16 MB PSRAM |
| Display | 5.0" IPS TFT LCD, 800×480 px, 16-bit RGB565 (`ST7265` / `ST72568P`), active area 108.60×65.60 mm |
| Touch | Capacitive `GT911` (`I2C0` @ `0x5d`, `/dev/input/event0`) |
| RTC | Epson `RX8025` (`I2C0` @ `0x32`, `/dev/rtc0`) with CR1220 battery holder |
| Storage | microSD / TF card slot (`SDMMC0` 4-bit, boot/rootfs) |
| USB | 1× Full-Speed Type-C (`USB3` Serial/JTAG), 1× High-Speed Type-C (`USB2` OTG Host) |
| Headers & Buttons | `BOOT` (`GPIO61`), `RESET`, 2×6 2.54 mm `H1` GPIO header, `UART0`/`UART1`/`RS-485`/`SH 1.0 I2C`, battery & speaker connectors, `ES8389` audio codec |
| Power / Size | 5V (~500 mA typ.), 133.0 × 93.0 mm |

### Pin mapping in Linux ([esp32s31_jc8048f550.dts](linux/arch/riscv/boot/dts/espressif/esp32s31_jc8048f550.dts))

| Subsystem | GPIOs / Details |
| --- | --- |
| RGB565 LCD | `B0..B4`: `36, 37, 38, 39, 46`; `G0..G5`: `7, 35, 51, 50, 49, 48`; `R0..R4`: `4, 5, 0, 1, 6`; `PCLK=40`, `DE=43`, `HSYNC=44`, `VSYNC=45`, `BL=17` |
| `I2C0` (`GT911`, `RX8025`) | `SDA=GPIO2`, `SCL=GPIO3` (400 kHz), `TOUCH_RST=GPIO60` |
| microSD (`sdmmc0`) | `D0..D3=GPIO20..23`, `CLK=GPIO24`, `CMD=GPIO25` (IO MUX func 4, `non-removable`) |
| USB Serial/JTAG | `USB_JTAG_N=GPIO33`, `USB_JTAG_P=GPIO34` (kept enabled as secondary console) |
| User GPIOs / Buttons | `BOOT=GPIO61`; `2×6 H1` header: `GPIO8–15`, `GPIO18–19` (`gpioget`/`gpioset`/`gpiomon`/`pinctrl`) |
| Serial & Board Misc | `UART0=GPIO58/59` (MX 1.25 4P + console), `UART1=GPIO52/53`, `PA_CTRL=GPIO42`, `I2S=GPIO16,47,54,55,56`, `BAT_ADC=GPIO57` *(on-board PCB peripherals without kernel audio/RS-485/ADC drivers)* |

## Quick start (`BOARD=jc8048f550`)

All supported boards (`esp32s31`, `coreboard1`, `korvo1`, `jc8048f550`) build from the same tree:

| Board | Build target | Root | Release files |
| --- | --- | --- | --- |
| **Guition JC8048F550C_I_W_Y** | `jc8048f550` | microSD card | `*-jc8048f550-flash.zip`, `*-jc8048f550-sdcard.img.xz` |
| ESP32-S31-WROOM-3-N16R16V module alone | `esp32s31` (default) | flash (`squashfs` + UBIFS) | `*-esp32s31-flash.zip` |
| ESP32-S31-Function-CoreBoard-1 | `coreboard1` | USB stick | `*-coreboard1-flash.zip`, `*-coreboard1-usb.img.xz` |
| ESP32-S31-Korvo-1 | `korvo1` | microSD card | `*-korvo1-flash.zip`, `*-korvo1-sdcard.img.xz` |

1. Download `*-jc8048f550-flash.zip` and `*-jc8048f550-sdcard.img.xz` from this fork's [Releases](https://github.com/ZGQ-inc/esp32-s31-linux-jc8048f550/releases) page (or build from source below).
2. Install the tested `esptool` version (pinned in `bootloader/esptool.version`):
   ```sh
   pip install "esptool==5.5.0"
   ```
   *(Note: some Windows USB-Serial/JTAG CDC drivers reject `115200` baud in newer `esptool` releases; `esptool==5.5.0` works cleanly, or you can flash via `UART0`.)*
3. Connect the board's **Full-Speed Type-C** port (`USB3` Serial/JTAG) — or an external USB-TTL adapter to the `UART0` header — and flash `flash.bin` at `0x0`:
   ```sh
   esptool --chip esp32s31 -p PORT -b 921600 --after watchdog-reset write-flash 0x0 flash.bin
   ```
   > **USB Serial/JTAG reset note:** On ESP32-S31 `USB3` Serial/JTAG, `--after hard-reset` can leave the download latch asserted, and opening the COM port with `DTR=1, RTS=1` triggers ROM download mode. Use `--after watchdog-reset` (or press the physical Reset button) and set `dtr=False, rts=False` in your serial terminal if using the Type-C JTAG port.
4. Decompress `*-jc8048f550-sdcard.img.xz` and write the raw `.img` to a microSD card (with balenaEtcher, `dd`, etc.; **all data on the card is erased**). Insert the card into the TF slot before powering on.
5. Power on or reset the board:
   - The 5.0" LCD turns on with the Tux logo and auto-logs into a `tmux` session on `tty1` (`Alt-F2` switches to kernel messages on `tty2`).
   - Connect a USB keyboard/mouse/drive to the **High-Speed Type-C** (`USB2` host) port (via Type-C OTG adapter/hub).

### Large microSD card partitioning (optional `/home` on `p4`)

The stock `sdcard.img` uses MBR signature `0x45533331` with three `4 MiB`-aligned partitions:
- `p1` (`0x0c` FAT32, 64 MiB): mounted on `/mnt/sd` for easy configuration transfer from a PC (`wpa_supplicant.conf`, `autostart.sh`)
- `p2` (`0x83` ext4, 512 MiB default): `/` root filesystem (expandable offline with `resize2fs`)
- `p3` (`0x82` swap, 64 MiB): formatted and activated on every boot by `/etc/init.d/S05swap.sh`

Because `/etc/default/disk` and `S05swap.sh` expect `p1` (FAT), `p2` (`/`), and `p3` (swap) in slots 1–3, you can resize `p2` and add a fourth `ext4` partition `p4` at the end of a large card (e.g. half `/` and half `/home` on a 32 GB card). [/etc/init.d/S12home.sh](br2-external/board/esp32s31/rootfs-overlay-jc8048f550/etc/init.d/S12home.sh) detects `/dev/mmcblk0p4` at boot and mounts it on `/home`.

### RTC, Touch, Wi-Fi, SSH & Userspace

- **Touchscreen**: `evtest /dev/input/event0` or `/usr/share/examples/touch.sh`.
- **Hardware RTC**: `hwclock -r` reads `RX8025` (`/dev/rtc0`), `hwclock -w` writes current system time to the RTC (install a CR1220 battery to preserve time across power loss).
- **Wi-Fi / SSH / Bluetooth / Thread / MQTT / WireGuard / Firewall**: Identical to upstream [`annoyedmilk/esp32-s31-linux`](https://github.com/annoyedmilk/esp32-s31-linux):
  ```sh
  wpa_passphrase "<ssid>" "<passphrase>" >> /etc/wpa_supplicant.conf
  /etc/init.d/S40wifi restart
  wpa_cli status
  ```
  You can also place `wpa_supplicant.conf` on `p1` (FAT32, `/mnt/sd`) from your computer so it connects automatically on first boot. SSH (`dropbear`) requires an SSH public key in `/root/.ssh/authorized_keys` (or in `local-overlay/root/.ssh/authorized_keys` before building).

## Hardware verification status

- **Verified on real hardware (`ESP32-S31NRV16`, chip rev `v0.0`, 16 MB Flash, 16 MB PSRAM)**:
  - Bootloader PSRAM init (`200 MHz`) and `320 MHz` Linux boot
  - `800×480` RGB565 `simple-framebuffer` (`0x50f40000`) & `GPIO17` backlight
  - `GT911` capacitive touch controller (`Goodix-TS 0-005d: ID 911`, `/dev/input/event0`)
  - `RX8025` RTC (`rtc-rx8025 0-0032`, `/dev/rtc0`)
  - `USB3` Serial/JTAG flashing and console output
  - ESP-Hosted Bluetooth init and `/dev/esp_rcp0` registration
- **Fixed in source & rebuilt (pending post-rebuild hardware boot check)**:
  - Added missing `pinctrl-0 = <&sd_cfg>` (IO MUX function 4 on `GPIO20–25` + `CNNT` select) and `non-removable` to `&sdmmc0` in [esp32s31_jc8048f550.dts](linux/arch/riscv/boot/dts/espressif/esp32s31_jc8048f550.dts), plus [S12home.sh](br2-external/board/esp32s31/rootfs-overlay-jc8048f550/etc/init.d/S12home.sh) for `p4` `/home` auto-mount. Verified compiled DTB via `dtc` and built `flash.bin` / `sdcard.img`.
- **Not supported out-of-the-box**:
  - `ES8389` audio codec / speaker (`GPIO16/42/47/54–56`), `RS-485`, `BAT_ADC` (`GPIO57`), and camera interfaces have no kernel drivers enabled in this build.

## Build from source

### Linux / WSL2 host

Requires ESP-IDF checked out at the commit in `bootloader/esp-idf.version`, patched with `scripts/patch-esp-idf.sh`, ESP-IDF `esp32s31` tools installed, `esptool==5.5.0`, and standard Buildroot host packages:

```sh
git clone --recursive https://github.com/ZGQ-inc/esp32-s31-linux-jc8048f550.git
cd esp32-s31-linux-jc8048f550

# First time only: prepare ESP-IDF at ~/esp/esp-idf per bootloader/esp-idf.version
# IDF_PATH=~/esp/esp-idf scripts/patch-esp-idf.sh

BOARD=jc8048f550 scripts/ci-build.sh
ESPTOOL="$HOME/.espressif/python_env/idf6.1_py3.14_env/bin/python -m esptool" \
  scripts/package-release.sh "$(make -s version)" jc8048f550
```

Release archives are generated in `build/release/` (`*-jc8048f550-flash.zip`, `*-jc8048f550-sdcard.img.xz`, `SHA256SUMS`), and individual artifacts in `build/jc8048f550/`.

*(On macOS, `make check && make build BOARD=jc8048f550` builds the Buildroot userspace inside the Debian container image from `container/Containerfile`.)*

## License & credits

- **Original project:** [`annoyedmilk/esp32-s31-linux`](https://github.com/annoyedmilk/esp32-s31-linux) — Copyright (c) 2026 Marco Müller `<hello@annoyedmilk.ch>`
- **JC8048F550 board port:** Copyright (c) 2026 ZGQ Inc. `<zgqinc@gmail.com>`
- **Licenses:** `LICENSE` (MIT) applies to the build system, scripts, and rootfs files; `bootloader/` and OpenSBI platform files carry `BSD-2-Clause`, `bootloader/components/esp_hosted/` is `Apache-2.0`, `linux/` modifications and device trees are `GPL-2.0`, `shared/esp32s31-hosted-shm.h` is `GPL-2.0 OR Apache-2.0`, `tools/pinctrl/pinctrl.c` is `BSD-3-Clause` (Raspberry Pi Ltd), and patch files inherit the license of the software they modify.
