# Quick start

This page gives the sequence for the first start with the standalone firmware. For Klipper, use the instructions in the `klipper/` folder.

!!! danger "Mains voltage 110–230 V"
    Make all connections with the power off. Do not leave the heater unattended during the first tests.

## What you need

- iHeater r2.0 board.
- Heater, fan and thermal fuse, 130–135 °C.
- Two 100K 3950 NTC thermistors. The bed trigger needs a third thermistor.
- USB data cable.
- [iDryer Link](installation/link.md) module (ESP32-C3 Super Mini) with the firmware for iHeater.
- iDryer app: [App Store](https://apps.apple.com/app/idryer/id6760609044), [Google Play](https://play.google.com/store/apps/details?id=org.idryer.mobile).

## Procedure

1. [Upload the firmware](installation/firmware-install.md).
2. [Connect](hardware/wiring.md) the thermistors, the heater and the fan.
3. [Test the board](installation/firmware-install.md#board-test) with the test firmware.
4. Upload the main firmware again and disconnect the board from USB.
5. [Upload the firmware to the Link module and install it](installation/link.md) on the board.
6. Set the [5 V power jumper](hardware/wiring.md#5-v-power-jumper) to the power supply position.
7. Make sure that the module has the [firmware for iHeater](installation/link.md#which-firmware-the-module-needs), not for the dryer. Turn on iHeater.
8. [Connect it to Wi-Fi and pair it](installation/link.md#wi-fi-connection-and-pairing) in the app.
9. Make sure that the air and heater temperatures are close to the room temperature.
10. Turn on the print bed. The bed gives most of the heat.
11. Start `CHAMBER HEAT`.
12. Make sure that the fan operates and the heater temperature increases.
13. Press `STOP`. The heater turns off immediately.
14. Calibrate the [PID](operation/menu-manual.md#pid) in the assembled chamber.
