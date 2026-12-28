/*****************************************************************
************ HIGH IMPACT CONFIGURATION AREA **********************
********* Changes here may break core functionality. *************
********* Modify only with full understanding of effects. ********
*****************************************************************/

#define PID_UPDATE_INTERVAL_MS 250 // PID update interval in milliseconds
#define SAMPLE_RATE_HZ 100         // Sensor read interval in Hz
#define PID_UPDATE_INTERVAL_S (PID_UPDATE_INTERVAL_MS / 1000.0f)

// ---- Verify Heater (klipper-like) ----
#define VH_HYST_C 5.0f             // зона цели 5C (hysteresis)
#define VH_TICK_PERIOD_MS 1000UL   // интеграция ошибки раз в 1s
#define VH_AVG_TICKS 8             // проверка видит средние за 8 тиков (8s), а не один замер
// Разрыв «нагреватель − воздух» при высокой мощности
#define VH_GAP_OK_C 5.0f           // нагреватель горячее воздуха на 5°C: греет, err сбрасываем
#define VH_GAP_MIN_C 3.0f          // разрыв меньше и не растёт: датчик отпал или нагреватель не греет
#define VH_GAP_TIME_S 60           // сколько секунд подряд, затем авария
#define VH_DISARM_PWM_OFFSET 0.05f // автоматический отступ от vh_arm_pwm_min для DISARM (5%)
#define VH_SNAPSHOT_RISE_C 1.0f    // setpoint вырос на >1°C - ждем нагрев - новый snapshot
#define VH_SNAPSHOT_FALL_C 1.0f    // setpoint упал на >1°C - новый snapshot, err не сбрасываем

/* ---- Hardware Configuration ----
 * На плате один контроллер нагрева. Значение должно совпадать с
 * --num-units генератора меню: от него зависят массивы MenuState и EEPROM.
 */
#define MAX_NUM_UNITS 1
#define NUM_UNITS MAX_NUM_UNITS

// Модуль UART компилируется всегда, инициализируется только при наличии LNK-порта.

// Serial  = USB (не требует дополнительных пинов)
// Serial1 (link) - пины определены в hardware/pins.h (CRADLE_TX_PIN, CRADLE_RX_PIN)

#define UART_BAUD_RATE 115200 // Скорость передачи (baud)

// Интервалы отправки данных (миллисекунды)
#define UART_TELEMETRY_INTERVAL_MS 5000  // Телеметрия (температура, влажность) каждые 5 сек
#define UART_STATUS_INTERVAL_MS 10000    // Статус (режим, таймеры) каждые 10 сек
#define UART_HEARTBEAT_INTERVAL_MS 30000 // Heartbeat (uptime) каждые 30 сек

/**************************************************
****************** USER SETTINGS ******************
***************************************************/

#define BOARD_REV_1_0 0

//! >>> Specify the hardware version: <<<
#define BOARD_REVISION BOARD_REV_1_0 // BOARD_REV_1_1 or BOARD_REV_1_0

// Thermistor type selection macros
#define THERMISTOR_TYPE_0 0 // ATC Semitec 104GT-2
#define THERMISTOR_TYPE_1 1 // ATC Semitec 104NT-4-R025H42G
#define THERMISTOR_TYPE_2 2 // EPCOS 100K B57560G104F
#define THERMISTOR_TYPE_3 3 // Generic 3950
#define THERMISTOR_TYPE_4 4 // SliceEngineering 450
#define THERMISTOR_TYPE_5 5 // TDK NTCG104LH104JT1

//! Select thermistor type here
#define THERM_HEATER_MODEL THERMISTOR_TYPE_3  // T1, нагреватель
#define THERM_CHAMBER_MODEL THERMISTOR_TYPE_3 // T2, воздух камеры
#define THERM_BED_MODEL THERMISTOR_TYPE_3     // T3, стол

// Actual resistance of the pull-up resistors
#define THERM_HEATER_PULLUP 4700.0f
#define THERM_CHAMBER_PULLUP 4700.0f
#define THERM_BED_PULLUP 4700.0f

// Resistor wire resistance
#define THERM_HEATER_INLINE_R 0.0f
#define THERM_CHAMBER_INLINE_R 0.0f
#define THERM_BED_INLINE_R 0.0f

// Таймер подогрева и сушки запускается, когда до цели осталось TIMER_START_GAP_C,
// или через TIMER_WARMUP_MAX_MIN минут, если камера цели не достигла.
#define TIMER_START_GAP_C 1.0f
#define TIMER_WARMUP_MAX_MIN 60

// LED-лента. Блок питания 5 В 2 А: минус плата, ESP32 и серво, минус запас 20 %.
#define LED_BUDGET_MA 750       // ток ленты, мА
#define LED_BUDGET_SERVO_MA 400 // то же, пока движется серво
#define LED_COOL_COLOR 0xFFD200 // плавное охлаждение
#define LED_COOL_END_SCALE 40   // яркость в конце плавного охлаждения, 0..255

#define ALPHA 0.05f // 0.1f
