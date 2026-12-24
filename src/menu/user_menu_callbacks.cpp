#include "../version.h"
#include "claiming/claiming.h"
#include "configuration.h"
#include "controller/control.h"
#include "hardware/hardware.h"
#include "leds/leds.h"
#include "menu_eeprom.h"
#include "menu_eeprom_io.h"
#include "menu_state.h"
#include "uart/uart_manager.h"
#include <Arduino.h>

#define KASYAK_FINDER 1
#define LOG_LEVEL LOG_LEVEL_TRACE
#define LOG_TAG "MENU_CB"
#include "debug_log.h"

extern MenuState menu;
extern DryerController *controllers[NUM_UNITS];

extern "C" uint8_t menu_get_active_controller(void);
extern "C" {

#if 0 // CLAIM ОТКЛЮЧЁН
void start_claim(void) {
  const uint32_t now = millis();
  claim_begin(now);

  if (!hasLink() || !uartLinkReady()) {
    DEBUG_W("[CLAIM] Link not ready, showing error");
    idryer::UartClaimStatusPayload err{};
    err.status = idryer::UartClaimStatus::Error;
    claim_on_status(err, now);
    return;
  }

  if (!sendUartClaimStart()) {
    DEBUG_W("[CLAIM] Failed to send ClaimStart");
    idryer::UartClaimStatusPayload err{};
    err.status = idryer::UartClaimStatus::Error;
    claim_on_status(err, now);
  }
}
#endif // CLAIM ОТКЛЮЧЁН

// На плате один контроллер.
uint8_t menu_get_active_controller(void) { return 0; }

void start_heating(void) {
  if (!controllers[0]->startHeating()) DEBUG_W("[MENU] start_heating rejected: fault");
}

void start_drying(void) {
  if (!controllers[0]->startDrying()) DEBUG_W("[MENU] start_drying rejected: fault");
}

void finish_heating_smooth(void) {
  if (!controllers[0]->finishHeatingSmooth()) DEBUG_W("[MENU] finish_heating_smooth ignored: not heating");
}

void stop_all(void) { controllers[0]->stop(); }

// Положение применяет DryerController::tick() из menu.flap_open.
// В умном режиме заслонкой управляет датчик воздуха: вернуть фактическое.
void flap_set(void * /*ptr*/) {
  if (menu.aq_smart_mode) menu.flap_open[0] = controllers[0]->flapIsOpen();
}

void pid_autotune_heater(void * /*arg*/) {
  const uint8_t u = menu_get_active_controller();
  if (u >= NUM_UNITS || !controllers[u]) return;

  DEBUG_E("pid_autotune_heater u=%d", u);
  float t = (float)menu.heater_max_temp[u] * 0.8f;
  if (t <= 0) t = 100; // запасной дефолт

  controllers[u]->startPidAutoTune((uint16_t)lroundf(t),
                                   /*cycles*/ 10, AutoTuneTarget::HeaterTemp,
                                   /*band*/ 2.0f,
                                   /*power*/ 1.0f);
}

void pid_autotune_chamber(void * /*arg*/) {
  const uint8_t u = menu_get_active_controller();
  if (u >= NUM_UNITS || !controllers[u]) return;

  DEBUG_E("pid_autotune_chamber u=%d", u);

  float t = (float)menu.air_max_temp[u] * 0.9f;
  if (t <= 0) t = 60;

  controllers[u]->startPidAutoTune((uint16_t)lroundf(t),
                                   /*cycles*/ 10, AutoTuneTarget::AirTemp,
                                   /*band*/ 2.0f,
                                   /*power*/ 1.0f);
}

extern "C" void on_servo_preview(void *ptr) {
  const uint8_t i = menu_get_active_controller();

  // DEBUG_E("on_servo_preview controllers = %d", i);
  if (i >= NUM_UNITS || !controllers[i]) return;
  // угол берём из массива для активного контроллера
  if (ptr == (void *)&menu.servo_closed_angle[i]) {
    controllers[i]->previewServoAngle(menu.servo_closed_angle[i]);
    controllers[i]->setServoLimits(menu.servo_closed_angle[i], menu.servo_open_angle[i]);
    DEBUG_W("on_servo_preview controller = %d   servo_closed = %d", i, menu.servo_closed_angle[i]);
  } else if (ptr == (void *)&menu.servo_open_angle[i]) {
    controllers[i]->previewServoAngle(menu.servo_open_angle[i]);
    controllers[i]->setServoLimits(menu.servo_closed_angle[i], menu.servo_open_angle[i]);
    DEBUG_W("on_servo_preview controller = %d    servo_open = %d", i, menu.servo_open_angle[i]);
  }
}

static inline void apply_heater_pid(uint8_t u) {
  if (u >= NUM_UNITS) return;
  controllers[u]->setHeaterPid(u, PID_ACT_HEATER, menu.pid_kp_heater[u], menu.pid_ki_heater[u], menu.pid_kd_heater[u],
                               /*minOut*/ 0.0f,
                               /*maxOut*/ 100.0f,
                               /*sample*/ PID_UPDATE_INTERVAL_S,
                               /*gain_multiplier*/ menu.pid_gain_heater[u]);
  DEBUG_I("[PID][HEATER][U%u] Kp=%.3f Ki=%.3f Kd=%.3f", u, menu.pid_kp_heater[u], menu.pid_ki_heater[u], menu.pid_kd_heater[u]);
}

static inline void apply_chamber_pid(uint8_t u) {
  if (u >= NUM_UNITS) return;
  controllers[u]->setAirPid(u, PID_ACT_AIR, menu.pid_kp_chamber[u], menu.pid_ki_chamber[u], menu.pid_kd_chamber[u],
                            /*minOut*/ 0.0f,
                            /*maxOut*/ menu.heater_max_temp[u],
                            /*sample*/ PID_UPDATE_INTERVAL_S,
                            /*gain_multiplier*/ menu.pid_gain_chamber[u]);
  DEBUG_I("[PID][AIR][U%u] Kp=%.3f Ki=%.3f Kd=%.3f", u, menu.pid_kp_chamber[u], menu.pid_ki_chamber[u], menu.pid_kd_chamber[u]);
}

void pid_recalc_heater(void *arg) {
  DEBUG_I("pid_recalc_heater arg=%p", arg);
  if (arg) {
    uint8_t u = (uint8_t)(uintptr_t)arg;
    apply_heater_pid(u);
  } else {
    for (uint8_t u = 0; u < NUM_UNITS; ++u)
      apply_heater_pid(u);
  }
}

void pid_recalc_chamber(void *arg) {
  DEBUG_I("pid_recalc_chamber arg=%p", arg);
  if (arg) {
    uint8_t u = (uint8_t)(uintptr_t)arg;
    apply_chamber_pid(u);
  } else {
    for (uint8_t u = 0; u < NUM_UNITS; ++u)
      apply_chamber_pid(u);
  }
}

void pid_recalc_gain_heater(void *arg) {
  DEBUG_I("pid_recalc_gain_heater arg=%p", arg);
  if (arg) {
    uint8_t u = (uint8_t)(uintptr_t)arg;
    if (u < NUM_UNITS && controllers[u]) controllers[u]->updateHeaterGain(menu.pid_gain_heater[u]);
  } else {
    for (uint8_t u = 0; u < NUM_UNITS; ++u)
      if (controllers[u]) controllers[u]->updateHeaterGain(menu.pid_gain_heater[u]);
  }
}

void pid_recalc_gain_chamber(void *arg) {
  DEBUG_I("pid_recalc_gain_chamber arg=%p", arg);
  if (arg) {
    uint8_t u = (uint8_t)(uintptr_t)arg;
    if (u < NUM_UNITS && controllers[u]) controllers[u]->updateAirGain(menu.pid_gain_chamber[u]);
  } else {
    for (uint8_t u = 0; u < NUM_UNITS; ++u)
      if (controllers[u]) controllers[u]->updateAirGain(menu.pid_gain_chamber[u]);
  }
}

// =============================================================================
// WEBSOCKET LOCAL ACCESS
// =============================================================================

void ws_toggle(void * /*ptr*/) {
  bool en = menu.ws_enabled;
  if (en && (!hasLink() || !uartLinkReady())) {
    DEBUG_W("[WS] Link not ready, reverting toggle");
    menu.ws_enabled = false;
    return;
  }

  sendWsEnable(en);
  DEBUG_I("[WS] toggle -> %s", en ? "ON" : "OFF");
}

} // extern "C
