# Test protocol

This protocol lists the planned test scenarios for iHeater r2.0 and shows which of them are complete. It applies to the standalone controller firmware, the iDryer Link module and operation under Klipper.

**The device has not passed all tests yet. Do not leave it unattended during heating.**

| Status | Meaning | Scenarios |
|---|---|---|
| ✅ On the device | Tested on an iHeater r2.0 board | 33 |
| ☑️ On a computer | Code checked by a test, a simulation or shared code. Not tested on the device | 6 |
| ⬜ Planned | Not tested yet | 27 |
| Total | | 66 |

## Conditions

- The tests were done on 22–28 December 2026 on one iHeater r2.0 board.
- Heating was tested on an open bench, without a printer chamber.
- Tests on 28 December, section "Heating from the printer": controller `a47f09d`, Link `96bd2f0`. The heater limit during the test was 90 °C.
- Earlier tests used previous builds. Not all of them were repeated after firmware changes.

## 1. Hardware

| No. | Scenario | Status | Date | Result |
|---|---|---|---|---|
| 1.1 | Boot, USB, restart | ✅ On the device | 22 Dec | Pass |
| 1.2 | T1, T2, T3 at room temperature | ✅ On the device | 22 Dec | 24.5–26 °C |
| 1.3 | SHT31 sensor: absent and connected | ✅ On the device | 22 Dec | No error without the sensor, humidity is read with it |
| 1.4 | Heater, fan, servo, LED strip | ✅ On the device | 22 Dec | Each part responds to the `hw_test` command |
| 1.5 | SGP40 air quality sensor | ⬜ Planned | — | Detected at start, readings are not supported yet |
| 1.6 | Current of a long LED strip and the current limiter | ⬜ Planned | — | Tested with a 10-LED strip only |

## 2. Heating and modes

| No. | Scenario | Status | Date | Result |
|---|---|---|---|---|
| 2.1 | Heating to the target temperature | ✅ On the device | 24 Dec | Target reached and held |
| 2.2 | Target change during heating | ✅ On the device | 24 Dec | New target applies immediately |
| 2.3 | Timed heating | ✅ On the device | 24 Dec | Timer started at the target, heating stopped after 2 minutes |
| 2.4 | Controlled cooling | ✅ On the device | 24 Dec | 53.9 → 35 °C in 30 minutes, deviation −0.5 to +0.9 °C, heating stopped at the end |
| 2.5 | Bed temperature trigger | ✅ On the device | 24 Dec | Heating started above the first threshold and stopped below the second |
| 2.6 | Settings after a firmware update over USB | ✅ On the device | 28 Dec | All 87 settings kept |
| 2.7 | Timed drying in the chamber | ☑️ On a computer | 24 Dec | Shares the heating and timer code with chamber heating. Not run separately on the device |
| 2.8 | PID autotune | ⬜ Planned | — | Needs an enclosed chamber |
| 2.9 | Long heating in an enclosed chamber | ⬜ Planned | — | Tested on an open bench so far |
| 2.10 | Flap: manual control and control by the air sensor | ⬜ Planned | — | Sensor control needs SGP40 |

## 3. Protection

| No. | Scenario | Status | Date | Result |
|---|---|---|---|---|
| 3.1 | T3 short circuit during heating | ✅ On the device | 24 Dec | Heating off, ERROR mode |
| 3.2 | T2 short circuit, heating off | ✅ On the device | 28 Dec | ERROR mode, the error is shown on the portal |
| 3.3 | Error reset from the app | ✅ On the device | 28 Dec | The device returned to IDLE |
| 3.4 | Error reset with a hot bed and the trigger on | ✅ On the device | 24 Dec | Heating resumed, as designed |
| 3.5 | Over-the-air update with a file for another board | ☑️ On a computer | 28 Dec | File rejected |
| 3.6 | Link of another device | ☑️ On a computer | 28 Dec | Only Stop is accepted |
| 3.7 | Different major versions of Link and controller | ☑️ On a computer | 28 Dec | Menu and heating start are blocked, Stop works |
| 3.8 | T1, T2 and T3 open circuit during heating | ⬜ Planned | — | — |
| 3.9 | T1 and T2 short circuit during heating | ⬜ Planned | — | — |
| 3.10 | Heater is on but the temperature does not rise | ⬜ Planned | 28 Dec | Error found: the protection did not operate in 3 minutes. The code is corrected but not tested on the device yet |
| 3.11 | Fan stops during heating | ⬜ Planned | — | — |
| 3.12 | Power loss during heating | ⬜ Planned | — | — |
| 3.13 | The board and version checks above, on the device | ⬜ Planned | — | — |

## 4. Heating from the printer: Klipper through Moonraker

| No. | Scenario | Status | Date | Result |
|---|---|---|---|---|
| 4.1 | `M141 S40` command | ✅ On the device | 28 Dec | Heating started, target 40 °C |
| 4.2 | `M191 S45` command during heating | ✅ On the device | 28 Dec | Target 45 °C accepted without interruption. Air up to 45.6 °C, heater up to 60.9 °C |
| 4.3 | `M141 S0` command | ✅ On the device | 28 Dec | Heating stopped, the fan cooled the heater |
| 4.4 | End of the print file | ✅ On the device | 28 Dec | Heating did not start again |
| 4.5 | Stop in the app during a print | ✅ On the device | 28 Dec | Heating stopped. A new printer command in the same print did not start it |
| 4.6 | Link restart during a print | ☑️ On a computer | 28 Dec | Heating is not interrupted |
| 4.7 | Link restart during a print, on the device | ✅ On the device | 28 Dec | Without mains power. Online again in 5 s, target 40 °C kept |
| 4.8 | Controlled cooling after `M141 S0` | ⬜ Planned | — | Cooling was disabled in the 28 Dec test |
| 4.9 | Real print: pause, print progress in the app, end | ⬜ Planned | — | Tested so far with a file that does not move the printer |
| 4.10 | Operation from mains without USB | ⬜ Planned | — | — |
| 4.11 | Loss of the printer or Link connection during a print | ⬜ Planned | — | — |

## 5. Heating from the printer: Bambu Lab

| No. | Scenario | Status | Date | Result |
|---|---|---|---|---|
| 5.1 | Connection to the printer and print state | ⬜ Planned | — | — |
| 5.2 | Heating to the chamber temperature of the job | ⬜ Planned | — | — |
| 5.3 | Heating by filament type from the menu | ⬜ Planned | — | — |
| 5.4 | Print pause, cancel and end | ⬜ Planned | — | — |
| 5.5 | Stop in the app during a print | ⬜ Planned | — | — |

## 6. Board controlled by Klipper

| No. | Scenario | Status | Date | Result |
|---|---|---|---|---|
| 6.1 | Klipper firmware and the configuration from `klipper/` | ⬜ Planned | — | — |
| 6.2 | `M141`, `M191` and `iHEATER_ON` macros | ⬜ Planned | — | — |

## 7. Wi-Fi

| No. | Scenario | Status | Date | Result |
|---|---|---|---|---|
| 7.1 | Connection to a new network from the app, iPhone | ✅ On the device | 27 Dec | 5 of 5 |
| 7.2 | Link restart on a known network | ✅ On the device | 27 Dec | 2 of 2, portal in 8–9 s |
| 7.3 | Router password changed while the device runs | ✅ On the device | 27 Dec | 3 of 3. Setup mode starts after 5 minutes, the new network is accepted |
| 7.4 | Link restarted after the password change | ✅ On the device | 28 Dec | 1 of 1. Setup mode started after 90 s |
| 7.5 | Wrong password, then the correct one | ✅ On the device | 27 Dec | 1 of 1. Correct password accepted without a restart |
| 7.6 | Start without a network, network appears later | ✅ On the device | 27 Dec | 1 of 1. The device reconnected by itself, one attempt every 10 minutes |
| 7.7 | Network lost during operation and restored with the same password | ⬜ Planned | — | Passed on an earlier firmware, must be repeated on the current one |
| 7.8 | Connection to a new network from the app, Android | ⬜ Planned | — | — |

## 8. Portal and app

| No. | Scenario | Status | Date | Result |
|---|---|---|---|---|
| 8.1 | Device online, temperatures and menu shown | ✅ On the device | 28 Dec | Pass |
| 8.2 | Heating start from the portal | ✅ On the device | 25 Dec | Heating started, target reached |
| 8.3 | Find command | ✅ On the device | 28 Dec | The strip blinks cyan for 10 s |
| 8.4 | Remaining time on the portal and in the app | ⬜ Planned | — | Shown incorrectly on 25 Dec, must be repeated |
| 8.5 | Over-the-air update of the controller and Link | ⬜ Planned | — | — |

## 9. LED strip

| No. | Scenario | Status | Date | Result |
|---|---|---|---|---|
| 9.1 | Wi-Fi and portal connection | ✅ On the device | 28 Dec | Green, blue, white wave |
| 9.2 | Network search and Wi-Fi setup mode | ✅ On the device | 28 Dec | Green breathing, then a running green light |
| 9.3 | Heating and cooling | ✅ On the device | 24 Dec | Red when heating, yellow when cooling |
| 9.4 | Error with the indication turned off | ✅ On the device | 28 Dec | The strip blinks red |
| 9.5 | Device not linked, portal unavailable, wrong board | ☑️ On a computer | 28 Dec | Signals match the table |
| 9.6 | The same signals on the device | ⬜ Planned | — | — |
