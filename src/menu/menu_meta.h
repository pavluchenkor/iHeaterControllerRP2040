// Auto-generated for ESP32 LINK. Do not edit.
// Contains menu metadata only (no pointers to data or callbacks).
#pragma once

#include <stdint.h>
#include <stdbool.h>

#define MENU_META_COUNT 113
#define MENU_LANG_COUNT 2
#define MENU_SERIALIZED_MAX_SIZE 15353

typedef enum {
    META_SUBMENU = 0,
    META_ACTION = 1,
    META_VALUE = 2,
    META_TOGGLE = 3
} MenuMetaType;

typedef enum {
    META_VT_F32 = 0,
    META_VT_U16 = 1,
    META_VT_U8 = 2,
    META_VT_I32 = 3,
    META_VT_BOOL = 4,
    META_VT_U32 = 5
} MenuMetaValueType;

typedef enum {
    META_SCOPE_GLOBAL = 0,
    META_SCOPE_PER_UNIT = 1
} MenuMetaScope;

typedef struct {
    uint16_t id;
    const char* title[MENU_LANG_COUNT];
    const char* unit[MENU_LANG_COUNT];
    MenuMetaType type;
    int16_t parent;
    int16_t first_child;
    uint16_t child_count;
    // Value/Toggle fields (ignored for submenu/action)
    MenuMetaValueType vtype;
    float min_val;
    float max_val;
    float step;
    MenuMetaScope scope;
    const char* role;  // semantic role for portal (nullptr if not set)
} MenuMeta;

static const MenuMeta g_menu_meta[MENU_META_COUNT] = {
    // [0] root
    { 0, { "МЕНЮ", "MENU" }, { nullptr, nullptr },
      META_SUBMENU, -1, 1, 5,
      META_VT_F32, 0.0f, 0.0f, 0.0f, META_SCOPE_PER_UNIT, nullptr },
    // [1] stop
    { 1, { "СТОП", "STOP" }, { nullptr, nullptr },
      META_ACTION, 0, -1, 0,
      META_VT_F32, 0.0f, 0.0f, 0.0f, META_SCOPE_PER_UNIT, nullptr },
    // [2] chamber_heat
    { 2, { "ПОДОГРЕВ КАМЕРЫ", "CHAMBER HEAT" }, { nullptr, nullptr },
      META_SUBMENU, 0, 3, 4,
      META_VT_F32, 0.0f, 0.0f, 0.0f, META_SCOPE_PER_UNIT, nullptr },
    // [3] heat_temp
    { 3, { "ТЕМПЕРАТУРА", "TEMPERATURE" }, { "°C", "°C" },
      META_VALUE, 2, -1, 0,
      META_VT_U8, 35.0f, 80.0f, 1.0f, META_SCOPE_PER_UNIT, nullptr },
    // [4] heat_time
    { 4, { "ВРЕМЯ", "TIME" }, { "мин", "min" },
      META_VALUE, 2, -1, 0,
      META_VT_U16, 0.0f, 1440.0f, 1.0f, META_SCOPE_PER_UNIT, nullptr },
    // [5] heat_start
    { 5, { "СТАРТ", "START" }, { nullptr, nullptr },
      META_ACTION, 2, -1, 0,
      META_VT_F32, 0.0f, 0.0f, 0.0f, META_SCOPE_PER_UNIT, nullptr },
    // [6] heat_finish_smooth
    { 6, { "КОНТРОЛИРУЕМОЕ ОХЛАЖДЕНИЕ", "CONTROLLED COOLING" }, { nullptr, nullptr },
      META_ACTION, 2, -1, 0,
      META_VT_F32, 0.0f, 0.0f, 0.0f, META_SCOPE_PER_UNIT, nullptr },
    // [7] drying
    { 7, { "СУШКА В КАМЕРЕ", "CHAMBER DRYING" }, { nullptr, nullptr },
      META_SUBMENU, 0, 8, 3,
      META_VT_F32, 0.0f, 0.0f, 0.0f, META_SCOPE_PER_UNIT, nullptr },
    // [8] dry_temp
    { 8, { "ТЕМПЕРАТУРА", "TEMPERATURE" }, { "°C", "°C" },
      META_VALUE, 7, -1, 0,
      META_VT_F32, 35.0f, 80.0f, 1.0f, META_SCOPE_PER_UNIT, nullptr },
    // [9] dry_time
    { 9, { "ВРЕМЯ", "TIME" }, { "мин", "min" },
      META_VALUE, 7, -1, 0,
      META_VT_U16, 1.0f, 1440.0f, 1.0f, META_SCOPE_PER_UNIT, nullptr },
    // [10] dry_start
    { 10, { "СТАРТ", "START" }, { nullptr, nullptr },
      META_ACTION, 7, -1, 0,
      META_VT_F32, 0.0f, 0.0f, 0.0f, META_SCOPE_PER_UNIT, nullptr },
    // [11] settings
    { 11, { "НАСТРОЙКИ", "SETTINGS" }, { nullptr, nullptr },
      META_SUBMENU, 0, 12, 10,
      META_VT_F32, 0.0f, 0.0f, 0.0f, META_SCOPE_PER_UNIT, nullptr },
    // [12] led
    { 12, { "LED-ЛЕНТА", "LED STRIP" }, { nullptr, nullptr },
      META_SUBMENU, 11, 13, 3,
      META_VT_F32, 0.0f, 0.0f, 0.0f, META_SCOPE_GLOBAL, nullptr },
    // [13] led_count
    { 13, { "КОЛ-ВО СВЕТОДИОДОВ", "LED COUNT" }, { nullptr, nullptr },
      META_VALUE, 12, -1, 0,
      META_VT_U8, 1.0f, 60.0f, 1.0f, META_SCOPE_GLOBAL, nullptr },
    // [14] led_brightness
    { 14, { "ЯРКОСТЬ", "BRIGHTNESS" }, { "%", "%" },
      META_VALUE, 12, -1, 0,
      META_VT_U8, 10.0f, 100.0f, 1.0f, META_SCOPE_GLOBAL, nullptr },
    // [15] led_indication
    { 15, { "ИНДИКАЦИЯ", "INDICATION" }, { nullptr, nullptr },
      META_TOGGLE, 12, -1, 0,
      META_VT_BOOL, 0.0f, 0.0f, 1.0f, META_SCOPE_GLOBAL, nullptr },
    // [16] flap
    { 16, { "ЗАСЛОНКА", "FLAP" }, { nullptr, nullptr },
      META_SUBMENU, 11, 17, 3,
      META_VT_F32, 0.0f, 0.0f, 0.0f, META_SCOPE_PER_UNIT, nullptr },
    // [17] flap_open
    { 17, { "ОТКРЫТА", "OPEN" }, { nullptr, nullptr },
      META_TOGGLE, 16, -1, 0,
      META_VT_BOOL, 0.0f, 0.0f, 1.0f, META_SCOPE_PER_UNIT, nullptr },
    // [18] servo_closed_angle
    { 18, { "ЗАКРЫТО УГОЛ", "CLOSED ANGLE" }, { "°", "°" },
      META_VALUE, 16, -1, 0,
      META_VT_U8, 0.0f, 180.0f, 1.0f, META_SCOPE_PER_UNIT, nullptr },
    // [19] servo_open_angle
    { 19, { "ОТКРЫТО УГОЛ", "OPEN ANGLE" }, { "°", "°" },
      META_VALUE, 16, -1, 0,
      META_VT_U8, 0.0f, 180.0f, 1.0f, META_SCOPE_PER_UNIT, nullptr },
    // [20] air_quality
    { 20, { "ВОЗДУХ", "AIR QUALITY" }, { nullptr, nullptr },
      META_SUBMENU, 11, 21, 4,
      META_VT_F32, 0.0f, 0.0f, 0.0f, META_SCOPE_GLOBAL, nullptr },
    // [21] aq_smart_mode
    { 21, { "УМНЫЙ РЕЖИМ", "SMART MODE" }, { nullptr, nullptr },
      META_TOGGLE, 20, -1, 0,
      META_VT_BOOL, 0.0f, 0.0f, 1.0f, META_SCOPE_GLOBAL, nullptr },
    // [22] aq_on_threshold
    { 22, { "ПОРОГ ВКЛ", "THRESHOLD ON" }, { nullptr, nullptr },
      META_VALUE, 20, -1, 0,
      META_VT_U16, 0.0f, 500.0f, 1.0f, META_SCOPE_GLOBAL, nullptr },
    // [23] aq_off_threshold
    { 23, { "ПОРОГ ВЫКЛ", "THRESHOLD OFF" }, { nullptr, nullptr },
      META_VALUE, 20, -1, 0,
      META_VT_U16, 0.0f, 500.0f, 1.0f, META_SCOPE_GLOBAL, nullptr },
    // [24] aq_min_filter_time
    { 24, { "МИН. ФИЛЬТРАЦИЯ", "MIN FILTER TIME" }, { "мин", "min" },
      META_VALUE, 20, -1, 0,
      META_VT_U8, 0.0f, 60.0f, 1.0f, META_SCOPE_GLOBAL, nullptr },
    // [25] bed_trigger
    { 25, { "ТРИГГЕР ПО СТОЛУ", "BED TRIGGER" }, { nullptr, nullptr },
      META_SUBMENU, 11, 26, 3,
      META_VT_F32, 0.0f, 0.0f, 0.0f, META_SCOPE_GLOBAL, nullptr },
    // [26] bed_trig_enabled
    { 26, { "ВКЛ/ВЫКЛ", "ON/OFF" }, { nullptr, nullptr },
      META_TOGGLE, 25, -1, 0,
      META_VT_BOOL, 0.0f, 0.0f, 1.0f, META_SCOPE_GLOBAL, nullptr },
    // [27] bed_trig_on_temp
    { 27, { "T СТОЛА ВКЛ", "BED TEMP ON" }, { "°C", "°C" },
      META_VALUE, 25, -1, 0,
      META_VT_U8, 35.0f, 120.0f, 1.0f, META_SCOPE_GLOBAL, nullptr },
    // [28] bed_trig_off_temp
    { 28, { "T СТОЛА ВЫКЛ", "BED TEMP OFF" }, { "°C", "°C" },
      META_VALUE, 25, -1, 0,
      META_VT_U8, 35.0f, 120.0f, 1.0f, META_SCOPE_GLOBAL, nullptr },
    // [29] printer
    { 29, { "ПРИНТЕР", "PRINTER" }, { nullptr, nullptr },
      META_SUBMENU, 11, 30, 3,
      META_VT_F32, 0.0f, 0.0f, 0.0f, META_SCOPE_GLOBAL, nullptr },
    // [30] printer_wait
    { 30, { "ОЖИДАНИЕ СВЯЗИ", "LINK LOSS WAIT" }, { "мин", "min" },
      META_VALUE, 29, -1, 0,
      META_VT_U8, 1.0f, 5.0f, 1.0f, META_SCOPE_GLOBAL, nullptr },
    // [31] mat_heat_enabled
    { 31, { "ГРЕТЬ ПО ПЛАСТИКУ", "HEAT BY MATERIAL" }, { nullptr, nullptr },
      META_TOGGLE, 29, -1, 0,
      META_VT_BOOL, 0.0f, 0.0f, 1.0f, META_SCOPE_GLOBAL, nullptr },
    // [32] materials
    { 32, { "ПЛАСТИКИ", "MATERIALS" }, { nullptr, nullptr },
      META_SUBMENU, 29, 33, 43,
      META_VT_F32, 0.0f, 0.0f, 0.0f, META_SCOPE_GLOBAL, nullptr },
    // [33] mat_pla
    { 33, { "PLA", "PLA" }, { "°C", "°C" },
      META_VALUE, 32, -1, 0,
      META_VT_U8, 0.0f, 80.0f, 1.0f, META_SCOPE_GLOBAL, nullptr },
    // [34] mat_petg
    { 34, { "PETG", "PETG" }, { "°C", "°C" },
      META_VALUE, 32, -1, 0,
      META_VT_U8, 0.0f, 80.0f, 1.0f, META_SCOPE_GLOBAL, nullptr },
    // [35] mat_pctg
    { 35, { "PCTG", "PCTG" }, { "°C", "°C" },
      META_VALUE, 32, -1, 0,
      META_VT_U8, 0.0f, 80.0f, 1.0f, META_SCOPE_GLOBAL, nullptr },
    // [36] mat_pet
    { 36, { "PET", "PET" }, { "°C", "°C" },
      META_VALUE, 32, -1, 0,
      META_VT_U8, 0.0f, 80.0f, 1.0f, META_SCOPE_GLOBAL, nullptr },
    // [37] mat_cpe
    { 37, { "CPE", "CPE" }, { "°C", "°C" },
      META_VALUE, 32, -1, 0,
      META_VT_U8, 0.0f, 80.0f, 1.0f, META_SCOPE_GLOBAL, nullptr },
    // [38] mat_abs
    { 38, { "ABS", "ABS" }, { "°C", "°C" },
      META_VALUE, 32, -1, 0,
      META_VT_U8, 0.0f, 80.0f, 1.0f, META_SCOPE_GLOBAL, nullptr },
    // [39] mat_asa
    { 39, { "ASA", "ASA" }, { "°C", "°C" },
      META_VALUE, 32, -1, 0,
      META_VT_U8, 0.0f, 80.0f, 1.0f, META_SCOPE_GLOBAL, nullptr },
    // [40] mat_hips
    { 40, { "HIPS", "HIPS" }, { "°C", "°C" },
      META_VALUE, 32, -1, 0,
      META_VT_U8, 0.0f, 80.0f, 1.0f, META_SCOPE_GLOBAL, nullptr },
    // [41] mat_pc
    { 41, { "PC", "PC" }, { "°C", "°C" },
      META_VALUE, 32, -1, 0,
      META_VT_U8, 0.0f, 80.0f, 1.0f, META_SCOPE_GLOBAL, nullptr },
    // [42] mat_pa
    { 42, { "PA / NYLON", "PA / NYLON" }, { "°C", "°C" },
      META_VALUE, 32, -1, 0,
      META_VT_U8, 0.0f, 80.0f, 1.0f, META_SCOPE_GLOBAL, nullptr },
    // [43] mat_pa6
    { 43, { "PA6", "PA6" }, { "°C", "°C" },
      META_VALUE, 32, -1, 0,
      META_VT_U8, 0.0f, 80.0f, 1.0f, META_SCOPE_GLOBAL, nullptr },
    // [44] mat_pa11
    { 44, { "PA11", "PA11" }, { "°C", "°C" },
      META_VALUE, 32, -1, 0,
      META_VT_U8, 0.0f, 80.0f, 1.0f, META_SCOPE_GLOBAL, nullptr },
    // [45] mat_pa12
    { 45, { "PA12", "PA12" }, { "°C", "°C" },
      META_VALUE, 32, -1, 0,
      META_VT_U8, 0.0f, 80.0f, 1.0f, META_SCOPE_GLOBAL, nullptr },
    // [46] mat_pa66
    { 46, { "PA66", "PA66" }, { "°C", "°C" },
      META_VALUE, 32, -1, 0,
      META_VT_U8, 0.0f, 80.0f, 1.0f, META_SCOPE_GLOBAL, nullptr },
    // [47] mat_ppa
    { 47, { "PPA", "PPA" }, { "°C", "°C" },
      META_VALUE, 32, -1, 0,
      META_VT_U8, 0.0f, 80.0f, 1.0f, META_SCOPE_GLOBAL, nullptr },
    // [48] mat_pp
    { 48, { "PP", "PP" }, { "°C", "°C" },
      META_VALUE, 32, -1, 0,
      META_VT_U8, 0.0f, 80.0f, 1.0f, META_SCOPE_GLOBAL, nullptr },
    // [49] mat_ps
    { 49, { "PS", "PS" }, { "°C", "°C" },
      META_VALUE, 32, -1, 0,
      META_VT_U8, 0.0f, 80.0f, 1.0f, META_SCOPE_GLOBAL, nullptr },
    // [50] mat_pmma
    { 50, { "PMMA", "PMMA" }, { "°C", "°C" },
      META_VALUE, 32, -1, 0,
      META_VT_U8, 0.0f, 80.0f, 1.0f, META_SCOPE_GLOBAL, nullptr },
    // [51] mat_pom
    { 51, { "POM", "POM" }, { "°C", "°C" },
      META_VALUE, 32, -1, 0,
      META_VT_U8, 0.0f, 80.0f, 1.0f, META_SCOPE_GLOBAL, nullptr },
    // [52] mat_pbt
    { 52, { "PBT", "PBT" }, { "°C", "°C" },
      META_VALUE, 32, -1, 0,
      META_VT_U8, 0.0f, 80.0f, 1.0f, META_SCOPE_GLOBAL, nullptr },
    // [53] mat_pvdf
    { 53, { "PVDF", "PVDF" }, { "°C", "°C" },
      META_VALUE, 32, -1, 0,
      META_VT_U8, 0.0f, 80.0f, 1.0f, META_SCOPE_GLOBAL, nullptr },
    // [54] mat_tpi
    { 54, { "TPI", "TPI" }, { "°C", "°C" },
      META_VALUE, 32, -1, 0,
      META_VT_U8, 0.0f, 80.0f, 1.0f, META_SCOPE_GLOBAL, nullptr },
    // [55] mat_ppe
    { 55, { "PPE", "PPE" }, { "°C", "°C" },
      META_VALUE, 32, -1, 0,
      META_VT_U8, 0.0f, 80.0f, 1.0f, META_SCOPE_GLOBAL, nullptr },
    // [56] mat_pps
    { 56, { "PPS", "PPS" }, { "°C", "°C" },
      META_VALUE, 32, -1, 0,
      META_VT_U8, 0.0f, 80.0f, 1.0f, META_SCOPE_GLOBAL, nullptr },
    // [57] mat_psu
    { 57, { "PSU", "PSU" }, { "°C", "°C" },
      META_VALUE, 32, -1, 0,
      META_VT_U8, 0.0f, 80.0f, 1.0f, META_SCOPE_GLOBAL, nullptr },
    // [58] mat_ppsu
    { 58, { "PPSU", "PPSU" }, { "°C", "°C" },
      META_VALUE, 32, -1, 0,
      META_VT_U8, 0.0f, 80.0f, 1.0f, META_SCOPE_GLOBAL, nullptr },
    // [59] mat_pes
    { 59, { "PES", "PES" }, { "°C", "°C" },
      META_VALUE, 32, -1, 0,
      META_VT_U8, 0.0f, 80.0f, 1.0f, META_SCOPE_GLOBAL, nullptr },
    // [60] mat_pei
    { 60, { "PEI", "PEI" }, { "°C", "°C" },
      META_VALUE, 32, -1, 0,
      META_VT_U8, 0.0f, 80.0f, 1.0f, META_SCOPE_GLOBAL, nullptr },
    // [61] mat_pekk
    { 61, { "PEKK", "PEKK" }, { "°C", "°C" },
      META_VALUE, 32, -1, 0,
      META_VT_U8, 0.0f, 80.0f, 1.0f, META_SCOPE_GLOBAL, nullptr },
    // [62] mat_peek
    { 62, { "PEEK", "PEEK" }, { "°C", "°C" },
      META_VALUE, 32, -1, 0,
      META_VT_U8, 0.0f, 80.0f, 1.0f, META_SCOPE_GLOBAL, nullptr },
    // [63] mat_tpu
    { 63, { "TPU", "TPU" }, { "°C", "°C" },
      META_VALUE, 32, -1, 0,
      META_VT_U8, 0.0f, 80.0f, 1.0f, META_SCOPE_GLOBAL, nullptr },
    // [64] mat_tpe
    { 64, { "TPE", "TPE" }, { "°C", "°C" },
      META_VALUE, 32, -1, 0,
      META_VT_U8, 0.0f, 80.0f, 1.0f, META_SCOPE_GLOBAL, nullptr },
    // [65] mat_tpc
    { 65, { "TPC", "TPC" }, { "°C", "°C" },
      META_VALUE, 32, -1, 0,
      META_VT_U8, 0.0f, 80.0f, 1.0f, META_SCOPE_GLOBAL, nullptr },
    // [66] mat_peba
    { 66, { "PEBA", "PEBA" }, { "°C", "°C" },
      META_VALUE, 32, -1, 0,
      META_VT_U8, 0.0f, 80.0f, 1.0f, META_SCOPE_GLOBAL, nullptr },
    // [67] mat_sbs
    { 67, { "SBS", "SBS" }, { "°C", "°C" },
      META_VALUE, 32, -1, 0,
      META_VT_U8, 0.0f, 80.0f, 1.0f, META_SCOPE_GLOBAL, nullptr },
    // [68] mat_obc
    { 68, { "OBC", "OBC" }, { "°C", "°C" },
      META_VALUE, 32, -1, 0,
      META_VT_U8, 0.0f, 80.0f, 1.0f, META_SCOPE_GLOBAL, nullptr },
    // [69] mat_eva
    { 69, { "EVA", "EVA" }, { "°C", "°C" },
      META_VALUE, 32, -1, 0,
      META_VT_U8, 0.0f, 80.0f, 1.0f, META_SCOPE_GLOBAL, nullptr },
    // [70] mat_pha
    { 70, { "PHA", "PHA" }, { "°C", "°C" },
      META_VALUE, 32, -1, 0,
      META_VT_U8, 0.0f, 80.0f, 1.0f, META_SCOPE_GLOBAL, nullptr },
    // [71] mat_pcl
    { 71, { "PCL", "PCL" }, { "°C", "°C" },
      META_VALUE, 32, -1, 0,
      META_VT_U8, 0.0f, 80.0f, 1.0f, META_SCOPE_GLOBAL, nullptr },
    // [72] mat_pvb
    { 72, { "PVB", "PVB" }, { "°C", "°C" },
      META_VALUE, 32, -1, 0,
      META_VT_U8, 0.0f, 80.0f, 1.0f, META_SCOPE_GLOBAL, nullptr },
    // [73] mat_pvc
    { 73, { "PVC", "PVC" }, { "°C", "°C" },
      META_VALUE, 32, -1, 0,
      META_VT_U8, 0.0f, 80.0f, 1.0f, META_SCOPE_GLOBAL, nullptr },
    // [74] mat_pva
    { 74, { "PVA", "PVA" }, { "°C", "°C" },
      META_VALUE, 32, -1, 0,
      META_VT_U8, 0.0f, 80.0f, 1.0f, META_SCOPE_GLOBAL, nullptr },
    // [75] mat_bvoh
    { 75, { "BVOH", "BVOH" }, { "°C", "°C" },
      META_VALUE, 32, -1, 0,
      META_VT_U8, 0.0f, 80.0f, 1.0f, META_SCOPE_GLOBAL, nullptr },
    // [76] smooth_cool
    { 76, { "КОНТРОЛИРУЕМОЕ ОХЛАЖДЕНИЕ", "CONTROLLED COOLING" }, { nullptr, nullptr },
      META_SUBMENU, 11, 77, 3,
      META_VT_F32, 0.0f, 0.0f, 0.0f, META_SCOPE_PER_UNIT, nullptr },
    // [77] cool_enabled
    { 77, { "ВКЛ/ВЫКЛ", "ON/OFF" }, { nullptr, nullptr },
      META_TOGGLE, 76, -1, 0,
      META_VT_BOOL, 0.0f, 0.0f, 1.0f, META_SCOPE_PER_UNIT, nullptr },
    // [78] cool_time
    { 78, { "ВРЕМЯ", "TIME" }, { "мин", "min" },
      META_VALUE, 76, -1, 0,
      META_VT_U16, 30.0f, 360.0f, 1.0f, META_SCOPE_PER_UNIT, nullptr },
    // [79] cool_end_temp
    { 79, { "КОНЕЧНАЯ T", "END TEMP" }, { "°C", "°C" },
      META_VALUE, 76, -1, 0,
      META_VT_U8, 35.0f, 60.0f, 1.0f, META_SCOPE_PER_UNIT, nullptr },
    // [80] PID_heater
    { 80, { "ПИД НАГРЕВАТЕЛЬ", "PID HEATER" }, { nullptr, nullptr },
      META_SUBMENU, 11, 81, 5,
      META_VT_F32, 0.0f, 0.0f, 0.0f, META_SCOPE_PER_UNIT, nullptr },
    // [81] pid_kp_heater
    { 81, { "КП", "Kp" }, { nullptr, nullptr },
      META_VALUE, 80, -1, 0,
      META_VT_F32, 0.1f, 1000.0f, 0.1f, META_SCOPE_PER_UNIT, nullptr },
    // [82] pid_ki_heater
    { 82, { "КИ", "Ki" }, { nullptr, nullptr },
      META_VALUE, 80, -1, 0,
      META_VT_F32, 0.0f, 1000.0f, 0.01f, META_SCOPE_PER_UNIT, nullptr },
    // [83] pid_kd_heater
    { 83, { "КД", "Kd" }, { nullptr, nullptr },
      META_VALUE, 80, -1, 0,
      META_VT_F32, 0.0f, 1000.0f, 0.1f, META_SCOPE_PER_UNIT, nullptr },
    // [84] pid_gain_heater
    { 84, { "GAIN", "GAIN" }, { "×", "×" },
      META_VALUE, 80, -1, 0,
      META_VT_F32, 0.1f, 50.0f, 0.01f, META_SCOPE_PER_UNIT, nullptr },
    // [85] pid_autotune_heater
    { 85, { "Автопид", "Autopid" }, { nullptr, nullptr },
      META_ACTION, 80, -1, 0,
      META_VT_F32, 0.0f, 0.0f, 0.0f, META_SCOPE_PER_UNIT, nullptr },
    // [86] PID_chamber
    { 86, { "ПИД ВОЗДУХ", "PID CHAMBER" }, { nullptr, nullptr },
      META_SUBMENU, 11, 87, 5,
      META_VT_F32, 0.0f, 0.0f, 0.0f, META_SCOPE_PER_UNIT, nullptr },
    // [87] pid_kp_chamber
    { 87, { "КП", "Kp" }, { nullptr, nullptr },
      META_VALUE, 86, -1, 0,
      META_VT_F32, 0.1f, 1000.0f, 0.1f, META_SCOPE_PER_UNIT, nullptr },
    // [88] pid_ki_chamber
    { 88, { "КИ", "Ki" }, { nullptr, nullptr },
      META_VALUE, 86, -1, 0,
      META_VT_F32, 0.0f, 1000.0f, 0.01f, META_SCOPE_PER_UNIT, nullptr },
    // [89] pid_kd_chamber
    { 89, { "КД", "Kd" }, { nullptr, nullptr },
      META_VALUE, 86, -1, 0,
      META_VT_F32, 0.0f, 1000.0f, 0.1f, META_SCOPE_PER_UNIT, nullptr },
    // [90] pid_gain_chamber
    { 90, { "GAIN", "GAIN" }, { "×", "×" },
      META_VALUE, 86, -1, 0,
      META_VT_F32, 0.1f, 200.0f, 0.01f, META_SCOPE_PER_UNIT, nullptr },
    // [91] pid_autotune_chamber
    { 91, { "Автопид", "Autopid" }, { nullptr, nullptr },
      META_ACTION, 86, -1, 0,
      META_VT_F32, 0.0f, 0.0f, 0.0f, META_SCOPE_PER_UNIT, nullptr },
    // [92] heating
    { 92, { "НАГРЕВ", "HEATING" }, { nullptr, nullptr },
      META_SUBMENU, 11, 93, 5,
      META_VT_F32, 0.0f, 0.0f, 0.0f, META_SCOPE_PER_UNIT, nullptr },
    // [93] heater_max_temp
    { 93, { "МАКС.НАГРЕВАТЕЛЬ", "MAX TEMP" }, { "°C", "°C" },
      META_VALUE, 92, -1, 0,
      META_VT_F32, 35.0f, 150.0f, 1.0f, META_SCOPE_PER_UNIT, nullptr },
    // [94] air_max_temp
    { 94, { "МАКС.ТЕМП.ВОЗДУХ", "MAX AIR TEMP" }, { "°C", "°C" },
      META_VALUE, 92, -1, 0,
      META_VT_F32, 35.0f, 80.0f, 1.0f, META_SCOPE_PER_UNIT, "system.air_max_temp" },
    // [95] delta
    { 95, { "ДЕЛЬТА", "DELTA" }, { "°C", "°C" },
      META_VALUE, 92, -1, 0,
      META_VT_U8, 0.0f, 55.0f, 1.0f, META_SCOPE_PER_UNIT, nullptr },
    // [96] heater_delta_is_percent
    { 96, { "ДЕЛЬТА АБС/%", "DELTA ABS/%" }, { nullptr, nullptr },
      META_TOGGLE, 92, -1, 0,
      META_VT_BOOL, 0.0f, 0.0f, 1.0f, META_SCOPE_PER_UNIT, nullptr },
    // [97] heating_check
    { 97, { "ПРОВЕРКА", "CHECK" }, { nullptr, nullptr },
      META_SUBMENU, 92, 98, 4,
      META_VT_F32, 0.0f, 0.0f, 0.0f, META_SCOPE_PER_UNIT, nullptr },
    // [98] vh_max_err
    { 98, { "ПОРОГ ОШИБКИ", "ERROR LIMIT" }, { nullptr, nullptr },
      META_VALUE, 97, -1, 0,
      META_VT_F32, 0.0f, 500.0f, 10.0f, META_SCOPE_PER_UNIT, nullptr },
    // [99] vh_heating_gain
    { 99, { "ПРИРОСТ T", "TEMP GAIN" }, { "°C", "°C" },
      META_VALUE, 97, -1, 0,
      META_VT_F32, 0.1f, 10.0f, 0.1f, META_SCOPE_PER_UNIT, nullptr },
    // [100] vh_check_gain_time
    { 100, { "ОКНО ПРОВЕРКИ", "CHECK WINDOW" }, { "с", "s" },
      META_VALUE, 97, -1, 0,
      META_VT_U16, 5.0f, 120.0f, 1.0f, META_SCOPE_PER_UNIT, nullptr },
    // [101] vh_arm_pwm_min
    { 101, { "ШИМ СТАРТ %", "PWM START %" }, { "%", "%" },
      META_VALUE, 97, -1, 0,
      META_VT_U8, 10.0f, 100.0f, 5.0f, META_SCOPE_PER_UNIT, nullptr },
    // [102] fan
    { 102, { "ВЕНТИЛЯТОР", "FAN" }, { nullptr, nullptr },
      META_SUBMENU, 11, 103, 2,
      META_VT_F32, 0.0f, 0.0f, 0.0f, META_SCOPE_PER_UNIT, nullptr },
    // [103] fan_temp_on
    { 103, { "ПОРОГ T ВКЛ", "ON THRESHOLD" }, { "°C", "°C" },
      META_VALUE, 102, -1, 0,
      META_VT_F32, 35.0f, 70.0f, 0.5f, META_SCOPE_PER_UNIT, nullptr },
    // [104] fan_hyst
    { 104, { "ГИСТЕРЕЗИС", "HYSTERESIS" }, { "°C", "°C" },
      META_VALUE, 102, -1, 0,
      META_VT_F32, 5.0f, 20.0f, 0.5f, META_SCOPE_PER_UNIT, nullptr },
    // [105] global_settings
    { 105, { "ОБЩИЕ", "GLOBAL" }, { nullptr, nullptr },
      META_SUBMENU, 0, 106, 4,
      META_VT_F32, 0.0f, 0.0f, 0.0f, META_SCOPE_PER_UNIT, nullptr },
    // [106] ignore_external_cmd
    { 106, { "ИГНОР КОМАНД", "IGNOR EXT CMD" }, { nullptr, nullptr },
      META_TOGGLE, 105, -1, 0,
      META_VT_BOOL, 0.0f, 0.0f, 1.0f, META_SCOPE_GLOBAL, "system.ignore_external_cmd" },
    // [107] heat_counters
    { 107, { "СЧЁТЧИКИ", "COUNTERS" }, { nullptr, nullptr },
      META_SUBMENU, 105, 108, 2,
      META_VT_F32, 0.0f, 0.0f, 0.0f, META_SCOPE_PER_UNIT, nullptr },
    // [108] heat_session_count
    { 108, { "СЕССИИ НАГРЕВА", "HEAT SESSIONS" }, { nullptr, nullptr },
      META_VALUE, 107, -1, 0,
      META_VT_U16, 0.0f, 65535.0f, 1.0f, META_SCOPE_GLOBAL, nullptr },
    // [109] heat_hours
    { 109, { "ЧАСЫ НАГРЕВА", "HEAT HOURS" }, { "ч", "h" },
      META_VALUE, 107, -1, 0,
      META_VT_U16, 0.0f, 65535.0f, 1.0f, META_SCOPE_GLOBAL, nullptr },
    // [110] ws_local
    { 110, { "WS ЛОКАЛЬНЫЙ", "WS LOCAL" }, { nullptr, nullptr },
      META_SUBMENU, 105, 111, 1,
      META_VT_F32, 0.0f, 0.0f, 0.0f, META_SCOPE_PER_UNIT, nullptr },
    // [111] ws_enabled
    { 111, { "ВКЛ/ВЫКЛ", "ON/OFF" }, { nullptr, nullptr },
      META_TOGGLE, 110, -1, 0,
      META_VT_BOOL, 0.0f, 0.0f, 1.0f, META_SCOPE_GLOBAL, nullptr },
    // [112] language
    { 112, { "ЯЗЫК", "LANGUAGE" }, { nullptr, nullptr },
      META_VALUE, 105, -1, 0,
      META_VT_U8, 0.0f, 1.0f, 1.0f, META_SCOPE_GLOBAL, nullptr },
};

// Get menu item by id
static inline const MenuMeta* menu_meta_get(uint16_t id) {
    if (id < MENU_META_COUNT) return &g_menu_meta[id];
    return nullptr;
}
