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
| `FUSE` | Thermal fuse, 130–135 °C |
| `AC` | Mains, 110–230 V |

The `FUSE` terminals are in series with the mains. Without a thermal fuse or a jumper on them, the board, the heater and the fan get no mains power.

Attach the thermal fuse to the heater body. It disconnects the mains power if the heater is too hot.

| Type | After it opens |
|---|---|
| One-time thermal fuse, for example `RH130` | The circuit stays open until you replace the fuse |
| `KSD9700` thermal switch | The circuit closes again when it cools down |

!!! danger "Do not turn on the device without a thermal fuse"
    The firmware checks the heater and its sensor, but it does not replace the thermal fuse. If the sensor comes off, the firmware does not stop the heating immediately. During this time, the heater can become too hot.

!!! danger "Do not replace the thermal fuse with a jumper"
    Without the thermal fuse, nothing disconnects the heater if the electronics fail.

!!! warning "Use KSD9700 only for assembly and tests"
    If there is a fault, `KSD9700` turns the heater on again each time it cools down. For permanent operation, install a one-time thermal fuse.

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

## Link module

The module goes into the two `LINK` sockets. For the installation steps, see [iDryer Link module](../installation/link.md#installation-on-the-board).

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
