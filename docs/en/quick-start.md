# Quick start

This page gives the sequence for the first start with the standalone firmware.

!!! danger "Mains voltage 110–230 V"
    Make all connections with the power off. Do not leave the heater unattended during the first tests.

## What you need

- iHeater r2.0 board.
- Heater, fan and thermal fuse, 130–135 °C.
- Two 100K 3950 NTC thermistors. The bed trigger needs a third thermistor.
- USB data cable.
- iDryer Link module (ESP32-C3 Super Mini) for the portal and the app.

## Procedure

1. [Upload the firmware](installation/firmware-install.md).
2. [Connect](hardware/wiring.md) the thermistors, the heater and the fan.
3. [Test the board](installation/firmware-install.md#board-test) with the test firmware.
4. Upload the main firmware again and turn on the power.
5. Make sure that T1 and T2 show the room temperature.
6. Turn on the print bed. The bed gives most of the heat.
7. Start `CHAMBER HEAT`.
8. Make sure that the fan operates and the T1 temperature increases.
9. Press `STOP`. The heater turns off immediately.
10. Calibrate the [PID](operation/menu-manual.md#pid) in the assembled chamber.
