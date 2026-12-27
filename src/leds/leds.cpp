#include "leds.h"

#include <Arduino.h>
#include <led_strip_animations.h>
#include <led_strip_executor.h>

#include "configuration.h"
#include "controller/control.h"
#include "error/error_eelog.h"
#include "hardware/hardware.h"
#include "menu/menu_state.h"
#include "uart/uart_manager.h"

using idryer::signals::Effect;
using idryer::signals::Look;

static CRGB s_leds[IDRYER_LED_MAX];
static LedStripExecutor s_strip(s_leds, IDRYER_LED_MAX);

static idryer::signals::Signals s_signals;

// Библиотека вычитает из бюджета ток платы ESP32. У нас бюджет только на ленту.
static void setStripBudget(uint16_t mA) { s_strip.setMaxCurrentMa(mA + kMaEsp); }

void ledsBegin() {
  ledStripBegin<NEOPIXEL>(LedChip::WS2812B, s_leds, menu.led_count);
  s_strip.setLedsCount(menu.led_count);
  s_strip.setColorOrder(ColorOrder::GRB);
  setStripBudget(LED_BUDGET_MA);
  animationsWire(&s_strip);
}

void ledsNotify(idryer::signals::Signal signal) { s_signals.start(signal, millis()); }

void ledsClearErrors() {
  s_signals.cancel(idryer::signals::Signal::UnitStopped);
  s_signals.cancel(idryer::signals::Signal::Warning);
}

// Камера «на цели», пока воздух не ушёл ниже неё на 3 °C: шум датчика не
// должен переключать ленту.
static bool atTarget(const DryerController &c) {
  static bool reached = false;
  const float gap = c.getStatusTargetTempC10() / 10.0f - c.getInputs().airTempC;
  if (!isfinite(gap)) return reached = false;
  return reached = gap <= (reached ? 3.0f : 1.0f);
}

// Вид работы. false — контроллер ничего не делает.
static bool workLook(const DryerController &c, uint32_t now, Look &out) {
  switch (c.mode()) {
  case DryerMode::Cooling: {
    // К концу охлаждения яркость падает до LED_COOL_END_SCALE.
    const uint32_t totalMs = c.getStatusDurationMinutes() * 60000UL;
    const uint32_t leftMs = c.getStatusTotalRemainingSeconds(now) * 1000UL;
    const uint8_t scale = totalMs ? LED_COOL_END_SCALE + (uint64_t)(255 - LED_COOL_END_SCALE) * leftMs / totalMs : LED_COOL_END_SCALE;
    CRGB color(LED_COOL_COLOR);
    color.nscale8_video(scale);
    out = {Effect::Solid, (uint32_t)color.r << 16 | (uint32_t)color.g << 8 | color.b};
    return true;
  }
  case DryerMode::Heating:
  case DryerMode::Drying:
    out = {atTarget(c) ? Effect::Solid : Effect::Breathe, idryer::signals::RED};
    return true;
  case DryerMode::PidAutoTune:
    out = {Effect::Breathe, idryer::signals::RED};
    return true;
  default:
    return false;
  }
}

static Look lookFor(const DryerController &c, uint32_t now) {
  idryer::signals::Input in;
  in.fault = c.mode() == DryerMode::Error;
  in.errorStored = errlog_count() > 0;
  in.working = workLook(c, now, in.work);
  in.indication = menu.led_indication;
  in.link = uartLinkState(now);
  in.linkAgeMs = uartLinkStateAgeMs(now);
  in.ledCount = menu.led_count;
  s_signals.tick(now);
  return idryer::signals::choose(in, s_signals, now);
}

static AnimKind animFor(Effect effect) {
  switch (effect) {
  case Effect::Blink: return AnimKind::Blink;
  case Effect::Breathe: return AnimKind::Breathe;
  case Effect::Chase: return AnimKind::Scanner;
  case Effect::Wave: return AnimKind::Wave;
  default: return AnimKind::Solid;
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
  static Look shown = {Effect::Solid, idryer::signals::BLACK};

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

  // Свежее время: сигнал мог начаться позже, чем взят now этого прохода.
  const Look look = lookFor(c, millis());
  if (!(look == shown)) {
    shown = look;
    animationsSetBase(true, animFor(look.effect), CRGB(look.color));
  }
  animationsLoop(now);
}
