# TODO

English is the main version. Russian: [TODO.ru.md](TODO.ru.md).

The menu is defined in `src/menu/menu_v2.yaml`. The behavior below follows that menu.

## 1. Hardware

Do this before any code change. Defects of the board must not look like firmware bugs.

1. Check the thermistor models and the pull-up values in `src/configuration.h` against the board.
2. Flash the hardware test: `pio run -e hw_test -t upload`, then `pio device monitor -e hw_test`.
3. Check each node with the test commands (`h` shows the list):
   - `t`: T1, T2 and T3 show the room temperature, no open or short.
   - `sht`, `i2c`: SHT31 at `0x44`, if it is installed.
   - `servo`: the flap moves between the angles.
   - `fan on`, `fan off`: the fan starts and stops.
   - `heater`: T1 rises. The test stops the heater at 80 °C on T1.
   - `led`: the strip shows red, green, blue, white.
4. Record the results and the found defects in this file.

Results 2026-12-22, board without peripherals, only thermistors connected:
- [x] Boot, USB, `reboot`: work.
- [x] T1, T2, T3: 24.5…26 °C at room temperature.
- [x] I2C: the bus does not hang. No SHT31, no error.
- [x] Fan GPIO10: turns on and off.
- [x] Heater GPIO9: heats.
- [x] SHT31 `0x44`: reads.
- [x] Servo GPIO11: moves 20°↔50°.
- [x] WS2812 strip GPIO25: red, green, blue, white.
- [ ] One USB hang after `i2c`. Not reproduced, cause not found.

## 2. Menu code — done

- If you change the set, order or `vtype` of the saved fields, increase `--magic` by 1. The current value is `0x48545232`.
- Test on the board: first start with a settings reset, menu read and write through UART, write protection of `heat_session_count` and `heat_hours`.

## 3. Modes

- [x] Implemented in `src/controller/control.cpp` and tested in a simulation on a computer.
- [x] Tested on the board: heating, target change during heating, bed trigger, T3 short → ERROR, error reset with a hot bed.
- [x] Controlled cooling tested on the board: 53.9 → 35 °C in 30 minutes, deviation from −0.5 to +0.9 °C, the heater switched off at the end.
- [x] End of heating by time is checked on the board: 2 minutes after the target is reached, then idle or controlled cooling.
- [x] Drying: checked the same way as heating, by the timer. The heating and timer code is shared.
- [ ] Test on the board: PID autotune (when the chamber is ready).
- A change between heating modes does not reset the PID. The PID is reset only at a start from the heater-off state.

States: IDLE, HEATING, DRYING, COOLING, ERROR.

| Event | Transition |
|---|---|
| HEATING START | any state except ERROR → HEATING |
| DRYING START | any state except ERROR → DRYING |
| STOP | any state except ERROR → IDLE, no cooling |
| Heating time expired (`heat_time` > 0) | HEATING → COOLING if `cool_enabled`, else IDLE |
| Bed rises above `bed_trig_on_temp` | IDLE → HEATING |
| Bed falls below `bed_trig_off_temp` | HEATING → COOLING if `cool_enabled`, else IDLE |
| CONTROLLED COOLING (button) | HEATING → COOLING, also when `cool_enabled` is off |
| Cooling reached `cool_end_temp` | COOLING → IDLE |
| Drying time expired | DRYING → IDLE |
| Thermistor open or short | any state → ERROR, heater off |
| Errors cleared | ERROR → IDLE |

- The heating and drying timer starts 1 °C below the target, or after 60 minutes if the target is not reached. A running timer does not stop.
- `heat_time` = 0: heating runs until STOP or the bed trigger.
- The controller reads the target from `heat_temp` or `dry_temp` on each tick. A change from the menu, the app or the link applies at once.
- The bed trigger reacts to the crossing of a threshold, not to the level. A manual start with a cold bed does not stop at once.
- After an error reset, the trigger uses the current bed temperature: at or above `bed_trig_on_temp` → HEATING at once. After STOP, a new crossing of the threshold is necessary.
- Test commands on the USB port: `status`, `heat`, `dry`, `cool`, `stop`, `set <item> <number>`, `errclear`, `help`. The item name is `bind` from `menu_v2.yaml`.
- COOLING: the target falls in a straight line from `heat_temp` to `cool_end_temp` in `cool_time` minutes.
- The minimum air target is 35 °C (`src/controller/control.cpp`, menu `min: 35`).

## 4. Sensors and errors

- T1 heater and T2 air: open or short is CRITICAL, as now.
- T3 bed: open or short is an error and a stop only when `bed_trig_enabled` is on. Done, test on the board.
- SHT31: optional. Select its use.
- [x] Air quality sensor: SGP40. `aq_on_threshold` and `aq_off_threshold` are VOC Index values, 0 to 500.

## 5. Flap

- `flap_open` moves the servo to `servo_open_angle` or `servo_closed_angle`. After a reboot the flap is closed. Done, test on the board.
- `aq_smart_mode` on: the air quality sensor controls the flap. The firmware ignores manual changes, and `flap_open` shows the actual position.
- `aq_smart_mode` on: open above `aq_on_threshold`, close below `aq_off_threshold`, keep open for at least `aq_min_filter_time` minutes.

## 6. LED strip

- [x] `led_count` from the menu, applied without a reboot.
- [x] The strip is always on. `led_indication` off: white at `led_brightness`.
- [x] `led_indication` on, priority from high to low:

| State | Color and effect |
|---|---|
| Error | red, blink |
| Dirty air (not done, needs the sensor) | purple, breath |
| Cooling | yellow, brightness falls to the end of cooling |
| Heating to target | red, breath |
| Target reached | red, steady |
| Idle | white, wave |

- [x] The effects come from the `idryer-led` library. Colors and effects are checked on the board with 10 LEDs.
- [x] Current limiter: 750 mA, 400 mA while the servo moves, then the brightness returns smoothly. The budgets are in `src/configuration.h`.
- [ ] Measure the strip current and check the limiter on a long strip. The current is now estimated by the library model.
- [ ] Check the servo model and its stall current. The 350 mA value is an estimate.
- [ ] Any log record turns on the red "error not cleared" blink, a warning too. The firmware does not post warnings now. When it does, decide which records turn on red.
- [ ] If the link reports "online" right after "no network", the "Wi-Fi connected" and "online" signals start together. Then only green is visible for 3 s.

## 7. Notification and counters

- At each start of HEATING and DRYING, send a WARNING event: "Turn on the bed at <T> °C". Check how the portal turns events into push messages. A new event type needs a change of `mqtt_contract.yaml` in `idryer-core`.
- The counters are done, test on the board.
- `WorkTimeCounter` writes the EEPROM each minute. Each write erases the same flash sector. Write less often. The same applies to `iDryerControllerV2`.
- `heat_session_count`: +1 at each entry to HEATING, DRYING or COOLING.
- `heat_hours`: hours while any of these modes is active.

## 8. Link, portal, app

- [x] `mqtt_contract.yaml` has the `heater` profile, the `RAMP_DOWN` mode, the `voc` sensor (SGP40) and the `PRINTER` flag. Product IDs: `iheater_controller` (controller), `iheater_controller_link` (link).
- [x] Status sends the `RampDown` mode, the Start command with the `RampDown` mode is accepted.
- [x] The SGP40 (I2C 0x59) is detected at start, the same as the SHT31 (0x44). The `status` command shows both sensors.
- [ ] SGP40 (the sensor is ordered): driver, `AirQuality` UART message (0x15).
- [ ] Portal: database migration with the `RAMP_DOWN` status, before the release of the firmware that sends it.
- [ ] Portal and app: names of the `RAMP_DOWN` mode. The status shows the full name with temperatures: "Controlled cooling: 65 → 40 °C". Hint: "The chamber cools down slowly. The heater turns on at times to keep the part from warping."

| | Section and status | Button |
|---|---|---|
| RU | Контролируемое охлаждение | Охладить плавно |
| EN | Controlled cooling | Cool down slowly |
| DE | Kontrollierte Kühlung | Kontrolliert kühlen |
| FR | Refroidissement contrôlé | Refroidir progressivement |
| ES | Enfriamiento controlado | Enfriar gradualmente |
| PT | Arrefecimento controlado | Arrefecer gradualmente |
| PT-BR | Resfriamento controlado | Resfriar gradualmente |
| CS | Řízené chlazení | Řízeně chladit |
| JA | 制御冷却 | 制御冷却を開始 |
| ZH | 受控冷却 | 开始受控冷却 |

- [x] Hello sends the `Heater` type. Humidity is declared only if the SHT31 is found.
- [ ] Search for the link after startup: tested in simulation. Test on the board: start the controller without the link, start the link one minute later.
- Build iDryer Link for iHeater with this menu and `version.h`. Link compares its major version with the controller major version.
- Add iHeater to the portal and the app: modes, menu, OTA, flasher-portal.
- [x] Heating from the printer (`PRINTER` flag). Tested in the simulation, test it with the link. The link makes the decision (see the `idryer-link` TODO). The controller does this:
  - The printer temperature applies to the current heating only. `heat_temp` does not change.
  - While the printer controls the heating, the bed trigger does not operate.
  - The link connection is lost → heat for `printer_wait_min` more minutes. Then start controlled cooling if it is enabled, or stop.
  - The link restarted → a new printer command is necessary in `printer_wait_min` minutes, or the heating ends.
  - Manual heating continues when the connection is lost. Printer commands do not stop it.
  - The `heat_temp` and `heat_time` menu items have no effect on the heating from the printer.
  - STOP is effective until the next print.

## 9. Publication

- Replace the `lib/idryer-core` and `lib/idryer-led` symlinks with git submodules.
- Rewrite the initial commit `e37ad32`. It still contains the RFID PDF files (18 MB).
