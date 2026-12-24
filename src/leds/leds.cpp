#include "leds.h"

#include <Arduino.h>
#include <led_strip_animations.h>
#include <led_strip_executor.h>

#include "configuration.h"
#include "controller/control.h"
#include "error/error_eelog.h"
#include "hardware/hardware.h"
#include "menu/menu_state.h"

static CRGB s_leds[IDRYER_LED_MAX];
static LedStripExecutor s_strip(s_leds, IDRYER_LED_MAX);

static uint32_t s_notifyColor = 0;
static uint32_t s_notifyStartMs = 0;
static uint32_t s_notifyMs = 0; // 0 — сигнала нет

struct Look {
  AnimKind anim;
  CRGB color;
};

// Библиотека вычитает из бюджета ток платы ESP32. У нас бюджет только на ленту.
static void setStripBudget(uint16_t mA) { s_strip.setMaxCurrentMa(mA + kMaEsp); }

void ledsBegin() {
  ledStripBegin<NEOPIXEL>(LedChip::WS2812B, s_leds, menu.led_count);
  s_strip.setLedsCount(menu.led_count);
  s_strip.setColorOrder(ColorOrder::GRB);
  setStripBudget(LED_BUDGET_MA);
  animationsWire(&s_strip);
}

void ledsNotify(uint32_t color, uint32_t durationMs) {
  s_notifyColor = color;
  s_notifyStartMs = millis();
  s_notifyMs = durationMs;
}

// Камера «на цели», пока воздух не ушёл ниже неё на 3 °C: шум датчика не
// должен переключать ленту.
static bool atTarget(const DryerController &c) {
  static bool reached = false;
  const float gap = c.getStatusTargetTempC10() / 10.0f - c.getInputs().airTempC;
  if (!isfinite(gap)) return reached = false;
  return reached = gap <= (reached ? 3.0f : 1.0f);
}

static Look lookFor(const DryerController &c, uint32_t now) {
  if (!menu.led_indication) return {AnimKind::Solid, CRGB(LedColors::WHITE)};

  const DryerMode mode = c.mode();
  if (mode == DryerMode::Error) return {AnimKind::Blink, CRGB(LedColors::RED)};
  if (s_notifyMs != 0) {
    if (now - s_notifyStartMs < s_notifyMs) return {AnimKind::Blink, CRGB(s_notifyColor)};
    s_notifyMs = 0;
  }

  switch (mode) {
  case DryerMode::Cooling: {
    // К концу охлаждения яркость падает до LED_COOL_END_SCALE.
    const uint32_t totalMs = c.getStatusDurationMinutes() * 60000UL;
    const uint32_t leftMs = c.getStatusTotalRemainingSeconds(now) * 1000UL;
    const uint8_t scale = totalMs ? LED_COOL_END_SCALE + (uint64_t)(255 - LED_COOL_END_SCALE) * leftMs / totalMs : LED_COOL_END_SCALE;
    CRGB color(LedColors::YELLOW);
    return {AnimKind::Solid, color.nscale8_video(scale)};
  }
  case DryerMode::Heating:
  case DryerMode::Drying:
    return {atTarget(c) ? AnimKind::Solid : AnimKind::Breathe, CRGB(LedColors::RED)};
  case DryerMode::PidAutoTune:
    return {AnimKind::Breathe, CRGB(LedColors::RED)};
  default:
    // Нагрев стоит, но ошибка не сброшена.
    if (errlog_count() > 0) return {AnimKind::Blink, CRGB(LedColors::RED)};
    return {AnimKind::Solid, CRGB(LedColors::WHITE)};
  }
}

// Серво и лента питаются от одного блока: пока серво движется, лента тусклее,
// затем яркость плавно возвращается.
static void updateBudget(const DryerController &c, uint32_t now) {
  static uint16_t budget = LED_BUDGET_MA;
  static uint32_t lastMs = 0;
  if (now - lastMs < 30) return;
  lastMs = now;

  const uint16_t prev = budget;
  if (c.servoMoving(now)) budget = LED_BUDGET_SERVO_MA;
  else if (budget < LED_BUDGET_MA) budget = min(budget + 10, LED_BUDGET_MA);
  if (budget != prev) setStripBudget(budget);
}

void ledsTick(uint32_t now) {
  static uint8_t count = menu.led_count;
  static uint8_t brightness = 0; // в меню минимум 10: первый вызов применит значение
  static Look shown = {AnimKind::Solid, CRGB(CRGB::Black)};

  if (count != menu.led_count) {
    count = menu.led_count;
    s_strip.setLedsCount(count);
  }
  if (brightness != menu.led_brightness) {
    brightness = menu.led_brightness;
    s_strip.setBrightness((uint16_t)brightness * 255 / 100);
  }

  const DryerController &c = *controllers[0];
  updateBudget(c, now);

  const Look look = lookFor(c, now);
  if (look.anim != shown.anim || look.color != shown.color) {
    shown = look;
    animationsSetBase(true, look.anim, look.color);
  }
  animationsLoop(now);
}
