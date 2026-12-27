#pragma once

#include <stdint.h>

#include <signals/led_signals.h>

// Лента показывает состояние iHeater и связи. Приоритеты и сроки — signals/led_signals.h в idryer-core,
// эффекты, гамма и ограничитель тока — библиотека idryer-led.

// После загрузки меню.
void ledsBegin();

// Каждый проход loop(): читает состояние контроллера, link и меню.
void ledsTick(uint32_t now);

// Временный сигнал: вид и срок — idryer::signals::SIGNALS.
void ledsNotify(idryer::signals::Signal signal);

// Ошибки сброшены: снять сигналы об ошибках раньше срока.
void ledsClearErrors();
