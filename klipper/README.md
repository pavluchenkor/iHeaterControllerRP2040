# iHeater r2.0 with Klipper

The iHeater r2.0 board operates as a separate Klipper MCU. Klipper controls the chamber heater with the `M141` and `M191` macros.

Russian version: [README.ru.md](README.ru.md).

**This configuration is only for the iHeater r2.0 board (RP2040). For iHeater rev 1.x boards with STM32, use the [iHeater repository](https://github.com/pavluchenkor/iHeater).**

**Do not leave the heater unattended during the first tests. The board controls a 110–230 V load.**

The menu, the portal and the iDryer Link module do not operate with Klipper. They are available only with the [standalone firmware](../README.md).

## Klipper firmware

1. Open the build configuration on the Klipper host:
   ```bash
   cd ~/klipper
   make menuconfig
   ```
2. Select these options:
   ```
   Micro-controller Architecture (Raspberry Pi RP2040/RP235x)
   Processor model (rp2040)
   Bootloader offset (No bootloader)
   Communication Interface (USBSERIAL)
   ```
3. Build the firmware:
   ```bash
   make clean
   make
   ```
4. Put the board in BOOTSEL mode and connect it to the host with a USB cable.
5. Upload the firmware:
   ```bash
   make flash FLASH_DEVICE=2e8a:0003
   ```
6. Find the board ID:
   ```bash
   ls /dev/serial/by-id/*
   ```

## Configuration

1. Copy `iHeater_r2.0.cfg` to the folder that contains `printer.cfg`.
2. Add this line to `printer.cfg`:
   ```ini
   [include iHeater_r2.0.cfg]
   ```
3. If the configuration has no `[respond]` section, add it. `mainsail.cfg` and `fluidd.cfg` already contain it.
4. Set the board ID in the `[mcu iHeater]` section.
5. If the printer configuration already has an `M141` or `M191` macro, delete or rename it.
6. Restart Klipper with `FIRMWARE_RESTART`.

## PID calibration

The PID values in the file are from the iHeater rev 1.x board. Calibrate the heater before the first print:

```
PID_CALIBRATE HEATER=iHeater_H TARGET=70
SAVE_CONFIG
```

## Commands

| Command | Action |
|---|---|
| `M141 S60` | Set the chamber to 60 °C and continue the print |
| `M191 S60` | Set 60 °C and wait. The wait ends `start_offset` degrees before the target |
| `iHEATER_OFF` | Turn off the heater |

Add `M141` or `M191` to the start G-code and `iHEATER_OFF` to the end G-code. Turn on the bed before the chamber heater: the bed gives most of the heat.

The heating parameters are in the `CHAMBER_VARS` macro. Do not set `max_heater_temp` higher than the heater housing can withstand.

## Pins

| Function | Name in the configuration | GPIO |
|---|---|---|
| Heater thermistor T1 | `TH0` | 26 |
| Air thermistor T2 | `TH1` | 27 |
| Bed thermistor T3 | `TH2` | 28 |
| Heater | `HEATER` | 9 |
| Fan | `FAN` | 10 |
| Damper servo | `SERVO` | 11 |
| WS2812B LED strip | `LED` | 25 |
| SHT31, I2C | `SDA`, `SCL` | 20, 21 |

T3, SHT31, the servo and the LED strip are disabled in the file. To enable a device, delete the `#` symbol in the lines of its section.

Limit the brightness of a long strip: Klipper does not limit its current.

## Return to the standalone firmware

1. Put the board in BOOTSEL mode.
2. Upload the standalone firmware as described in the [main README](../README.md).
