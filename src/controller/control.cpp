#include "control.h"
#include "menu/menu_state.h"
#include "session/session_counters.h"
#include <math.h>

#include "error/error_bus.h"
#include "error/error_post.h"

#define KASYAK_FINDER 1
#define LOG_LEVEL LOG_LEVEL_CONTROL
#define LOG_TAG "CTRL"
#include "debug_log.h"


#if defined(ARDUINO_ARCH_RP2040)
extern void analogWriteFreq(uint32_t freq);
extern void analogWriteRange(uint32_t range);
#endif

extern "C" {
void pid_recalc_heater(void *u);
void pid_recalc_chamber(void *u);
}

void DryerController::getPidAutoView(PidAutoView &o, uint32_t nowMs) const {
  o.active = (mode_ == DryerMode::PidAutoTune) && auto_.active;
  o.heating = auto_.heating;
  o.targetSel = auto_.targetSel;
  o.targetC = auto_.targetC;
  o.bandC = auto_.bandC;
  o.peaks = auto_.peaks;
  o.needCycles = auto_.needCycles;

  o.currentTempC = (auto_.targetSel == AutoTuneTarget::HeaterTemp) ? inputs_.heaterTempC : inputs_.airTempC;
  o.duty01 = lastDuty01_;
  o.sinceToggleMs = nowMs - auto_.lastToggleMs;

  o.resultOk = auto_.result.ok;
  o.Kp = auto_.result.Kp;
  o.Ki = auto_.result.Ki;
  o.Kd = auto_.result.Kd;
}

extern MenuState menu;

DryerController::DryerController(uint8_t heaterPin, uint8_t fanPin, uint8_t servoPin, uint16_t heaterPwmRange, uint32_t heaterPwmFreqHz, uint8_t unitIndex) : heaterPin_(heaterPin), fanPin_(fanPin), servoPin_(servoPin), pwmRange_(heaterPwmRange), pwmFreq_(heaterPwmFreqHz), unitIndex_(unitIndex) {}

void DryerController::begin() {
  // Серво
  flapServo_.attach(servoPin_);
  // стартовая позиция: ЗАКРЫТО (один write, без дёрганья)
  servoCurrentAngle_ = angleClosed_;
  servoTargetAngle_ = angleClosed_;
  flapServo_.write(servoCurrentAngle_);
  lastServoWriteMs_ = millis();
  flap_is_open_ = false;
  lastServoStepMs_ = millis();

  DEBUG_I("[%d] Servo is closed angle: %d", index(), angleClosed_);

  // Вентилятор
  pinMode(fanPin_, OUTPUT);
  digitalWrite(fanPin_, LOW);
  fan_on_ = false;

  // Нагреватель
#ifndef USE_SOFT_PWM
#if defined(ARDUINO_ARCH_RP2040)
  analogWriteFreq(pwmFreq_);   // частота ТОЛЬКО для пина нагревателя (его слайс)
  analogWriteRange(pwmRange_); // диапазон счётчика
#endif
  pinMode(heaterPin_, OUTPUT);
  analogWrite(heaterPin_, 0); // старт 0% duty
#else
  // Софт‑PWM: не трогаем analogWrite*/частоты вовсе
  pinMode(heaterPin_, OUTPUT);
  pwmChannel_ = SoftPwmManager::instance().addChannel(heaterPin_, (float)pwmFreq_, 0.0f);
#endif
}

void DryerController::setAirPid(uint8_t controller, PID_Actuator kind, float kp, float ki, float kd, float minOut, float maxOut, float sampleSec, float gain_multiplier) {
  // Air: d_T=0.2..0.4, deriv_alpha=0.3..0.6, slew_per_sec=0, окно без min_on/off, taper_band=0.8..1.2.

  PID_Init(&pid_air_, controller, kind, kp, ki, kd,
           /*out_min=*/minOut,
           /*out_max=*/maxOut,
           /*min_dt=*/sampleSec,
           /*gain_multiplier=*/gain_multiplier);

  dumpPid(&pid_air_);
}

void DryerController::updateHeaterGain(float gain_multiplier) { PID_UpdateGain(&pid_heater_, gain_multiplier, pid_heater_.Kp); }

void DryerController::updateAirGain(float gain_multiplier) { PID_UpdateGain(&pid_air_, gain_multiplier, pid_air_.Kp); }

void DryerController::setHeaterPid(uint8_t controller, PID_Actuator kind, float kp, float ki, float kd, float minOut, float maxOut, float sampleSec, float gain_multiplier) {
  PID_Init(&pid_heater_, controller, kind, kp, ki, kd,
           /*out_min=*/minOut,
           /*out_max=*/maxOut,
           /*min_dt=*/sampleSec,
           /*gain_multiplier=*/gain_multiplier);

  dumpPid(&pid_heater_);

}

void DryerController::enterAutoTuneMode_() {
  // сохранить обдув; заслонка остаётся в положении, выбранном пользователем
  bak_.fan_on = fan_on_;
  bak_.valid = true;

  // зафиксировать чтобы динамика объекта не менялась
  driveFan(bak_.fan_on); //  вручную true/false
}

void DryerController::leaveAutoTuneMode_() {
  if (!bak_.valid) return;

  driveFan(bak_.fan_on);

  bak_.valid = false;
}

void DryerController::dumpPid(const PID_Controller *p) {
  const float gm = p->gain_multiplier;
  const float Kp_eff = p->Kp * gm;
  const float Ki_eff = p->Ki * gm;
  const float Kd_eff = p->Kd * gm;

  DEBUG_T("[PID][id=%u kind=%s]\n"
          "Base:      Kp=%.3f  Ki=%.3f  Kd=%.3f\n"
          "Gain:      gm=%.3f  (P_level≈%.3f per °C)\n"
          "Effective: Kp=%.3f  Ki=%.3f  Kd=%.3f\n"
          "Out:       [%.1f .. %.1f]\n"
          "dt_min:    %.2fs\n"
          "Gain_mult: %.2f",
          (unsigned)p->id, pid_actuator_str(p->kind), (double)p->Kp, (double)p->Ki, (double)p->Kd, (double)gm, (double)Kp_eff, (double)Kp_eff, (double)Ki_eff, (double)Kd_eff, (double)p->output_min, (double)p->output_max, (double)p->min_dt, (double)p->gain_multiplier);
}

void DryerController::resetPid() {
  PID_ResetState(&pid_air_);
  PID_ResetState(&pid_heater_);
  pidPrevMs_ = millis();
  dumpPid(&pid_air_);
  dumpPid(&pid_heater_);
}

void DryerController::updatePid() {
  uint8_t u = index();
  setAirPid(u, PID_ACT_AIR, menu.pid_kp_chamber[u], menu.pid_ki_chamber[u], menu.pid_kd_chamber[u],
            /*minOut*/ 0.0f,
            /*maxOut*/ menu.heater_max_temp[u], // menu.air_max_temp[u],
            /*sample*/ PID_UPDATE_INTERVAL_S,
            /*gain_multiplier*/ menu.pid_gain_chamber[u]);
  setHeaterPid(u, PID_ACT_HEATER, menu.pid_kp_heater[u], menu.pid_ki_heater[u], menu.pid_kd_heater[u],
               /*minOut*/ 0.0f,
               /*maxOut*/ 100.0f,
               /*sample*/ PID_UPDATE_INTERVAL_S,
               /*gain_multiplier*/ menu.pid_gain_heater[u]);
}

void DryerController::setServoLimits(uint8_t angleClosed, uint8_t angleOpen) {
  // Пользователь задаёт углы руками
  angleClosed_ = angleClosed;
  angleOpen_ = angleOpen;
}

// Минимум цели воздуха; совпадает с min в menu_v2.yaml.
static constexpr float AIR_TARGET_MIN_C = 35.0f;
// Допуск на задержку heartbeat при поиске перезагрузки link.
static constexpr uint32_t LINK_UPTIME_SLACK_S = 3;
// Гистерезис взвода триггера по столу.
static constexpr float BED_TRIG_HYST_C = 5.0f;
// Сколько заслонка стоит на угле, который пользователь подбирает в меню.
static constexpr uint32_t SERVO_PREVIEW_MS = 5000;

float DryerController::menuTemp_() const {
  return (mode_ == DryerMode::Drying) ? menu.dry_temp[index()] : (float)menu.heat_temp[index()];
}

uint16_t DryerController::plannedMinutes_() const {
  if (mode_ == DryerMode::Cooling) return coolMinutes_;
  if (printerSource_) return 0;
  if (overrideMinutes_ > 0) return overrideMinutes_;
  return (mode_ == DryerMode::Drying) ? menu.dry_time[index()] : menu.heat_time[index()];
}

// Запущенный таймер не останавливается, даже если камера остыла.
void DryerController::updateTimer_(uint32_t nowMs, uint16_t minutes) {
  if (timerRunning_) return;
  const bool reached = inputs_.airTempC >= targetTemp_ - TIMER_START_GAP_C;
  if (!reached && (nowMs - modeStartMs_) < TIMER_WARMUP_MAX_MIN * 60000UL) return;
  timerRunning_ = true;
  timerStartMs_ = nowMs;
  if (minutes > 0) {
    DEBUG_W("[TIMER][%d] %s: air %.1fC, target %.1fC, %u min left", index(), reached ? "target reached" : "warm-up limit",
            (double)inputs_.airTempC, (double)targetTemp_, (unsigned)minutes);
  }
}

void DryerController::beginMode_(DryerMode m, float tempC, uint16_t minutes, bool fromPrinter) {
  const bool entering = (mode_ != m);
  const bool wasHeating = isHeatingMode();
  mode_ = m;
  printerSource_ = fromPrinter;
  modeStartMs_ = millis();
  timerStartMs_ = modeStartMs_;
  timerRunning_ = (m == DryerMode::Cooling);
  overrideTempC_ = tempC;
  overrideMinutes_ = minutes;
  menuTempAtStart_ = menuTemp_();
  updateTarget_(modeStartMs_);

  // Повторный старт того же режима меняет только цель и время.
  if (!entering) return;
  sessionCountersIncrement(menu);
  resetVerifyHeater_(modeStartMs_, inputs_.heaterTempC);
  // Нагрев уже идёт: накопленный интеграл ПИД держит нужную мощность. Сброс
  // выключил бы нагреватель, и камера провалилась бы по температуре.
  if (wasHeating) return;
  updatePid();
  resetPid();
}

bool DryerController::startHeating(float tempC, uint16_t minutes) {
  if (mode_ == DryerMode::Error) return false;
  beginMode_(DryerMode::Heating, tempC, minutes);
  POST_ERROR(ERRSEV_INFO, index(), ERRSRC_MODE, ERRC_STATE_CHANGE, "Mode=HEATING start", (int32_t)lroundf(targetTemp_));
  return true;
}

bool DryerController::startDrying(float tempC, uint16_t minutes) {
  if (mode_ == DryerMode::Error) return false;
  beginMode_(DryerMode::Drying, tempC, minutes);
  POST_ERROR(ERRSEV_INFO, index(), ERRSRC_DRYING, ERRC_STATE_CHANGE, "Mode=DRYING start", (int32_t)lroundf(targetTemp_));
  return true;
}

bool DryerController::startPrinterHeating(float tempC) {
  if (mode_ == DryerMode::Error || mode_ == DryerMode::PidAutoTune || !(tempC > 0.0f)) return false;
  linkRestarted_ = false;
  linkAliveMs_ = millis();
  beginMode_(DryerMode::Heating, tempC, 0, true);
  POST_ERROR(ERRSEV_INFO, index(), ERRSRC_MODE, ERRC_STATE_CHANGE, "Mode=HEATING printer", (int32_t)lroundf(targetTemp_));
  return true;
}

void DryerController::finishPrinterHeating(bool smooth) {
  if (printerHeating()) finishHeating_(smooth);
}

void DryerController::noteLinkAlive(uint32_t linkUptimeS) {
  // После перезагрузки link не помнит, что печать шла: одного heartbeat мало,
  // нужна новая команда принтера.
  // Перезагрузка видна по uptime: он вырос меньше, чем прошло времени здесь.
  const uint32_t nowMs = millis();
  const uint32_t passedS = (nowMs - linkUptimeMs_) / 1000UL;
  const bool known = linkUptimeMs_ != 0; // с первым heartbeat сравнивать не с чем
  if (known && (linkUptimeS < linkUptimeS_ || linkUptimeS - linkUptimeS_ + LINK_UPTIME_SLACK_S < passedS)) linkRestarted_ = true;
  linkUptimeS_ = linkUptimeS;
  linkUptimeMs_ = nowMs;
  if (!linkRestarted_) linkAliveMs_ = nowMs;
}

bool DryerController::finishHeatingSmooth() {
  if (mode_ != DryerMode::Heating) return false;
  finishHeating_(true);
  return true;
}

void DryerController::finishHeating_(bool smooth) {
  POST_ERROR(ERRSEV_INFO, index(), ERRSRC_MODE, ERRC_STATE_CHANGE, "Heating=DONE", 0);
  if (smooth) startCooling_();
  else stop();
}

void DryerController::startCooling_() {
  // Воздух мог не дойти до цели: начинать выше него нельзя, иначе
  // «охлаждение» сначала догревало бы камеру.
  float from = targetTemp_;
  if (isfinite(inputs_.airTempC) && inputs_.airTempC < from) from = inputs_.airTempC;
  const float to = (float)menu.cool_end_temp[index()];
  if (from <= to) {
    stop(); // остужать уже нечего
    return;
  }
  coolFromC_ = from;
  coolToC_ = to;
  coolMinutes_ = menu.cool_time[index()];
  beginMode_(DryerMode::Cooling, 0.0f, 0);
  POST_ERROR(ERRSEV_INFO, index(), ERRSRC_MODE, ERRC_STATE_CHANGE, "Mode=COOLING start", (int32_t)lroundf(to));
}

void DryerController::updateTarget_(uint32_t nowMs) {
  float t;
  if (mode_ == DryerMode::Cooling) {
    const float totalMs = coolMinutes_ * 60000.0f;
    const float k = (totalMs > 0.0f) ? clampf((nowMs - modeStartMs_) / totalMs, 0.0f, 1.0f) : 1.0f;
    t = coolFromC_ + (coolToC_ - coolFromC_) * k;
  } else {
    const float fromMenu = menuTemp_();
    if (!printerSource_ && fromMenu != menuTempAtStart_) overrideTempC_ = 0.0f;
    t = (overrideTempC_ > 0.0f) ? overrideTempC_ : fromMenu;
  }
  // Верхняя граница важнее нижней.
  if (t < AIR_TARGET_MIN_C) t = AIR_TARGET_MIN_C;
  if (t > menu.air_max_temp[index()]) t = menu.air_max_temp[index()];
  targetTemp_ = t;
}

void DryerController::tickBedTrigger_() {
  const float bed = inputs_.bedTempC;
  if (!menu.bed_trig_enabled || printerHeating()) {
    bedRiseArmed_ = false;
    bedFallArmed_ = false;
    return;
  }
  if (!isfinite(bed)) return;

  const float on = (float)menu.bed_trig_on_temp;
  const float off = (float)menu.bed_trig_off_temp;

  if (bed <= fminf(off, on - BED_TRIG_HYST_C)) bedRiseArmed_ = true;
  if (bed >= ((off < on) ? fminf(off + BED_TRIG_HYST_C, on) : off + 1.0f)) bedFallArmed_ = true;

  if (bedRiseArmed_ && bed >= on) {
    bedRiseArmed_ = false;
    if (mode_ == DryerMode::Idle) {
      DEBUG_W("[BED][%d] %.1fC >= %.1fC -> heating", index(), (double)bed, (double)on);
      startHeating();
    }
  } else if (bedFallArmed_ && bed <= off) {
    bedFallArmed_ = false;
    if (mode_ == DryerMode::Heating) {
      DEBUG_W("[BED][%d] %.1fC <= %.1fC -> finish heating", index(), (double)bed, (double)off);
      finishHeating_(menu.cool_enabled[index()]);
    }
  }
}

void DryerController::stop() {
  if (mode_ == DryerMode::Error) return; // аварию снимает только clearFault()
  mode_ = DryerMode::Idle;
  printerSource_ = false;
  targetTemp_ = 0.0f;
  driveHeater(0.0f);
  resetVerifyHeater_(millis(), inputs_.heaterTempC);
  // Вентилятор не трогаем: updateFanSimple() выключит его, когда нагреватель остынет.
  if (!post_err_ex(index(), ERRSRC_MODE, ERRSEV_INFO, ERRC_STATE_CHANGE, "Mode=IDLE", 0, millis())) {
    DEBUG_W("[ERRBUS] in stop() drop: Mode=IDLE");
  }
}

void DryerController::clearFault() {
  if (mode_ != DryerMode::Error) return;
  mode_ = DryerMode::Idle;
  stop();
  // Аварию снимает только человек, печать при этом могла продолжаться: если стол
  // уже не холоднее порога, триггер включит нагрев сразу, не дожидаясь остывания.
  bedRiseArmed_ = true;
}

void DryerController::emergencyStop(bool state) {
  driveHeater(0.0f);
  driveFan(true);
  resetVerifyHeater_(millis(), inputs_.heaterTempC);
}

void DryerController::tick() {

  const uint32_t nowMs = millis();
  const uint8_t idx = index();

  // Заслонка не зависит от режима: положение задаёт меню.
  if ((int32_t)(nowMs - previewUntilMs_) >= 0) setFlapOpen(menu.flap_open[idx]);
  updateServoSmooth();

  if (mode_ == DryerMode::Error) {
    // в аварийном режиме - только вентилятор включен, нагрев отключен
    printerSource_ = false;
    emergencyStop(true);
    return;
  }

  tickBedTrigger_();

  const float air_temp = inputs_.airTempC;
  const float heater_temp = inputs_.heaterTempC;

  /** ===  EMERGENCY STOPS when the temperature is exceeded === */
  if (isHeatingMode() || mode_ == DryerMode::PidAutoTune) {
    if (air_temp >= menu.air_max_temp[idx] + 5.0f) {
      emergencyStop(true);
      POST_ERROR(ERRSEV_CRITICAL, idx, ERRSRC_AIR, ERRC_OVER_MAX, "Air over max", (int32_t)lroundf(air_temp));
      return;
    }
    if (heater_temp >= menu.heater_max_temp[idx] + 10.0f) {
      emergencyStop(true);
      DEBUG_E("[STOP][%d] overheat heaterTemp=%.1fC >= max=%.1fC", idx, (double)heater_temp, (double)menu.heater_max_temp[idx]);
      POST_ERROR(ERRSEV_CRITICAL, idx, ERRSRC_HEATER, ERRC_OVER_MAX, "Heater over max", (int32_t)lroundf(heater_temp));
      return;
    }
  }

  /** -------  AUTOPID TUNE  -------------*/
  if (mode_ == DryerMode::PidAutoTune) {
    driveFan(true);
    tickPidAutoTune(nowMs);

    // если уже всё применили и идёт показ результата - уйти в Idle по таймеру
    if (autoApplied_ && !auto_.active) {
      if ((int32_t)(nowMs - auto_.resultShowUntilMs) >= 0) {
        autoApplied_ = false;
        mode_ = DryerMode::Idle;
        DEBUG_T("[PID][AUTO][%d] result show time expired -> back to IDLE", index());
      }
      return;
    }

    // Финиш автотюна → применить и сохранить
    if (!autoApplied_ && !auto_.active) {
      const uint8_t u = index();

      if (auto_.result.ok) {
        if (auto_.targetSel == AutoTuneTarget::HeaterTemp) {
          menu.pid_kp_heater[u] = auto_.result.Kp;
          menu.pid_ki_heater[u] = auto_.result.Ki;
          menu.pid_kd_heater[u] = auto_.result.Kd;
          menu.pid_gain_heater[u] = auto_.result.Kp;
          pid_recalc_heater((void *)(uintptr_t)u);
        } else {
          menu.pid_kp_chamber[u] = auto_.result.Kp;
          menu.pid_ki_chamber[u] = auto_.result.Ki;
          menu.pid_kd_chamber[u] = auto_.result.Kd;
          menu.pid_gain_chamber[u] = auto_.result.Kp;
          pid_recalc_chamber((void *)(uintptr_t)u);
        }
        menu.saveToEEPROM();
        DEBUG_I("[PID][AUTO] applied & saved U%u  Kp=%.3f Ki=%.3f Kd=%.3f", u, auto_.result.Kp, auto_.result.Ki, auto_.result.Kd);
      } else {
        DEBUG_W("[PID][AUTO][%d] finished without result (aborted?) – skip apply", index());
      }
      leaveAutoTuneMode_();
      autoApplied_ = true;
      driveHeater(0.0f);
    }
    return;
  }

  updateFanSimple(heater_temp);

  if (!isHeatingMode()) return;

  if (printerHeating() && (nowMs - linkAliveMs_) >= menu.printer_wait_min * 60000UL) {
    // INFO: предупреждение попало бы в журнал ошибок, и лента мигала бы аварией.
    POST_ERROR(ERRSEV_INFO, idx, ERRSRC_MODE, ERRC_STATE_CHANGE, "Printer link lost", 0);
    finishHeating_(menu.cool_enabled[idx]);
    return;
  }

  // === TIMER ===
  const uint16_t minutes = plannedMinutes_();
  updateTimer_(nowMs, minutes);
  // 0 минут — без ограничения: до СТОП или триггера по столу. Только у подогрева:
  // у сушки min: 1 в меню, у охлаждения min: 30.
  const bool unlimited = (mode_ == DryerMode::Heating && minutes == 0);
  if (!unlimited && timerRunning_ && (nowMs - timerStartMs_) >= (uint32_t)minutes * 60000UL) {
    switch (mode_) {
    case DryerMode::Heating:
      finishHeating_(menu.cool_enabled[idx]);
      break;
    case DryerMode::Drying:
      POST_ERROR(ERRSEV_INFO, idx, ERRSRC_DRYING, ERRC_STATE_CHANGE, "Drying=DONE", 0);
      stop();
      break;
    default:
      POST_ERROR(ERRSEV_INFO, idx, ERRSRC_MODE, ERRC_STATE_CHANGE, "Cooling=DONE", 0);
      stop();
      break;
    }
    return;
  }

  // Нет данных обязательного датчика — не греть. Ошибку публикует readDryerInputs().
  if (!isfinite(air_temp) || !isfinite(heater_temp)) {
    driveHeater(0.0f);
    return;
  }

  // === synchronization of PID calculation frequency ===
  if ((uint32_t)(nowMs - pidPrevMs_) < pidUpdateIntervalMs_) return;
  pidPrevMs_ = nowMs;
  const float nowSec = nowMs / 1000.0f;

  /** === PID cascade === */
  updateTarget_(nowMs);
  const float air_target = targetTemp_;
  float deltaC = menu.delta_c[idx]; // общая дельта по температуре
  if (menu.heater_delta_is_percent[idx]) deltaC = air_target * deltaC / 100.0f;
  if (air_target + deltaC > menu.heater_max_temp[idx]) deltaC = menu.heater_max_temp[idx] - air_target;

  heater_setpoint_ = computeHeaterTargetFromAir(air_temp, heater_temp, air_target, deltaC, nowSec);
  if (heater_setpoint_ > menu.heater_max_temp[idx]) heater_setpoint_ = menu.heater_max_temp[idx];

  const float duty01 = runHeaterInnerPID_ToDuty01(heater_temp, heater_setpoint_, nowSec, menu.heater_max_temp[idx]);

  if (verifyHeaterUpdate_(nowMs, air_temp, heater_temp, heater_setpoint_, duty01, idx)) {
    driveHeater(0.0f);
    return;
  }

  driveHeater(duty01);

  if (nowMs - lastPidLogMs_ < 250) return;
  lastPidLogMs_ = nowMs;
  DEBUG_OP("[%d] AirT:%.1f→%.1fC(e:%.1f) [aP:%.2f aI:%.2f aD:%.2f aGm:%.3f]"
           " HeatT:%.1f→%.1fC(e:%.1f) [hP:%.2f hI:%.2f hD:%.2f hGm:%.3f] duty:%.0f%%",
           idx, (double)air_temp, (double)air_target, (double)(air_target - air_temp), (double)pid_air_.proportional, (double)pid_air_.integral, (double)pid_air_.deriv, (double)pid_air_.gain_multiplier, (double)heater_temp, (double)heater_setpoint_, (double)(heater_setpoint_ - heater_temp), (double)pid_heater_.proportional, (double)pid_heater_.integral, (double)pid_heater_.deriv,
           (double)pid_heater_.gain_multiplier, (double)(duty01 * 100.0f));
}


float DryerController::computeHeaterTargetFromAir(float air_temp, float heater_temp, float air_target, float deltaC, float nowSec) {
  pid_air_.output_max = air_target + deltaC;
  float heater_sp = PID_Compute(&pid_air_, air_temp, air_target, nowSec);
  return heater_sp;
}


float DryerController::runHeaterInnerPID_ToDuty01(float heater_temp, float heater_target, float nowSec, float heater_abs_maxC) {
  float pwm_percent = PID_Compute(&pid_heater_, heater_temp, heater_target, nowSec);

  float d = pwm_percent / 100.0f;
  // DEBUG_W("  -------------------> PID out=%.1f%% out_map=%.4f%%", (double)pwm_percent, (double)d);
  if (d < 0) d = 0;
  if (d > 1) d = 1;
  return d;
}


void DryerController::applyServoFromMenu(uint8_t idx, bool apply_now) {
  auto clamp = [](int v) { return v < 0 ? 0 : (v > 180 ? 180 : v); };
  int c = clamp(menu.servo_closed_angle[idx]);
  int o = clamp(menu.servo_open_angle[idx]);
  setServoLimits((uint8_t)c, (uint8_t)o);
  if (apply_now) setServoTarget_(angleClosed_, /*immediate=*/true);
}

void DryerController::driveHeater(float power01) {
  lastDuty01_ = clampf(power01, 0.0f, 1.0f);

  if (!isHeatingMode() && mode_ != DryerMode::PidAutoTune) power01 = 0.0f;
  if (power01 < 0.0f) power01 = 0.0f;
  if (power01 > 1.0f) power01 = 1.0f;


#ifdef USE_SOFT_PWM
  auto &sp = SoftPwmManager::instance();
  const float dutyPct = power01 * 100.0f;


  if (power01 <= 0.0f) {
    if (pwmChannel_ >= 0) {
      sp.setDuty(pwmChannel_, 0.0f);
      sp.removeChannel((uint8_t)pwmChannel_);
      pwmChannel_ = -1;
    }
    pinMode(heaterPin_, OUTPUT);
    digitalWrite(heaterPin_, HEATER_OFF_LEVEL);
    DEBUG_T("[CTRL][%d] HEATER OFF", index());
    return;
  }

  if (pwmChannel_ < 0) {
    DEBUG_T("[CTRL][%d] addChannel", index());
    pwmChannel_ = sp.addChannel((uint32_t)heaterPin_, (float)pwmFreq_, dutyPct);
    if (pwmChannel_ < 0) {
      DEBUG_E("[CTRL][%d] addChannel failed (pin=%d, freq=%.1f, duty=%.0f%%)", index(), heaterPin_, (float)pwmFreq_, dutyPct);
      pinMode(heaterPin_, OUTPUT);
      digitalWrite(heaterPin_, HEATER_OFF_LEVEL);
      return;
    }
    DEBUG_T("[CTRL][%d] attach softPWM ch=%d pin=%d", index(), pwmChannel_, heaterPin_);
  } else if (1 /* // TODO: Обновлять при изменении */) {
    sp.setDuty(pwmChannel_, dutyPct); // 0..100%
  }

#else // ---- HW PWM ветка ----
  const uint32_t duty = (uint32_t)(power01 * pwmRange_ + 0.5f);

  if (duty == 0) {
    analogWrite(heaterPin_, 0);
    pinMode(heaterPin_, OUTPUT);
    digitalWrite(heaterPin_, HEATER_OFF_LEVEL);
    DEBUG_I("[CTRL] HEATER OFF (hwPWM)");
    return;
  } else {
    analogWrite(heaterPin_, duty);
    DEBUG_I("[CTRL] HEATER duty=%.0f%%", power01 * 100.0f);
  }

#endif
}

void DryerController::updateFanSimple(float tempC) {
  if (isnan(tempC)) return;

  const uint8_t idx = index();
  // DEBUG_I("[[%d]]fan_temp_on_c = %.1f", idx, (double)menu.fan_temp_on_c[idx]);
  const float t_on = menu.fan_temp_on_c[idx];
  const float hyst = menu.fan_hyst_c[idx];
  const float t_off = t_on - hyst;

  bool want_on = fan_on_ ? (tempC > t_off) : (tempC >= t_on);

  // Диагностика раз в N секунд или при смене состояния:
  static uint32_t lastLogMs = 0;
  uint32_t now = millis();
  if (want_on != fan_on_ || (now - lastLogMs) > 3000) {
    lastLogMs = now;
    DEBUG_T("[FANCHK][%u] T_heater=%.2f t_on=%.1f hyst=%.1f t_off=%.1f "
            "fan_on=%d -> want_on=%d",
            idx, tempC, t_on, hyst, t_off, fan_on_, want_on);
  }

  if (want_on != fan_on_) {
    fan_on_ = want_on;
    driveFan(fan_on_);
  }
}

void DryerController::driveFan(bool on) {
  fan_on_ = on;
  // DEBUG_I("[%d] Fan %s", index(), on ? "ON" : "OFF");
  digitalWrite(fanPin_, on ? HIGH : LOW);
}

void DryerController::setServoTarget_(int angle, bool immediate) {
  angle = clampAngle_(angle);
  int oldTgt = servoTargetAngle_;
  int oldCur = servoCurrentAngle_;

  if (immediate) {
    servoTargetAngle_ = angle;
    servoCurrentAngle_ = angle;
    flapServo_.write(servoCurrentAngle_);
    lastServoWriteMs_ = millis();
    // мгновенный прыжок = прибытие: обновляем состояние по конечной позиции
    updateFlapStateAtPosition_();
    DEBUG_T("[SERVO_SET][%d] immediate=1 cur:%d->%d tgt:%d->%d", index(), oldCur, servoCurrentAngle_, oldTgt, servoTargetAngle_);
  } else {
    if (servoTargetAngle_ != angle) {
      servoTargetAngle_ = angle;
      // заставим updateServoSmooth() начать движение сразу
      lastServoStepMs_ = 0;
      DEBUG_T("[SERVO_SET][%d] immediate=0 tgt:%d->%d (cur=%d)", index(), oldTgt, servoTargetAngle_, oldCur);
    } else {
      DEBUG_T("[SERVO_SET][%d] immediate=0 tgt:UNCHANGED=%d (cur=%d)", index(), servoTargetAngle_, oldCur);
    }
  }
}

void DryerController::setFlapOpen(bool open) { setServoTarget_(open ? angleOpen_ : angleClosed_, /*immediate=*/false); }

void DryerController::updateServoSmooth() {
  uint32_t now = millis();
  const uint32_t stepInterval = 200; // мс между шагами (скорость)
  const int stepSize = 1;            // градусов за шаг

  if (now - lastServoStepMs_ < stepInterval) return;
  lastServoStepMs_ = now;

  int delta = servoTargetAngle_ - servoCurrentAngle_;
  if (delta == 0) return; // уже на цели

  // шаг строго в сторону цели, без перескока
  int step = (delta > 0) ? stepSize : -stepSize;
  if (abs(delta) < abs(step)) step = delta; // последний неполный шаг

  int before = servoCurrentAngle_;
  servoCurrentAngle_ += step;
  flapServo_.write(servoCurrentAngle_);
  lastServoWriteMs_ = millis();

  DEBUG_T("[SERVO_STEP][%d] %d -> %d (tgt=%d, step=%d)", index(), before, servoCurrentAngle_, servoTargetAngle_, step);

  // Состояние заслонки меняется только по прибытию в конечную позицию.
  if (servoCurrentAngle_ == servoTargetAngle_) updateFlapStateAtPosition_();
}

void DryerController::updateFlapStateAtPosition_() {
  bool newOpen;
  if (servoCurrentAngle_ == (int)angleOpen_) newOpen = true;
  else if (servoCurrentAngle_ == (int)angleClosed_) newOpen = false;
  else return; // промежуточное положение (preview произвольного угла) — не меняем
  if (newOpen != flap_is_open_) {
    flap_is_open_ = newOpen;
    DEBUG_T("[SERVO_STATE][%d] flap=%s at angle %d", index(), newOpen ? "OPEN" : "CLOSED", servoCurrentAngle_);
  }
}

void DryerController::previewServoAngle(uint8_t angle) {
  DEBUG_T("[PREVIEWSERVOANGLE][%d] angle = %u", index(), angle);
  setServoTarget_(angle, /*immediate=*/true);
  previewUntilMs_ = millis() + SERVO_PREVIEW_MS; // затем tick() вернёт положение из меню
}

void DryerController::startPidAutoTune(uint16_t targetTemp, uint8_t cycles, AutoTuneTarget which, float bandC, float power01) {
  if (mode_ == DryerMode::Error) return;
  DEBUG_E("[PID][AUTO][%d] start: target=%.1fC cycles=%u sensor=%s band=%.1fC maxPower=%.0f%%", index(), (double)targetTemp, (unsigned)cycles, (which == AutoTuneTarget::HeaterTemp) ? "Heater" : "Air", (double)bandC, (double)(power01 * 100.0f));

  auto_ = PidAutoState{}; // сброс
  auto_.active = true;
  auto_.heating = true;
  auto_.targetSel = which;
  auto_.targetC = (float)targetTemp;
  auto_.bandC = bandC;
  auto_.maxPower01 = constrain(power01, 0.0f, 1.0f);
  auto_.needCycles = (cycles == 0) ? 8 : cycles;
  auto_.minHoldMs = 4000;
  auto_.lastToggleMs = millis();
  auto_.lastStepMs = auto_.lastToggleMs;
  autoApplied_ = false;

  if (which == AutoTuneTarget::HeaterTemp) {
    // Внутренний контур: классический relay test напрямую по мощности нагревателя.
    auto_.relayLow = 0.0f;
    auto_.relayHigh = auto_.maxPower01;
  } else {
    // Внешний контур: relay test не по мощности, а по уставке внутреннего heater PID.
    uint8_t idx = index();
    float deltaC = menu.delta_c[idx];
    if (menu.heater_delta_is_percent[idx]) deltaC = auto_.targetC * deltaC / 100.0f;
    if (auto_.targetC + deltaC > menu.heater_max_temp[idx]) deltaC = menu.heater_max_temp[idx] - auto_.targetC;
    if (deltaC < 5.0f) deltaC = 5.0f;
    auto_.relayLow = auto_.targetC;
    auto_.relayHigh = clampf(auto_.targetC + deltaC, auto_.relayLow + 1.0f, (float)menu.heater_max_temp[idx]);
    PID_ResetState(&pid_heater_);
  }

  mode_ = DryerMode::PidAutoTune;
  enterAutoTuneMode_();
  if (which == AutoTuneTarget::HeaterTemp) {
    driveHeater(auto_.maxPower01);
  } else {
    const float heaterTarget = auto_.heating ? auto_.relayHigh : auto_.relayLow;
    const float nowSec = auto_.lastToggleMs / 1000.0f;
    const float duty01 = runHeaterInnerPID_ToDuty01(inputs_.heaterTempC, heaterTarget, nowSec, menu.heater_max_temp[index()]);
    driveHeater(duty01);
  }
}

inline float DryerController::clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

void DryerController::tickPidAutoTune(uint32_t nowMs) {
  if (!auto_.active) return;

  // выбираем какой датчик калибруем
  float temp = (auto_.targetSel == AutoTuneTarget::HeaterTemp) ? inputs_.heaterTempC : inputs_.airTempC;
  if (!isfinite(temp)) return;

  auto applyAutoDrive = [&](bool heating) {
    if (auto_.targetSel == AutoTuneTarget::HeaterTemp) {
      // Heater autotune: реле напрямую включает/выключает мощность.
      driveHeater(heating ? auto_.maxPower01 : 0.0f);
      return;
    }

    if (!isfinite(inputs_.heaterTempC)) {
      driveHeater(0.0f);
      return;
    }

    // Air autotune: реле переключает heater setpoint, а внутренний PID сам считает duty.
    const float heaterTarget = heating ? auto_.relayHigh : auto_.relayLow;
    const float nowSec = nowMs / 1000.0f;
    const float duty01 = runHeaterInnerPID_ToDuty01(inputs_.heaterTempC, heaterTarget, nowSec, menu.heater_max_temp[index()]);
    driveHeater(duty01);
  };

  // --- фиксированный шаг тюнинга (гейтинг по времени) ---
  if ((uint32_t)(nowMs - auto_.lastStepMs) < pidUpdateIntervalMs_) {
    // поддерживаем текущую фазу
    applyAutoDrive(auto_.heating);
    return;
  }
  auto_.lastStepMs = nowMs;

  // Трекинг экстремумов в текущей фазе
  if (auto_.heating) {
    if (temp > auto_.curMax) {
      auto_.curMax = temp;
      auto_.curMaxTime = nowMs;
    }
  } else {
    if (temp < auto_.curMin) {
      auto_.curMin = temp;
      auto_.curMinTime = nowMs;
    }
  }

  // гистерезис по времени (антидребезг фаз)
  if (nowMs - auto_.lastToggleMs < auto_.minHoldMs) {
    // просто поддерживаем текущую фазу
    applyAutoDrive(auto_.heating);
    return;
  }

  const float hi = auto_.targetC + auto_.bandC;
  const float lo = auto_.targetC - auto_.bandC;

  // фиксация пиков/впадин при смене фазы
  if (auto_.heating && temp >= hi) {
    // завершили нагрев — записываем ДЕЙСТВИТЕЛЬНЫЙ максимум
    if (auto_.peaks < PidAutoState::MAX_PEAKS) {
      auto_.maxTemps[auto_.peaks] = auto_.curMax;
      auto_.maxTimes[auto_.peaks] = auto_.curMaxTime ? auto_.curMaxTime : nowMs;
    }
    auto_.heating = false;
    auto_.lastToggleMs = nowMs;
    // сброс текущего минимума для фазы охлаждения
    auto_.curMin = INFINITY;
    auto_.curMinTime = 0;

  } else if (!auto_.heating && temp <= lo) {
    // завершили охлаждение — записываем ДЕЙСТВИТЕЛЬНЫЙ минимум
    if (auto_.peaks < PidAutoState::MAX_PEAKS) {
      auto_.minTemps[auto_.peaks] = auto_.curMin;
      auto_.minTimes[auto_.peaks] = auto_.curMinTime ? auto_.curMinTime : nowMs;
    }
    auto_.peaks++;
    auto_.heating = true;
    auto_.lastToggleMs = nowMs;
    // сброс текущего максимума для следующей фазы нагрева
    auto_.curMax = -INFINITY;
    auto_.curMaxTime = 0;

    // Достаточно циклов → считаем параметры
    if (auto_.peaks >= auto_.needCycles) {
      const uint8_t n = auto_.peaks;

      // Период Tu — среднее по временам последовательных максимумов
      // Игнорируем первые циклы как разгон (IGN), усредняем по остальным
      const uint8_t IGN = 2;
      float Tu_ms_sum = 0.0f;
      int Tu_cnt = 0;
      for (uint8_t i = (uint8_t)(IGN + 1); i < n; ++i) {
        if (auto_.maxTimes[i] && auto_.maxTimes[i - 1]) {
          Tu_ms_sum += (float)(auto_.maxTimes[i] - auto_.maxTimes[i - 1]);
          ++Tu_cnt;
        }
      }
      const float Tu = (Tu_cnt > 0) ? (Tu_ms_sum / Tu_cnt) / 1000.0f : 0.0f;

      // Амплитуда температуры a = среднее (max[i] - min[i]) / 2
      // Берём последние AVG_TAIL циклов после разгона
      const uint8_t AVG_TAIL = 5;
      uint8_t start = n > (AVG_TAIL + IGN) ? (uint8_t)(n - AVG_TAIL) : IGN;
      float a_sum = 0.0f;
      int a_cnt = 0;
      for (uint8_t i = start; i < n; ++i) {
        const float tmax = auto_.maxTemps[i];
        const float tmin = auto_.minTemps[i];
        if (isfinite(tmax) && isfinite(tmin) && (tmax != 0.0f || tmin != 0.0f)) {
          a_sum += 0.5f * fabsf(tmax - tmin);
          ++a_cnt;
        }
      }
      const float a = (a_cnt > 0) ? (a_sum / a_cnt) : 0.0f;

      // Эквивалентная амплитуда реле d = (u_high - u_low)/2.
      const float d = 0.5f * fabsf(auto_.relayHigh - auto_.relayLow);

      // Heater autotune даёт Ku в шкале мощности 0..1, а рабочий PID управляет процентами 0..100.
      // Air autotune уже работает в °C heater setpoint, здесь дополнительное масштабирование не нужно.
      const float inputScale = (auto_.targetSel == AutoTuneTarget::HeaterTemp) ? 100.0f : 1.0f;
      const float Ku = (a > 0.0f) ? (4.0f * d / (3.1415926f * a)) * inputScale : 0.0f;

      // --- Ziegler–Nichols classic (прежний вариант) ---
      // float Kp_ZN = 0.6f * Ku;
      // float Ti_ZN = 0.5f * Tu;
      // float Td_ZN = 0.125f * Tu;
      // float Ki_ZN = (Ti_ZN > 0.0f) ? (Kp_ZN / Ti_ZN) : 0.0f;
      // float Kd_ZN = Kp_ZN * Td_ZN;

      // --- Tyreus–Luyben (TL) ---
      float Kp = 0.0f, Ki = 0.0f, Kd = 0.0f;
      if (auto_.targetSel == AutoTuneTarget::HeaterTemp) {
        // TL-PI для heater: Kd=0 для устойчивости теплового объекта
        PID_Tune_TL_heater(Ku, Tu, &Kp, &Ki, &Kd);
        // Kd = 0.0f;
      } else {
        PID_Tune_TL_air(Ku, Tu, 0.6f, &Kp, &Ki, &Kd); // внешний контур консервативнее
      }

      auto_.result.ok = isfinite(Kp) && isfinite(Ki) && isfinite(Kd) && (Tu > 0.0f);
      auto_.result.Kp = Kp;
      auto_.result.Ki = Ki;
      auto_.result.Kd = Kd;
      auto_.result.Ku = Ku;
      auto_.result.Tu = Tu;

      auto_.resultShowUntilMs = millis() + 10000; // показываем 10 секунд

      // стоп
      auto_.active = false;
      driveHeater(0.0f);
      return;
    }
  }

  // подавать мощность согласно текущей фазе
  applyAutoDrive(auto_.heating);
}

/********* Verify Heater (Klipper-like) ********/
void DryerController::resetVerifyHeater_(uint32_t nowMs, float heater_temp) {
  vh_ = VerifyHeaterState{};
  vh_.active = true; // был валидный вызов
  vh_.lastTickMs = nowMs;
  // лестницу подготовим при арме
}

bool DryerController::verifyHeaterUpdate_(uint32_t nowMs, float air_temp, float heater_temp, float heater_setpoint, float duty01, uint8_t idx) {
  if (isfinite(air_temp) && isfinite(heater_temp) && isfinite(heater_setpoint)) {
    vh_.tickSum.heater += heater_temp;
    vh_.tickSum.air += air_temp;
    vh_.tickSum.setpoint += heater_setpoint;
    vh_.tickSum.duty += duty01;
    vh_.tickCount++;
  }

  // Дальше функция работает не чаще VH_TICK_PERIOD_MS
  if ((uint32_t)(nowMs - vh_.lastTickMs) < VH_TICK_PERIOD_MS) {
    return false;
  }
  vh_.lastTickMs += VH_TICK_PERIOD_MS;

  // Базовые проверки и сброс состояния
  if (!isfinite(air_temp) || !isfinite(heater_temp) || !isfinite(heater_setpoint) || !vh_.active) {
    if (vh_.armed) {
      DEBUG_W("VH[%u] DISARMED: invalid data (T=%.1f, SP=%.1f, active=%d)", idx, heater_temp, heater_setpoint, vh_.active);
    }
    resetVerifyHeater_(nowMs, heater_temp);
    vh_.armed = false;
    return false;
  }

  // Дальше air_temp, heater_temp, heater_setpoint и duty01 — средние за последние VH_AVG_TICKS тиков
  VerifyHeaterState::Sample &tick = vh_.avg[vh_.avgPos];
  tick.heater = vh_.tickSum.heater / vh_.tickCount;
  tick.air = vh_.tickSum.air / vh_.tickCount;
  tick.setpoint = vh_.tickSum.setpoint / vh_.tickCount;
  tick.duty = vh_.tickSum.duty / vh_.tickCount;
  vh_.avgPos = (vh_.avgPos + 1) % VH_AVG_TICKS;
  if (vh_.avgCount < VH_AVG_TICKS) vh_.avgCount++;
  vh_.tickSum = VerifyHeaterState::Sample{};
  vh_.tickCount = 0;
  air_temp = heater_temp = heater_setpoint = duty01 = 0.0f;
  for (uint8_t i = 0; i < vh_.avgCount; i++) {
    air_temp += vh_.avg[i].air / vh_.avgCount;
    heater_temp += vh_.avg[i].heater / vh_.avgCount;
    heater_setpoint += vh_.avg[i].setpoint / vh_.avgCount;
    duty01 += vh_.avg[i].duty / vh_.avgCount;
  }

  // Вычисляем пороги ARM/DISARM с автоматическим гистерезисом
  const float vhArmPwmMin = menu.vh_arm_pwm_min_pct[idx] / 100.0f;
  const float vhDisarmPwmMax = fmaxf(0.0f, vhArmPwmMin - VH_DISARM_PWM_OFFSET);

  // Disarm условия
  if (vh_.armed) {
    if (duty01 < vhDisarmPwmMax) {
      DEBUG_W("VH[%u] DISARMED: duty too low (duty=%.2f<%.2f, SP=%.1f→%.1f, err=%.1f)", idx, duty01, vhDisarmPwmMax, vh_.snapshotTarget, heater_setpoint, vh_.err);
      vh_.armed = false;
      vh_.approaching = false;
      vh_.err = 0.0f;
      vh_.snapshotTarget = NAN;
      vh_.gapBase = NAN;
      vh_.gapBadS = 0;
    } else if (isfinite(vh_.snapshotTarget) && heater_setpoint <= vh_.snapshotTarget - VH_SNAPSHOT_FALL_C - VH_HYST_C) {
      // Уставка упала, но мощность высокая: нагрев продолжается. Внешний ПИД качает
      // уставку на шуме датчика воздуха, поэтому err не сбрасываем.
      DEBUG_W("VH[%u] NEW SNAPSHOT: SP %.1f→%.1f, T=%.1f, err=%.1f (kept)", idx, vh_.snapshotTarget, heater_setpoint, heater_temp, vh_.err);
      vh_.snapshotTarget = heater_setpoint;
      vh_.snapshotAtSetpoint = heater_setpoint;
      vh_.approaching = true;
      vh_.goalTemp = heater_temp + menu.vh_heating_gain[idx];
      vh_.goalDeadlineMs = nowMs + (uint32_t)menu.vh_check_gain_time_s[idx] * 1000UL;
    }
  }

  // Arm условие
  // const float vhArmPwmMin = menu.vh_arm_pwm_min_pct[idx] / 100.0f;
  if (!vh_.armed && duty01 >= vhArmPwmMin) {
    const float vhHeatingGain = menu.vh_heating_gain[idx];
    const uint32_t vhCheckGainTimeMs = (uint32_t)menu.vh_check_gain_time_s[idx] * 1000UL;
    DEBUG_W("VH[%u] ARMED: duty=%.2f, T=%.1f, SP=%.1f, goal=+%.1f°C in %ds", idx, duty01, heater_temp, heater_setpoint, vhHeatingGain, vhCheckGainTimeMs / 1000);
    vh_.armed = true;
    vh_.err = 0.0f;
    vh_.approaching = true;
    vh_.snapshotTarget = heater_setpoint;
    vh_.snapshotAtSetpoint = heater_setpoint;
    vh_.goalTemp = heater_temp + vhHeatingGain;
    vh_.goalDeadlineMs = nowMs + vhCheckGainTimeMs;
  }

  if (!vh_.armed || !isfinite(vh_.snapshotTarget)) return false;

  // Разрыв «нагреватель − воздух». Отпавший датчик показывает воздух: его показания
  // растут вместе с камерой и проходят проверку прироста, а разрыв остаётся около нуля.
  const float gap = heater_temp - air_temp;
  if (!isfinite(vh_.gapBase) || gap >= VH_GAP_MIN_C || gap >= vh_.gapBase + VH_GAP_MIN_C) {
    vh_.gapBase = gap;
    vh_.gapBadS = 0;
  } else if (++vh_.gapBadS >= VH_GAP_TIME_S) {
    DEBUG_W("VH[%u] GAP: heater %.1f, air %.1f, %us at high power", idx, heater_temp, air_temp, vh_.gapBadS);
    POST_ERROR(ERRSEV_CRITICAL, idx, ERRSRC_HEATER, ERRC_NO_RESPONSE, "Heater or its sensor fault", (int32_t)lroundf(heater_temp));
    return true;
  }
  // Нагреватель заметно горячее воздуха — он греет, даже если упёрся в свой предел
  if (gap >= VH_GAP_OK_C) vh_.err = 0.0f;

  // Новый снапшот при росте уставки (с гистерезисом)
  if (heater_setpoint >= vh_.snapshotTarget + VH_SNAPSHOT_RISE_C + VH_HYST_C / 2.0f) {
    const float vhHeatingGain = menu.vh_heating_gain[idx];
    const uint32_t vhCheckGainTimeMs = (uint32_t)menu.vh_check_gain_time_s[idx] * 1000UL;
    DEBUG_W("VH[%u] NEW SNAPSHOT: SP %.1f→%.1f (+%.1f°C), T=%.1f, err=%.1f (kept)", idx, vh_.snapshotTarget, heater_setpoint, heater_setpoint - vh_.snapshotTarget, heater_temp, vh_.err);
    vh_.snapshotTarget = heater_setpoint;
    vh_.snapshotAtSetpoint = heater_setpoint;
    vh_.approaching = true;
    vh_.goalTemp = heater_temp + vhHeatingGain;
    vh_.goalDeadlineMs = nowMs + vhCheckGainTimeMs;
  }

  const float lowerBand = vh_.snapshotTarget - VH_HYST_C;

  // Проверка достижения цели - ЗДЕСЬ сбрасываем err
  if (heater_temp >= lowerBand) {
    DEBUG_W("VH[%u] TARGET REACHED: T=%.1f ≥ lowerBand=%.1f, err %.1f→0", idx, heater_temp, lowerBand, vh_.err);
    vh_.approaching = false;
    vh_.err = 0.0f;
    return false;
  }

  // Интегратор ошибки
  const float vhMaxErr = menu.vh_max_err[idx];
  float deficit = lowerBand - heater_temp;
  if (deficit > 0.0f) {
    float prevErr = vh_.err;
    vh_.err += (deficit > 1.0f) ? 1.0f : deficit;

    // Логируем каждые 10 единиц ошибки или критические значения
    if ((int)vh_.err / 10 > (int)prevErr / 10 || vh_.err > vhMaxErr * 0.9f) {
      DEBUG_W("VH[%u] ERROR RISING: err %.1f→%.1f, deficit=%.1f, T=%.1f, target=%.1f", idx, prevErr, vh_.err, deficit, heater_temp, lowerBand);
    }

    if (vh_.err > vhMaxErr) {
      POST_ERROR(ERRSEV_CRITICAL, idx, ERRSRC_HEATER, ERRC_NO_RESPONSE, "Heater not heating", (int32_t)lroundf(heater_temp));
      // DEBUG_W("VH[%u] CRITICAL: err=%.1f > MAX=%.1f, T=%.1f stuck below %.1f",
      //         idx, vh_.err, vhMaxErr, heater_temp, lowerBand);
      return true;
    }
  }

  // Проверка прироста температуры (лестница)
  if (vh_.approaching) {
    const float vhHeatingGain = menu.vh_heating_gain[idx];
    const uint32_t vhCheckGainTimeMs = (uint32_t)menu.vh_check_gain_time_s[idx] * 1000UL;
    if (heater_temp >= vh_.goalTemp) {
      DEBUG_W("VH[%u] GAIN OK: T %.1f→%.1f (+%.1f°C), err %.1f→0, next goal +%.1f°C", idx, vh_.goalTemp - vhHeatingGain, heater_temp, heater_temp - (vh_.goalTemp - vhHeatingGain), vh_.err, vhHeatingGain);
      vh_.err = 0.0f;
      vh_.goalTemp = heater_temp + vhHeatingGain;
      vh_.goalDeadlineMs = nowMs + vhCheckGainTimeMs;
    } else if (nowMs >= vh_.goalDeadlineMs) {
      uint32_t overdue = (nowMs - vh_.goalDeadlineMs) / 1000;
      DEBUG_W("VH[%u] GAIN MISSED: T=%.1f < goal=%.1f after %ds (+%ds overdue)", idx, heater_temp, vh_.goalTemp, vhCheckGainTimeMs / 1000, overdue);
      vh_.approaching = false;
    }
  }
  return false;
}
