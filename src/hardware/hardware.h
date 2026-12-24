#pragma once
#include "configuration.h"
#include "controller/control.h"
#include "sensor/Sht31Sensor.h"
#include "sensor/ThermistorSensor.h"
#include <Arduino.h>
#include <math.h>
#include <stdint.h>

#include "configuration.h"
#include "error/error_defs.h"
#include "error/error_post.h"
#include "menu/menu_state.h"

#include "hardware/pins.h"

// SHT31 — необязательный датчик климата, только адрес 0x44 (platformio.ini).
#ifndef SHT31_ADDRESS
#define SHT31_ADDRESS 0x44
#endif

// ----------------- CONTROLLERS -----------------
extern DryerController *controllers[NUM_UNITS];
inline DryerController *get_controller(uint8_t i) { return (i < NUM_UNITS) ? controllers[i] : nullptr; }

// ----------------- HEATER SENSORS -----------------
extern ThermistorSensor *heaterSensors[NUM_UNITS];
inline ThermistorSensor *get_heater_sensor(uint8_t i) { return (i < NUM_UNITS) ? heaterSensors[i] : nullptr; }

// ----------------- CHAMBER / BED THERMISTORS -----------------
// T2 — температура воздуха для контроллера. Обязательный, как T1.
extern ThermistorSensor chamberSensor;
// T3 — стол. Читается всегда. Обрыв или КЗ — ошибка, только когда включён
// триггер по столу (menu.bed_trig_enabled).
extern ThermistorSensor bedSensor;
SensorReading bedReading();

// ----------------- SHT31 (необязательный) -----------------
// Есть датчик или нет, фиксируется один раз при старте. Отсутствие — не ошибка.
// Пока датчик даёт только влажность в DryerInputs.airHumRH.
bool shtPresent();
// SGP40 (качество воздуха) — необязательный. Пока только определяется при старте.
#define SGP40_ADDRESS 0x59
bool sgpPresent();
extern Sht31Sensor airSht;

extern DryerInputs g_inputs;

DryerInputs readDryerInputs(uint8_t unit, uint32_t now);
void initHardware();

// ----------------- LINK -----------------
// Link только на UART0 (GPIO16/17). Вызвать после обнаружения link при старте.
void setLinkPresent(bool present);
bool hasLink();

// На плате один контроллер.
constexpr uint8_t activeUnits() { return NUM_UNITS; }

static inline ErrCode sensor_err_code_for(ErrSource src) { return (src == ERRSRC_HEATER) ? ERRC_SENSOR_INVALID : ERRC_SENSOR_INVALID; }

// Ошибки термисторов T1 (ERRSRC_HEATER), T2 (ERRSRC_AIR) и T3 (ERRSRC_THERM).
void report_sensor_error(uint8_t idx,
                         ErrSource src,           // ERRSRC_HEATER, ERRSRC_AIR или ERRSRC_THERM
                         const SensorReading &rd, // что вернул сенсор
                         uint32_t now_ms);

static inline void report_therm_error(uint8_t idx, ErrSource src, ThermErr err, const SensorReading &rd, uint32_t now_ms);

// uint8_t scanI2C(TwoWire *wire, const char *name);
uint8_t scanI2C(TwoWire &wire, const char *name);
