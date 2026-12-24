#pragma once

#include <stdint.h>

// Лента показывает состояние iHeater: ошибка, охлаждение, нагрев, цель достигнута,
// ожидание. Эффекты, гамма и ограничитель тока — в библиотеке idryer-led.
// Цвета и приоритеты — TODO.md, раздел «LED strip».

namespace LedColors {
  constexpr uint32_t RED    = 0xFF0000;
  constexpr uint32_t GREEN  = 0x00FF00;
  constexpr uint32_t BLUE   = 0x0000FF;
  constexpr uint32_t YELLOW = 0xFFD200;
  constexpr uint32_t ORANGE = 0xFF7800;
  constexpr uint32_t CYAN   = 0x00FFFF;
  constexpr uint32_t WHITE  = 0xFFFFFF;
}

// После загрузки меню.
void ledsBegin();

// Каждый проход loop(): читает состояние контроллера и меню.
void ledsTick(uint32_t now);

// Временный сигнал: мигание цветом durationMs поверх состояния, кроме аварии.
// Новый сигнал заменяет показанный.
void ledsNotify(uint32_t color, uint32_t durationMs);
