// AUTO-GENERATED. DO NOT EDIT.
#include <string.h>
#include "menu_bindings.h"
#include "menu_eeprom_io.h"

#ifdef __cplusplus
extern "C" {
#endif

// forward decl for optional on_change
void flap_set(void* ctx); // C++ linkage
// forward decl for optional on_change
void on_servo_preview(void* ctx); // C++ linkage
// forward decl for optional on_change
void pid_recalc_heater(void* ctx); // C++ linkage
// forward decl for optional on_change
void pid_recalc_gain_heater(void* ctx); // C++ linkage
// forward decl for optional on_change
void pid_recalc_chamber(void* ctx); // C++ linkage
// forward decl for optional on_change
void pid_recalc_gain_chamber(void* ctx); // C++ linkage
// forward decl for optional on_change
void ws_toggle(void* ctx); // C++ linkage
// forward decl for optional on_change
void on_language_changed(void* ctx); // C++ linkage
#ifdef __cplusplus
}
#endif

extern MenuState menu;
const MenuBinding g_bindings[] = {
  {MENU_HEAT_TEMP, "heat_temp", VT_U8, (void*)&menu.heat_temp, true, nullptr, false, SCOPE_PER_CONTROLLER, 2220, 1},
  {MENU_HEAT_TIME, "heat_time", VT_U16, (void*)&menu.heat_time, true, nullptr, false, SCOPE_PER_CONTROLLER, 2221, 2},
  {MENU_DRY_TEMP, "dry_temp", VT_F32, (void*)&menu.dry_temp, true, nullptr, false, SCOPE_PER_CONTROLLER, 2223, 4},
  {MENU_DRY_TIME, "dry_time", VT_U16, (void*)&menu.dry_time, true, nullptr, false, SCOPE_PER_CONTROLLER, 2227, 2},
  {MENU_LED_COUNT, "led_count", VT_U8, (void*)&menu.led_count, true, nullptr, false, SCOPE_GLOBAL, 2229, 0},
  {MENU_LED_BRIGHTNESS, "led_brightness", VT_U8, (void*)&menu.led_brightness, true, nullptr, false, SCOPE_GLOBAL, 2230, 0},
  {MENU_LED_INDICATION, "led_indication", VT_BOOL, (void*)&menu.led_indication, true, nullptr, false, SCOPE_GLOBAL, 2231, 0},
  {MENU_FLAP_OPEN, "flap_open", VT_BOOL, (void*)&menu.flap_open, false, flap_set, false, SCOPE_PER_CONTROLLER, 0, 0},
  {MENU_SERVO_CLOSED_ANGLE, "servo_closed_angle", VT_U8, (void*)&menu.servo_closed_angle, true, on_servo_preview, false, SCOPE_PER_CONTROLLER, 2232, 1},
  {MENU_SERVO_OPEN_ANGLE, "servo_open_angle", VT_U8, (void*)&menu.servo_open_angle, true, on_servo_preview, false, SCOPE_PER_CONTROLLER, 2233, 1},
  {MENU_AQ_SMART_MODE, "aq_smart_mode", VT_BOOL, (void*)&menu.aq_smart_mode, true, nullptr, false, SCOPE_GLOBAL, 2234, 0},
  {MENU_AQ_ON_THRESHOLD, "aq_on_threshold", VT_U16, (void*)&menu.aq_on_threshold, true, nullptr, false, SCOPE_GLOBAL, 2235, 0},
  {MENU_AQ_OFF_THRESHOLD, "aq_off_threshold", VT_U16, (void*)&menu.aq_off_threshold, true, nullptr, false, SCOPE_GLOBAL, 2237, 0},
  {MENU_AQ_MIN_FILTER_TIME, "aq_min_filter_time", VT_U8, (void*)&menu.aq_min_filter_time, true, nullptr, false, SCOPE_GLOBAL, 2239, 0},
  {MENU_BED_TRIG_ENABLED, "bed_trig_enabled", VT_BOOL, (void*)&menu.bed_trig_enabled, true, nullptr, false, SCOPE_GLOBAL, 2240, 0},
  {MENU_BED_TRIG_ON_TEMP, "bed_trig_on_temp", VT_U8, (void*)&menu.bed_trig_on_temp, true, nullptr, false, SCOPE_GLOBAL, 2241, 0},
  {MENU_BED_TRIG_OFF_TEMP, "bed_trig_off_temp", VT_U8, (void*)&menu.bed_trig_off_temp, true, nullptr, false, SCOPE_GLOBAL, 2242, 0},
  {MENU_PRINTER_WAIT, "printer_wait_min", VT_U8, (void*)&menu.printer_wait_min, true, nullptr, false, SCOPE_GLOBAL, 2243, 0},
  {MENU_MAT_HEAT_ENABLED, "mat_heat_enabled", VT_BOOL, (void*)&menu.mat_heat_enabled, true, nullptr, false, SCOPE_GLOBAL, 2244, 0},
  {MENU_MAT_PLA, "mat_pla", VT_U8, (void*)&menu.mat_pla, true, nullptr, false, SCOPE_GLOBAL, 2245, 0},
  {MENU_MAT_PETG, "mat_petg", VT_U8, (void*)&menu.mat_petg, true, nullptr, false, SCOPE_GLOBAL, 2246, 0},
  {MENU_MAT_PCTG, "mat_pctg", VT_U8, (void*)&menu.mat_pctg, true, nullptr, false, SCOPE_GLOBAL, 2247, 0},
  {MENU_MAT_PET, "mat_pet", VT_U8, (void*)&menu.mat_pet, true, nullptr, false, SCOPE_GLOBAL, 2248, 0},
  {MENU_MAT_CPE, "mat_cpe", VT_U8, (void*)&menu.mat_cpe, true, nullptr, false, SCOPE_GLOBAL, 2249, 0},
  {MENU_MAT_ABS, "mat_abs", VT_U8, (void*)&menu.mat_abs, true, nullptr, false, SCOPE_GLOBAL, 2250, 0},
  {MENU_MAT_ASA, "mat_asa", VT_U8, (void*)&menu.mat_asa, true, nullptr, false, SCOPE_GLOBAL, 2251, 0},
  {MENU_MAT_HIPS, "mat_hips", VT_U8, (void*)&menu.mat_hips, true, nullptr, false, SCOPE_GLOBAL, 2252, 0},
  {MENU_MAT_PC, "mat_pc", VT_U8, (void*)&menu.mat_pc, true, nullptr, false, SCOPE_GLOBAL, 2253, 0},
  {MENU_MAT_PA, "mat_pa", VT_U8, (void*)&menu.mat_pa, true, nullptr, false, SCOPE_GLOBAL, 2254, 0},
  {MENU_MAT_PA6, "mat_pa6", VT_U8, (void*)&menu.mat_pa6, true, nullptr, false, SCOPE_GLOBAL, 2255, 0},
  {MENU_MAT_PA11, "mat_pa11", VT_U8, (void*)&menu.mat_pa11, true, nullptr, false, SCOPE_GLOBAL, 2256, 0},
  {MENU_MAT_PA12, "mat_pa12", VT_U8, (void*)&menu.mat_pa12, true, nullptr, false, SCOPE_GLOBAL, 2257, 0},
  {MENU_MAT_PA66, "mat_pa66", VT_U8, (void*)&menu.mat_pa66, true, nullptr, false, SCOPE_GLOBAL, 2258, 0},
  {MENU_MAT_PPA, "mat_ppa", VT_U8, (void*)&menu.mat_ppa, true, nullptr, false, SCOPE_GLOBAL, 2259, 0},
  {MENU_MAT_PP, "mat_pp", VT_U8, (void*)&menu.mat_pp, true, nullptr, false, SCOPE_GLOBAL, 2260, 0},
  {MENU_MAT_PS, "mat_ps", VT_U8, (void*)&menu.mat_ps, true, nullptr, false, SCOPE_GLOBAL, 2261, 0},
  {MENU_MAT_PMMA, "mat_pmma", VT_U8, (void*)&menu.mat_pmma, true, nullptr, false, SCOPE_GLOBAL, 2262, 0},
  {MENU_MAT_POM, "mat_pom", VT_U8, (void*)&menu.mat_pom, true, nullptr, false, SCOPE_GLOBAL, 2263, 0},
  {MENU_MAT_PBT, "mat_pbt", VT_U8, (void*)&menu.mat_pbt, true, nullptr, false, SCOPE_GLOBAL, 2264, 0},
  {MENU_MAT_PVDF, "mat_pvdf", VT_U8, (void*)&menu.mat_pvdf, true, nullptr, false, SCOPE_GLOBAL, 2265, 0},
  {MENU_MAT_TPI, "mat_tpi", VT_U8, (void*)&menu.mat_tpi, true, nullptr, false, SCOPE_GLOBAL, 2266, 0},
  {MENU_MAT_PPE, "mat_ppe", VT_U8, (void*)&menu.mat_ppe, true, nullptr, false, SCOPE_GLOBAL, 2267, 0},
  {MENU_MAT_PPS, "mat_pps", VT_U8, (void*)&menu.mat_pps, true, nullptr, false, SCOPE_GLOBAL, 2268, 0},
  {MENU_MAT_PSU, "mat_psu", VT_U8, (void*)&menu.mat_psu, true, nullptr, false, SCOPE_GLOBAL, 2269, 0},
  {MENU_MAT_PPSU, "mat_ppsu", VT_U8, (void*)&menu.mat_ppsu, true, nullptr, false, SCOPE_GLOBAL, 2270, 0},
  {MENU_MAT_PES, "mat_pes", VT_U8, (void*)&menu.mat_pes, true, nullptr, false, SCOPE_GLOBAL, 2271, 0},
  {MENU_MAT_PEI, "mat_pei", VT_U8, (void*)&menu.mat_pei, true, nullptr, false, SCOPE_GLOBAL, 2272, 0},
  {MENU_MAT_PEKK, "mat_pekk", VT_U8, (void*)&menu.mat_pekk, true, nullptr, false, SCOPE_GLOBAL, 2273, 0},
  {MENU_MAT_PEEK, "mat_peek", VT_U8, (void*)&menu.mat_peek, true, nullptr, false, SCOPE_GLOBAL, 2274, 0},
  {MENU_MAT_TPU, "mat_tpu", VT_U8, (void*)&menu.mat_tpu, true, nullptr, false, SCOPE_GLOBAL, 2275, 0},
  {MENU_MAT_TPE, "mat_tpe", VT_U8, (void*)&menu.mat_tpe, true, nullptr, false, SCOPE_GLOBAL, 2276, 0},
  {MENU_MAT_TPC, "mat_tpc", VT_U8, (void*)&menu.mat_tpc, true, nullptr, false, SCOPE_GLOBAL, 2277, 0},
  {MENU_MAT_PEBA, "mat_peba", VT_U8, (void*)&menu.mat_peba, true, nullptr, false, SCOPE_GLOBAL, 2278, 0},
  {MENU_MAT_SBS, "mat_sbs", VT_U8, (void*)&menu.mat_sbs, true, nullptr, false, SCOPE_GLOBAL, 2279, 0},
  {MENU_MAT_OBC, "mat_obc", VT_U8, (void*)&menu.mat_obc, true, nullptr, false, SCOPE_GLOBAL, 2280, 0},
  {MENU_MAT_EVA, "mat_eva", VT_U8, (void*)&menu.mat_eva, true, nullptr, false, SCOPE_GLOBAL, 2281, 0},
  {MENU_MAT_PHA, "mat_pha", VT_U8, (void*)&menu.mat_pha, true, nullptr, false, SCOPE_GLOBAL, 2282, 0},
  {MENU_MAT_PCL, "mat_pcl", VT_U8, (void*)&menu.mat_pcl, true, nullptr, false, SCOPE_GLOBAL, 2283, 0},
  {MENU_MAT_PVB, "mat_pvb", VT_U8, (void*)&menu.mat_pvb, true, nullptr, false, SCOPE_GLOBAL, 2284, 0},
  {MENU_MAT_PVC, "mat_pvc", VT_U8, (void*)&menu.mat_pvc, true, nullptr, false, SCOPE_GLOBAL, 2285, 0},
  {MENU_MAT_PVA, "mat_pva", VT_U8, (void*)&menu.mat_pva, true, nullptr, false, SCOPE_GLOBAL, 2286, 0},
  {MENU_MAT_BVOH, "mat_bvoh", VT_U8, (void*)&menu.mat_bvoh, true, nullptr, false, SCOPE_GLOBAL, 2287, 0},
  {MENU_COOL_ENABLED, "cool_enabled", VT_BOOL, (void*)&menu.cool_enabled, true, nullptr, false, SCOPE_PER_CONTROLLER, 2288, 1},
  {MENU_COOL_TIME, "cool_time", VT_U16, (void*)&menu.cool_time, true, nullptr, false, SCOPE_PER_CONTROLLER, 2289, 2},
  {MENU_COOL_END_TEMP, "cool_end_temp", VT_U8, (void*)&menu.cool_end_temp, true, nullptr, false, SCOPE_PER_CONTROLLER, 2291, 1},
  {MENU_PID_KP_HEATER, "pid_kp_heater", VT_F32, (void*)&menu.pid_kp_heater, true, pid_recalc_heater, false, SCOPE_PER_CONTROLLER, 2292, 4},
  {MENU_PID_KI_HEATER, "pid_ki_heater", VT_F32, (void*)&menu.pid_ki_heater, true, pid_recalc_heater, false, SCOPE_PER_CONTROLLER, 2296, 4},
  {MENU_PID_KD_HEATER, "pid_kd_heater", VT_F32, (void*)&menu.pid_kd_heater, true, pid_recalc_heater, false, SCOPE_PER_CONTROLLER, 2300, 4},
  {MENU_PID_GAIN_HEATER, "pid_gain_heater", VT_F32, (void*)&menu.pid_gain_heater, true, pid_recalc_gain_heater, false, SCOPE_PER_CONTROLLER, 2304, 4},
  {MENU_PID_KP_CHAMBER, "pid_kp_chamber", VT_F32, (void*)&menu.pid_kp_chamber, true, pid_recalc_chamber, false, SCOPE_PER_CONTROLLER, 2308, 4},
  {MENU_PID_KI_CHAMBER, "pid_ki_chamber", VT_F32, (void*)&menu.pid_ki_chamber, true, pid_recalc_chamber, false, SCOPE_PER_CONTROLLER, 2312, 4},
  {MENU_PID_KD_CHAMBER, "pid_kd_chamber", VT_F32, (void*)&menu.pid_kd_chamber, true, pid_recalc_chamber, false, SCOPE_PER_CONTROLLER, 2316, 4},
  {MENU_PID_GAIN_CHAMBER, "pid_gain_chamber", VT_F32, (void*)&menu.pid_gain_chamber, true, pid_recalc_gain_chamber, false, SCOPE_PER_CONTROLLER, 2320, 4},
  {MENU_HEATER_MAX_TEMP, "heater_max_temp", VT_F32, (void*)&menu.heater_max_temp, true, nullptr, false, SCOPE_PER_CONTROLLER, 2324, 4},
  {MENU_AIR_MAX_TEMP, "air_max_temp", VT_F32, (void*)&menu.air_max_temp, true, nullptr, false, SCOPE_PER_CONTROLLER, 2328, 4},
  {MENU_DELTA, "delta_c", VT_U8, (void*)&menu.delta_c, true, nullptr, false, SCOPE_PER_CONTROLLER, 2332, 1},
  {MENU_HEATER_DELTA_IS_PERCENT, "heater_delta_is_percent", VT_BOOL, (void*)&menu.heater_delta_is_percent, true, nullptr, false, SCOPE_PER_CONTROLLER, 2333, 1},
  {MENU_VH_MAX_ERR, "vh_max_err", VT_F32, (void*)&menu.vh_max_err, true, nullptr, false, SCOPE_PER_CONTROLLER, 2334, 4},
  {MENU_VH_HEATING_GAIN, "vh_heating_gain", VT_F32, (void*)&menu.vh_heating_gain, true, nullptr, false, SCOPE_PER_CONTROLLER, 2338, 4},
  {MENU_VH_CHECK_GAIN_TIME, "vh_check_gain_time_s", VT_U16, (void*)&menu.vh_check_gain_time_s, true, nullptr, false, SCOPE_PER_CONTROLLER, 2342, 2},
  {MENU_VH_ARM_PWM_MIN, "vh_arm_pwm_min_pct", VT_U8, (void*)&menu.vh_arm_pwm_min_pct, true, nullptr, false, SCOPE_PER_CONTROLLER, 2344, 1},
  {MENU_FAN_TEMP_ON, "fan_temp_on_c", VT_F32, (void*)&menu.fan_temp_on_c, true, nullptr, false, SCOPE_PER_CONTROLLER, 2345, 4},
  {MENU_FAN_HYST, "fan_hyst_c", VT_F32, (void*)&menu.fan_hyst_c, true, nullptr, false, SCOPE_PER_CONTROLLER, 2349, 4},
  {MENU_IGNORE_EXTERNAL_CMD, "ign_ext_cmd", VT_BOOL, (void*)&menu.ign_ext_cmd, true, nullptr, false, SCOPE_GLOBAL, 2353, 0},
  {MENU_HEAT_SESSION_COUNT, "heat_session_count", VT_U16, (void*)&menu.heat_session_count, true, nullptr, false, SCOPE_GLOBAL, 2354, 0},
  {MENU_HEAT_HOURS, "heat_hours", VT_U16, (void*)&menu.heat_hours, true, nullptr, false, SCOPE_GLOBAL, 2356, 0},
  {MENU_WS_ENABLED, "ws_enabled", VT_BOOL, (void*)&menu.ws_enabled, true, ws_toggle, false, SCOPE_GLOBAL, 2358, 0},
  {MENU_LANGUAGE, "language", VT_U8, (void*)&menu.language, true, on_language_changed, true, SCOPE_GLOBAL, 2359, 0},
};
const uint16_t g_bindings_count = sizeof(g_bindings)/sizeof(g_bindings[0]);

// Global config change hook
ConfigChangeHookFn g_config_change_hook = nullptr;

void menu_set_config_change_hook(ConfigChangeHookFn hook) {
  g_config_change_hook = hook;
}

const MenuBinding* menu_find_bind(const char* bind) {
  if (!bind) return nullptr;
  for (uint16_t i=0;i<g_bindings_count;i++)
    if (strcmp(g_bindings[i].bind, bind) == 0) return &g_bindings[i];
  return nullptr;
}

static inline void store_value(const MenuBinding& b, float v, uint8_t idx) {
  switch (b.vtype) {
    case VT_F32:  if (b.scope==SCOPE_GLOBAL) *(float*)b.ptr    = v; else ((float*)b.ptr)[idx]    = v; break;
    case VT_U16:  if (b.scope==SCOPE_GLOBAL) *(uint16_t*)b.ptr = (uint16_t)v; else ((uint16_t*)b.ptr)[idx] = (uint16_t)v; break;
    case VT_U8:   if (b.scope==SCOPE_GLOBAL) *(uint8_t*)b.ptr  = (uint8_t)v;  else ((uint8_t*)b.ptr)[idx]  = (uint8_t)v;  break;
    case VT_I32:  if (b.scope==SCOPE_GLOBAL) *(int32_t*)b.ptr  = (int32_t)v;  else ((int32_t*)b.ptr)[idx]  = (int32_t)v;  break;
    case VT_BOOL: if (b.scope==SCOPE_GLOBAL) *(bool*)b.ptr     = (bool)(v!=0.0f); else ((bool*)b.ptr)[idx]     = (bool)(v!=0.0f); break;
    case VT_U32:  if (b.scope==SCOPE_GLOBAL) *(uint32_t*)b.ptr = (uint32_t)v; else ((uint32_t*)b.ptr)[idx] = (uint32_t)v; break;
  }
}

static inline void read_value(const MenuBinding& b, void* out_value, uint8_t idx) {
  switch (b.vtype) {
    case VT_F32:  *(float*)out_value    = (b.scope==SCOPE_GLOBAL)? *(float*)b.ptr    : ((float*)b.ptr)[idx]; break;
    case VT_U16:  *(uint16_t*)out_value = (b.scope==SCOPE_GLOBAL)? *(uint16_t*)b.ptr : ((uint16_t*)b.ptr)[idx]; break;
    case VT_U8:   *(uint8_t*)out_value  = (b.scope==SCOPE_GLOBAL)? *(uint8_t*)b.ptr  : ((uint8_t*)b.ptr)[idx]; break;
    case VT_I32:  *(int32_t*)out_value  = (b.scope==SCOPE_GLOBAL)? *(int32_t*)b.ptr  : ((int32_t*)b.ptr)[idx]; break;
    case VT_BOOL: *(bool*)out_value     = (b.scope==SCOPE_GLOBAL)? *(bool*)b.ptr     : ((bool*)b.ptr)[idx]; break;
    case VT_U32:  *(uint32_t*)out_value = (b.scope==SCOPE_GLOBAL)? *(uint32_t*)b.ptr : ((uint32_t*)b.ptr)[idx]; break;
  }
}

static inline uint16_t calc_eeprom_offset(const MenuBinding& b, uint8_t idx){
  if (!b.persist) return 0;
  if (b.scope == SCOPE_GLOBAL) return b.ee_base;
  return (uint16_t)(b.ee_base + (uint16_t)idx * b.ee_stride);
}

bool menu_read_by_bind(const char* bind, void* out_value) {
  const MenuBinding* b = menu_find_bind(bind);
  if (!b || !out_value) return false;
  uint8_t idx = 0;
  if (b->scope == SCOPE_PER_CONTROLLER) idx = menu_get_active_controller();
  read_value(*b, out_value, idx);
  return true;
}

bool menu_apply_by_bind(const char* bind, float v) {
  const MenuBinding* b = menu_find_bind(bind);
  if (!b) return false;
  uint8_t idx = 0;
  if (b->scope == SCOPE_PER_CONTROLLER) idx = menu_get_active_controller();
  store_value(*b, v, idx);
  if (b->persist) {
    uint16_t ee = calc_eeprom_offset(*b, idx);
    switch (b->vtype) {
      case VT_F32:  ee_store_field<float>(   ee, (b->scope==SCOPE_GLOBAL)? *(float*)b->ptr    : ((float*)b->ptr)[idx]); break;
      case VT_U16:  ee_store_field<uint16_t>(ee, (b->scope==SCOPE_GLOBAL)? *(uint16_t*)b->ptr : ((uint16_t*)b->ptr)[idx]); break;
      case VT_U8:   ee_store_field<uint8_t>( ee, (b->scope==SCOPE_GLOBAL)? *(uint8_t*)b->ptr  : ((uint8_t*)b->ptr)[idx]); break;
      case VT_I32:  ee_store_field<int32_t>( ee, (b->scope==SCOPE_GLOBAL)? *(int32_t*)b->ptr  : ((int32_t*)b->ptr)[idx]); break;
      case VT_BOOL: ee_store_field<bool>(    ee, (b->scope==SCOPE_GLOBAL)? *(bool*)b->ptr     : ((bool*)b->ptr)[idx]); break;
      case VT_U32:  ee_store_field<uint32_t>(ee, (b->scope==SCOPE_GLOBAL)? *(uint32_t*)b->ptr : ((uint32_t*)b->ptr)[idx]); break;
    }
  }
  if (b->on_change) b->on_change((void*)b->ptr);
  if (g_config_change_hook) g_config_change_hook(b->id, idx, b->bind);
  return true;
}
