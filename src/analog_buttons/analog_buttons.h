#pragma once

#include <cstdint>
#include "ADCbuttons.h"  // для ButtonEvent enum

// Обработка аналоговых кнопок
// Ничего не делает, если на плате нет экрана (hasScreen()).
void handleAnalogButtons(uint32_t now);
