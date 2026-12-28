#pragma once
#include "configuration.h"
#include <Arduino.h>
#include <Servo.h>
#include <stdint.h>

extern "C" {
#include "pid.h"
}

#if defined(ARDUINO_ARCH_RP2040)
#include "SoftPWM/soft_pwm.h"
#define USE_SOFT_PWM
#endif

#ifndef HEATER_OFF_LEVEL
#define HEATER_OFF_LEVEL LOW
#endif

enum class AutoTuneTarget : uint8_t { HeaterTemp, AirTemp };

struct PidAutoResult {
  bool ok = false;
  float Ku = 0, Tu = 0;         // предельный коэффициент и период
  float Kp = 0, Ki = 0, Kd = 0; // параллельная форма: u = Kp*e + Ki*∫e dt + Kd*de/dt
};

struct PidAutoState {
  static constexpr uint8_t MAX_PEAKS = 24;

  bool active = false;
  bool heating = true;
  AutoTuneTarget targetSel = AutoTuneTarget::HeaterTemp;

  // Параметры
  float targetC = 0.0f;      // целевая температура
  float bandC = 2.0f;        // полуширина зоны переключения (+-bandC)
  float maxPower01 = 1.0f;   // мощность в фазе нагрева
  float relayLow = 0.0f;     // нижний уровень релейного воздействия: power(0..1) для heater, heater setpoint(°C) для air
  float relayHigh = 0.0f;    // верхний уровень релейного воздействия: power(0..1) для heater, heater setpoint(°C) для air
  uint8_t needCycles = 12;   // сколько пиков (≈ как в Klipper)
  uint16_t minHoldMs = 1000; // антидребезг фазы

  // Данные
  uint8_t peaks = 0;
  float maxTemps[24]; // пик горячо
  float minTemps[24]; // впадина холодно
  uint32_t maxTimes[24];
  uint32_t minTimes[24];

  float lastTemp = NAN;
  uint32_t lastToggleMs = 0;
  uint32_t lastStepMs = 0; // для фиксированного шага тюнинга (гейтинг по времени)

  float curMax = -INFINITY, curMin = INFINITY; // трекинг текущего пика/впадины
  uint32_t curMaxTime = 0, curMinTime = 0;     // время достижения текущего экстремума
  uint8_t nMax = 0, nMin = 0;                  // сколько записали
  bool haveHot = false, haveCold = false;      // для полного цикла

  uint32_t resultShowUntilMs = 0;

  PidAutoResult result;
};

struct PidAutoView {
  bool active = false;
  bool heating = false;
  AutoTuneTarget targetSel = AutoTuneTarget::HeaterTemp;

  float targetC = 0.0f;
  float bandC = 0.0f;
  uint8_t peaks = 0, needCycles = 0;

  float currentTempC = NAN;   // что калибруем (heater/air)
  float duty01 = 0.0f;        // последняя поданная мощность 0..1
  uint32_t sinceToggleMs = 0; // сколько прошло с последнего переключения

  bool resultOk = false;
  float Kp = 0, Ki = 0, Kd = 0;

  uint32_t resultShowUntilMs;
};

// Режимы. Переходы — в TODO.md, раздел «Modes».
// Heating — подогрев камеры, Drying — сушка в камере,
// Cooling — плавное охлаждение: цель снижается по прямой до cool_end_temp.
enum class DryerMode : uint8_t { Error, Idle, Heating, Drying, Cooling, PidAutoTune };

// Данные от датчиков (снаружи)
struct DryerInputs {
  float airTempC = 0.0f;    // температура воздуха
  float airHumRH = 0.0f;    // влажность воздуха
  float heaterTempC = 0.0f; // температура нагревателя
  float bedTempC = NAN;     // температура стола (T3), NAN — нет данных
};


/**
 * @class DryerController
 * @brief Контроллер сушилки: управление нагревателем, вентилятором и сервоприводом.
 *
 * Создаёт экземпляр контроллера и настраивает базовые параметры управления нагревателем:
 * пин, частоту и диапазон ШИМ, а также пины вентилятора и сервопривода.
 *
 * @param heaterPin       GPIO-пин (MCU) для управления нагревателем (`PWM`/ключ).
 * @param fanPin          GPIO-пин для вентилятора камеры (обычно on/off или `PWM`).
 * @param servoPin        GPIO-пин сервопривода заслонки/клапана (`PWM` для сервопривода).
 * @param heaterPwmRange  Диапазон ШИМ нагревателя (число отсчётов duty).
 *                        Пример: 255 (8-бит), 1023 (10-бит). Влияет на разрешение duty.
 * @param heaterPwmFreqHz Частота низкоуровневого ШИМ для нагревателя, Гц.
 *                        Используется как драйвер ключа; при тепловых нагрузках
 *                        часто комбинируется с оконным управлением (time-proportioning).
 * @param unitIndex       Индекс устройства в многоблочной системе (0 для одиночного).
 *
 * @note Желательно применять оконное управление (например, окно 8–12 с) поверх
 *       низкоуровневого ШИМ: PID выдаёт долю окна (0..1), а драйвер включает нагреватель
 *       на непрерывный интервал on_time = duty * window, используя внутренний ШИМ на 100%.
 *
 * @warning Убедитесь, что выбранная частота ШИМ и тип ключа (`MOSFET`/`SSR`) совместимы:
 *          механические реле не допускают частого переключения, а SSR (AC) работают на полупериодах сети.
 *
 * @see PID_Controller  для настройки Kp/Ki/Kd, slew-rate, min_on/off_thresh и taper-band.
 *
 */
class DryerController {
public:
  DryerController(uint8_t heaterPin, uint8_t fanPin, uint8_t servoPin,
                  uint16_t heaterPwmRange = 255,
                  uint32_t heaterPwmFreqHz = 5, uint8_t unitIndex = 0);

  void begin();
  void tick();
  uint8_t index() const { return unitIndex_; }
  void setAirPid(uint8_t controller, PID_Actuator kind, float kp, float ki, float kd, float minOut = 0.0f, float maxTempC = 100.0f, float sampleSec = 0.25f, float gain_multiplier = 3.0f);
  void setHeaterPid(uint8_t controller, PID_Actuator kind, float kp, float ki, float kd, float minOut = 0.0f, float maxTempC = 100.0f, float sampleSec = 0.25f, float gain_multiplier = 3.0f);
  void updateHeaterGain(float gain_multiplier);
  void updateAirGain(float gain_multiplier);
  void setPidUpdateIntervalMs(uint16_t ms) { pidUpdateIntervalMs_ = ms; }
  void resetPid();

  // Обновление углов сервы из меню
  void setServoLimits(uint8_t angleClosed, uint8_t angleOpen);
  // Датчики пушатся снаружи
  void setInputs(const DryerInputs &in) { inputs_ = in; }

  // Старт режима. tempC <= 0 — цель из меню, minutes == 0 — время из меню.
  // Явная tempC действует только на текущий запуск и меню не меняет; если
  // пользователь изменит температуру в меню, прошивка перейдёт на неё.
  // false — режим не запущен (контроллер в Error).
  bool startHeating(float tempC = 0.0f, uint16_t minutes = 0);
  bool startDrying(float tempC = 0.0f, uint16_t minutes = 0);
  // Нагрев по команде принтера (через link). Цель задаёт принтер, меню на неё не
  // влияет; времени нет; триггер по столу не работает. tempC <= 0 — отказ.
  bool startPrinterHeating(float tempC);
  // Принтер закончил: завершается только нагрев, который он начал.
  void finishPrinterHeating(bool smooth);
  bool printerHeating() const { return printerSource_ && mode_ == DryerMode::Heating; }
  // Heartbeat от link. Нагрев от принтера без него живёт printer_wait_min минут.
  void noteLinkAlive(uint32_t linkUptimeS);
  // Завершить подогрев плавным охлаждением. false — сейчас не подогрев.
  bool finishHeatingSmooth();
  // Снять аварию после очистки журнала ошибок.
  void clearFault();
  // Режим, в котором контроллер ведёт температуру воздуха.
  bool isHeatingMode() const { return mode_ == DryerMode::Heating || mode_ == DryerMode::Drying || mode_ == DryerMode::Cooling; }

  int16_t getStatusTargetTempC10() const { return isHeatingMode() ? (int16_t)lroundf(targetTemp_ * 10.0f) : 0; }
  uint16_t getStatusDurationMinutes() const { return isHeatingMode() ? plannedMinutes_() : 0; }
  // Время таймера: 0, пока камера разогревается.
  uint32_t getStatusElapsedSeconds(uint32_t nowMs) const { return timerRunning() ? (nowMs - timerStartMs_) / 1000UL : 0; }
  bool timerRunning() const { return isHeatingMode() && timerRunning_; }
  // 0 и для режима без ограничения времени.
  uint32_t getStatusTotalRemainingSeconds(uint32_t nowMs) const {
    const uint32_t total = getStatusDurationMinutes() * 60UL;
    const uint32_t elapsed = getStatusElapsedSeconds(nowMs);
    return (elapsed >= total) ? 0 : (total - elapsed);
  }
  void startPidAutoTune(uint16_t targetTemp, uint8_t cycles, AutoTuneTarget which = AutoTuneTarget::HeaterTemp, float bandC = 2.0f, float power01 = 1.0f);
  void tickPidAutoTune(uint32_t nowMs);
  void getPidAutoView(PidAutoView &out, uint32_t nowMs) const;
  float heaterPower01() const { return lastDuty01_; }
  bool fanOn() const { return fan_on_; }
  DryerInputs getInputs() const { return inputs_; }
  void stop();

  void emergencyFanOn(bool state = true) { driveFan(state); }
  void emergencyStop(bool state = true);

  DryerMode mode() const { return mode_; }
  void setMode(DryerMode mode) { mode_ = mode; }

  bool flapIsOpen() const { return flap_is_open_; }
  // Флаг заслонки обновляется ТОЛЬКО по прибытию сервы в конечную позицию
  // (полностью открыта/закрыта); промежуточные углы состояние не меняют.
  void updateFlapStateAtPosition_();
  void setFlapOpen(bool open);
  void updateServoSmooth();
  // Серво движется или только что остановилось (мгновенный прыжок длится ~доли секунды).
  bool servoMoving(uint32_t now) const { return now - lastServoWriteMs_ < 1000; }
  void applyServoFromMenu(uint8_t idx, bool apply_now);
  void setServoTarget_(int angle, bool immediate = false);
  static inline int clampAngle_(int a) { return a < 0 ? 0 : (a > 180 ? 180 : a); }

  void previewServoAngle(uint8_t angle);

private:
  void driveHeater(float power01);
  void driveFan(bool on);
  void updateFanSimple(float tempC);
  void beginMode_(DryerMode m, float tempC, uint16_t minutes, bool fromPrinter = false);
  void startCooling_();
  void finishHeating_(bool smooth);
  void tickBedTrigger_();
  void updateTarget_(uint32_t nowMs);
  uint16_t plannedMinutes_() const;
  void updateTimer_(uint32_t nowMs, uint16_t minutes);
  float menuTemp_() const; // цель текущего режима из меню


  static inline float clampf(float v, float lo, float hi);
  float computeHeaterTargetFromAir(float air_temp, float heater_temp, float air_target, float deltaC, float nowSec);
  float runHeaterInnerPID_ToDuty01(float heater_temp, float heater_target, float nowSec, float heater_abs_maxC);
  void dumpPid(const PID_Controller *p);
  void updatePid();

  /**  ---- Verify Heater (klipper-like) ---- */
  struct VerifyHeaterState {
    bool active = false;      // был хотя бы один валидный вызов
    bool armed = false;       // проверка включена (идёт нагрев)
    bool approaching = false; // идём по лестнице
    float err = 0.0f;         /// интеграл недогрева
    uint32_t lastTickMs = 0;  // 1 Гц тик для интеграла
    // Средние: шум датчиков не должен выглядеть ни приростом, ни падением мощности
    struct Sample {
      float heater = 0.0f;
      float air = 0.0f;
      float setpoint = 0.0f;
      float duty = 0.0f;
    };
    Sample tickSum;           // сумма замеров текущего тика
    uint16_t tickCount = 0;
    Sample avg[VH_AVG_TICKS]; // средние последних тиков
    uint8_t avgPos = 0;
    uint8_t avgCount = 0;
    // Лестница
    float goalTemp = 0.0f;       // текущая ступень: T_now + menu.vh_heating_gain[idx]
    uint32_t goalDeadlineMs = 0; // дедлайн на взятие ступени
    // Разрыв «нагреватель − воздух»
    float gapBase = NAN;      // разрыв в начале отсчёта
    uint16_t gapBadS = 0;     // секунд подряд разрыв мал и не растёт
    // Snapshot внутренней цели (замороженная цель для проверки)
    float snapshotTarget = NAN;     // именно по ней считаем inBand/дефицит
    float snapshotAtSetpoint = NAN; // какой setpoint был в момент съёма
  } vh_;


  bool verifyHeaterUpdate_(uint32_t nowMs, float air_temp, float heater_temp, float heater_setpoint, float duty01, uint8_t idx);
  void resetVerifyHeater_(uint32_t nowMs, float heater_temp);

  /**  ---- Verify Heater (klipper-like) ---- */

  DryerMode mode_ = DryerMode::Idle;

  uint8_t unitIndex_ = 0;
  float targetTemp_ = 0.0f; // цель воздуха в текущем режиме

  uint32_t modeStartMs_ = 0;       // старт режима, от него идёт охлаждение
  uint32_t timerStartMs_ = 0;      // старт таймера: подогрев и сушка — от выхода на цель
  bool timerRunning_ = false;
  float overrideTempC_ = 0.0f;     // > 0 — цель из команды, а не из меню
  float menuTempAtStart_ = 0.0f;   // значение меню при старте: изменилось → override снят
  uint16_t overrideMinutes_ = 0;   // > 0 — время из команды, а не из меню
  bool printerSource_ = false;     // текущий нагрев начал принтер
  bool linkRestarted_ = false;     // link перезагрузился и ещё не подтвердил нагрев
  uint32_t linkUptimeS_ = 0;
  uint32_t linkUptimeMs_ = 0;      // когда получен linkUptimeS_
  uint32_t linkAliveMs_ = 0;       // последнее подтверждение для нагрева от принтера
  float coolFromC_ = 0.0f;         // охлаждение: начальная цель
  float coolToC_ = 0.0f;           // охлаждение: конечная цель
  uint16_t coolMinutes_ = 0;       // охлаждение: длительность

  // Триггер по столу срабатывает на переход через порог, а не на уровень.
  // Взводится только после ухода от порога, чтобы шум T3 не перезапускал нагрев.
  bool bedRiseArmed_ = false;
  bool bedFallArmed_ = false;

  uint32_t lastPidLogMs_ = 0;

  // --- Cascaded PID controllers (outer: air -> heater setpoint, inner: heater -> PWM) ---
  PID_Controller pid_air_;
  PID_Controller pid_heater_;
  uint32_t pidUpdateIntervalMs_ = PID_UPDATE_INTERVAL_MS; // compute every 250 ms
  uint32_t pidPrevMs_ = 0;

  float lastDuty01_ = 0.0f; // обновляем в driveHeater()
  PidAutoState auto_;       // состояние автотюна
  bool autoApplied_ = false;

  // telemetry/state for cascade
  float air_target_ = 0.0f;
  float heater_setpoint_ = 0.0f; // target heater temp produced by air PID
  float pwm_percent_ = 0.0f;     // 0..100 from heater PID

  DryerInputs inputs_;

  // Пины
  uint8_t heaterPin_;
  uint8_t fanPin_;
  uint8_t servoPin_;
  uint16_t pwmRange_;
  uint32_t pwmFreq_;
  // fan state
  bool fan_on_ = false;
  // Углы сервы (по умолчанию)
  uint8_t angleClosed_ = 40;
  uint8_t angleOpen_ = 60;

  int servoCurrentAngle_ = 0; // где реально стоим
  int servoTargetAngle_ = 0;  // куда хотим прийти
  uint32_t lastServoStepMs_ = 0;
  uint32_t lastServoWriteMs_ = 0;

  Servo flapServo_;
  bool flap_is_open_ = false;   // состояние заслонки
  uint32_t previewUntilMs_ = 0; // до этого момента заслонка показывает угол из меню

  // PID tuning ON/OFF
  struct HeaterPidBackup {
    bool valid = false;
    float deriv_alpha;
    float slew_per_sec;
    float out_min, out_max;
    float min_on, off_thresh;
    float taper_band;
    bool fan_on;
  };

  void enterAutoTuneMode_(); // выключаем улучшайзеры, фиксируем механику
  void leaveAutoTuneMode_(); // возвращаем всё как было

  HeaterPidBackup bak_;

#ifdef USE_SOFT_PWM
  int pwmChannel_ = -1;
#endif
};

extern DryerController gDryer;
