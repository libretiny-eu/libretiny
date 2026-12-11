# Beken BK7236

## Introduction

Beken BK7236 is a Wi-Fi 6 and BLE microcontroller. Tuya sells it as "T3" in the T3 series of modules (T3-U, T3-2S,
T3-3S, T3-M, T3-E2 and others). LibreTiny builds it on Beken's ARMINO SDK, not on the BDK used for BK7231.

Features:

- ARMv8-M CPU (Cortex-M33 compatible, up to 320 MHz; LibreTiny runs it at the SDK default)
- 640 KiB SRAM
- 4 MiB SPI flash in the package, with XiP
- 802.11b/g/n/ax Wi-Fi
- Bluetooth LE (not supported by LibreTiny)

Resources:

- [Tuya T3-U](https://developer.tuya.com/en/docs/iot/T3-U-Module-Datasheet?id=Kdd4pzscwf0il) : module datasheet
- [Tuya T3-2S](https://developer.tuya.com/en/docs/iot/T3-2S-Module-Datasheet?id=Ke4h1uh9ect1s) : module datasheet
- [Tuya T3-3S](https://developer.tuya.com/en/docs/iot/T3-3S-Module-Datasheet?id=Kdhkyow9fuplc) : module datasheet
- [Tuya T3-M](https://developer.tuya.com/en/docs/iot/T3-M-Moudule-Datasheet?id=Ke6h0cjl4ie54) : module datasheet
- [Tuya T3-E2](https://developer.tuya.com/en/docs/iot/T3-E2-Module-Datasheet?id=Kdirs4kx3uotg) : module datasheet

!!! note
	Until the port is merged, the ARMINO SDK and its lwIP port are installed from the porting repositories:
	[bavci1988/bk7236-sdk](https://github.com/bavci1988/bk7236-sdk) (`armino-v2.2.1`) and
	[bavci1988/libretiny-lwip](https://github.com/bavci1988/libretiny-lwip) (`armino-v2.2.1-port`).

## Finding your board

{%
	include-markdown "../../inc/find-board.md"
%}

---

## Flashing

{%
	include-markdown "../../inc/flashing-note.md"
%}

BK7236 has three UART ports. LibreTiny numbers them like the datasheet and Tuya:

Port               | Pins       | Use
-------------------|------------|--------------------------------------------------------------
`Serial0` (UART0)  | P10 / P11  | flashing; on Tuya modules also the UART of the device's MCU
`Serial1` (UART1)  | P0 / P1    | log output of Tuya's firmware ("TX1"/"RX1" on Tuya modules)
`Serial2` (UART2)  | P40 / P41  | free (not on every module)

LibreTiny prints its log to UART0 by default, like the SDK. On devices where UART0 talks to an MCU, move the log to
UART1 (`LT_UART_DEFAULT_PORT=1`, in ESPHome `uart_port: 1` under `framework:`).

!!! note
	On Tuya devices with an MCU (e.g. a thermostat), UART0 is shared with the MCU. Disconnect it or hold it in reset
	while flashing.

### Wiring

Connect UART0 of the BK7236 to the USB-TTL adapter:

PC  | BK7236
----|-----------------------
RX  | TX0 (GPIO11 / P11)
TX  | RX0 (GPIO10 / P10)
GND | GND

{%
	include-markdown "../../inc/uart-power.md"
%}

{%
	include-markdown "../../inc/uart-cen.md"
%}

The download mode is entered when the chip communicates with the flasher program. Hence, the first step is running the
flasher program (described below). While the program is trying to establish communication, **the chip has to be
rebooted**: bridge the CEN pin to GND with a wire for a moment, or toggle the 3.3V power.

!!! danger
	On BK7236, the download mode is part of the bootloader in the flash, not of a ROM. If the bootloader is erased or
	damaged, the chip can only be recovered with an SPI flash programmer.

### Partition layout

{%
	include-markdown "../../inc/partition-layout.md"
%}

The boards use the SDK's default layout, which is also the one of Tuya's firmware:

Partition     | Offset     | Size      | Content
--------------|------------|-----------|---------------------------------------------
bootloader    | `0x000000` | 68 KiB    | bootloader (kept, see below)
app           | `0x011000` | 2312 KiB  | application
download      | `0x253000` | 1564 KiB  | OTA image
kvs           | `0x3DA000` | 32 KiB    | key-value storage
userdata      | `0x3E2000` | 104 KiB   | user data
calibration   | `0x3FE000` | 4 KiB     | RF calibration (device-specific)
net           | `0x3FF000` | 4 KiB     | network data

Bootloader and app partitions contain a CRC16 every 32 bytes; offsets and sizes are physical flash addresses,
including these bytes.

LibreTiny does not build a bootloader. It needs the bootloader that is already on the chip (Tuya's firmware ships the
SDK's bootloader). Don't erase the first 68 KiB of the flash, and make a backup of the whole flash, including the
RF calibration, before flashing the first time.

### OTA

An OTA update writes the new application, in the SDK's "diff2ya" format (full image, not a difference), into the
download partition. On the next boot, the bootloader checks it and copies it into the app partition.

### Flashing

The recommended tool to flash (or dump firmware) is `ltchiptool`.

!!! warning
	BK7236 support in `ltchiptool` (and in `bk7231tools`, which it uses for Beken chips) is being submitted
	separately. Until it is released, use a version of `ltchiptool` that has it.

**Read [Using ltchiptool](../../flashing/tools/ltchiptool.md) to learn the flashing procedure**

## Firmware output files

These files are present in the build directory after successful compilation:

File                                | Description
------------------------------------|------------------------------------------------------------
**firmware.uf2**                    | **UF2 package for UART and OTA upload**
image_bk7236_app.0x011000.crc       | Application partition image (with CRC16) - flashable at 0x11000
image_bk7236_app.ota.ug.bin         | OTA image - written to the download partition at 0x253000
image_bk7236_app.diff2ya.dat        | OTA information for the bootloader
