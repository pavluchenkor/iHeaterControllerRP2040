# Controller firmware

Build the firmware with [PlatformIO](https://platformio.org/) and upload it through USB.

**Do not upload this firmware to iHeater rev 1.x boards. They have an STM32 MCU.**

## First upload

1. Disconnect the board from the mains.
2. Build the firmware:
   ```bash
   pio run
   ```
3. Set the [5 V power jumper](../hardware/wiring.md#5-v-power-jumper) to USB.
4. Hold the `BOOT` button and connect the board to the computer with a USB cable. The `RPI-RP2` drive appears.
5. Copy `firmware/firmware_v<version>.uf2` to the drive. The board restarts.

## Update

If the board already has this firmware, upload the new version with one command:

```bash
pio run -t upload
```

## Board test

The test firmware tests the thermistors, SHT31, heater, fan, servo and LED strip.

1. Upload the test firmware:
   ```bash
   pio run -e hw_test -t upload
   ```
2. Open the serial monitor:
   ```bash
   pio device monitor -e hw_test
   ```
3. Type `h` and press Enter to see the commands.
4. Upload the main firmware after the test:
   ```bash
   pio run -t upload
   ```

The test turns off the heater at 80 °C on T1.

## Serial commands

The main firmware accepts commands through USB. Press Enter after each command.

| Command | Action |
|---|---|
| `status` | Show the mode, target and temperatures |
| `heat` | Start chamber heat |
| `dry` | Start chamber drying |
| `cool` | Start controlled cooling |
| `stop` | Turn off the heater |
| `set <item> <number>` | Change a setting, for example `set heat_temp 50` |
| `errclear` | Clear errors |
| `help` | Show all commands and items |
