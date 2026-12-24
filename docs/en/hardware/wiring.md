# Wiring

The board has a mains section (110–230 V) and a low-voltage section.

!!! danger "Dangerous voltage"
    Disconnect the device from the mains before you connect wires. Examine the insulation of all connections before you turn on the power.

## Mains terminals

![iHeater r2.0 mains terminals](../../img/board-terminals.png)

| Terminals | Connection |
|---|---|
| `HEAT` | Heater |
| `FAN` | Fan |
| `FUSE` | Fuse |
| `AC` | Mains |

!!! warning "Do not swap HEAT and FAN"
    If you swap them, the firmware cannot control the heater temperature.

## Low-voltage connections

![Side view of the iHeater r2.0 board](../../img/board-side.png)

| Function | GPIO | Required |
|---|---|---|
| T1, heater thermistor | 26 | Yes |
| T2, chamber air thermistor | 27 | Yes |
| T3, bed thermistor | 28 | For the bed trigger |
| SHT31 sensor, I2C address `0x44` | 20 (SDA), 21 (SCL) | No |
| Flap servo, `SRV` | 11 | No |
| WS2812B LED strip, `NPXL` | 25 | No |
| iDryer Link module, UART | 16 (TX), 17 (RX) | For the portal and the app |

Use 100K 3950 NTC thermistors. The pull-up resistors on the board are 4.7 kΩ.

## Thermistor positions

- **T1**: attach it to the heater. Bare leads must not touch metal.
- **T2**: put it in the chamber at the print head level.
- **T3**: attach it to the print bed.

**Never turn on the heater if T1 is not attached to it.** The firmware cannot detect overheating without T1.

## LED strip

Set the number of LEDs in `SETTINGS → LED STRIP`. The firmware limits the calculated strip current to 750 mA. The limit is 400 mA while the servo moves.
