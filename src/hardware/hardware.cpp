#include "hardware.h"
#include "../RFID/GpioCs.h"
#include "../RFID/drivers/Pn5180Driver.h"

#define KASYAK_FINDER 1
#define LOG_LEVEL LOG_LEVEL_HADWARE
#define LOG_TAG "HADWARE"
#include "debug_log.h"

extern MenuState menu;

// ----------------- RFID -----------------
static GpioCs rfidCs0(RFID_CS0);
static Pn5180Driver pn5180_0(SPI1, rfidCs0, RFID_BUSY0, RFID_RST, RFID_IRQ0, RFID_MISO, RFID_MOSI, RFID_SCK);

// ----------------- SCALES -----------------
// Объект создаётся в initHardware() по getScalesPort()
HX711Multi *hx711MultiPtr = nullptr;

// ----------------- CONTROLLERS -----------------
DryerController iDryer0(HEATER0, FAN0, SERVO0, 256, 5, 0);
DryerController iDryer1(HEATER1, FAN1, SERVO1, 256, 5, 1);
DryerController iDryer2(HEATER2, FAN2, SERVO2, 256, 5, 2);
DryerController *controllers[3] = {&iDryer0, &iDryer1, &iDryer2};

// ----------------- HEATER SENSORS -----------------
auto makeHeaterSensor0() { return ThermistorSensor::byType(THERMISTOR0, HEATER_UNIT0_THERMISTOR_MODEL, PULLUP_UNIT0, INLINE_RESISTOR_UNIT0, ALPHA); }
auto makeHeaterSensor1() { return ThermistorSensor::byType(THERMISTOR1, HEATER_UNIT1_THERMISTOR_MODEL, PULLUP_UNIT1, INLINE_RESISTOR_UNIT1, ALPHA); }
ThermistorSensor heaterSensor0 = makeHeaterSensor0();
ThermistorSensor heaterSensor1 = makeHeaterSensor1();

auto makeHeaterSensor2() { return ThermistorSensor::byType(THERMISTOR2, HEATER_UNIT2_THERMISTOR_MODEL, PULLUP_UNIT2, INLINE_RESISTOR_UNIT2, ALPHA); }
ThermistorSensor heaterSensor2 = makeHeaterSensor2();
ThermistorSensor *heaterSensors[3] = {&heaterSensor0, &heaterSensor1, &heaterSensor2};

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

Sht31Sensor airSensor0(SHT31_ADDR_UNIT0, &Wire);
Sht31Sensor airSensor1(SHT31_ADDR_UNIT1, &Wire);
Sht31Sensor airSensor2(SHT31_ADDR_UNIT2, &Wire1);
Sht31Sensor *airSensors[3] = {&airSensor0, &airSensor1, &airSensor2};

static void initShtWithLog(uint8_t idx, Sht31Sensor &s, const char *name, float rate_hz) {
  Serial.print("[INIT] ");
  Serial.print(name);
  Serial.print(": ");
  if (!s.begin()) {
    auto r = s.get();
    Serial.print("FAILED, err=");
    Serial.print(r.err);
    Serial.print(" (");
    Serial.print(shtErrToStr(r.err));
    Serial.println(")");
  } else {
    s.setRateHz(rate_hz);
    delay(50); // время на инициализацию
    Serial.println("OK");
  }
}

// ----------------- INIT -----------------
void initHardware() {
  extern MenuState menu;
  DEBUG_I("[initHardware] START: units_count=%u", activeUnits());

  const uint8_t N = active_units();
  DEBUG_I("[initHardware] N=%u (active_units)", N);

  if (N >= 1) {
    heaterSensor0.begin();
    heaterSensor0.setRateHz(SAMPLE_RATE_HZ);
  }
  if (N >= 2) {
    heaterSensor1.begin();
    heaterSensor1.setRateHz(SAMPLE_RATE_HZ);
  }
  if (N >= 3) {
    heaterSensor2.begin();
    heaterSensor2.setRateHz(SAMPLE_RATE_HZ);
  }
  // Первичная проверка статуса датчиков нагревателя только активные
  uint32_t nowMs = millis();

  if (N >= 1) {
    auto rd0 = heaterSensor0.get();
    report_sensor_error(0, ERRSRC_HEATER, rd0, nowMs);
  }
  if (N >= 2) {
    auto rd1 = heaterSensor1.get();
    report_sensor_error(1, ERRSRC_HEATER, rd1, nowMs);
  }
  if (N >= 3) {
    auto rd2 = heaterSensor2.get();
    report_sensor_error(2, ERRSRC_HEATER, rd2, nowMs);
  }
  // AIR SENSORS
  Serial.println("[INIT] SHT31 I2C addresses:");
  Serial.printf("  UNIT0: 0x%02x, UNIT1: 0x%02x, UNIT2: 0x%02x\n", SHT31_ADDR_UNIT0, SHT31_ADDR_UNIT1, SHT31_ADDR_UNIT2);

  // Используем sprintf для форматирования адресов в runtime
  char sht0_name[32], sht1_name[32], sht2_name[32];
  snprintf(sht0_name, sizeof(sht0_name), "SHT0(Wire,0x%02x)", SHT31_ADDR_UNIT0);
  snprintf(sht1_name, sizeof(sht1_name), "SHT1(Wire1,0x%02x)", SHT31_ADDR_UNIT1);
  snprintf(sht2_name, sizeof(sht2_name), "SHT2(Wire1,0x%02x)", SHT31_ADDR_UNIT2);

  if (N >= 1) initShtWithLog(0, airSensor0, sht0_name, 10.0f);
  if (N >= 2) initShtWithLog(1, airSensor1, sht1_name, 10.0f);
  if (N >= 3) initShtWithLog(2, airSensor2, sht2_name, 10.0f);

  if (N >= 1) {
    auto rd0 = airSensor0.get();
    report_sensor_error(0, ERRSRC_AIR, rd0, nowMs);
  }
  if (N >= 2) {
    auto rd1 = airSensor1.get();
    report_sensor_error(1, ERRSRC_AIR, rd1, nowMs);
  }
  if (N >= 3) {
    auto rd2 = airSensor2.get();
    report_sensor_error(2, ERRSRC_AIR, rd2, nowMs);
  }
  // Контроллеры
  if (N >= 1) iDryer0.begin();
  if (N >= 2) iDryer1.begin();
  if (N >= 3) iDryer2.begin();

  // HX711 init по рантайм-конфигурации портов
  uint8_t scalesPort = getScalesPort();
  if (scalesPort == 1) {
    hx711MultiPtr = new HX711Multi(menu.scales_count, HEATER1, FAN1, SERVO1, THERMISTOR1);
  } else if (scalesPort == 2) {
    hx711MultiPtr = new HX711Multi(menu.scales_count, HEATER2, FAN2, SERVO2, THERMISTOR2);
  }
  if (hx711MultiPtr) {
    hx711MultiPtr->begin(128);
    DEBUG_I("HX711 inited on Port%u", scalesPort);
  } else {
    DEBUG_I("HX711 not configured (no SCL port)");
  }

  // RFID: single-reader configuration, reader0 -> unit0
  rfidManager.addReader(&pn5180_0, 0);
  rfidManager.begin();
}

// ----------------- READ SENSORS -----------------
DryerInputs readDryerInputs(uint8_t unit, uint32_t now) {
  DryerInputs in{};
  const uint8_t N = active_units();
  if (unit >= N) return in; // неактивный блок - пусто

  airSensors[unit]->tick(now);
  heaterSensors[unit]->tick(now);

  auto a = airSensors[unit]->get();
  auto h = heaterSensors[unit]->get();

  report_sensor_error(unit, ERRSRC_AIR, a, millis());
  report_sensor_error(unit, ERRSRC_HEATER, h, millis());

  // Точка отладки раз в 2 секунды: сравнить показания SHT31 с тем, что ушло в MQTT telemetry
  static uint32_t s_lastDbg = 0;
  uint32_t nowMs = millis();
  if (nowMs - s_lastDbg > 2000) {
    s_lastDbg = nowMs;
    // Serial.printf("[SHT] u=%u menu.uc=%u air ok=%d t=%.2f h=%.2f | heater ok=%d t=%.2f\n",
    //               unit, menu.units_count, a.ok, a.temperature, a.humidity, h.ok, h.temperature);
  }

  in.airTempC = a.ok ? a.temperature : NAN;
  in.airHumRH = a.ok ? a.humidity : NAN;
  in.heaterTempC = h.ok ? h.temperature : NAN;
  return in;
}

/**** RETURN THE NUMBER OF CONTROLLERS CURRENTLY BROUGHT UP ****/
// Не menu.units_count: значение из меню может опережать железо на время
// горячей активации новой камеры. Опрос датчиков обязан ходить по снапшоту,
// иначе полезет на шину за юнитом, который ещё не инициализирован.
static inline uint8_t active_units() { return activeUnits(); }

// ----------------- PORT CONFIG -----------------
const char *portModeToString(PortMode mode) {
  switch (mode) {
  case PORT_EXT:
    return "EXT";
  case PORT_SCREEN:
    return "SCR";
  case PORT_SCALES:
    return "SCL";
  case PORT_LINK:
    return "LNK";
  default:
    return "???";
  }
}

bool isPortModeValid(uint8_t port, PortMode mode) {
  // Допустимые режимы по портам:
  //   Port1: EXT, SCL
  //   Port2: EXT, SCL, LNK
  //   Port3: SCR, LNK
  switch (port) {
  case 1:
    if (mode != PORT_EXT && mode != PORT_SCALES) return false;
    break;
  case 2:
    if (mode != PORT_EXT && mode != PORT_SCALES && mode != PORT_LINK) return false;
    break;
  case 3:
    if (mode != PORT_SCREEN && mode != PORT_LINK) return false;
    break;
  default:
    return false;
  }

  // Singleton: SCR, SCL, LNK — только один экземпляр во всей системе
  PortMode others[2];
  if (port == 1) {
    others[0] = (PortMode)menu.port2_mode;
    others[1] = (PortMode)menu.port3_mode;
  } else if (port == 2) {
    others[0] = (PortMode)menu.port1_mode;
    others[1] = (PortMode)menu.port3_mode;
  } else {
    others[0] = (PortMode)menu.port1_mode;
    others[1] = (PortMode)menu.port2_mode;
  }

  if (mode == PORT_SCREEN || mode == PORT_SCALES || mode == PORT_LINK) {
    if (others[0] == mode || others[1] == mode) return false;
  }

  // EXT подряд от Port1: Port2=EXT требует Port1=EXT
  if (port == 2 && mode == PORT_EXT && menu.port1_mode != PORT_EXT) return false;

  return true;
}

// Снапшот конфигурации портов (фиксируется при старте, не меняется до ребута)
static uint8_t g_hw_port1 = PORT_EXT;
static uint8_t g_hw_port2 = PORT_EXT;
static uint8_t g_hw_port3 = PORT_SCREEN;
static bool g_hw_cradle_link = false;

void snapshotPortConfig() {
  g_hw_port1 = menu.port1_mode;
  g_hw_port2 = menu.port2_mode;
  g_hw_port3 = menu.port3_mode;
}

// Снапшот количества юнитов. Как и порты, железо работает по нему, а не по
// menu.units_count: значение в меню — это «сколько хочет пользователь», а
// снапшот — «сколько реально поднято». Разъезжаются они ровно на время
// горячей активации (unit_hotplug), пока идёт поиск датчика новой камеры.
static uint8_t g_hw_units = 1;

static inline uint8_t activeUnitsClamp(uint8_t n) { return (n < 1) ? 1 : (n > NUM_UNITS ? NUM_UNITS : n); }

void snapshotUnitsCount() { g_hw_units = activeUnitsClamp(menu.units_count); }

uint8_t activeUnits() { return g_hw_units; }

void setActiveUnits(uint8_t n) { g_hw_units = activeUnitsClamp(n); }

// ----------------- ГОРЯЧАЯ АКТИВАЦИЯ КАМЕРЫ -----------------
// Повторяет ту же последовательность, что initHardware() делает для юнита на
// старте. Вызывать можно в любой момент из loop-контекста: ядро одно, гонок с
// опросом датчиков нет, а активное число камер поднимает уже вызывающий —
// только после того, как эта функция вернула true.
bool bringUpUnit(uint8_t idx, uint32_t now) {
  if (idx >= NUM_UNITS) return false;

  // Юнит 2 (idx 2) живёт на Wire1 — той же шине, что экран. Если экрана нет,
  // шина могла остаться неподнятой (см. setup). Юниты 0 и 1 сидят на Wire,
  // она поднимается всегда.
  if (idx >= 2) {
    static bool wire1Started = false;
    if (!wire1Started && !hasScreen()) {
      Wire1.setSDA(SDA13);
      Wire1.setSCL(SCL13);
      Wire1.begin();
      wire1Started = true;
      DEBUG_I("[bringUpUnit] Wire1 started for unit %u", idx);
    }
  }

  // Датчик воздуха — единственный признак присутствия модуля: он на I2C и
  // либо отвечает ACK'ом на свой адрес, либо нет. Термистор по ADC не
  // детектируется, поэтому в критерий не входит.
  Sht31Sensor *air = get_air_sensor(idx);
  if (!air) return false;
  // begin() делает soft-reset и запускает новое измерение. Если датчик уже
  // отдал валидное значение (так приходит горячая активация — unit_hotplug
  // сперва дожидается данных), повторный reset выбросил бы это состояние, и
  // первый же опрос после включения камеры попал бы в окно «измерение ещё не
  // готово» — то есть выдал бы ошибку SHT no data на ровном месте.
  if (!air->get().ok) {
    if (!air->begin()) {
      DEBUG_W("[bringUpUnit] unit %u: air sensor not responding", idx);
      return false;
    }
    air->setRateHz(10.0f);
  }

  ThermistorSensor *heat = get_heater_sensor(idx);
  if (heat) {
    heat->begin();
    heat->setRateHz(SAMPLE_RATE_HZ);
    heat->tick(millis()); // первый сэмпл до того, как камеру увидит цикл опроса
  }

  DryerController *ctrl = get_controller(idx);
  if (!ctrl) {
    DEBUG_E("[bringUpUnit] unit %u: controller is NULL", idx);
    return false;
  }
  ctrl->begin(); // серво attach, pinMode вентилятора и нагревателя

  // Те же параметры, что блок PID SETUP в setup()
  ctrl->setHeaterPid(idx, PID_ACT_HEATER, menu.pid_kp_heater[idx], menu.pid_ki_heater[idx], menu.pid_kd_heater[idx],
                     /*minOut*/ 0.0f, /*maxOut*/ 100.0f, /*sample*/ PID_UPDATE_INTERVAL_S,
                     /*gain_multiplier*/ menu.pid_gain_heater[idx]);
  ctrl->setAirPid(idx, PID_ACT_AIR, menu.pid_kp_chamber[idx], menu.pid_ki_chamber[idx], menu.pid_kd_chamber[idx],
                  /*minOut*/ 0.0f, /*maxOut*/ menu.heater_max_temp[idx], /*sample*/ PID_UPDATE_INTERVAL_S,
                  /*gain_multiplier*/ menu.pid_gain_chamber[idx]);
  ctrl->applyServoFromMenu(idx, true);

  DEBUG_I("[bringUpUnit] unit %u is up", idx);
  return true;
}

void shutDownUnit(uint8_t idx) {
  if (idx >= NUM_UNITS) return;
  DryerController *ctrl = get_controller(idx);
  if (!ctrl) return;
  ctrl->stop(); // режим в Idle, нагрев и обдув снимаются внутри
  DEBUG_I("[shutDownUnit] unit %u is down", idx);
}

void setCradleLink(bool active) { g_hw_cradle_link = active; }

// Runtime queries — все по снапшоту, не по menu.*
uint8_t portModeSnapshot(uint8_t port) {
  if (port == 1) return g_hw_port1;
  if (port == 2) return g_hw_port2;
  if (port == 3) return g_hw_port3;
  return PORT_EXT;
}

static bool g_screen_present = true;
void setScreenPresent(bool present) { g_screen_present = present; }
bool hasScreen() { return g_hw_port3 == PORT_SCREEN && g_screen_present; }
bool hasLink() { return g_hw_cradle_link || g_hw_port2 == PORT_LINK || g_hw_port3 == PORT_LINK; }
uint8_t getLinkPort() { return (g_hw_port2 == PORT_LINK) ? 2 : (g_hw_port3 == PORT_LINK) ? 3 : 0; }
uint8_t getScalesPort() { return (g_hw_port1 == PORT_SCALES) ? 1 : (g_hw_port2 == PORT_SCALES) ? 2 : 0; }

bool isPortExt(uint8_t port) {
  if (port == 0) return true; // Port0 всегда MAIN
  if (port == 1) return g_hw_port1 == PORT_EXT;
  if (port == 2) return g_hw_port2 == PORT_EXT;
  if (port == 3) return g_hw_port3 == PORT_EXT;
  return false;
}

uint8_t calcMaxUnits() {
  uint8_t max = 1; // Port0 всегда MAIN
  if (g_hw_port1 == PORT_EXT) {
    max = 2;
    if (g_hw_port2 == PORT_EXT) max = 3;
  }
  return max;
}

void report_sensor_error(uint8_t idx, ErrSource src, const SensorReading &rd, uint32_t now_ms) {
  if (rd.ok) return;

  // Разбираем по узлу, а не по типу чипа: одна и та же неисправность должна
  // выглядеть одинаково и при старте, и в работе. Раньше термистор при
  // инициализации репортился как THERMISTOR, а в цикле как HEATER — журнал
  // дедуплицирует по (code, source, unit), и один обрыв занимал две записи.
  if (src == ERRSRC_HEATER) {
    report_therm_error(idx, src, static_cast<ThermErr>(rd.err), rd, now_ms);
  } else if (src == ERRSRC_AIR) {
    report_sht_error(idx, src, static_cast<ShtErr>(rd.err), rd, now_ms);
  } else { // SERVO/SCALE — разбора нет, заглушка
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

// SHT31 error reporting
//
// ВСЕ отказы климата — CRITICAL, то есть стоп всего устройства. Обоснование:
// датчики камер сидят на общей I2C-шине (U1 и U2 на Wire, U3 на Wire1), и по
// отказу одного адреса нельзя понять, умер чип или легла линия. А ослепшая
// камера продолжила бы греть, не зная температуры воздуха. Гадать здесь
// нельзя — глушим всё. Термистор нагревателя тут ни при чём: у него своя
// ADC-линия на камеру, его отказы разбираются отдельно.
static inline void report_sht_error(uint8_t idx, ErrSource src, ShtErr err, const SensorReading &rd, uint32_t now_ms) {
  switch (err) {
  case ShtErr::NotFound:
    POST_ERROR(ERRSEV_CRITICAL, idx, src, ERRC_NO_RESPONSE, "SHT not found", 0); // begin() не увидел чип
    break;
  case ShtErr::NoData:
    POST_ERROR(ERRSEV_CRITICAL, idx, src, ERRC_TIMEOUT, "SHT no data", 0); // dataReady() молчит
    break;
  case ShtErr::ReadFail:
    // Нет ACK или битый CRC — поднимается после READ_FAIL_LIMIT неудач подряд,
    // одиночная помеха на шине сюда не долетает (см. Sht31Sensor::tick).
    POST_ERROR(ERRSEV_CRITICAL, idx, src, ERRC_SENSOR_INVALID, "SHT read failed", 0);
    break;
  case ShtErr::OutOfRange: {
    int32_t t10 = isfinite(rd.temperature) ? (int32_t)lroundf(rd.temperature) : 0;
    POST_ERROR(ERRSEV_CRITICAL, idx, src, ERRC_OUT_OF_RANGE, "SHT out of range", t10);
  } break;
  case ShtErr::OK:
    break;
  }
}
