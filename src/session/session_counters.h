#pragma once

#include <stdint.h>

#include "menu/menu_state.h"

enum class SessionCounterKind : uint8_t {
  Drying = 0,
  Storage = 1,
  Profile = 2
};

// Восстанавливает/синхронизирует счётчики с backup-областью EEPROM.
// Возвращает true, если значения в menu были изменены.
bool sessionCountersRestoreFromBackup(MenuState &menu, bool layoutValid);

// Инкрементирует счётчик указанной камеры и синхронно пишет:
// 1) основные поля в EEPROM (menu layout)
// 2) backup-запись в стабильной области EEPROM
// Возвращает новое значение инкрементированного счётчика.
uint16_t sessionCountersIncrement(MenuState &menu, uint8_t unitIndex, SessionCounterKind kind);

// Номер сессии камеры для передачи наружу (UART -> Link -> MQTT): сумма всех
// её счётчиков. Внутри одной сессии значение неизменно, между сессиями растёт,
// сессии соседних камер на него не влияют — ровно то, что требует бэкенд.
uint16_t sessionCountersNumber(const MenuState &menu, uint8_t unitIndex);
