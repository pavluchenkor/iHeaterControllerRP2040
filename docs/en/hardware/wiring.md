# Wiring

The board has a mains section (110–230 V) and a low-voltage section.

!!! danger "Dangerous voltage"
    Disconnect the device from the mains before you connect wires. Examine the insulation of all connections before you turn on the power.

## Connector layout

![Connectors and buttons of the iHeater r2.0 board](../../img/board-pinout.en.png)

The terminals with mains voltage are red.

## Mains terminals

![iHeater r2.0 mains terminals](../../img/board-terminals.png)

| Terminals | Connection |
|---|---|
| `HEAT` | Heater |
| `FAN` | Mains voltage fan |
| `FUSE` | External fuse |
| `AC` | Mains, 110–230 V |

The `FUSE` terminals are in series with the mains. Without a fuse or a jumper on them, the board, the heater and the fan get no mains power.

!!! warning "Do not swap HEAT and FAN"
    If you swap them, the firmware cannot control the heater temperature.

## Low-voltage connections

![Side view of the iHeater r2.0 board](../../img/board-side.png)

| Connector | Function | GPIO | Required |
|---|---|---|---|
| `NTC1` | T1, heater thermistor | 26 | Yes |
| `NTC2` | T2, chamber air thermistor | 27 | Yes |
| `NTC3` | T3, bed thermistor | 28 | For the bed trigger |
| `SDA SCL GND 3V3` | SHT31 sensor, I2C address `0x44` | 20 (SDA), 21 (SCL) | No |
| `SRV` | Flap servo | 11 | No |
| `NPXL` | WS2812B LED strip | 25 | No |
| `LINK` | iDryer Link module, UART | 16 (TX), 17 (RX) | For the portal and the app |

Use 100K 3950 NTC thermistors. The pull-up resistors on the board are 4.7 kΩ.

Contact order from top to bottom, as in the picture:

- `NPXL`: signal, 5 V, GND.
- `SRV`: signal, 5 V, GND.

## 5 V power jumper

The jumper selects the power source of the low-voltage section.

| Connected contacts | 5 V source |
|---|---|
| Left and middle | USB |
| Middle and right | Power supply on the board |

Without the jumper, the low-voltage section gets no power.

## Buttons

| Button | Function |
|---|---|
| `BOOT` | Puts the board in the firmware upload mode |
| `RESET` | Restarts the controller |

## Thermistor positions

- **T1**: attach it to the heater. Bare leads must not touch metal.
- **T2**: put it in the chamber at the print head level.
- **T3**: attach it to the print bed.

**Never turn on the heater if T1 is not attached to it.** The firmware cannot detect overheating without T1.

## LED strip

Set the number of LEDs in `SETTINGS → LED STRIP`. The firmware limits the calculated strip current to 750 mA. The limit is 400 mA while the servo moves.
