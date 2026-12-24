#pragma once

#include <stdint.h>

#include "menu/menu_state.h"

// Счётчики наработки нагревателя: сессии и часы. Пишет их только прошивка,
// запись из меню и по UART запрещена (см. isReadOnlyMenuId).

// Восстанавливает счётчики из резервной записи в конце EEPROM.
// Возвращает true, если значения в menu были изменены.
bool sessionCountersRestoreFromBackup(MenuState &menu, bool layoutValid);

// +1 сессия, запись в EEPROM. Возвращает новое значение.
uint16_t sessionCountersIncrement(MenuState &menu);

// Учёт времени нагрева. Вызывать каждый цикл. EEPROM пишется раз в час нагрева
// и при выходе из режима: каждая запись стирает сектор flash.
void sessionCountersTick(MenuState &menu, bool heating, uint32_t nowMs);

// Номер сессии для UART -> Link -> MQTT. Внутри сессии не меняется.
uint16_t sessionCountersNumber(const MenuState &menu);

// Пункт меню, который можно только читать.
bool isReadOnlyMenuId(uint16_t id);
