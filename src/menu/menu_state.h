// Auto-generated. Do not edit.
#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "menu_ids.h"

#ifndef NUM_UNITS
#define NUM_UNITS 1
#endif

class MenuState {
public:
  uint8_t heat_temp[NUM_UNITS] = { (uint8_t)60 };
  uint16_t heat_time[NUM_UNITS] = { (uint16_t)0 };
  float dry_temp[NUM_UNITS] = { 60.0f };
  uint16_t dry_time[NUM_UNITS] = { (uint16_t)240 };
  uint8_t led_count = (uint8_t)10;
  uint8_t led_brightness = (uint8_t)50;
  bool led_indication = true;
  bool flap_open[NUM_UNITS] = { false };
  uint8_t servo_closed_angle[NUM_UNITS] = { (uint8_t)20 };
  uint8_t servo_open_angle[NUM_UNITS] = { (uint8_t)50 };
  bool aq_smart_mode = false;
  uint16_t aq_on_threshold = (uint16_t)300;
  uint16_t aq_off_threshold = (uint16_t)200;
  uint8_t aq_min_filter_time = (uint8_t)5;
  bool bed_trig_enabled = false;
  uint8_t bed_trig_on_temp = (uint8_t)80;
  uint8_t bed_trig_off_temp = (uint8_t)70;
  uint8_t printer_wait_min = (uint8_t)5;
  bool mat_heat_enabled = false;
  uint8_t mat_pla = (uint8_t)0;
  uint8_t mat_petg = (uint8_t)0;
  uint8_t mat_pctg = (uint8_t)0;
  uint8_t mat_pet = (uint8_t)0;
  uint8_t mat_cpe = (uint8_t)0;
  uint8_t mat_abs = (uint8_t)60;
  uint8_t mat_asa = (uint8_t)65;
  uint8_t mat_hips = (uint8_t)0;
  uint8_t mat_pc = (uint8_t)70;
  uint8_t mat_pa = (uint8_t)70;
  uint8_t mat_pa6 = (uint8_t)60;
  uint8_t mat_pa11 = (uint8_t)60;
  uint8_t mat_pa12 = (uint8_t)60;
  uint8_t mat_pa66 = (uint8_t)70;
  uint8_t mat_ppa = (uint8_t)80;
  uint8_t mat_pp = (uint8_t)60;
  uint8_t mat_ps = (uint8_t)60;
  uint8_t mat_pmma = (uint8_t)60;
  uint8_t mat_pom = (uint8_t)60;
  uint8_t mat_pbt = (uint8_t)60;
  uint8_t mat_pvdf = (uint8_t)60;
  uint8_t mat_tpi = (uint8_t)60;
  uint8_t mat_ppe = (uint8_t)80;
  uint8_t mat_pps = (uint8_t)80;
  uint8_t mat_psu = (uint8_t)80;
  uint8_t mat_ppsu = (uint8_t)80;
  uint8_t mat_pes = (uint8_t)80;
  uint8_t mat_pei = (uint8_t)80;
  uint8_t mat_pekk = (uint8_t)80;
  uint8_t mat_peek = (uint8_t)80;
  uint8_t mat_tpu = (uint8_t)0;
  uint8_t mat_tpe = (uint8_t)0;
  uint8_t mat_tpc = (uint8_t)0;
  uint8_t mat_peba = (uint8_t)0;
  uint8_t mat_sbs = (uint8_t)0;
  uint8_t mat_obc = (uint8_t)0;
  uint8_t mat_eva = (uint8_t)0;
  uint8_t mat_pha = (uint8_t)0;
  uint8_t mat_pcl = (uint8_t)0;
  uint8_t mat_pvb = (uint8_t)0;
  uint8_t mat_pvc = (uint8_t)0;
  uint8_t mat_pva = (uint8_t)0;
  uint8_t mat_bvoh = (uint8_t)0;
  bool cool_enabled[NUM_UNITS] = { false };
  uint16_t cool_time[NUM_UNITS] = { (uint16_t)180 };
  uint8_t cool_end_temp[NUM_UNITS] = { (uint8_t)35 };
  float pid_kp_heater[NUM_UNITS] = { 9.81f };
  float pid_ki_heater[NUM_UNITS] = { 0.084f };
  float pid_kd_heater[NUM_UNITS] = { 87.825f };
  float pid_gain_heater[NUM_UNITS] = { 9.81f };
  float pid_kp_chamber[NUM_UNITS] = { 5.873f };
  float pid_ki_chamber[NUM_UNITS] = { 0.18f };
  float pid_kd_chamber[NUM_UNITS] = { 50.402f };
  float pid_gain_chamber[NUM_UNITS] = { 5.873f };
  float heater_max_temp[NUM_UNITS] = { 130.0f };
  float air_max_temp[NUM_UNITS] = { 80.0f };
  uint8_t delta_c[NUM_UNITS] = { (uint8_t)40 };
  bool heater_delta_is_percent[NUM_UNITS] = { false };
  float vh_max_err[NUM_UNITS] = { 250.0f };
  float vh_heating_gain[NUM_UNITS] = { 0.3f };
  uint16_t vh_check_gain_time_s[NUM_UNITS] = { (uint16_t)60 };
  uint8_t vh_arm_pwm_min_pct[NUM_UNITS] = { (uint8_t)70 };
  float fan_temp_on_c[NUM_UNITS] = { 55.0f };
  float fan_hyst_c[NUM_UNITS] = { 5.0f };
  bool ign_ext_cmd = false;
  uint16_t heat_session_count = (uint16_t)0;
  uint16_t heat_hours = (uint16_t)0;
  bool ws_enabled = false;
  uint8_t language = (uint8_t)1;

  void initDefaults();   // выставить дефолты (из YAML)
  void loadFromEEPROM(); // подхватить, если MAGIC/VER совпали
  void saveToEEPROM();   // записать только изменённые поля
};

extern MenuState menu;