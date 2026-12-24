// AUTO-GENERATED. DO NOT EDIT.
// Weak stubs for menu callbacks so linking always succeeds.
#include <Arduino.h>
#ifdef __cplusplus
extern "C" {
#endif
void flap_set(void*) __attribute__((weak));
void flap_set(void*) { /* stub */ }
void on_language_changed(void*) __attribute__((weak));
void on_language_changed(void*) { /* stub */ }
void on_servo_preview(void*) __attribute__((weak));
void on_servo_preview(void*) { /* stub */ }
void pid_recalc_chamber(void*) __attribute__((weak));
void pid_recalc_chamber(void*) { /* stub */ }
void pid_recalc_gain_chamber(void*) __attribute__((weak));
void pid_recalc_gain_chamber(void*) { /* stub */ }
void pid_recalc_gain_heater(void*) __attribute__((weak));
void pid_recalc_gain_heater(void*) { /* stub */ }
void pid_recalc_heater(void*) __attribute__((weak));
void pid_recalc_heater(void*) { /* stub */ }
void ws_toggle(void*) __attribute__((weak));
void ws_toggle(void*) { /* stub */ }
void finish_heating_smooth(void) __attribute__((weak));
void finish_heating_smooth(void) { /* stub */ }
void pid_autotune_chamber(void) __attribute__((weak));
void pid_autotune_chamber(void) { /* stub */ }
void pid_autotune_heater(void) __attribute__((weak));
void pid_autotune_heater(void) { /* stub */ }
void start_drying(void) __attribute__((weak));
void start_drying(void) { /* stub */ }
void start_heating(void) __attribute__((weak));
void start_heating(void) { /* stub */ }
void stop_all(void) __attribute__((weak));
void stop_all(void) { /* stub */ }
uint8_t menu_get_active_controller(void) __attribute__((weak));
uint8_t menu_get_active_controller(void) { return 0; }
#ifdef __cplusplus
} // extern "C"
#endif