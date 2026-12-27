#pragma once

// Что показывает лента: приоритеты и сроки сигналов.
// Без Arduino, чтобы логику можно было проверить на компьютере.
// Таблица сигналов — idryer-core/contracts/mqtt_contract.yaml, секция led_signals.

#include <stdint.h>

namespace ledstate {

enum class Effect : uint8_t { Solid, Blink, Breathe, Chase, Wave };

struct Look {
  Effect effect;
  uint32_t color;
  bool operator==(const Look &o) const { return effect == o.effect && color == o.color; }
};

constexpr uint32_t BLACK = 0x000000;
constexpr uint32_t RED = 0xFF0000;
constexpr uint32_t GREEN = 0x00FF00;
constexpr uint32_t BLUE = 0x0000FF;
constexpr uint32_t YELLOW = 0xFFFF00;
constexpr uint32_t ORANGE = 0xFF8000;
constexpr uint32_t CYAN = 0x00FFFF;
constexpr uint32_t MAGENTA = 0xFF00FF;
constexpr uint32_t WHITE = 0xFFFFFF;

// Временные сигналы. Порядок — приоритет: верхний перекрывает нижние.
enum class Signal : uint8_t { Find, UnitStopped, Warning, WrongMcu, WifiConnected, Bound, Online, Count };

struct SignalView {
  Look look;
  uint32_t durationMs;
};

constexpr SignalView SIGNALS[(uint8_t)Signal::Count] = {
    {{Effect::Blink, CYAN}, 10000},
    {{Effect::Blink, ORANGE}, 9000},
    {{Effect::Blink, YELLOW}, 3000},
    {{Effect::Blink, MAGENTA}, 10000},
    {{Effect::Solid, GREEN}, 3000},
    {{Effect::Solid, BLUE}, 5000},
    {{Effect::Solid, BLUE}, 3000},
};

// У каждого сигнала свой срок: новый не стирает показанный.
class Signals {
public:
  void start(Signal s, uint32_t now) {
    startMs_[(uint8_t)s] = now;
    active_[(uint8_t)s] = true;
  }
  void cancel(Signal s) { active_[(uint8_t)s] = false; }

  // Вызывать каждый проход: снимает истёкшие сигналы.
  void tick(uint32_t now) {
    for (uint8_t i = 0; i < (uint8_t)Signal::Count; i++)
      if (active_[i] && now - startMs_[i] >= SIGNALS[i].durationMs) active_[i] = false;
  }
  bool active(Signal s) const { return active_[(uint8_t)s]; }

private:
  uint32_t startMs_[(uint8_t)Signal::Count] = {};
  bool active_[(uint8_t)Signal::Count] = {};
};

// Коды UartLinkCloudState, у которых есть свой вид.
constexpr uint8_t LINK_WIFI_CONNECTING = 1;
constexpr uint8_t LINK_AWAITING_CLAIM = 4;
constexpr uint8_t LINK_MQTT_CONNECTING = 6;
constexpr uint8_t LINK_ONLINE = 7;
constexpr uint8_t LINK_WIFI_SETUP = 8;
constexpr uint8_t LINK_UNKNOWN = 0xFF; // heartbeat не было или он пропал

constexpr uint32_t WIFI_CONNECTING_DELAY_MS = 10000;
constexpr uint32_t PORTAL_UNAVAILABLE_DELAY_MS = 60000;

// Сеть есть. Неизвестный код сетью не считается: для него обычный вид.
constexpr bool linkHasNetwork(uint8_t code) { return code > LINK_WIFI_CONNECTING && code <= LINK_ONLINE; }

// Последнее состояние link и время, когда оно началось.
class LinkState {
public:
  explicit LinkState(uint32_t lossMs) : lossMs_(lossMs) {}

  void onHeartbeat(uint8_t newCode, uint32_t now) {
    if (newCode != code(now)) sinceMs_ = now;
    code_ = newCode;
    lastMs_ = now;
  }
  uint8_t code(uint32_t now) const { return code_ != LINK_UNKNOWN && now - lastMs_ < lossMs_ ? code_ : LINK_UNKNOWN; }
  uint32_t ageMs(uint32_t now) const { return now - sinceMs_; }

private:
  uint32_t lossMs_;
  uint32_t lastMs_ = 0;
  uint32_t sinceMs_ = 0;
  uint8_t code_ = LINK_UNKNOWN;
};

struct Input {
  bool fault = false;       // режим «авария»
  bool errorStored = false; // ошибка в журнале не сброшена
  bool working = false;     // нагрев, сушка, охлаждение, автонастройка
  Look work = {Effect::Solid, WHITE};
  bool indication = true; // пункт меню «ИНДИКАЦИЯ»
  uint8_t link = LINK_UNKNOWN;
  uint32_t linkAgeMs = 0;
  uint8_t ledCount = 10;
};

// Огонёк библиотеки шириной два диода: на такой ленте он стоит на месте и
// читается как «готово». Вместо него 1 с горит, 1 с погашено.
constexpr uint8_t CHASE_MIN_LEDS = 3;

inline Look chase(uint32_t color, uint8_t ledCount, uint32_t now) {
  if (ledCount >= CHASE_MIN_LEDS) return {Effect::Chase, color};
  return {Effect::Solid, now % 2000 < 1000 ? color : BLACK};
}

inline Look choose(const Input &in, const Signals &signals, uint32_t now) {
  const Look fault = {Effect::Blink, RED};
  const bool storedIdle = in.errorStored && !in.working;

  // Аварию и «Найти прибор» лента показывает и при выключенной индикации.
  if (in.fault) return fault;
  if (signals.active(Signal::Find)) return SIGNALS[(uint8_t)Signal::Find].look;
  if (!in.indication) return storedIdle ? fault : Look{Effect::Solid, WHITE};

  for (uint8_t i = 0; i < (uint8_t)Signal::Count; i++)
    if (signals.active((Signal)i)) return SIGNALS[i].look;

  if (in.working) return in.work;
  if (storedIdle) return fault;

  switch (in.link) {
  case LINK_WIFI_SETUP: return chase(GREEN, in.ledCount, now);
  case LINK_WIFI_CONNECTING:
    if (in.linkAgeMs >= WIFI_CONNECTING_DELAY_MS) return {Effect::Breathe, GREEN};
    break;
  case LINK_AWAITING_CLAIM: return chase(BLUE, in.ledCount, now);
  case LINK_MQTT_CONNECTING:
    if (in.linkAgeMs >= PORTAL_UNAVAILABLE_DELAY_MS) return {Effect::Breathe, BLUE};
    break;
  default: break;
  }
  return {Effect::Wave, WHITE};
}

} // namespace ledstate
