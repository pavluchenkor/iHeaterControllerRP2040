# iDryer Link module

![iHeater r2.0 board with the iDryer Link module installed](../../img/board-side.png)

The photo shows the iHeater r2.0 heater board with the iDryer Link module installed. The module is the small black board with a USB-C connector, plugged into the sockets. The firmware on this page is for this module.

iDryer Link connects iHeater to Wi-Fi, the portal and the iDryer app. It operates only with the standalone controller firmware.

The module is optional. Without it, iHeater operates in one of two ways:

- **Under Klipper control.** The controller needs the Klipper firmware, and the printer controls the heating. The instructions are in the [`klipper/`](https://github.com/pavluchenkor/iHeaterControllerRP2040/tree/main/klipper) folder.
- **With the standalone firmware.** The bed trigger or a USB command starts the heating.

The module is an ESP32-C3 Super Mini board. It goes into the `LINK` sockets on the iHeater r2.0 board.

## Which board do you have

![Old and new iHeater boards](../../img/board-revisions.en.png)

| | iHeater rev 1.x, old | iHeater r2.0, new |
|---|---|---|
| Microcontroller | STM32 | RP2040 |
| 5 V power | External: USB or a separate power supply | Power supply on the board |
| Link module connection | Wires to the connectors | `LINK` sockets on the board |
| Module firmware | `iHeater Link` | iDryer Link for iHeater r2.0 |

**This page is only for iHeater r2.0.** For the old board, use [iHeater Link](https://github.com/pavluchenkor/iHeater-link).

## Which firmware the module needs

The ESP32-C3 Super Mini module is the same for all devices. Each device has its own firmware.

| Device | Module firmware |
|---|---|
| iHeater r2.0 | iDryer Link for iHeater r2.0, build environment `iheater-esp32c3-super-mini-prod` |
| iHeater rev 1.x | `iHeater Link` |
| iDryer dryer | `iDryer Link` |

!!! danger "Do not install a module with the dryer firmware in iHeater"
    The portal identifies the device by the module firmware. With the dryer firmware, the portal identifies iHeater as a dryer and can load the dryer firmware into its controller. After that, iHeater does not control the heater correctly.

    Was the module installed in a dryer before? First upload the firmware for iHeater r2.0 to it.

## Module firmware upload

Upload the firmware before you install the module on the board. There are two methods with the same result:

- **In the browser.** You do not need to install any software.
- **Build it yourself.** For those who want to change the code or build the firmware from the source code.

Both methods need a USB-C data cable. A charge-only cable does not work.

### Method 1. In the browser

1. Open [install.idryer.org](https://install.idryer.org/) on a computer in Chrome, Edge or Opera. Safari and Firefox do not work.
2. Connect the module to the computer with the USB cable.
3. Select the firmware for **iHeater r2.0**.
4. Press the install button and select the module port.
5. Wait for the completion message and disconnect the module.

### Method 2. Build it yourself

1. Install [Git](https://git-scm.com/downloads) and [Visual Studio Code](https://code.visualstudio.com/).
2. In Visual Studio Code, open the extensions view and install `PlatformIO IDE`.
3. Open the PlatformIO terminal: PlatformIO icon in the side bar → `Miscellaneous` → `New Terminal`.
4. Download the source code:
   ```bash
   git clone https://github.com/pavluchenkor/iDryer-Link.git
   cd iDryer-Link
   ```
5. Connect the module to the computer with the USB cable. Disconnect other ESP32 boards.
6. Build and upload the firmware:
   ```bash
   pio run -e iheater-esp32c3-super-mini-prod -t upload
   ```
   During the first build, PlatformIO downloads libraries and tools. An internet connection is necessary.
7. Wait for the word `SUCCESS` and disconnect the module.

### If the upload does not start

1. Hold `BOOT` on the module, press and release `RST`, then release `BOOT`.
2. Start the upload again.
3. If this does not help, replace the USB cable.

## Installation on the board

1. Disconnect iHeater from the mains and from USB.
2. Turn the module so that its USB-C connector points to the `BOOT` and `RESET` buttons of the iHeater board.
3. Compare the contacts with the table:

   | Label on the iHeater board | Module contact |
   |---|---|
   | `5V` | `5V` |
   | `GND` | `G` |
   | `TX` | `6` |
   | `RX` | `7` |

4. Push the module into both `LINK` sockets.

**Do not install the module the wrong way round.** The 5 V power goes to the wrong contacts.

## Wi-Fi connection and pairing

The module operates only on 2.4 GHz.

1. Install the iDryer app: [App Store](https://apps.apple.com/app/idryer/id6760609044) or [Google Play](https://play.google.com/store/apps/details?id=org.idryer.mobile).
2. Open the app and sign in.
3. Connect the phone to the Wi-Fi network for iHeater.
4. Turn on iHeater. Wait for the running green light on the strip.
5. In the app, press `Connect a new device`.
6. Enter the network name and the password, then press `Connect device`.
7. Wait for the running blue light and press `Next: pairing`.
8. Press `Pair`.

A constant blue light means that iHeater is paired. The device appears in the app and on [portal.idryer.org](https://portal.idryer.org/).

For the signals and the steps after a network change, see [What the LED strip shows: Wi-Fi and portal](https://github.com/pavluchenkor/iDryer-Link/blob/main/docs/en/led-signals.md).

## Check

Open iHeater in the app. If the air and heater temperatures are shown, the module operates.

If there are no temperatures, check the module connection and firmware.
