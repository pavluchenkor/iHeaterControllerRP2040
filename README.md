# iHeater Controller RP2040

Firmware for the iHeater active chamber heater controller on RP2040. The controller keeps the set air temperature in the printer chamber.

**This firmware is only for the iHeater r2.0 board (RP2040 MCU). Do not upload it to iHeater rev 1.x boards: they have an STM32 MCU and use different firmware.**

Russian version: [README.ru.md](README.ru.md).

> **Version 0.1.2. This is a DIY device that uses mains voltage, 110–230 V.**
>
> - Do not turn on the device without a 130–135 °C thermal fuse: the firmware does not replace it. [Wiring](docs/en/hardware/wiring.md).
> - Do not leave the device unattended when it is on.
> - What is tested and what is not: [test protocol](docs/en/operation/test-protocol.md).

<div align="center">

<img src="docs/img/board-mcu.png" width="560" alt="iHeater r2.0 board">

</div>

Documentation: [docs/en](docs/en/README.md). First start: [quick start](docs/en/quick-start.md).

## Control methods

The same board operates with one of two firmwares:

| Method | What controls the heater | Instructions |
|---|---|---|
| Standalone firmware | The board. The menu, portal and app operate through the iDryer Link module | This README |
| Klipper | The Klipper host, the board is a separate MCU | [klipper/](klipper/README.md) |

## Hardware

- Board: iHeater r2.0, `iheater-r2.0` in the firmware.
- MCU: RP2040.
- Thermistors: 3 — heater (T1), chamber air (T2), print bed (T3, bed temperature trigger).
- Temperature and humidity sensor: SHT31, I2C address `0x44`. The sensor is optional.
- RGB LED strip output.
- Servo output: damper or filter.
- Sockets for the iDryer Link module (ESP32-C3 Super Mini). The module needs the firmware for iHeater, the dryer firmware is not suitable: [instructions](docs/en/installation/link.md).

## Build

Install [PlatformIO](https://platformio.org/), then run:

```bash
pio run
pio run -t upload
```

The build copies the firmware to `firmware/firmware_v<version>.uf2`.

The pin map is in `src/hardware/pins.h`.

## Hardware test

The `hw_test` firmware tests the board: thermistors, SHT31, heater, fan, servo and LED strip.

1. Upload the test firmware:
   ```bash
   pio run -e hw_test -t upload
   ```
2. Open the serial monitor:
   ```bash
   pio device monitor -e hw_test
   ```
3. Type `h` and press Enter to see the commands.

The test turns on the heater for a limited time. The heater stops at 80 °C on the heater thermistor T1.

## Dependencies

The firmware uses the `idryer-core` and `idryer-led` libraries. PlatformIO downloads them during the build.

## License

GPL-3.0-or-later. See [LICENSE](LICENSE) and [NOTICE](NOTICE).
