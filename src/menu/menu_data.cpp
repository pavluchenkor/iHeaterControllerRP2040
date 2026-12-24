// Auto-generated. Do not edit.
#include <stddef.h>
#include "menu_ids.h"
#include "menu_types.h"
#include "menu_state.h"

#ifdef __cplusplus
extern "C" {
#endif
void flap_set(void*);
void on_servo_preview(void*);
void pid_recalc_heater(void*);
void pid_recalc_gain_heater(void*);
void pid_recalc_chamber(void*);
void pid_recalc_gain_chamber(void*);
void ws_toggle(void*);
void on_language_changed(void*);
void stop_all(void);
void start_heating(void);
void finish_heating_smooth(void);
void start_drying(void);
void pid_autotune_heater(void);
void pid_autotune_chamber(void);
#ifdef __cplusplus
}
#endif

extern MenuState menu;

const MenuItem g_menu[MENU__COUNT] = {
  [0] = {
    MENU_ROOT, { "МЕНЮ", "MENU" }, { nullptr, nullptr },
    MN_SUBMENU, -1, 1, 5,
    { { NULL }, { VT_F32, NULL, 0, 0, 0, NULL, false } },
    -1, 0
  },
  [1] = {
    MENU_STOP, { "СТОП", "STOP" }, { nullptr, nullptr },
    MN_ACTION, 0, -1, 0,
    { { stop_all }, { VT_F32, NULL, 0, 0, 0, NULL, false } },
    -1, 0
  },
  [2] = {
    MENU_CHAMBER_HEAT, { "ПОДОГРЕВ КАМЕРЫ", "CHAMBER HEAT" }, { nullptr, nullptr },
    MN_SUBMENU, 0, 3, 4,
    { { NULL }, { VT_F32, NULL, 0, 0, 0, NULL, false } },
    -1, 0
  },
  [3] = {
    MENU_HEAT_TEMP, { "ТЕМПЕРАТУРА", "TEMPERATURE" }, { "°C", "°C" },
    MN_VALUE, 2, -1, 0,
    { { NULL }, { VT_U8, (void*)&menu.heat_temp, 35, 80, 1, nullptr, false } },
    -1, 0
  },
  [4] = {
    MENU_HEAT_TIME, { "ВРЕМЯ", "TIME" }, { "мин", "min" },
    MN_VALUE, 2, -1, 0,
    { { NULL }, { VT_U16, (void*)&menu.heat_time, 0, 1440, 1, nullptr, false } },
    -1, 0
  },
  [5] = {
    MENU_HEAT_START, { "СТАРТ", "START" }, { nullptr, nullptr },
    MN_ACTION, 2, -1, 0,
    { { start_heating }, { VT_F32, NULL, 0, 0, 0, NULL, false } },
    -1, 0
  },
  [6] = {
    MENU_HEAT_FINISH_SMOOTH, { "КОНТРОЛИРУЕМОЕ ОХЛАЖДЕНИЕ", "CONTROLLED COOLING" }, { nullptr, nullptr },
    MN_ACTION, 2, -1, 0,
    { { finish_heating_smooth }, { VT_F32, NULL, 0, 0, 0, NULL, false } },
    -1, 0
  },
  [7] = {
    MENU_DRYING, { "СУШКА В КАМЕРЕ", "CHAMBER DRYING" }, { nullptr, nullptr },
    MN_SUBMENU, 0, 8, 3,
    { { NULL }, { VT_F32, NULL, 0, 0, 0, NULL, false } },
    -1, 0
  },
  [8] = {
    MENU_DRY_TEMP, { "ТЕМПЕРАТУРА", "TEMPERATURE" }, { "°C", "°C" },
    MN_VALUE, 7, -1, 0,
    { { NULL }, { VT_F32, (void*)&menu.dry_temp, 35, 80, 1, nullptr, false } },
    -1, 0
  },
  [9] = {
    MENU_DRY_TIME, { "ВРЕМЯ", "TIME" }, { "мин", "min" },
    MN_VALUE, 7, -1, 0,
    { { NULL }, { VT_U16, (void*)&menu.dry_time, 1, 1440, 1, nullptr, false } },
    -1, 0
  },
  [10] = {
    MENU_DRY_START, { "СТАРТ", "START" }, { nullptr, nullptr },
    MN_ACTION, 7, -1, 0,
    { { start_drying }, { VT_F32, NULL, 0, 0, 0, NULL, false } },
    -1, 0
  },
  [11] = {
    MENU_SETTINGS, { "НАСТРОЙКИ", "SETTINGS" }, { nullptr, nullptr },
    MN_SUBMENU, 0, 12, 10,
    { { NULL }, { VT_F32, NULL, 0, 0, 0, NULL, false } },
    -1, 0
  },
  [12] = {
    MENU_LED, { "LED-ЛЕНТА", "LED STRIP" }, { nullptr, nullptr },
    MN_SUBMENU, 11, 13, 3,
    { { NULL }, { VT_F32, NULL, 0, 0, 0, NULL, false } },
    -1, 0
  },
  [13] = {
    MENU_LED_COUNT, { "КОЛ-ВО СВЕТОДИОДОВ", "LED COUNT" }, { nullptr, nullptr },
    MN_VALUE, 12, -1, 0,
    { { NULL }, { VT_U8, (void*)&menu.led_count, 1, 60, 1, nullptr, false } },
    2229, 1
  },
  [14] = {
    MENU_LED_BRIGHTNESS, { "ЯРКОСТЬ", "BRIGHTNESS" }, { "%", "%" },
    MN_VALUE, 12, -1, 0,
    { { NULL }, { VT_U8, (void*)&menu.led_brightness, 10, 100, 1, nullptr, false } },
    2230, 1
  },
  [15] = {
    MENU_LED_INDICATION, { "ИНДИКАЦИЯ", "INDICATION" }, { nullptr, nullptr },
    MN_TOGGLE, 12, -1, 0,
    { { NULL }, { VT_BOOL, (void*)&menu.led_indication, 0, 0, 1, nullptr, false } },
    2231, 1
  },
  [16] = {
    MENU_FLAP, { "ЗАСЛОНКА", "FLAP" }, { nullptr, nullptr },
    MN_SUBMENU, 11, 17, 3,
    { { NULL }, { VT_F32, NULL, 0, 0, 0, NULL, false } },
    -1, 0
  },
  [17] = {
    MENU_FLAP_OPEN, { "ОТКРЫТА", "OPEN" }, { nullptr, nullptr },
    MN_TOGGLE, 16, -1, 0,
    { { NULL }, { VT_BOOL, (void*)&menu.flap_open, 0, 0, 1, flap_set, false } },
    -1, 0
  },
  [18] = {
    MENU_SERVO_CLOSED_ANGLE, { "ЗАКРЫТО УГОЛ", "CLOSED ANGLE" }, { "°", "°" },
    MN_VALUE, 16, -1, 0,
    { { NULL }, { VT_U8, (void*)&menu.servo_closed_angle, 0, 180, 1, on_servo_preview, false } },
    -1, 0
  },
  [19] = {
    MENU_SERVO_OPEN_ANGLE, { "ОТКРЫТО УГОЛ", "OPEN ANGLE" }, { "°", "°" },
    MN_VALUE, 16, -1, 0,
    { { NULL }, { VT_U8, (void*)&menu.servo_open_angle, 0, 180, 1, on_servo_preview, false } },
    -1, 0
  },
  [20] = {
    MENU_AIR_QUALITY, { "ВОЗДУХ", "AIR QUALITY" }, { nullptr, nullptr },
    MN_SUBMENU, 11, 21, 4,
    { { NULL }, { VT_F32, NULL, 0, 0, 0, NULL, false } },
    -1, 0
  },
  [21] = {
    MENU_AQ_SMART_MODE, { "УМНЫЙ РЕЖИМ", "SMART MODE" }, { nullptr, nullptr },
    MN_TOGGLE, 20, -1, 0,
    { { NULL }, { VT_BOOL, (void*)&menu.aq_smart_mode, 0, 0, 1, nullptr, false } },
    2234, 1
  },
  [22] = {
    MENU_AQ_ON_THRESHOLD, { "ПОРОГ ВКЛ", "THRESHOLD ON" }, { nullptr, nullptr },
    MN_VALUE, 20, -1, 0,
    { { NULL }, { VT_U16, (void*)&menu.aq_on_threshold, 0, 500, 1, nullptr, false } },
    2235, 2
  },
  [23] = {
    MENU_AQ_OFF_THRESHOLD, { "ПОРОГ ВЫКЛ", "THRESHOLD OFF" }, { nullptr, nullptr },
    MN_VALUE, 20, -1, 0,
    { { NULL }, { VT_U16, (void*)&menu.aq_off_threshold, 0, 500, 1, nullptr, false } },
    2237, 2
  },
  [24] = {
    MENU_AQ_MIN_FILTER_TIME, { "МИН. ФИЛЬТРАЦИЯ", "MIN FILTER TIME" }, { "мин", "min" },
    MN_VALUE, 20, -1, 0,
    { { NULL }, { VT_U8, (void*)&menu.aq_min_filter_time, 0, 60, 1, nullptr, false } },
    2239, 1
  },
  [25] = {
    MENU_BED_TRIGGER, { "ТРИГГЕР ПО СТОЛУ", "BED TRIGGER" }, { nullptr, nullptr },
    MN_SUBMENU, 11, 26, 3,
    { { NULL }, { VT_F32, NULL, 0, 0, 0, NULL, false } },
    -1, 0
  },
  [26] = {
    MENU_BED_TRIG_ENABLED, { "ВКЛ/ВЫКЛ", "ON/OFF" }, { nullptr, nullptr },
    MN_TOGGLE, 25, -1, 0,
    { { NULL }, { VT_BOOL, (void*)&menu.bed_trig_enabled, 0, 0, 1, nullptr, false } },
    2240, 1
  },
  [27] = {
    MENU_BED_TRIG_ON_TEMP, { "T СТОЛА ВКЛ", "BED TEMP ON" }, { "°C", "°C" },
    MN_VALUE, 25, -1, 0,
    { { NULL }, { VT_U8, (void*)&menu.bed_trig_on_temp, 35, 120, 1, nullptr, false } },
    2241, 1
  },
  [28] = {
    MENU_BED_TRIG_OFF_TEMP, { "T СТОЛА ВЫКЛ", "BED TEMP OFF" }, { "°C", "°C" },
    MN_VALUE, 25, -1, 0,
    { { NULL }, { VT_U8, (void*)&menu.bed_trig_off_temp, 35, 120, 1, nullptr, false } },
    2242, 1
  },
  [29] = {
    MENU_PRINTER, { "ПРИНТЕР", "PRINTER" }, { nullptr, nullptr },
    MN_SUBMENU, 11, 30, 3,
    { { NULL }, { VT_F32, NULL, 0, 0, 0, NULL, false } },
    -1, 0
  },
  [30] = {
    MENU_PRINTER_WAIT, { "ОЖИДАНИЕ СВЯЗИ", "LINK LOSS WAIT" }, { "мин", "min" },
    MN_VALUE, 29, -1, 0,
    { { NULL }, { VT_U8, (void*)&menu.printer_wait_min, 1, 5, 1, nullptr, false } },
    2243, 1
  },
  [31] = {
    MENU_MAT_HEAT_ENABLED, { "ГРЕТЬ ПО ПЛАСТИКУ", "HEAT BY MATERIAL" }, { nullptr, nullptr },
    MN_TOGGLE, 29, -1, 0,
    { { NULL }, { VT_BOOL, (void*)&menu.mat_heat_enabled, 0, 0, 1, nullptr, false } },
    2244, 1
  },
  [32] = {
    MENU_MATERIALS, { "ПЛАСТИКИ", "MATERIALS" }, { nullptr, nullptr },
    MN_SUBMENU, 29, 33, 43,
    { { NULL }, { VT_F32, NULL, 0, 0, 0, NULL, false } },
    -1, 0
  },
  [33] = {
    MENU_MAT_PLA, { "PLA", "PLA" }, { "°C", "°C" },
    MN_VALUE, 32, -1, 0,
    { { NULL }, { VT_U8, (void*)&menu.mat_pla, 0, 80, 1, nullptr, false } },
    2245, 1
  },
  [34] = {
    MENU_MAT_PETG, { "PETG", "PETG" }, { "°C", "°C" },
    MN_VALUE, 32, -1, 0,
    { { NULL }, { VT_U8, (void*)&menu.mat_petg, 0, 80, 1, nullptr, false } },
    2246, 1
  },
  [35] = {
    MENU_MAT_PCTG, { "PCTG", "PCTG" }, { "°C", "°C" },
    MN_VALUE, 32, -1, 0,
    { { NULL }, { VT_U8, (void*)&menu.mat_pctg, 0, 80, 1, nullptr, false } },
    2247, 1
  },
  [36] = {
    MENU_MAT_PET, { "PET", "PET" }, { "°C", "°C" },
    MN_VALUE, 32, -1, 0,
    { { NULL }, { VT_U8, (void*)&menu.mat_pet, 0, 80, 1, nullptr, false } },
    2248, 1
  },
  [37] = {
    MENU_MAT_CPE, { "CPE", "CPE" }, { "°C", "°C" },
    MN_VALUE, 32, -1, 0,
    { { NULL }, { VT_U8, (void*)&menu.mat_cpe, 0, 80, 1, nullptr, false } },
    2249, 1
  },
  [38] = {
    MENU_MAT_ABS, { "ABS", "ABS" }, { "°C", "°C" },
    MN_VALUE, 32, -1, 0,
    { { NULL }, { VT_U8, (void*)&menu.mat_abs, 0, 80, 1, nullptr, false } },
    2250, 1
  },
  [39] = {
    MENU_MAT_ASA, { "ASA", "ASA" }, { "°C", "°C" },
    MN_VALUE, 32, -1, 0,
    { { NULL }, { VT_U8, (void*)&menu.mat_asa, 0, 80, 1, nullptr, false } },
    2251, 1
  },
  [40] = {
    MENU_MAT_HIPS, { "HIPS", "HIPS" }, { "°C", "°C" },
    MN_VALUE, 32, -1, 0,
    { { NULL }, { VT_U8, (void*)&menu.mat_hips, 0, 80, 1, nullptr, false } },
    2252, 1
  },
  [41] = {
    MENU_MAT_PC, { "PC", "PC" }, { "°C", "°C" },
    MN_VALUE, 32, -1, 0,
    { { NULL }, { VT_U8, (void*)&menu.mat_pc, 0, 80, 1, nullptr, false } },
    2253, 1
  },
  [42] = {
    MENU_MAT_PA, { "PA / NYLON", "PA / NYLON" }, { "°C", "°C" },
    MN_VALUE, 32, -1, 0,
    { { NULL }, { VT_U8, (void*)&menu.mat_pa, 0, 80, 1, nullptr, false } },
    2254, 1
  },
  [43] = {
    MENU_MAT_PA6, { "PA6", "PA6" }, { "°C", "°C" },
    MN_VALUE, 32, -1, 0,
    { { NULL }, { VT_U8, (void*)&menu.mat_pa6, 0, 80, 1, nullptr, false } },
    2255, 1
  },
  [44] = {
    MENU_MAT_PA11, { "PA11", "PA11" }, { "°C", "°C" },
    MN_VALUE, 32, -1, 0,
    { { NULL }, { VT_U8, (void*)&menu.mat_pa11, 0, 80, 1, nullptr, false } },
    2256, 1
  },
  [45] = {
    MENU_MAT_PA12, { "PA12", "PA12" }, { "°C", "°C" },
    MN_VALUE, 32, -1, 0,
    { { NULL }, { VT_U8, (void*)&menu.mat_pa12, 0, 80, 1, nullptr, false } },
    2257, 1
  },
  [46] = {
    MENU_MAT_PA66, { "PA66", "PA66" }, { "°C", "°C" },
    MN_VALUE, 32, -1, 0,
    { { NULL }, { VT_U8, (void*)&menu.mat_pa66, 0, 80, 1, nullptr, false } },
    2258, 1
  },
  [47] = {
    MENU_MAT_PPA, { "PPA", "PPA" }, { "°C", "°C" },
    MN_VALUE, 32, -1, 0,
    { { NULL }, { VT_U8, (void*)&menu.mat_ppa, 0, 80, 1, nullptr, false } },
    2259, 1
  },
  [48] = {
    MENU_MAT_PP, { "PP", "PP" }, { "°C", "°C" },
    MN_VALUE, 32, -1, 0,
    { { NULL }, { VT_U8, (void*)&menu.mat_pp, 0, 80, 1, nullptr, false } },
    2260, 1
  },
  [49] = {
    MENU_MAT_PS, { "PS", "PS" }, { "°C", "°C" },
    MN_VALUE, 32, -1, 0,
    { { NULL }, { VT_U8, (void*)&menu.mat_ps, 0, 80, 1, nullptr, false } },
    2261, 1
  },
  [50] = {
    MENU_MAT_PMMA, { "PMMA", "PMMA" }, { "°C", "°C" },
    MN_VALUE, 32, -1, 0,
    { { NULL }, { VT_U8, (void*)&menu.mat_pmma, 0, 80, 1, nullptr, false } },
    2262, 1
  },
  [51] = {
    MENU_MAT_POM, { "POM", "POM" }, { "°C", "°C" },
    MN_VALUE, 32, -1, 0,
    { { NULL }, { VT_U8, (void*)&menu.mat_pom, 0, 80, 1, nullptr, false } },
    2263, 1
  },
  [52] = {
    MENU_MAT_PBT, { "PBT", "PBT" }, { "°C", "°C" },
    MN_VALUE, 32, -1, 0,
    { { NULL }, { VT_U8, (void*)&menu.mat_pbt, 0, 80, 1, nullptr, false } },
    2264, 1
  },
  [53] = {
    MENU_MAT_PVDF, { "PVDF", "PVDF" }, { "°C", "°C" },
    MN_VALUE, 32, -1, 0,
    { { NULL }, { VT_U8, (void*)&menu.mat_pvdf, 0, 80, 1, nullptr, false } },
    2265, 1
  },
  [54] = {
    MENU_MAT_TPI, { "TPI", "TPI" }, { "°C", "°C" },
    MN_VALUE, 32, -1, 0,
    { { NULL }, { VT_U8, (void*)&menu.mat_tpi, 0, 80, 1, nullptr, false } },
    2266, 1
  },
  [55] = {
    MENU_MAT_PPE, { "PPE", "PPE" }, { "°C", "°C" },
    MN_VALUE, 32, -1, 0,
    { { NULL }, { VT_U8, (void*)&menu.mat_ppe, 0, 80, 1, nullptr, false } },
    2267, 1
  },
  [56] = {
    MENU_MAT_PPS, { "PPS", "PPS" }, { "°C", "°C" },
    MN_VALUE, 32, -1, 0,
    { { NULL }, { VT_U8, (void*)&menu.mat_pps, 0, 80, 1, nullptr, false } },
    2268, 1
  },
  [57] = {
    MENU_MAT_PSU, { "PSU", "PSU" }, { "°C", "°C" },
    MN_VALUE, 32, -1, 0,
    { { NULL }, { VT_U8, (void*)&menu.mat_psu, 0, 80, 1, nullptr, false } },
    2269, 1
  },
  [58] = {
    MENU_MAT_PPSU, { "PPSU", "PPSU" }, { "°C", "°C" },
    MN_VALUE, 32, -1, 0,
    { { NULL }, { VT_U8, (void*)&menu.mat_ppsu, 0, 80, 1, nullptr, false } },
    2270, 1
  },
  [59] = {
    MENU_MAT_PES, { "PES", "PES" }, { "°C", "°C" },
    MN_VALUE, 32, -1, 0,
    { { NULL }, { VT_U8, (void*)&menu.mat_pes, 0, 80, 1, nullptr, false } },
    2271, 1
  },
  [60] = {
    MENU_MAT_PEI, { "PEI", "PEI" }, { "°C", "°C" },
    MN_VALUE, 32, -1, 0,
    { { NULL }, { VT_U8, (void*)&menu.mat_pei, 0, 80, 1, nullptr, false } },
    2272, 1
  },
  [61] = {
    MENU_MAT_PEKK, { "PEKK", "PEKK" }, { "°C", "°C" },
    MN_VALUE, 32, -1, 0,
    { { NULL }, { VT_U8, (void*)&menu.mat_pekk, 0, 80, 1, nullptr, false } },
    2273, 1
  },
  [62] = {
    MENU_MAT_PEEK, { "PEEK", "PEEK" }, { "°C", "°C" },
    MN_VALUE, 32, -1, 0,
    { { NULL }, { VT_U8, (void*)&menu.mat_peek, 0, 80, 1, nullptr, false } },
    2274, 1
  },
  [63] = {
    MENU_MAT_TPU, { "TPU", "TPU" }, { "°C", "°C" },
    MN_VALUE, 32, -1, 0,
    { { NULL }, { VT_U8, (void*)&menu.mat_tpu, 0, 80, 1, nullptr, false } },
    2275, 1
  },
  [64] = {
    MENU_MAT_TPE, { "TPE", "TPE" }, { "°C", "°C" },
    MN_VALUE, 32, -1, 0,
    { { NULL }, { VT_U8, (void*)&menu.mat_tpe, 0, 80, 1, nullptr, false } },
    2276, 1
  },
  [65] = {
    MENU_MAT_TPC, { "TPC", "TPC" }, { "°C", "°C" },
    MN_VALUE, 32, -1, 0,
    { { NULL }, { VT_U8, (void*)&menu.mat_tpc, 0, 80, 1, nullptr, false } },
    2277, 1
  },
  [66] = {
    MENU_MAT_PEBA, { "PEBA", "PEBA" }, { "°C", "°C" },
    MN_VALUE, 32, -1, 0,
    { { NULL }, { VT_U8, (void*)&menu.mat_peba, 0, 80, 1, nullptr, false } },
    2278, 1
  },
  [67] = {
    MENU_MAT_SBS, { "SBS", "SBS" }, { "°C", "°C" },
    MN_VALUE, 32, -1, 0,
    { { NULL }, { VT_U8, (void*)&menu.mat_sbs, 0, 80, 1, nullptr, false } },
    2279, 1
  },
  [68] = {
    MENU_MAT_OBC, { "OBC", "OBC" }, { "°C", "°C" },
    MN_VALUE, 32, -1, 0,
    { { NULL }, { VT_U8, (void*)&menu.mat_obc, 0, 80, 1, nullptr, false } },
    2280, 1
  },
  [69] = {
    MENU_MAT_EVA, { "EVA", "EVA" }, { "°C", "°C" },
    MN_VALUE, 32, -1, 0,
    { { NULL }, { VT_U8, (void*)&menu.mat_eva, 0, 80, 1, nullptr, false } },
    2281, 1
  },
  [70] = {
    MENU_MAT_PHA, { "PHA", "PHA" }, { "°C", "°C" },
    MN_VALUE, 32, -1, 0,
    { { NULL }, { VT_U8, (void*)&menu.mat_pha, 0, 80, 1, nullptr, false } },
    2282, 1
  },
  [71] = {
    MENU_MAT_PCL, { "PCL", "PCL" }, { "°C", "°C" },
    MN_VALUE, 32, -1, 0,
    { { NULL }, { VT_U8, (void*)&menu.mat_pcl, 0, 80, 1, nullptr, false } },
    2283, 1
  },
  [72] = {
    MENU_MAT_PVB, { "PVB", "PVB" }, { "°C", "°C" },
    MN_VALUE, 32, -1, 0,
    { { NULL }, { VT_U8, (void*)&menu.mat_pvb, 0, 80, 1, nullptr, false } },
    2284, 1
  },
  [73] = {
    MENU_MAT_PVC, { "PVC", "PVC" }, { "°C", "°C" },
    MN_VALUE, 32, -1, 0,
    { { NULL }, { VT_U8, (void*)&menu.mat_pvc, 0, 80, 1, nullptr, false } },
    2285, 1
  },
  [74] = {
    MENU_MAT_PVA, { "PVA", "PVA" }, { "°C", "°C" },
    MN_VALUE, 32, -1, 0,
    { { NULL }, { VT_U8, (void*)&menu.mat_pva, 0, 80, 1, nullptr, false } },
    2286, 1
  },
  [75] = {
    MENU_MAT_BVOH, { "BVOH", "BVOH" }, { "°C", "°C" },
    MN_VALUE, 32, -1, 0,
    { { NULL }, { VT_U8, (void*)&menu.mat_bvoh, 0, 80, 1, nullptr, false } },
    2287, 1
  },
  [76] = {
    MENU_SMOOTH_COOL, { "КОНТРОЛИРУЕМОЕ ОХЛАЖДЕНИЕ", "CONTROLLED COOLING" }, { nullptr, nullptr },
    MN_SUBMENU, 11, 77, 3,
    { { NULL }, { VT_F32, NULL, 0, 0, 0, NULL, false } },
    -1, 0
  },
  [77] = {
    MENU_COOL_ENABLED, { "ВКЛ/ВЫКЛ", "ON/OFF" }, { nullptr, nullptr },
    MN_TOGGLE, 76, -1, 0,
    { { NULL }, { VT_BOOL, (void*)&menu.cool_enabled, 0, 0, 1, nullptr, false } },
    -1, 0
  },
  [78] = {
    MENU_COOL_TIME, { "ВРЕМЯ", "TIME" }, { "мин", "min" },
    MN_VALUE, 76, -1, 0,
    { { NULL }, { VT_U16, (void*)&menu.cool_time, 30, 360, 1, nullptr, false } },
    -1, 0
  },
  [79] = {
    MENU_COOL_END_TEMP, { "КОНЕЧНАЯ T", "END TEMP" }, { "°C", "°C" },
    MN_VALUE, 76, -1, 0,
    { { NULL }, { VT_U8, (void*)&menu.cool_end_temp, 35, 60, 1, nullptr, false } },
    -1, 0
  },
  [80] = {
    MENU_PID_HEATER, { "ПИД НАГРЕВАТЕЛЬ", "PID HEATER" }, { nullptr, nullptr },
    MN_SUBMENU, 11, 81, 5,
    { { NULL }, { VT_F32, NULL, 0, 0, 0, NULL, false } },
    -1, 0
  },
  [81] = {
    MENU_PID_KP_HEATER, { "КП", "Kp" }, { nullptr, nullptr },
    MN_VALUE, 80, -1, 0,
    { { NULL }, { VT_F32, (void*)&menu.pid_kp_heater, 0.1, 1000, 0.1, pid_recalc_heater, false } },
    -1, 0
  },
  [82] = {
    MENU_PID_KI_HEATER, { "КИ", "Ki" }, { nullptr, nullptr },
    MN_VALUE, 80, -1, 0,
    { { NULL }, { VT_F32, (void*)&menu.pid_ki_heater, 0, 1000, 0.01, pid_recalc_heater, false } },
    -1, 0
  },
  [83] = {
    MENU_PID_KD_HEATER, { "КД", "Kd" }, { nullptr, nullptr },
    MN_VALUE, 80, -1, 0,
    { { NULL }, { VT_F32, (void*)&menu.pid_kd_heater, 0, 1000, 0.1, pid_recalc_heater, false } },
    -1, 0
  },
  [84] = {
    MENU_PID_GAIN_HEATER, { "GAIN", "GAIN" }, { "×", "×" },
    MN_VALUE, 80, -1, 0,
    { { NULL }, { VT_F32, (void*)&menu.pid_gain_heater, 0.1, 50, 0.01, pid_recalc_gain_heater, false } },
    -1, 0
  },
  [85] = {
    MENU_PID_AUTOTUNE_HEATER, { "Автопид", "Autopid" }, { nullptr, nullptr },
    MN_ACTION, 80, -1, 0,
    { { pid_autotune_heater }, { VT_F32, NULL, 0, 0, 0, NULL, false } },
    -1, 0
  },
  [86] = {
    MENU_PID_CHAMBER, { "ПИД ВОЗДУХ", "PID CHAMBER" }, { nullptr, nullptr },
    MN_SUBMENU, 11, 87, 5,
    { { NULL }, { VT_F32, NULL, 0, 0, 0, NULL, false } },
    -1, 0
  },
  [87] = {
    MENU_PID_KP_CHAMBER, { "КП", "Kp" }, { nullptr, nullptr },
    MN_VALUE, 86, -1, 0,
    { { NULL }, { VT_F32, (void*)&menu.pid_kp_chamber, 0.1, 1000, 0.1, pid_recalc_chamber, false } },
    -1, 0
  },
  [88] = {
    MENU_PID_KI_CHAMBER, { "КИ", "Ki" }, { nullptr, nullptr },
    MN_VALUE, 86, -1, 0,
    { { NULL }, { VT_F32, (void*)&menu.pid_ki_chamber, 0, 1000, 0.01, pid_recalc_chamber, false } },
    -1, 0
  },
  [89] = {
    MENU_PID_KD_CHAMBER, { "КД", "Kd" }, { nullptr, nullptr },
    MN_VALUE, 86, -1, 0,
    { { NULL }, { VT_F32, (void*)&menu.pid_kd_chamber, 0, 1000, 0.1, pid_recalc_chamber, false } },
    -1, 0
  },
  [90] = {
    MENU_PID_GAIN_CHAMBER, { "GAIN", "GAIN" }, { "×", "×" },
    MN_VALUE, 86, -1, 0,
    { { NULL }, { VT_F32, (void*)&menu.pid_gain_chamber, 0.1, 200, 0.01, pid_recalc_gain_chamber, false } },
    -1, 0
  },
  [91] = {
    MENU_PID_AUTOTUNE_CHAMBER, { "Автопид", "Autopid" }, { nullptr, nullptr },
    MN_ACTION, 86, -1, 0,
    { { pid_autotune_chamber }, { VT_F32, NULL, 0, 0, 0, NULL, false } },
    -1, 0
  },
  [92] = {
    MENU_HEATING, { "НАГРЕВ", "HEATING" }, { nullptr, nullptr },
    MN_SUBMENU, 11, 93, 5,
    { { NULL }, { VT_F32, NULL, 0, 0, 0, NULL, false } },
    -1, 0
  },
  [93] = {
    MENU_HEATER_MAX_TEMP, { "МАКС.НАГРЕВАТЕЛЬ", "MAX TEMP" }, { "°C", "°C" },
    MN_VALUE, 92, -1, 0,
    { { NULL }, { VT_F32, (void*)&menu.heater_max_temp, 35, 150, 1, nullptr, false } },
    -1, 0
  },
  [94] = {
    MENU_AIR_MAX_TEMP, { "МАКС.ТЕМП.ВОЗДУХ", "MAX AIR TEMP" }, { "°C", "°C" },
    MN_VALUE, 92, -1, 0,
    { { NULL }, { VT_F32, (void*)&menu.air_max_temp, 35, 80, 1, nullptr, false } },
    -1, 0
  },
  [95] = {
    MENU_DELTA, { "ДЕЛЬТА", "DELTA" }, { "°C", "°C" },
    MN_VALUE, 92, -1, 0,
    { { NULL }, { VT_U8, (void*)&menu.delta_c, 0, 55, 1, nullptr, false } },
    -1, 0
  },
  [96] = {
    MENU_HEATER_DELTA_IS_PERCENT, { "ДЕЛЬТА АБС/%", "DELTA ABS/%" }, { nullptr, nullptr },
    MN_TOGGLE, 92, -1, 0,
    { { NULL }, { VT_BOOL, (void*)&menu.heater_delta_is_percent, 0, 0, 1, nullptr, false } },
    -1, 0
  },
  [97] = {
    MENU_HEATING_CHECK, { "ПРОВЕРКА", "CHECK" }, { nullptr, nullptr },
    MN_SUBMENU, 92, 98, 4,
    { { NULL }, { VT_F32, NULL, 0, 0, 0, NULL, false } },
    -1, 0
  },
  [98] = {
    MENU_VH_MAX_ERR, { "ПОРОГ ОШИБКИ", "ERROR LIMIT" }, { nullptr, nullptr },
    MN_VALUE, 97, -1, 0,
    { { NULL }, { VT_F32, (void*)&menu.vh_max_err, 0, 500, 10, nullptr, false } },
    -1, 0
  },
  [99] = {
    MENU_VH_HEATING_GAIN, { "ПРИРОСТ T", "TEMP GAIN" }, { "°C", "°C" },
    MN_VALUE, 97, -1, 0,
    { { NULL }, { VT_F32, (void*)&menu.vh_heating_gain, 0.1, 10, 0.1, nullptr, false } },
    -1, 0
  },
  [100] = {
    MENU_VH_CHECK_GAIN_TIME, { "ОКНО ПРОВЕРКИ", "CHECK WINDOW" }, { "с", "s" },
    MN_VALUE, 97, -1, 0,
    { { NULL }, { VT_U16, (void*)&menu.vh_check_gain_time_s, 5, 120, 1, nullptr, false } },
    -1, 0
  },
  [101] = {
    MENU_VH_ARM_PWM_MIN, { "ШИМ СТАРТ %", "PWM START %" }, { "%", "%" },
    MN_VALUE, 97, -1, 0,
    { { NULL }, { VT_U8, (void*)&menu.vh_arm_pwm_min_pct, 10, 100, 5, nullptr, false } },
    -1, 0
  },
  [102] = {
    MENU_FAN, { "ВЕНТИЛЯТОР", "FAN" }, { nullptr, nullptr },
    MN_SUBMENU, 11, 103, 2,
    { { NULL }, { VT_F32, NULL, 0, 0, 0, NULL, false } },
    -1, 0
  },
  [103] = {
    MENU_FAN_TEMP_ON, { "ПОРОГ T ВКЛ", "ON THRESHOLD" }, { "°C", "°C" },
    MN_VALUE, 102, -1, 0,
    { { NULL }, { VT_F32, (void*)&menu.fan_temp_on_c, 35, 70, 0.5, nullptr, false } },
    -1, 0
  },
  [104] = {
    MENU_FAN_HYST, { "ГИСТЕРЕЗИС", "HYSTERESIS" }, { "°C", "°C" },
    MN_VALUE, 102, -1, 0,
    { { NULL }, { VT_F32, (void*)&menu.fan_hyst_c, 5, 20, 0.5, nullptr, false } },
    -1, 0
  },
  [105] = {
    MENU_GLOBAL_SETTINGS, { "ОБЩИЕ", "GLOBAL" }, { nullptr, nullptr },
    MN_SUBMENU, 0, 106, 4,
    { { NULL }, { VT_F32, NULL, 0, 0, 0, NULL, false } },
    -1, 0
  },
  [106] = {
    MENU_IGNORE_EXTERNAL_CMD, { "ИГНОР КОМАНД", "IGNOR EXT CMD" }, { nullptr, nullptr },
    MN_TOGGLE, 105, -1, 0,
    { { NULL }, { VT_BOOL, (void*)&menu.ign_ext_cmd, 0, 0, 1, nullptr, false } },
    2353, 1
  },
  [107] = {
    MENU_HEAT_COUNTERS, { "СЧЁТЧИКИ", "COUNTERS" }, { nullptr, nullptr },
    MN_SUBMENU, 105, 108, 2,
    { { NULL }, { VT_F32, NULL, 0, 0, 0, NULL, false } },
    -1, 0
  },
  [108] = {
    MENU_HEAT_SESSION_COUNT, { "СЕССИИ НАГРЕВА", "HEAT SESSIONS" }, { nullptr, nullptr },
    MN_VALUE, 107, -1, 0,
    { { NULL }, { VT_U16, (void*)&menu.heat_session_count, 0, 65535, 1, nullptr, false } },
    2354, 2
  },
  [109] = {
    MENU_HEAT_HOURS, { "ЧАСЫ НАГРЕВА", "HEAT HOURS" }, { "ч", "h" },
    MN_VALUE, 107, -1, 0,
    { { NULL }, { VT_U16, (void*)&menu.heat_hours, 0, 65535, 1, nullptr, false } },
    2356, 2
  },
  [110] = {
    MENU_WS_LOCAL, { "WS ЛОКАЛЬНЫЙ", "WS LOCAL" }, { nullptr, nullptr },
    MN_SUBMENU, 105, 111, 1,
    { { NULL }, { VT_F32, NULL, 0, 0, 0, NULL, false } },
    -1, 0
  },
  [111] = {
    MENU_WS_ENABLED, { "ВКЛ/ВЫКЛ", "ON/OFF" }, { nullptr, nullptr },
    MN_TOGGLE, 110, -1, 0,
    { { NULL }, { VT_BOOL, (void*)&menu.ws_enabled, 0, 0, 1, ws_toggle, false } },
    2358, 1
  },
  [112] = {
    MENU_LANGUAGE, { "ЯЗЫК", "LANGUAGE" }, { nullptr, nullptr },
    MN_VALUE, 105, -1, 0,
    { { NULL }, { VT_U8, (void*)&menu.language, 0, 1, 1, on_language_changed, true } },
    2359, 1
  },
};
