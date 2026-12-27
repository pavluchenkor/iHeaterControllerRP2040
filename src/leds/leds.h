#pragma once

#include <stdint.h>

#include "led_state.h"

// Лента показывает состояние iHeater и связи. Приоритеты и сроки — led_state.h,
// эффекты, гамма и ограничитель тока — библиотека idryer-led.

// После загрузки меню.
void ledsBegin();

// Каждый проход loop(): читает состояние контроллера, link и меню.
void ledsTick(uint32_t now);

// Временный сигнал: вид и срок — ledstate::SIGNALS.
void ledsNotify(ledstate::Signal signal);

// Ошибки сброшены: снять сигналы об ошибках раньше срока.
void ledsClearErrors();
