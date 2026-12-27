// Прошивка контроллера нагревателя камеры. Плата: iHeater r2.0 (RP2040).

#include "configuration.h"
#include "controller/control.h"
#include "error/error_bus.h"
#include "error/error_eelog.h"
#include "error/error_names.h"
#include "error/error_post.h"
#include "error/error_table.h"
#include "hardware/hardware.h"
#include "leds/leds.h"
#include "menu/menu_bindings.h"
#include "menu/menu_eeprom.h"
#include "menu/menu_eeprom_io.h"
#include "menu/menu_ids.h"
#include "menu/menu_state.h"
#include "menu/menu_state_dump.h"
#include "menu/menu_types.h"
#include "sensor/Sensor.h"
#include "sensor/Sht31Sensor.h"
#include "sensor/ThermistorSensor.h"
#include "session/session_counters.h"
#include "uart/ota_proxy_rp.h"
#include "uart/uart_manager.h"
#include "version.h"
#include <Arduino.h>
#include <EEPROM.h>
#include <SHT31.h>
#include <Servo.h>
#include <Wire.h>
#include <WorkTimeCounter.h>
#include <ema_filter.h>
#include <thermistor.h>
#include <uart/uart_bridge.h>

#define KASYAK_FINDER 1
// DEBUG_I/DEBUG_W блокируют Serial.print() на 1-5мс → RX FIFO переполняется.
// При проблемах с переполнением снижать уровень до LOG_LEVEL_ERROR
#define LOG_LEVEL LOG_LEVEL_INFO
#define LOG_TAG "MAIN"
#include "debug_log.h"

// Runtime gate: true = IDLE (все логи), false = активный режим (только WARN+/OPR)
volatile bool g_verbose_logs = true;

#ifndef EE_EEPROM_SIZE
#define EE_EEPROM_SIZE 4096 // фиксированный размер EEPROM, чтобы не сдвигать системную зону (таймер и калибровки)
#endif

// ----------------- WorkHoursCounter -----------------
WorkTimeCounter wtc;

// ----------------- UART -----------------
#include <hal/hal_arduino.h>
using namespace idryer::hal;

// Link — только UART0 (GPIO16/17).
ArduinoSerial uartSerial1(Serial1);
LinkSerial linkSerial(uartSerial1);

void serviceTasks(uint32_t now);
void handlePendingUartCommands();

void waitSerial(uint32_t timeout_ms = 2000) {
  // Ждём терминал недолго и только ради читаемого boot-лога. Держать здесь
  // десятки секунд нельзя: без открытого USB контроллер досиживает весь
  // таймаут молча, ESP всё это время шлёт HelloRequest впустую и показывает
  // «нет связи с контроллером».
  uint32_t t0 = millis();
  while (!Serial) {
    if (millis() - t0 > timeout_ms) break;
    delay(10);
  }
  delay(200);
}


static void errorReportTick(uint32_t now);

// Очистить журнал ошибок и снять аварию.
static void clearAllErrors() {
  errlog_clear();
  for (uint8_t i = 0; i < activeUnits(); i++) {
    if (controllers[i] && controllers[i]->mode() == DryerMode::Error) {
      controllers[i]->clearFault(); // Переводим в Idle и безопасно выключаем
      DEBUG_I("[MAIN] Unit %d reset from Error to Idle", i);
    }
  }
  ledsClearErrors();
}

static const char *modeName(DryerMode m) {
  switch (m) {
  case DryerMode::Error: return "ERROR";
  case DryerMode::Idle: return "IDLE";
  case DryerMode::Heating: return "HEATING";
  case DryerMode::Drying: return "DRYING";
  case DryerMode::Cooling: return "COOLING";
  case DryerMode::PidAutoTune: return "PID_AUTOTUNE";
  }
  return "?";
}

static void printDebugStatus() {
  const DryerController &c = *controllers[0];
  const DryerInputs in = c.getInputs();
  const uint32_t now = millis();
  Serial.printf("[STATUS] mode=%s target=%.1f T1=%.1f T2=%.1f T3=%.1f RH=%.0f power=%.0f%% fan=%s flap=%s timer=%s elapsed=%lus left=%lus errors=%u SHT31=%s SGP40=%s\n",
                modeName(c.mode()), c.getStatusTargetTempC10() / 10.0, (double)in.heaterTempC, (double)in.airTempC,
                (double)in.bedTempC, (double)in.airHumRH, (double)(c.heaterPower01() * 100.0f), c.fanOn() ? "on" : "off",
                c.flapIsOpen() ? "open" : "closed", c.timerRunning() ? "running" : c.isHeatingMode() ? "warm-up" : "off",
                (unsigned long)c.getStatusElapsedSeconds(now),
                (unsigned long)c.getStatusTotalRemainingSeconds(now), (unsigned)errlog_count(), shtPresent() ? "yes" : "no",
                sgpPresent() ? "yes" : "no");
}

// set <пункт> <значение>: значение вне границ пункта прижимается к границе.
static void debugSetMenu(char *args) {
  char *save = nullptr;
  const char *name = strtok_r(args, " ", &save);
  const char *value = strtok_r(nullptr, " ", &save);
  char *end = nullptr;
  float v = value ? strtof(value, &end) : NAN;
  if (!name || !value || *end != '\0' || !isfinite(v) || strtok_r(nullptr, " ", &save)) {
    Serial.println("[SET] usage: set <item> <number>");
    return;
  }
  const MenuBinding *b = menu_find_bind(name);
  if (!b || isReadOnlyMenuId(b->id)) {
    Serial.printf("[SET] %s: %s\n", name, b ? "read-only" : "unknown item");
    return;
  }
  const MenuItem &item = g_menu[b->id];
  if (item.type == MN_VALUE) v = constrain(v, item.u.value.minv, item.u.value.maxv);
  else v = (v != 0.0f) ? 1.0f : 0.0f;
  menu_apply_by_bind(name, v);
  Serial.printf("[SET] %s = %g\n", name, (double)v);
}

// Строки настроек берутся из меню: диапазон и текущее значение всегда верные.
static void printSettingsHelp(uint8_t lang, bool plastics) {
  int16_t section = -1;
  for (uint16_t i = 0; i < g_bindings_count; ++i) {
    const MenuBinding &b = g_bindings[i];
    if ((strncmp(b.bind, "mat_", 4) == 0) != plastics) continue;
    const MenuItem &item = g_menu[b.id];
    if (item.parent != section) {
      section = item.parent;
      Serial.printf("\n%s\n", g_menu[section].title[lang]);
    }

    union { float f; uint32_t u32; int32_t i32; uint16_t u16; uint8_t u8; bool b; } raw = {};
    menu_read_by_bind(b.bind, &raw);
    float v = 0.0f;
    switch (b.vtype) {
    case VT_F32: v = raw.f; break;
    case VT_U16: v = raw.u16; break;
    case VT_U8: v = raw.u8; break;
    case VT_I32: v = raw.i32; break;
    case VT_BOOL: v = raw.b ? 1.0f : 0.0f; break;
    case VT_U32: v = raw.u32; break;
    }

    char line[48];
    const bool readOnly = isReadOnlyMenuId(b.id);
    snprintf(line, sizeof(line), "%s%s %g", readOnly ? "" : "set ", b.bind, (double)v);
    Serial.printf("  %-34s %s", line, item.title[lang]);
    if (readOnly) Serial.print(lang == 0 ? ", только чтение" : ", read-only");
    else if (item.type == MN_VALUE) Serial.printf(", %g..%g %s", (double)item.u.value.minv, (double)item.u.value.maxv, item.unit[lang] ? item.unit[lang] : "");
    else Serial.print(lang == 0 ? ", 1 вкл / 0 выкл" : ", 1 on / 0 off");
    Serial.println();
  }
}

static void printDebugHelp() {
  static const struct {
    const char *cmd;
    const char *text[2];
  } kCommands[] = {
      {"heat", {"включить подогрев камеры", "start chamber heating"}},
      {"dry", {"включить сушку", "start drying"}},
      {"cool", {"начать контролируемое охлаждение", "start controlled cooling"}},
      {"stop", {"выключить нагрев сразу", "stop heating at once"}},
      {"status", {"режим, цель, температуры, мощность, таймер", "mode, target, temperatures, power, timer"}},
      {"errclear", {"сбросить ошибки и аварию", "clear errors and the fault"}},
      {"set <item> <number>", {"изменить настройку, пример: set heat_temp 50", "change a setting, example: set heat_temp 50"}},
      {"help", {"эта справка", "this help"}},
      {"help mat", {"температуры по пластикам", "temperatures by plastic"}},
  };
  const uint8_t lang = menu.language == 0 ? 0 : 1;
  Serial.println(lang == 0 ? "\nКОМАНДЫ" : "\nCOMMANDS");
  for (const auto &c : kCommands) Serial.printf("  %-34s %s\n", c.cmd, c.text[lang]);
  Serial.println(lang == 0 ? "\nНАСТРОЙКИ, показано текущее значение" : "\nSETTINGS, the current value is shown");
  printSettingsHelp(lang, false);
}

static void runDebugCommand(char *cmd) {
  Serial.printf("[SERIAL] cmd='%s'\n", cmd);
  DryerController &c = *controllers[0];

  if (strcmp(cmd, "status") == 0) {
    printDebugStatus();
  } else if (strcmp(cmd, "heat") == 0) {
    Serial.println(c.startHeating() ? "[SERIAL] ok" : "[SERIAL] rejected: fault, use errclear");
  } else if (strcmp(cmd, "dry") == 0) {
    Serial.println(c.startDrying() ? "[SERIAL] ok" : "[SERIAL] rejected: fault, use errclear");
  } else if (strcmp(cmd, "cool") == 0) {
    Serial.println(c.finishHeatingSmooth() ? "[SERIAL] ok" : "[SERIAL] rejected: not heating");
  } else if (strcmp(cmd, "stop") == 0) {
    c.stop();
    Serial.println("[SERIAL] ok");
  } else if (strncmp(cmd, "set ", 4) == 0) {
    debugSetMenu(cmd + 4);
  } else if (strcmp(cmd, "errclear") == 0) {
    clearAllErrors();
    Serial.println("[ERRLOG] cleared");
  } else if (strcmp(cmd, "help") == 0 || strcmp(cmd, "?") == 0) {
    printDebugHelp();
  } else if (strcmp(cmd, "help mat") == 0) {
    printSettingsHelp(menu.language == 0 ? 0 : 1, true);
  } else {
    Serial.println("[SERIAL] unknown command, type help");
  }
}

/**
 * @brief Обработчик debug-команд из USB Serial. Команда заканчивается Enter:
 * монитор порта шлёт набранные символы по одному.
 */
static void serviceSerialDebugCommands() {
  static char cmdBuf[64] = {};
  static uint8_t cmdLen = 0;
  static bool overflow = false;

  while (Serial.available() > 0) {
    const char c = static_cast<char>(Serial.read());
    if (c != '\r' && c != '\n') {
      if (cmdLen + 1 < sizeof(cmdBuf)) cmdBuf[cmdLen++] = c;
      else overflow = true;
      continue;
    }
    while (cmdLen > 0 && (cmdBuf[cmdLen - 1] == ' ' || cmdBuf[cmdLen - 1] == '\t')) cmdLen--;
    cmdBuf[cmdLen] = '\0';
    if (overflow) Serial.println("[SERIAL] command too long");
    else if (cmdLen > 0) runDebugCommand(cmdBuf);
    cmdLen = 0;
    overflow = false;
  }
}

// Температура стола видна в USB-порту всегда, в любом режиме.
static void debugBedTick(uint32_t now) {
  static uint32_t lastPrintMs = 0;
  if (now - lastPrintMs < 2000) return;
  lastPrintMs = now;
  Serial.printf("[BED] T3=%.1f trigger=%s on=%u off=%u mode=%s\n", (double)controllers[0]->getInputs().bedTempC,
                menu.bed_trig_enabled ? "on" : "off",
                (unsigned)menu.bed_trig_on_temp, (unsigned)menu.bed_trig_off_temp, modeName(controllers[0]->mode()));
}

void printDryerInputs(const char *name, const DryerInputs &in, uint32_t now) {
  static uint32_t last_print = 0;
  if (now - last_print < 2500) return;
  last_print = now;
  DEBUG_I("AirT:%.2f, Hum:%.2f, HeaterT:%.2f", in.airTempC, in.airHumRH, in.heaterTempC);
}

static const char *modeToStr(DryerMode m) {
  switch (m) {
  case DryerMode::Idle:
    return "Idle";
  case DryerMode::Drying:
    return "Drying";
  case DryerMode::Heating:
    return "Heating";
  case DryerMode::Cooling:
    return "Cooling";
  case DryerMode::Error:
    return "Error";
  case DryerMode::PidAutoTune:
    return "AutoTune";
  default:
    return "?";
  }
}

static void printControllerBrief(uint32_t now, DryerMode m) {
  static uint32_t last = 0;
  if (now - last < 2000) return;
  last = now;
  DEBUG_I("mode=%s air_sp=", modeToStr(m));
}

void safety_supervisor_tick(uint32_t now);

// Отправка сохранённых ошибок в бэк по UART
static void sendStoredErrorsToBackend() {
  if (!hasLink()) return;
  uint16_t count = errlog_count();
  if (count == 0) return;

  for (uint16_t i = 0; i < count; ++i) {
    ErrLogRec rec{};
    if (!errlog_read_ith_oldest(i, &rec)) break;

    idryer::UartLogPayload payload{};
    const char *sev = (rec.severity == ERRSEV_CRITICAL) ? "CRIT" : (rec.severity == ERRSEV_ERROR) ? "ERROR" : (rec.severity == ERRSEV_WARNING) ? "WARN" : "INFO";
    strncpy(payload.severity, sev, sizeof(payload.severity) - 1);

    const char *src = errsrc_short_name((ErrSource)rec.source);
    if (src) strncpy(payload.source, src, sizeof(payload.source) - 1);

    const char *evt = errcode_machine_name((ErrCode)rec.code);
    if (evt) strncpy(payload.event, evt, sizeof(payload.event) - 1);

    const char *msg = errcode_human_text((ErrCode)rec.code);
    if (msg) strncpy(payload.message, msg, sizeof(payload.message) - 1);

    payload.unitId = rec.ctrl_id;

    uartBridge.sendLog(payload);
  }
}

static void printStoredErrorsToSerial() {
  uint16_t count = errlog_count();
  if (count == 0) return;

  Serial.printf("[ERRLOG] stored errors: count=%u\n", (unsigned)count);

  for (uint16_t i = 0; i < count; ++i) {
    ErrLogRec rec{};
    if (!errlog_read_ith_oldest(i, &rec)) break;

    ErrorEvent ev{};
    ev.ts_ms = rec.ts_ms;
    ev.severity = (ErrSeverity)rec.severity;
    ev.source = (ErrSource)rec.source;
    ev.code = (ErrCode)rec.code;
    ev.msg = errcode_human(ev.code);
    ev.data = rec.data;
    ev.ctrl_id = rec.ctrl_id;

    char line[160];
    error_format_line(&ev, line, sizeof(line));
    Serial.printf("[ERRLOG] #%u count=%u %s\n", (unsigned)i, (unsigned)rec.count, line);
  }
}

// Периодическая отправка ошибок, пока лог не очищен (работает из serviceTasks)
static void errorReportTick(uint32_t now) {
  static uint32_t next_send_ms = 0;
  static uint32_t next_serial_ms = 0;
  static bool errors_reported = false;

  bool hasErrors = errlog_count() > 0;

  if (hasErrors) {
    if (!errors_reported) {
      errors_reported = true;
      printStoredErrorsToSerial();
      next_serial_ms = now + 15000;
    }

    if ((int32_t)(now - next_serial_ms) >= 0) {
      printStoredErrorsToSerial();
      next_serial_ms = now + 15000;
    }

    // Ждём, пока LINK станет готовым, чтобы не слать в пустоту. Как только он
    // поднялся — отправляем сразу: экран уже знает из статуса, что авария не
    // снята, и ждёт текст. Иначе он до 15 секунд показывает заглушку.
    if (uartLinkReady() && (uartLinkJustUp() || (int32_t)(now - next_send_ms) >= 0)) {
      sendStoredErrorsToBackend();
      next_send_ms = now + 15000; // каждые ~15 секунд
    }
  } else {
    errors_reported = false;
    next_send_ms = now + 15000;
    next_serial_ms = now + 15000;
  }
}

// ============================================================================
// UART Protocol - см. src/uart/uart_manager.h
// ============================================================================

// Прижимает все значения меню к min/max из menu_v2.yaml. true — что-то исправлено.
static bool clampMenuToLimits() {
  bool fixed = false;
  for (uint16_t i = 0; i < MENU__COUNT; i++) {
    const MenuItem &item = g_menu[i];
    if (item.type != MN_VALUE || !item.u.value.ptr) continue;
    const ValueSpec &v = item.u.value;
    auto clampTo = [&](auto *p) {
      const float cur = (float)*p;
      float val = cur;
      if (!isfinite(val) || val < v.minv) val = v.minv;
      else if (val > v.maxv) val = v.maxv;
      if (val == cur) return;
      DEBUG_W("EEPROM: menu item %u out of limits, set to %.2f", (unsigned)item.id, (double)val);
      *p = val;
      fixed = true;
    };
    switch (v.vtype) {
    case VT_F32: clampTo((float *)v.ptr); break;
    case VT_U16: clampTo((uint16_t *)v.ptr); break;
    case VT_U8: clampTo((uint8_t *)v.ptr); break;
    case VT_I32: clampTo((int32_t *)v.ptr); break;
    case VT_U32: clampTo((uint32_t *)v.ptr); break;
    default: break; // bool
    }
  }
  return fixed;
}

void setup() {
  Serial.begin(115200); // Initialize serial communication at 115200 baud rate
  waitSerial();
  DEBUG_I("start");
  Serial.printf("\n\niHeaterRP2040 %s\n", VERSION_STR);
  // delay(200);

  errorbus_init();

  // ----------------- SHT31 -----------------
  Wire.setSDA(SDA12);
  Wire.setSCL(SCL12);
  // Wire.setClock(100000);
  Wire.begin();

  // ----------------- EEPROM -----------------
  EEPROM.begin(EE_EEPROM_SIZE);
  // sys_shadow_init();
  menu.initDefaults();
  menu.loadFromEEPROM();
  // Значения вне границ меню (повреждённая EEPROM) не должны попасть в нагрев.
  bool needSave = clampMenuToLimits();

  uint32_t magic = 0, ver = 0;
  ee_read(EE_SYS_OFF_MAGIC, magic);
  ee_read(EE_SYS_OFF_VERSION, ver);
  const bool layoutValid = (magic == EE_MAGIC && ver == EE_VERSION);
  if (sessionCountersRestoreFromBackup(menu, layoutValid)) {
    DEBUG_W("Session counters restored from backup");
  }
  if (!layoutValid) needSave = true;

  if (needSave) {
    DEBUG_W("Corrupted EEPROM detected, saving corrected values");
    menu.saveToEEPROM();
    DEBUG_W("Corrupted EEPROM corrected and saved");
  }

  errlog_init_eeprom();
  print_all_settings(Serial);
  // errlog_dump_to_serial();

  // ----------------- WorkTimeCounter -----------------
  wtc.beginNoInit(); // EEPROM уже начат выше
  wtc.start();       // Запускаем подсчёт времени
  // delay(200);

  // ----------------- LINK AUTO-DETECT -----------------
  // Инициализируем UartBridge на GPIO16/17 и отправляем HelloRequest.
  // Link ответит HelloAck независимо от своего состояния (новый или уже работал).
  DEBUG_I("=== Initializing Serial1 for link detection ===");
  Serial1.setTX(CRADLE_TX_PIN);
  Serial1.setRX(CRADLE_RX_PIN);
  Serial1.setFIFOSize(4096); // 4КБ: OTA-proxy chunk=4КБ, переживает паузы loop без overrun
  DEBUG_I("Serial1 configured: TX=GPIO%d, RX=GPIO%d, FIFO=4096, BAUD=%d", CRADLE_TX_PIN, CRADLE_RX_PIN, UART_BAUD_RATE);

  initArduinoHal(&Serial); // нужен до initUartBridge
  if (g_hal && g_hal->logger) g_hal->logger->setLevel(idryer::hal::LogLevel::Warning);
  initUartBridge(&linkSerial, UART_BAUD_RATE);
  DEBUG_I("UartBridge initialized on Serial1");

  uint32_t initStartTime = millis();
  const uint32_t minInitTime = 3000; // Минимум 3 секунды на инициализацию

  // Ждём до 10000ms, отправляя Hello Request каждую секунду
  bool linkFound = false;
  {
    uint32_t deadline = millis() + 10000;
    uint32_t startTime = millis();
    uint32_t lastLog = startTime;
    uint32_t lastProbe = 0;
    uint32_t probeInterval = 1000; // Отправляем probe каждую секунду
    uint32_t checks = 0;
    uint32_t probeAttempts = 0;

    DEBUG_I("=== Link detection started (timeout=10000ms, probe interval=1000ms) ===");

    while (millis() < deadline) {
      checks++;
      uint32_t now = millis();

      // Отправляем Hello Request probe каждые probeInterval ms
      if (now - lastProbe >= probeInterval) {
        idryer::UartHelloPayload probe = buildHelloPayload(menu, wtc);
        uartBridge.sendHello(probe, false);
        probeAttempts++;
        lastProbe = now;
        uint32_t elapsed = now - startTime;
        DEBUG_I("  Probe #%lu sent at t=%dms", probeAttempts, (int)elapsed);
      }

      // Проверяем ответ
      if (Serial1.available() > 0) {
        linkFound = true;
        uint32_t elapsed = millis() - startTime;
        DEBUG_I("✓ Link detected on GPIO%d/GPIO%d (t=%dms, checks=%lu, probes=%lu)", CRADLE_TX_PIN, CRADLE_RX_PIN, (int)elapsed, checks, probeAttempts);
        break;
      }

      // Логируем прогресс каждые 2000ms (реже, т.к. probe логи каждую секунду)
      if (now - lastLog >= 2000 && now - lastProbe > 100) {
        uint32_t elapsed = now - startTime;
        DEBUG_I("  Polling progress: t=%dms, checks=%lu, probes=%lu, available=%d", (int)elapsed, checks, probeAttempts, Serial1.available());
        lastLog = now;
      }

      // Минимальная задержка 1ms для частой проверки
      delay(1);
    }

    if (!linkFound) {
      DEBUG_I("✗ Link detection timeout (no data, checks=%lu, probes=%lu)", checks, probeAttempts);
    }
  }

  // Гарантируем минимум 3000ms на инициализацию
  uint32_t initElapsed = millis() - initStartTime;
  if (initElapsed < minInitTime) {
    uint32_t remainingTime = minInitTime - initElapsed;
    DEBUG_I("Init delay: holding for %dms more (min 3000ms)", (int)remainingTime);
    delay(remainingTime);
  }
  DEBUG_I("Init done (took %dms)", (int)(millis() - initStartTime));

  // ----------------- UART Bridge ESP32 -----------------
  // КРИТИЧНО: Инициализируем UART ДО SoftPWM чтобы избежать конфликта с ISR
  // initUartBridge вызывается повторно — сбрасывает состояние парсера после probe
  initArduinoHal(&Serial);
  // Link не ответил — порт остаётся открытым, поиск продолжается в loop().
  setLinkPresent(linkFound);
  linkSerial.setSearching(!linkFound);
  initUartBridge(&linkSerial, UART_BAUD_RATE);
  // Paired OTA — RP receiver: выделяем frag-буфер и монтируем LittleFS. Всегда
  // при старте: link может появиться во время нагрева.
  ota_rp::begin();
  if (linkFound) DEBUG_I("[LINK] GPIO%d/GPIO%d — OK", CRADLE_TX_PIN, CRADLE_RX_PIN);
  else DEBUG_W("[LINK] Link not found, still listening");

  // delay(200);
// ----------------- SOFT PWM -----------------
// КРИТИЧНО: запускаем SoftPWM ISR ПОСЛЕ инициализации UART
#ifdef USE_SOFT_PWM
  SoftPwmManager::instance().beginBackend(500); // запуск ISR бэк
  DEBUG_I("SoftPWM inited, units_count=%u", activeUnits());
#endif
  delay(50);
  // ----------------- WS2812 (NEOPIXEL) -----------------
  ledsBegin();
  DEBUG_I("Neopixel inited, units_count=%u", activeUnits());
  // delay(200);

  // ----------------- CONTROLLER -----------------
  initHardware();
  DEBUG_I("Hardware inited");
  // delay(200);
  errlog_dump_to_serial();

  /************** PID SETUP ***************/
  uint8_t n = activeUnits();
  DEBUG_I("PID setup: units_count=%u, NUM_UNITS=%u", n, NUM_UNITS);
  for (uint8_t u = 0; u < n; ++u) {
    DEBUG_I("PID setup for unit %u, controller=%p", u, controllers[u]);
    if (!controllers[u]) {
      DEBUG_E("Controller %u is NULL!", u);
      continue;
    }
    controllers[u]->setHeaterPid(
        /*controller*/ u, PID_ACT_HEATER, menu.pid_kp_heater[u], menu.pid_ki_heater[u], menu.pid_kd_heater[u],
        /*minOut*/ 0.0f,
        /*maxOut*/ 100.0f,
        /*sample*/ PID_UPDATE_INTERVAL_S,
        /*gain_multiplier*/ menu.pid_gain_heater[u]);

    controllers[u]->setAirPid(
        /*controller*/ u, PID_ACT_AIR, menu.pid_kp_chamber[u], menu.pid_ki_chamber[u], menu.pid_kd_chamber[u],
        /*minOut*/ 0.0f,
        /*maxOut*/ menu.heater_max_temp[u], // menu.air_max_temp[u],
        /*sample*/ PID_UPDATE_INTERVAL_S,
        /*gain_multiplier*/ menu.pid_gain_chamber[u]

    );
    DEBUG_I("PID setup done for unit %u", u);
  }

  for (uint8_t i = 0; i < n; ++i) {
    controllers[i]->applyServoFromMenu(i, true);
  }

  DEBUG_I("Setup done");

  if (hasLink()) {
    sendHello(menu, wtc, false);
  }

  /************ ERROR LOG ************/
  // Журнал ошибок не пуст: LED и отправку в link ведёт errorReportTick().
  if (errlog_count() > 0) {
    DEBUG_W("Errors in EEPROM. Count=%u", errlog_count());
  }


  watchdog_enable(4000, false);

  // DEBUG_I("[SELFTEST] MAIN INFO should print");
  // DEBUG_T("[SELFTEST] MAIN TRACE should print");
  // DEBUG_W("[SELFTEST] MAIN WARNING should print");
  // DEBUG_E("[SELFTEST] MAIN ERROR should print");
  // DEBUG_C("[SELFTEST] MAIN CRITICAL should print");

#if defined(TEST_FAN_ONLY) || defined(TEST_FAN_AND_HEATER)
  pinMode(FAN_PIN, OUTPUT);
  digitalWrite(FAN_PIN, HIGH);
#endif
#if defined(TEST_HEATER_ONLY) || defined(TEST_FAN_AND_HEATER)
  pinMode(HEATER_PIN, OUTPUT);
  digitalWrite(HEATER_PIN, HIGH);
#endif
}

void loop() {

  watchdog_update();

#if !defined(TEST_FAN_ONLY) && !defined(TEST_HEATER_ONLY) && !defined(TEST_FAN_AND_HEATER)

  serviceSerialDebugCommands();
  debugBedTick(millis());

  linkSerial.startPass();
  uartBridge.loop();
  watchdog_update();
  handlePendingUartCommands();

  safety_supervisor_tick(millis());

  uint32_t now = millis();

  // Обновить гейт логов: если хотя бы один контроллер не IDLE — verbose off
  bool anyActive = false;
  {
    for (uint8_t i = 0; i < activeUnits() && !anyActive; i++) {
      if (controllers[i] && controllers[i]->mode() != DryerMode::Idle) anyActive = true;
    }
    g_verbose_logs = !anyActive;
    // Синхронизируем уровень HAL-логгера с тем же гейтом
    if (g_hal && g_hal->logger) {
      // Пока link не найден, на его входе бывают помехи: ошибки кадров не печатаем.
      g_hal->logger->setLevel(hasLink() ? idryer::hal::LogLevel::Warning : idryer::hal::LogLevel::None);
    }
  }

  // Paired OTA Этап 5 — commit-gate: проверка готовности (self-healing или
  // paired-flow) + idle → инициация PicoOTA.commit + rp2040.reboot.
  ota_rp::tickCommitGate(millis(), /*allUnitsIdle=*/!anyActive);

  for (uint8_t i = 0; i < activeUnits(); i++) { // для каждого контроллера activeUnits()
    // Датчики читаем всегда, включая режим Error: при обрыве readDryerInputs
    // вернёт NaN → телеметрия отдаст sentinel «нет данных» (разрыв графика на
    // портале), а не замороженное последнее значение. В Error tick() всё равно
    // рано выходит (emergencyStop), inputs_ идёт только в телеметрию.
    DryerInputs in = readDryerInputs(i, now);
    controllers[i]->setInputs(in);
    controllers[i]->tick();
  }
  sessionCountersTick(menu, controllers[0]->isHeatingMode(), now);

  watchdog_update();
  ledsTick(now);
  serviceTasks(now); // Обработка сервисных задач

#endif
}


void serviceTasks(uint32_t now) {
  wtc.tick();

  errorReportTick(now);

  // LED индикация WiFi/MQTT переходов обрабатывается в handleUartHeartbeat()
  // через отслеживание cloudState переходов

  static unsigned long lastPrint = 0;
  if (millis() - lastPrint > 60000) {
    lastPrint = millis();
    DEBUG_W("Hours: %lu, Minutes: %u", wtc.getHours(), wtc.getMinutes());
  }

  if (hasLink()) {
    static uint32_t lastTelemetrySent = 0;
    static uint32_t lastStatusSent = 0;
    static uint32_t lastHeartbeatSent = 0;

    // Событийно: смена состояния заслонки шлёт телеметрию сразу, не дожидаясь
    // таймера — линк пробрасывает изменение в MQTT тоже событийно.
    static bool lastFlapOpen[NUM_UNITS] = {};
    bool flapChanged = false;
    for (uint8_t i = 0; i < activeUnits() && i < NUM_UNITS; i++) {
      bool open = controllers[i]->flapIsOpen();
      if (open != lastFlapOpen[i]) {
        lastFlapOpen[i] = open;
        flapChanged = true;
      }
    }
    if (flapChanged || now - lastTelemetrySent >= UART_TELEMETRY_INTERVAL_MS) {
      sendUartTelemetry();
      lastTelemetrySent = now;
    }
    // Событийно: смена режима юнита шлёт статус сразу, не дожидаясь таймера —
    // иначе экран/портал узнают о старте-остановке с задержкой до
    // UART_STATUS_INTERVAL_MS. lastStatusSent обновляется и здесь, поэтому
    // периодика сдвигается, а не дублируется — чаще слать не начинаем.
    static DryerMode lastMode[NUM_UNITS] = {};
    bool modeChanged = false;
    for (uint8_t i = 0; i < activeUnits() && i < NUM_UNITS; i++) {
      DryerMode m = controllers[i]->mode();
      if (m != lastMode[i]) {
        lastMode[i] = m;
        modeChanged = true;
      }
    }
    // Журнал ошибок уехал в статусе (pendingErrors) — на нём экраны держат
    // аварию. Ждать таймера нельзя: человек подтвердил ошибку и должен увидеть
    // результат сразу, а не через UART_STATUS_INTERVAL_MS. Покрывает очистку
    // командой ClearErrors по UART и командой errclear в USB Serial, а
    // заодно ускоряет показ новой аварии.
    static uint16_t lastErrCount = 0xFFFF;
    const uint16_t errCount = errlog_count();
    const bool errCountChanged = (errCount != lastErrCount);
    lastErrCount = errCount;

    if (modeChanged || errCountChanged || uartLinkJustUp() || now - lastStatusSent >= UART_STATUS_INTERVAL_MS) {
      sendUartStatus();
      lastStatusSent = now;
      uartLinkClearJustUp();
    }
    if (now - lastHeartbeatSent >= UART_HEARTBEAT_INTERVAL_MS) {
      sendUartHeartbeat();
      lastHeartbeatSent = now;
    }
  }
}


void handlePendingUartCommands() {
  if (!hasLink()) return;
  PendingUartCommand cmd;

  // Обрабатываем все команды из очереди
  while (dequeueUartCommand(&cmd)) {
    switch (cmd.code) {
    case idryer::UartCmdCode::Find: {
      // Мигание LED или экрана для идентификации устройства
      uint8_t unit = cmd.unitId;
      DEBUG_W("[MAIN] FIND command for unit %d - blinking", unit);
      ledsNotify(idryer::signals::Signal::Find);
      break;
    }

    case idryer::UartCmdCode::ResetFault: {
      uint8_t unit = cmd.unitId;
      DEBUG_W("[MAIN] RESET_FAULT command for unit %d", unit);

      // Сбрасываем ошибку контроллера
      if (unit < NUM_UNITS && controllers[unit]) {
        // TODO: добавить метод resetFault() в DryerController
        // controllers[unit]->resetFault();
        DEBUG_I("[MAIN] Fault reset for unit %d", unit);
      }
      break;
    }

    case idryer::UartCmdCode::ClearErrors: {
      DEBUG_W("[MAIN] CLEAR_ERRORS command");

      clearAllErrors();
      DEBUG_I("[MAIN] Error log cleared via UART");
      break;
    }

    default:
      DEBUG_E("[MAIN] Unknown pending command: %d", (int)cmd.code);
      break;
    }
  }
}


// Троттлинг отправки повторяющихся ошибок по UART: одинаковое (src,code,ctrl_id)
// уходит не чаще раза в ERR_SEND_COOLDOWN_MS, первое событие — сразу. Гасит спам
// при обрыве/замыкании датчика (SENSOR_INVALID постится каждую итерацию loop).
// INFO (например STATE_CHANGE) не троттлится — это единичные легитимные события.
// errlog_append_from_event и ACK обрабатываются всегда (дедуп count живёт в errlog).
static bool sendUartErrorEventThrottled(const ErrorEvent *ev, uint32_t now) {
  if (ev->severity == ERRSEV_INFO) return sendUartErrorEvent(ev);

  static const uint32_t ERR_SEND_COOLDOWN_MS = 5000;
  static const uint8_t SLOTS = 8;
  static struct {
    uint16_t code;
    uint8_t src;
    uint8_t ctrl;
    uint32_t last;
    bool used;
  } recent[SLOTS] = {};

  int slot = -1, freeSlot = -1;
  for (uint8_t i = 0; i < SLOTS; ++i) {
    if (recent[i].used && recent[i].code == (uint16_t)ev->code && recent[i].src == (uint8_t)ev->source && recent[i].ctrl == ev->ctrl_id) {
      slot = (int)i;
      break;
    }
    if (!recent[i].used && freeSlot < 0) freeSlot = (int)i;
  }

  if (slot >= 0) {
    if (now - recent[slot].last < ERR_SEND_COOLDOWN_MS) return false; // повтор — подавляем
    recent[slot].last = now;
  } else {
    uint8_t i = (freeSlot >= 0) ? (uint8_t)freeSlot : (uint8_t)(now % SLOTS); // нет места — вытесняем
    recent[i] = {(uint16_t)ev->code, (uint8_t)ev->source, ev->ctrl_id, now, true};
  }
  return sendUartErrorEvent(ev);
}

void safety_supervisor_tick(uint32_t now) {
  static uint32_t last_check = 0;
  if (now - last_check < 100) return;
  last_check = now;

  ErrorEvent ev;
  char line[160];
  while (errorbus_poll(&ev)) {
    watchdog_update();
    error_format_line(&ev, line, sizeof(line));
    Serial.printf("[ERRBUS] live %s\n", line);
    // DEBUG_E("[SAFETY] %s", line);
    switch (ev.severity) {
    case ERRSEV_CRITICAL: {
      DEBUG_C("%s", line);
      const uint8_t n = activeUnits();
      for (uint8_t u = 0; u < n; ++u) {
        auto *ctrl = controllers[u];
        ctrl->emergencyStop();
        ctrl->setMode(DryerMode::Error);
      }

      sendUartErrorEventThrottled(&ev, now);
      DEBUG_C("All units stopped due to critical error");
      break;
    }
    case ERRSEV_ERROR: {
      DEBUG_E("%s", line);
      auto *ctrl = controllers[ev.ctrl_id];
      // Критическую аварию обычная ошибка не снимает.
      if (ctrl->mode() != DryerMode::Error) {
        ctrl->emergencyStop();
        ctrl->setMode(DryerMode::Idle);
      }
      sendUartErrorEventThrottled(&ev, now);
      ledsNotify(idryer::signals::Signal::UnitStopped);
      DEBUG_E("Stopping unit %u due to error", ev.ctrl_id);
      break;
    }
    case ERRSEV_WARNING:
      DEBUG_W("%s", line);
      sendUartErrorEventThrottled(&ev, now);
      ledsNotify(idryer::signals::Signal::Warning);
      break;
    case ERRSEV_INFO:
      sendUartErrorEventThrottled(&ev, now);
      DEBUG_I("%s", line);
      break;
    default:
      break;
    }
    // Запись в EEPROM по серьезности ошибки(фильтр внутри)
    errlog_append_from_event(&ev);
  }
}
