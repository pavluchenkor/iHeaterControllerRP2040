#include "hardware.h"

#define KASYAK_FINDER 1
#define LOG_LEVEL LOG_LEVEL_HADWARE
#define LOG_TAG "HADWARE"
#include "debug_log.h"

extern MenuState menu;

// ----------------- CONTROLLER -----------------
DryerController iHeater0(HEATER_PIN, FAN_PIN, SERVO_PIN, 256, 5, 0);
DryerController *controllers[NUM_UNITS] = {&iHeater0};

// ----------------- THERMISTORS -----------------
ThermistorSensor heaterSensor0 = ThermistorSensor::byType(THERM_HEATER_PIN, THERM_HEATER_MODEL, THERM_HEATER_PULLUP, THERM_HEATER_INLINE_R, ALPHA);
ThermistorSensor *heaterSensors[NUM_UNITS] = {&heaterSensor0};
ThermistorSensor chamberSensor = ThermistorSensor::byType(THERM_CHAMBER_PIN, THERM_CHAMBER_MODEL, THERM_CHAMBER_PULLUP, THERM_CHAMBER_INLINE_R, ALPHA);
ThermistorSensor bedSensor = ThermistorSensor::byType(THERM_BED_PIN, THERM_BED_MODEL, THERM_BED_PULLUP, THERM_BED_INLINE_R, ALPHA);

SensorReading bedReading() { return bedSensor.get(); }

// ----------------- SHT31 (необязательный) -----------------
Sht31Sensor airSht(SHT31_ADDRESS, &Wire);
static bool g_sht_present = false;
bool shtPresent() { return g_sht_present; }

uint8_t scanI2C(TwoWire &wire, const char *name) {
  Serial.printf("\nScanning I2C bus %s...\n", name);
  uint8_t count = 0;

  // безопасный диапазон 7-битных адресов (0x00..0x07 и 0x78..0x7F —
  // зарезервированы)
  for (uint8_t addr = 0x08; addr <= 0x77; addr++) {
    wire.beginTransmission(addr);
    uint8_t err = wire.endTransmission();
    if (err == 0) {
      Serial.printf("I2C device at 7-bit 0x%02X (write 0x%02X, read 0x%02X)\n", addr, (uint8_t)(addr << 1), (uint8_t)((addr << 1) | 1));
      count++;
    } else if (err == 4) {
      Serial.printf("Unknown error at 0x%02X\n", addr);
    }
  }
  if (!count) Serial.printf("No I2C devices found on bus %s\n", name);
  return count;
}

// ----------------- INIT -----------------
void initHardware() {
  const uint32_t nowMs = millis();

  // T1 и T2 обязательные: без них нагрев работает вслепую.
  heaterSensor0.begin();
  heaterSensor0.setRateHz(SAMPLE_RATE_HZ);
  chamberSensor.begin();
  chamberSensor.setRateHz(SAMPLE_RATE_HZ);
  report_sensor_error(0, ERRSRC_HEATER, heaterSensor0.get(), nowMs);
  report_sensor_error(0, ERRSRC_AIR, chamberSensor.get(), nowMs);

  // T3 опрашивается всегда, ошибки не публикует (см. hardware.h).
  bedSensor.begin();
  bedSensor.setRateHz(SAMPLE_RATE_HZ);

  // SHT31: отметить наличие. Отсутствие — не ошибка.
  g_sht_present = airSht.begin();
  if (g_sht_present) {
    airSht.setRateHz(10.0f);
    Serial.printf("[INIT] SHT31 0x%02X: present\n", SHT31_ADDRESS);
  } else {
    Serial.printf("[INIT] SHT31 0x%02X: not present, working without it\n", SHT31_ADDRESS);
  }

  iHeater0.begin();
}

// ----------------- READ SENSORS -----------------
DryerInputs readDryerInputs(uint8_t unit, uint32_t now) {
  DryerInputs in{};
  if (unit != 0) return in;

  heaterSensor0.tick(now);
  chamberSensor.tick(now);
  bedSensor.tick(now);

  const auto h = heaterSensor0.get();
  const auto c = chamberSensor.get();
  report_sensor_error(unit, ERRSRC_HEATER, h, millis());
  report_sensor_error(unit, ERRSRC_AIR, c, millis());

  in.heaterTempC = h.ok ? h.temperature : NAN;
  in.airTempC = c.ok ? c.temperature : NAN;
  in.airHumRH = NAN;

  // SHT31 не публикует ошибок: если датчик пропал, влажность станет NaN.
  if (g_sht_present) {
    airSht.tick(now);
    const auto a = airSht.get();
    if (a.ok) in.airHumRH = a.humidity;
  }
  return in;
}

/**** RETURN THE NUMBER OF CONTROLLERS CURRENTLY BROUGHT UP ****/
// Не menu.units_count: значение из меню может опережать железо на время
// горячей активации новой камеры. Опрос датчиков обязан ходить по снапшоту,
// иначе полезет на шину за юнитом, который ещё не инициализирован.
static inline uint8_t active_units() { return activeUnits(); }

// ----------------- LINK -----------------
// Link подключается только к UART0 (GPIO16/17). Наличие фиксируется при старте.
static bool g_link_present = false;
void setLinkPresent(bool present) { g_link_present = present; }
bool hasLink() { return g_link_present; }

// ----------------- UNITS -----------------
// На плате один контроллер, снапшот всегда равен 1.
static uint8_t g_hw_units = 1;

static inline uint8_t activeUnitsClamp(uint8_t n) { return (n < 1) ? 1 : (n > NUM_UNITS ? NUM_UNITS : n); }

void snapshotUnitsCount() { g_hw_units = activeUnitsClamp(menu.units_count); }

uint8_t activeUnits() { return g_hw_units; }

void report_sensor_error(uint8_t idx, ErrSource src, const SensorReading &rd, uint32_t now_ms) {
  if (rd.ok) return;

  // T1 — узел HEATER, T2 — узел AIR. Оба термисторы.
  if (src == ERRSRC_HEATER || src == ERRSRC_AIR) {
    report_therm_error(idx, src, static_cast<ThermErr>(rd.err), rd, now_ms);
  } else {
    ErrCode ec = sensor_err_code_for(src);
    POST_ERROR(ERRSEV_ERROR, idx, src, ec, "Sensor error", (int32_t)rd.err);
  }
}

// Thermistor error reporting
static inline void report_therm_error(uint8_t idx, ErrSource src, ThermErr err, const SensorReading &rd, uint32_t now_ms) {
  switch (err) {
  case ThermErr::ShortCircuit:
    POST_ERROR(ERRSEV_CRITICAL, idx, src, ERRC_SENSOR_SHORT, "Thermistor short circuit", (int32_t)rd.err);
    break;
  case ThermErr::OpenCircuit:
    DEBUG_E("Thermistor open circuit");
    POST_ERROR(ERRSEV_CRITICAL, idx, src, ERRC_SENSOR_OPEN, "Thermistor open circuit", (int32_t)rd.err);
    break;
  case ThermErr::OutOfRange: {
    DEBUG_E("Thermistor out of range: tC=%.1f", (double)rd.temperature);
    POST_ERROR(ERRSEV_ERROR, idx, src, ERRC_OUT_OF_RANGE, "Thermistor out of range", (int32_t)rd.err);
  } break;
  case ThermErr::NoTable:
    DEBUG_E("Thermistor model not set");
    POST_ERROR(ERRSEV_ERROR, idx, src, ERRC_CONFIG_INVALID, "Thermistor model not set", (int32_t)rd.err);
    break;
  case ThermErr::OK:
    break;
  }
}
