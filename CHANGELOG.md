# Changelog

Notable changes to the iHeater Controller RP2040 firmware. Russian version: [CHANGELOG.ru.md](CHANGELOG.ru.md).

## [0.1.2] — 2026-12-28

### Added

- Initial firmware, based on the iDryer Controller V2 firmware (`c85024f`). Board: iHeater r2.0 (RP2040).
- Klipper configuration for the board: the `klipper/` folder.
- The LED strip shows the state of Wi-Fi and the portal. It shows a fault and "Find device" even when `INDICATION` is off.
- The controller also looks for the link after startup. If the link starts later, you do not have to restart the controller.
- The controller does not install firmware for another board: it looks for the `iheater-r2.0` tag in the update file.
- If the major versions of the controller and the link differ, the menu and heating start from the link are blocked until the update. Temperatures, faults, "Stop", "Find device" and "Clear errors" operate.
