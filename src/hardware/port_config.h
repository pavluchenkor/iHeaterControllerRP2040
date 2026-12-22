#pragma once
#include <stdint.h>

enum PortMode : uint8_t {
  PORT_EXT = 0,    // Дополнительный модуль сушилки (EXT)
  PORT_SCREEN = 1, // Экран OLED I2C
  PORT_SCALES = 2, // Весы HX711
  PORT_LINK = 3    // WiFi/Touch по UART
};

const char *portModeToString(PortMode mode);

// Валидация для меню (читает menu.port*_mode — желаемую конфигурацию)
bool isPortModeValid(uint8_t port, PortMode mode);

// Снапшот портов при старте. Вызвать один раз в setup() после loadFromEEPROM().
// Все runtime-запросы (hasScreen, hasLink, ...) работают по снапшоту.
void snapshotPortConfig();

// Вызвать после успешного обнаружения Link через кроватку (Port0).
// После этого hasLink() вернёт true даже если Port2/Port3 != PORT_LINK.
void setCradleLink(bool active);

// Дисплей не ответил при старте: hasScreen() вернёт false до перезагрузки,
// настройка Port3 не меняется. Вызывается из setup() до инициализации экрана.
void setScreenPresent(bool present);

// Runtime queries (читают снапшот, не menu.port*_mode)
bool hasScreen();          // Port3 == SCR и дисплей ответил при старте
bool hasLink();            // любой порт == LNK
uint8_t getLinkPort();     // 2 или 3, 0 если нет
uint8_t getScalesPort();   // 1 или 2, 0 если нет
bool isPortExt(uint8_t port);
// Режим порта из снимка (port = 1..3). Нужен, чтобы откатить недопустимое
// значение, пришедшее по UART: снимок — то, что реально работает с загрузки.
uint8_t portModeSnapshot(uint8_t port);
uint8_t calcMaxUnits();
