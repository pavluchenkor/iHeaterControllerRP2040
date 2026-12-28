# iHeater Controller

![iHeater r2.0 board](../img/board-mcu.png)

The iHeater r2.0 controller keeps the set air temperature in the chamber of a 3D printer. It controls the heater, the fan, the flap and the LED strip.

**This documentation is only for the iHeater r2.0 board (RP2040). iHeater rev 1.x boards have an STM32 MCU and use different firmware.**

!!! danger "Mains voltage 110–230 V"
    Do not touch the board while it is connected to the mains. Make all connections with the power off.

## Control methods

The board operates with one of two firmwares.

| Method | What controls the heater | Instructions |
|---|---|---|
| Standalone firmware | The board | This documentation |
| Klipper | The Klipper host | The `klipper/` folder of the repository |

The portal and the app operate with the standalone firmware through the [iDryer Link module](installation/link.md) (ESP32-C3).

## Modes

| Mode | Purpose |
|---|---|
| Chamber heat | Keeps the air temperature during a print |
| Chamber drying | Keeps the temperature for a set time |
| Controlled cooling | Decreases the temperature gradually after a print |

## Sections

- [Quick start](quick-start.md)
- [Controller firmware](installation/firmware-install.md)
- [iDryer Link module](installation/link.md)
- [Wiring](hardware/wiring.md)
- [Menu and modes](operation/menu-manual.md)
- [Test protocol](operation/test-protocol.md)
