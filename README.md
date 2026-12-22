# iHeater Controller RP2040

Firmware for the iHeater active chamber heater controller on RP2040. The controller keeps the set air temperature in the printer chamber.

Russian version: [README.ru.md](README.ru.md).

> **Status:** in development. Do not use this firmware on a printer yet.

## Hardware

- MCU: RP2040.
- Thermistors: 3 — heater, chamber air, print bed (bed temperature trigger).
- Temperature and humidity sensor: SHT31, I2C address `0x44`.
- RGB LED strip output.
- Servo output: damper or filter.
- UART connection to the iDryer Link Wi-Fi module.

## Build

Install [PlatformIO](https://platformio.org/), then run:

```bash
pio run
pio run -t upload
```

The build copies the firmware to `firmware/firmware_v<version>.uf2`.

## Dependencies

The firmware uses the `idryer-core` library in `lib/idryer-core/`.

## License

GPL-3.0-or-later. See [LICENSE](LICENSE) and [NOTICE](NOTICE).
