// Автономная прошивка проверки железа платы iHeater. Собирается env `hw_test`,
// из основной прошивки исключена (build_src_filter).
//
// При старте печатает отчёт (версия, плата, память, причина сброса, пины,
// термисторы T1..T3, SHT31), дальше ждёт команды в мониторе порта. `h` — список команд.
//
// Нагреватель включается только на время (по умолчанию HW_TEST_HEATER_S,
// не больше HW_TEST_HEATER_MAX_S) или без ограничения по времени (`heater inf`).
// Нагрев по времени гаснет, если T1 показал HW_TEST_HEATER_MAX_C или выше.
// У `heater inf` порога по температуре нет: T1 и T2 только печатаются.
// Обрыв или КЗ T1 выключает нагрев в обоих режимах.

#include "configuration.h"     // модели и подтяжки термисторов
#include "hardware/pins.h"     // пины платы

#include <Adafruit_NeoPixel.h>
#include <Arduino.h>
#include <SHT31.h>
#include <Servo.h>
#include <Wire.h>
#include <hardware/structs/vreg_and_chip_reset.h>
#include <hardware/watchdog.h>
#include <math.h>
#include <pico/unique_id.h>
#include <stdlib.h>
#include <string.h>

extern "C" {
#include "thermistor.h"
}

#include "version.h"

#ifndef HW_TEST_HEATER_S
#define HW_TEST_HEATER_S 10
#endif
#ifndef HW_TEST_HEATER_MAX_S
#define HW_TEST_HEATER_MAX_S 60
#endif
#ifndef HW_TEST_HEATER_MAX_C
#define HW_TEST_HEATER_MAX_C 80
#endif
#ifndef HW_TEST_SERVO_CYCLES
#define HW_TEST_SERVO_CYCLES 5
#endif
#ifndef HW_TEST_SERVO_STEP_MS
#define HW_TEST_SERVO_STEP_MS 400
#endif
#ifndef HW_TEST_LED_COUNT
#define HW_TEST_LED_COUNT 4
#endif
#ifndef SHT31_ADDRESS
#define SHT31_ADDRESS 0x44
#endif
#ifndef HW_CTRL
#define HW_CTRL "unknown"
#endif

#ifndef HEATER_OFF_LEVEL
#define HEATER_OFF_LEVEL LOW
#endif

namespace {

// Углы заслонки для теста хода сервы.
constexpr uint8_t kServoClosed = 20; // как servo_closed_angle в menu_v2.yaml
constexpr uint8_t kServoOpen = 50;   // как servo_open_angle в menu_v2.yaml

// Пороги «железных» отказов термистора, как в ThermistorSensor.
constexpr int kRawShort = 40;
constexpr int kRawOpen = 4040;

// ----------------- ТЕРМИСТОРЫ -----------------

struct ThermChannel {
  const char *name;
  uint8_t pin;
  uint8_t model;
  float pullup, inlineR;
  Thermistor th;
  bool tableOk;
};

ThermChannel s_therm[3] = {
    {"T1 heater", THERM_HEATER_PIN, THERM_HEATER_MODEL, THERM_HEATER_PULLUP, THERM_HEATER_INLINE_R, {}, false},
    {"T2 chamber", THERM_CHAMBER_PIN, THERM_CHAMBER_MODEL, THERM_CHAMBER_PULLUP, THERM_CHAMBER_INLINE_R, {}, false},
    {"T3 bed", THERM_BED_PIN, THERM_BED_MODEL, THERM_BED_PULLUP, THERM_BED_INLINE_R, {}, false},
};
ThermChannel &s_heaterTherm = s_therm[0];

SHT31 *s_sht = nullptr;

Servo s_servo;
uint8_t s_servoMovesLeft = 0;
uint32_t s_servoStepMs = 0;
bool s_servoOpen = false;

Adafruit_NeoPixel s_strip(HW_TEST_LED_COUNT, NEOPIXEL, NEO_GRB + NEO_KHZ800);
uint8_t s_ledStep = 0; // 0 = выкл
uint32_t s_ledStepMs = 0;

bool s_fanOn = false;

bool s_heaterOn = false;
uint32_t s_heaterStartMs = 0;
uint32_t s_heaterDurMs = 0;
uint32_t s_heaterLogMs = 0;

char s_line[48];
uint8_t s_lineLen = 0;

struct ThermReading {
  int raw;
  float tC;
  const char *err; // nullptr = ок
};

void initThermistor(ThermChannel &ch) {
  pinMode(ch.pin, INPUT);
  const ThermistorData *td = get_thermistor_data(ch.model);
  thermistor_init(&ch.th, ch.pullup, ch.inlineR);
  if (td) {
    thermistor_set_coefficients(&ch.th, td->t1, td->r1, td->t2, td->r2, td->t3, td->r3);
    ch.tableOk = true;
  }
}

ThermReading readThermistor(ThermChannel &ch) {
  int32_t sum = 0;
  for (int i = 0; i < 16; i++)
    sum += analogRead(ch.pin);
  ThermReading r{(int)(sum / 16), NAN, nullptr};
  if (r.raw <= kRawShort) {
    r.err = "short circuit";
  } else if (r.raw >= kRawOpen) {
    r.err = "open circuit (not connected?)";
  } else if (!ch.tableOk) {
    r.err = "no thermistor table";
  } else {
    r.tC = thermistor_calc_temp(&ch.th, r.raw / 4095.0f);
    if (isnan(r.tC)) r.err = "calculation error";
  }
  return r;
}

void printThermistors() {
  for (auto &ch : s_therm) {
    const ThermReading r = readThermistor(ch);
    if (r.err)
      Serial.printf("[TERM] %-10s GPIO%u raw=%d  ERROR: %s\n", ch.name, ch.pin, r.raw, r.err);
    else
      Serial.printf("[TERM] %-10s GPIO%u raw=%d  T=%.1f °C\n", ch.name, ch.pin, r.raw, r.tC);
  }
}

// ----------------- SHT31 -----------------

bool probeI2C(uint8_t addr) {
  Wire.beginTransmission(addr);
  return Wire.endTransmission() == 0;
}

void initSht() {
  delete s_sht;
  s_sht = nullptr;
  if (!probeI2C(SHT31_ADDRESS)) return;
  s_sht = new SHT31(SHT31_ADDRESS, &Wire);
  if (!s_sht->begin()) {
    delete s_sht;
    s_sht = nullptr;
  }
}

void printSht() {
  if (!s_sht) initSht();
  if (!s_sht) {
    Serial.printf("[SHT31] 0x%02X: not present (optional)\n", SHT31_ADDRESS);
    return;
  }
  if (!s_sht->read(false)) {
    Serial.printf("[SHT31] 0x%02X: read error (err=%d)\n", SHT31_ADDRESS, s_sht->getError());
    initSht(); // датчик могли переподключить
    return;
  }
  Serial.printf("[SHT31] 0x%02X: T=%.2f °C  RH=%.1f %%\n", SHT31_ADDRESS, s_sht->getTemperature(), s_sht->getHumidity());
}

void scanBus() {
  Serial.printf("[I2C] Wire (GPIO%u/%u):", SDA12, SCL12);
  uint8_t n = 0;
  for (uint8_t a = 0x08; a <= 0x77; a++) {
    if (probeI2C(a)) {
      Serial.printf(" 0x%02X", a);
      n++;
    }
  }
  Serial.println(n ? "" : " empty");
}

// ----------------- ИСПОЛНИТЕЛИ -----------------

void setFan(bool on) {
  s_fanOn = on;
  digitalWrite(FAN_PIN, on ? HIGH : LOW);
  Serial.printf("[FAN] GPIO%u %s\n", FAN_PIN, on ? "ON" : "OFF");
}

void heaterOff(const char *why) {
  digitalWrite(HEATER_PIN, HEATER_OFF_LEVEL);
  if (!s_heaterOn) return;
  s_heaterOn = false;
  Serial.printf("[HEATER] OFF (%s), ran %.1f s\n", why, (millis() - s_heaterStartMs) / 1000.0f);
}

void heaterOn(uint32_t sec, bool endless = false) {
  if (sec == 0) sec = HW_TEST_HEATER_S;
  if (sec > HW_TEST_HEATER_MAX_S) sec = HW_TEST_HEATER_MAX_S;
  const ThermReading r = readThermistor(s_heaterTherm);
  if (r.err) {
    Serial.printf("[HEATER] refused: T1 not readable (%s), will not run without control\n", r.err);
    return;
  }
  if (!endless && r.tC >= HW_TEST_HEATER_MAX_C) {
    Serial.printf("[HEATER] refused: already %.1f °C (limit %d °C)\n", r.tC, HW_TEST_HEATER_MAX_C);
    return;
  }
  s_heaterOn = true;
  s_heaterStartMs = millis();
  s_heaterLogMs = s_heaterStartMs;
  s_heaterDurMs = endless ? 0 : sec * 1000UL; // 0 — без ограничения по времени
  digitalWrite(HEATER_PIN, !HEATER_OFF_LEVEL);
  if (endless)
    Serial.printf("[HEATER] GPIO%u ON 100%% with NO time and NO temperature limit, start %.1f °C. Type heater off to stop\n", HEATER_PIN, r.tC);
  else
    Serial.printf("[HEATER] GPIO%u ON 100%% for %lu s, start %.1f °C, limit %d °C\n", HEATER_PIN, (unsigned long)sec, r.tC, HW_TEST_HEATER_MAX_C);
}

void serviceHeater(uint32_t now) {
  if (!s_heaterOn) return;
  const ThermReading r = readThermistor(s_heaterTherm);
  if (r.err) {
    heaterOff("T1 error");
    return;
  }
  if (s_heaterDurMs && r.tC >= HW_TEST_HEATER_MAX_C) {
    heaterOff("temperature limit reached");
    return;
  }
  if (s_heaterDurMs && now - s_heaterStartMs >= s_heaterDurMs) {
    heaterOff("time is up");
    return;
  }
  if (now - s_heaterLogMs >= 1000) {
    s_heaterLogMs = now;
    Serial.printf("[HEATER] %lu s  T1=%.1f °C", (unsigned long)((now - s_heaterStartMs) / 1000), r.tC);
    for (uint8_t i = 1; i < 3; i++) { // T2 воздух, T3 стол
      const ThermReading c = readThermistor(s_therm[i]);
      if (c.err)
        Serial.printf("  T%u error", i + 1);
      else
        Serial.printf("  T%u=%.1f °C", i + 1, c.tC);
    }
    Serial.println();
  }
}

void servoStart() {
  s_servoMovesLeft = HW_TEST_SERVO_CYCLES * 2;
  s_servoStepMs = millis() - HW_TEST_SERVO_STEP_MS;
  s_servoOpen = false;
  Serial.printf("[SERVO] GPIO%u: %d times %u°↔%u°\n", SERVO_PIN, HW_TEST_SERVO_CYCLES, kServoClosed, kServoOpen);
}

void serviceServo(uint32_t now) {
  if (!s_servoMovesLeft || now - s_servoStepMs < HW_TEST_SERVO_STEP_MS) return;
  s_servoStepMs = now;
  s_servoOpen = !s_servoOpen;
  s_servo.write(s_servoOpen ? kServoOpen : kServoClosed);
  if (--s_servoMovesLeft == 0) Serial.println("[SERVO] done");
}

// ----------------- NEOPIXEL -----------------

// Шаги: красный, зелёный, синий, белый — по 1 с на каждый, затем выкл.
const uint32_t kLedColors[] = {0xFF0000, 0x00FF00, 0x0000FF, 0xFFFFFF};
const char *const kLedNames[] = {"red", "green", "blue", "white"};
constexpr uint8_t kLedSteps = sizeof(kLedColors) / sizeof(kLedColors[0]);

void ledFill(uint32_t rgb) {
  for (uint16_t i = 0; i < s_strip.numPixels(); i++)
    s_strip.setPixelColor(i, rgb);
  s_strip.show();
}

void ledStart() {
  s_ledStep = 1;
  s_ledStepMs = millis();
  ledFill(kLedColors[0]);
  Serial.printf("[LED] GPIO%u, %d pixels: %s\n", NEOPIXEL, HW_TEST_LED_COUNT, kLedNames[0]);
}

void ledOff() {
  s_ledStep = 0;
  ledFill(0);
}

void serviceLed(uint32_t now) {
  if (!s_ledStep || now - s_ledStepMs < 1000) return;
  s_ledStepMs = now;
  if (s_ledStep >= kLedSteps) {
    ledOff();
    Serial.println("[LED] done");
    return;
  }
  ledFill(kLedColors[s_ledStep]);
  Serial.printf("[LED] %s\n", kLedNames[s_ledStep]);
  s_ledStep++;
}

void allOff() {
  heaterOff("off command");
  if (s_fanOn) setFan(false);
  s_servoMovesLeft = 0;
  s_servo.write(kServoClosed);
  ledOff();
  Serial.println("[OFF] everything off, flap closed");
}

// ----------------- ОТЧЁТ -----------------

void printMemory() {
  Serial.printf("[MEM] heap: free %d / total %d bytes (used %d)\n", rp2040.getFreeHeap(), rp2040.getTotalHeap(), rp2040.getUsedHeap());
}

void printReport() {
  const uint32_t cr = vreg_and_chip_reset_hw->chip_reset;
  char uid[2 * PICO_UNIQUE_BOARD_ID_SIZE_BYTES + 1];
  pico_get_unique_board_id_string(uid, sizeof(uid));

  Serial.println();
  Serial.println("==================================================");
  Serial.printf(" iHeater HW TEST  (test firmware, not for production)\n");
  Serial.printf(" main firmware version: %s, board: %s\n", VERSION_STR, HW_CTRL);
  Serial.printf(" built: %s %s\n", __DATE__, __TIME__);
  Serial.println("==================================================");
  Serial.printf("[CHIP] RP2040 %lu MHz, UID %s\n", (unsigned long)(rp2040.f_cpu() / 1000000), uid);
  Serial.printf("[RESET] por=%d run=%d psm=%d watchdog=%d\n", (int)!!(cr & VREG_AND_CHIP_RESET_CHIP_RESET_HAD_POR_BITS), (int)!!(cr & VREG_AND_CHIP_RESET_CHIP_RESET_HAD_RUN_BITS), (int)!!(cr & VREG_AND_CHIP_RESET_CHIP_RESET_HAD_PSM_RESTART_BITS), (int)watchdog_caused_reboot());
  printMemory();
  Serial.printf("[PINS] heater GPIO%u, fan GPIO%u, servo GPIO%u, neopixel GPIO%u, I2C GPIO%u/%u, link TX/RX GPIO%u/%u\n", HEATER_PIN, FAN_PIN, SERVO_PIN, NEOPIXEL, SDA12, SCL12, CRADLE_TX_PIN, CRADLE_RX_PIN);
  printThermistors();
  printSht();
  Serial.println("--------------------------------------------------");
  Serial.println("Alive. Type h and press Enter for the command list.");
}

void printHelp() {
  Serial.println();
  Serial.println("Commands (type + Enter):");
  Serial.println("  h, help        this help");
  Serial.println("  info           firmware, memory and sensor report");
  Serial.println("  mem            memory");
  Serial.println("  t              thermistors T1 heater, T2 chamber, T3 bed");
  Serial.println("  sht            SHT31 temperature and humidity (optional sensor)");
  Serial.println("  i2c            scan I2C bus");
  Serial.printf("  servo          move flap %d times %u°↔%u°\n", HW_TEST_SERVO_CYCLES, kServoClosed, kServoOpen);
  Serial.printf("  heater [sec]   heater 100%% for N s (default %d, max %d, stops at T1 %d °C)\n", HW_TEST_HEATER_S, HW_TEST_HEATER_MAX_S, HW_TEST_HEATER_MAX_C);
  Serial.println("  heater inf     heater 100% until heater off, NO temperature limit");
  Serial.println("  heater off     turn heater off");
  Serial.println("  fan [on|off]   fan (no argument toggles)");
  Serial.println("  led            LED strip: red, green, blue, white, then off");
  Serial.println("  off            turn everything off");
  Serial.println("  reboot         reboot");
}

// ----------------- КОМАНДЫ -----------------

void runCommand(char *line) {
  char *cmd = strtok(line, " \t");
  char *arg = strtok(nullptr, " \t");
  if (!cmd) return;

  if (!strcmp(cmd, "h") || !strcmp(cmd, "help") || !strcmp(cmd, "?")) {
    printHelp();
  } else if (!strcmp(cmd, "info")) {
    printReport();
  } else if (!strcmp(cmd, "mem")) {
    printMemory();
  } else if (!strcmp(cmd, "t")) {
    printThermistors();
  } else if (!strcmp(cmd, "sht")) {
    printSht();
  } else if (!strcmp(cmd, "i2c")) {
    scanBus();
  } else if (!strcmp(cmd, "servo")) {
    servoStart();
  } else if (!strcmp(cmd, "heater")) {
    if (arg && !strcmp(arg, "off"))
      heaterOff("command");
    else if (arg && !strcmp(arg, "inf"))
      heaterOn(0, true);
    else
      heaterOn(arg ? (uint32_t)strtoul(arg, nullptr, 10) : 0);
  } else if (!strcmp(cmd, "fan")) {
    if (arg && !strcmp(arg, "on"))
      setFan(true);
    else if (arg && !strcmp(arg, "off"))
      setFan(false);
    else
      setFan(!s_fanOn);
  } else if (!strcmp(cmd, "led")) {
    ledStart();
  } else if (!strcmp(cmd, "off")) {
    allOff();
  } else if (!strcmp(cmd, "reboot")) {
    allOff();
    Serial.flush();
    delay(100);
    rp2040.reboot();
  } else {
    Serial.printf("unknown command '%s', h for help\n", cmd);
  }
}

// Монитор порта не печатает ввод сам — эхо делаем здесь.
void serviceSerial() {
  while (Serial.available() > 0) {
    const char c = (char)Serial.read();
    if (c == '\r' || c == '\n') {
      if (s_lineLen == 0) continue;
      Serial.println();
      s_line[s_lineLen] = '\0';
      s_lineLen = 0;
      for (char *p = s_line; *p; p++)
        *p = (char)tolower((unsigned char)*p);
      runCommand(s_line);
    } else if (c == '\b' || c == 0x7F) {
      if (s_lineLen) {
        s_lineLen--;
        Serial.print("\b \b");
      }
    } else if (s_lineLen + 1 < sizeof(s_line) && isprint((unsigned char)c)) {
      s_line[s_lineLen++] = c;
      Serial.print(c);
    }
  }
}

} // namespace

void setup() {
  // Исполнители — в безопасное состояние до всего остального.
  pinMode(HEATER_PIN, OUTPUT);
  digitalWrite(HEATER_PIN, HEATER_OFF_LEVEL);
  pinMode(FAN_PIN, OUTPUT);
  digitalWrite(FAN_PIN, LOW);

  Serial.begin(115200);

  analogReadResolution(12);
  for (auto &ch : s_therm)
    initThermistor(ch);

  Wire.setSDA(SDA12);
  Wire.setSCL(SCL12);
  Wire.begin();
  initSht();

  s_servo.attach(SERVO_PIN);
  s_servo.write(kServoClosed);

  s_strip.begin();
  ledOff();

  // Ждём монитор до 3 с; если открыт позже — отчёт можно получить командой info.
  const uint32_t t0 = millis();
  while (!Serial && millis() - t0 < 3000)
    delay(10);
  delay(200);
  printReport();
}

void loop() {
  serviceSerial();
  // Время — после команд: иначе старт нагревателя/сервы окажется «в будущем».
  const uint32_t now = millis();
  serviceHeater(now);
  serviceServo(now);
  serviceLed(now);
}
