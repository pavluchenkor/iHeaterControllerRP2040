# Menu and modes

The menu is available in the portal and the app through the iDryer Link module. The board has no screen.

## STOP

`STOP` turns off the heater immediately, without controlled cooling. The fan can continue until the heater is cool.

## CHAMBER HEAT

| Item | Range | Default |
|---|---|---|
| `TEMPERATURE` | 35…80 °C | 60 |
| `TIME` | 0…1440 min | 0 (no limit) |
| `START` | — | — |
| `CONTROLLED COOLING` | — | — |

- The timer starts when the air is 1 °C or less below the target. If the target is not reached in 60 minutes, the timer starts automatically.
- You can change the temperature during heating. The new value applies immediately.
- `CONTROLLED COOLING` starts gradual cooling from the current mode.

## CHAMBER DRYING

| Item | Range | Default |
|---|---|---|
| `TEMPERATURE` | 35…80 °C | 60 |
| `TIME` | 1…1440 min | 240 |

The timer operates as in `CHAMBER HEAT`. When the time ends, the heater turns off.

## SETTINGS

### LED STRIP

| Item | Range | Default |
|---|---|---|
| `LED COUNT` | 1…60 | 10 |
| `BRIGHTNESS` | 10…100 % | 50 |
| `INDICATION` | on/off | on |

| State | Color and effect |
|---|---|
| Idle | White, wave |
| Heating to the target | Red, breathing |
| Target reached | Red, constant |
| Controlled cooling | Yellow, the brightness decreases |
| Error | Red, blinking |

If `INDICATION` is off, the strip is white. The strip always shows a fault, an error that is not cleared, and "Find device".

On a strip with 1–2 LEDs, the color is on for 1 s and off for 1 s instead of the running light.

Wi-Fi and portal signals: [What the LED strip shows: Wi-Fi and portal](https://github.com/pavluchenkor/iDryer-Link/blob/main/docs/en/led-signals.md).

### FLAP

| Item | Range | Default |
|---|---|---|
| `OPEN` | on/off | off |
| `CLOSED ANGLE` | 0…180° | 20 |
| `OPEN ANGLE` | 0…180° | 50 |

The flap is closed after a restart.

### AIR QUALITY

The items of the `AIR QUALITY` section have no effect yet. They are for the air quality sensor, which the firmware does not support yet.

### BED TRIGGER

The trigger starts chamber heat from the bed temperature. It needs the T3 thermistor.

| Item | Range | Default |
|---|---|---|
| `ON/OFF` | on/off | off |
| `BED TEMP ON` | 35…120 °C | 80 |
| `BED TEMP OFF` | 35…120 °C | 70 |

- Set `BED TEMP OFF` below `BED TEMP ON`.
- After `STOP`, the bed must cool below the threshold and heat again to start the heater.
- After an error is cleared, heating starts immediately if the bed is hot.

### PRINTER

| Item | Range | Default |
|---|---|---|
| `LINK LOSS WAIT` | 1…5 min | 5 |
| `HEAT BY MATERIAL` | on/off | off |

`LINK LOSS WAIT` is the time that heating continues after the connection to the printer is lost. `HEAT BY MATERIAL` uses the temperature from the `MATERIALS` table when the printer does not send a chamber temperature.

| Default | Materials |
|---|---|
| Off (0) | PLA, PETG, PCTG, PET, CPE, HIPS, TPU, TPE, TPC, PEBA, SBS, OBC, EVA, PHA, PCL, PVB, PVC, PVA, BVOH |
| 60 °C | ABS, PA6, PA11, PA12, PP, PS, PMMA, POM, PBT, PVDF, TPI |
| 65 °C | ASA |
| 70 °C | PC, PA / NYLON, PA66 |
| 80 °C | PPA, PPE, PPS, PSU, PPSU, PES, PEI, PEKK, PEEK |

### CONTROLLED COOLING

| Item | Range | Default |
|---|---|---|
| `ON/OFF` | on/off | off |
| `TIME` | 30…360 min | 180 |
| `END TEMP` | 35…60 °C | 35 |

Automatic cooling is off by default: after chamber heat, the heater turns off immediately. To decrease the temperature gradually, turn on the `ON/OFF` item. Cooling then starts automatically after chamber heat ends. The target decreases gradually to `END TEMP`. The heater turns on periodically during cooling. This is normal.

### PID

`PID HEATER` and `PID CHAMBER` contain the coefficients `Kp`, `Ki`, `Kd` and `GAIN`. Use `Autopid` to calculate them. Calibrate in the assembled chamber.

### HEATING

| Item | Range | Default |
|---|---|---|
| `MAX TEMP` (heater) | 35…150 °C | 130 |
| `MAX AIR TEMP` | 35…80 °C | 80 |
| `DELTA` | 0…55 °C | 40 |
| `DELTA ABS/%` | on/off | off |

`DELTA` is how much hotter than the air target the heater can be. If `DELTA ABS/%` is on, the value is a percentage of the target.

**Do not set `MAX TEMP` higher than the heater housing can withstand.**

`CHECK` contains the parameters of the heating check. The firmware stops heating if the heater temperature does not increase.

### FAN

| Item | Range | Default |
|---|---|---|
| `ON THRESHOLD` | 35…70 °C | 55 |
| `HYSTERESIS` | 5…20 °C | 5 |

## GLOBAL

| Item | Purpose |
|---|---|
| `IGNOR EXT CMD` | Ignore external commands |
| `COUNTERS` | Number of heating sessions and heating hours |
| `WS LOCAL` | Local connection without the portal |
| `LANGUAGE` | `0` — Russian, `1` — English |

## Errors

An open circuit, a short circuit or an out-of-range value of T1 or T2 stops the heater. T3 is monitored only when the bed trigger is on.

1. Disconnect the device from the mains.
2. Correct the cause.
3. Turn on the power and press `Clear errors` in the app. Over USB, use the `errclear` command.
