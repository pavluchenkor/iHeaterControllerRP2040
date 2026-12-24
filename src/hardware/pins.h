#pragma once
// Распиновка платы iHeater r2.0 (RP2040). Источник — схема платы (лист MCU).
// Файл без зависимостей: его подключает и основная прошивка, и hw_test.

// ----------------- ИСПОЛНИТЕЛИ -----------------
#define HEATER_PIN 9 // GPIO9  HEAT3
#define FAN_PIN 10   // GPIO10 FAN3
#define SERVO_PIN 11 // GPIO11 SRV3

// ----------------- ТЕРМИСТОРЫ -----------------
#define THERM_HEATER_PIN 26  // GPIO26 ADC0 T1 — нагреватель (обязательный)
#define THERM_CHAMBER_PIN 27 // GPIO27 ADC1 T2 — воздух камеры (обязательный)
#define THERM_BED_PIN 28     // GPIO28 ADC2 T3 — стол (используется по настройке меню)

// ----------------- I²C (Wire / I2C0) -----------------
// Подтяжки R6, R8 4.7k на плате. На шине — SHT31 (необязательный).
#define SDA12 20 // GPIO20
#define SCL12 21 // GPIO21

// ----------------- NEOPIXEL -----------------
#define NEOPIXEL 25 // GPIO25

// ----------------- LINK (UART0 / Serial1) -----------------
#define CRADLE_TX_PIN 16 // GPIO16 TXD0
#define CRADLE_RX_PIN 17 // GPIO17 RXD0
