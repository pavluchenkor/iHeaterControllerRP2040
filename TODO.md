# TODO

English is the main version. Russian: [TODO.ru.md](TODO.ru.md).

## Open

- Set the GPIO map of the iHeater board.
- Remove the RFID, HX711 scales, display, encoder and unit hotplug code.
- Create the iHeater menu: `src/menu/generator/gen_menu_v2.py` with `--num-units 1` and a new `--magic` value.
- Add the bed thermistor and the bed temperature trigger.
- Select the device type and the OTA product ID. This needs a change of `mqtt_contract.yaml` in `idryer-core`.
- Build iDryer Link with the iHeater menu and `version.h`. Link compares its major version with the controller major version.
- Add iHeater OTA support to the portal and to flasher-portal.
- Replace the `lib/idryer-core` symlink with a git submodule before publication.
- Bug: a change of the target temperature from the app does not apply to a running mode. The `commands/set` path in `src/uart/uart_manager.cpp` writes only to `menu.dry_temp[]` and does not change the controller target.
