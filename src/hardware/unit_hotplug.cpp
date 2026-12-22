#include "hardware/unit_hotplug.h"

#define LOG_TAG "HOTPLUG"
#include "debug_log.h"

#include "hardware/hardware.h"
#include "menu/menu_eeprom.h"
#include "menu/menu_eeprom_io.h"
#include "menu/menu_state.h"
#include "uart/uart_manager.h"

namespace {

// Раз выхода по кнопке нет, отсчёт — единственный способ выйти, поэтому он
// короткий. Типовой случай (модуль уже стоит) отрабатывает на первом же тике.
constexpr uint32_t WAIT_TIMEOUT_MS = 15000;
constexpr uint32_t PROBE_PERIOD_MS = 500;
constexpr uint32_t RESULT_HOLD_MS = 2000;

// Датчику воздуха мало ответить ACK'ом на свой адрес — нужно дождаться первого
// валидного измерения. Иначе цикл опроса, включённый сразу после ACK, получит
// ok=false и сгенерит ровно ту ошибку, ради которой всё затевалось.
constexpr uint32_t DATA_WAIT_MS = 400;

// Термистор нагревателя проверяем отдельно: без него у нагрева нет обратной
// связи, включать такую камеру нельзя. Читается он с АЦП на 100 Гц, так что
// первый сэмпл приходит сразу; обрыв и КЗ детектируются по сырому значению
// (ThermistorSensor::tick), то есть отсутствие модуля тоже видно.
constexpr uint32_t THERM_WAIT_MS = 500;

UnitHotplugState s_state = UnitHotplugState::Idle;
uint8_t s_targetUnits = 0; // сколько камер хочет пользователь
uint8_t s_nextIdx = 0;     // индекс камеры, которую поднимаем прямо сейчас
uint32_t s_deadlineMs = 0; // таймаут по текущей камере
uint32_t s_nextProbeMs = 0;
uint32_t s_resultUntilMs = 0;
bool s_sensorAcked = false; // датчик воздуха отозвался, ждём валидное чтение
bool s_airReady = false;    // воздух прочитан, проверяем термистор
uint32_t s_dataDeadlineMs = 0;
uint32_t s_thermDeadlineMs = 0;

void beginUnitSearch(uint8_t idx, uint32_t now) {
  s_nextIdx = idx;
  s_deadlineMs = now + WAIT_TIMEOUT_MS;
  s_nextProbeMs = now; // первая проба сразу: обычный случай — модуль уже стоит
  s_sensorAcked = false;
  s_airReady = false;
}

void finishFailed(uint32_t now) {
  // Откат значения в меню к тому, что реально поднято. Именно к активному
  // числу, а не к исходному: при запросе 1 -> 3 вторая камера могла успешно
  // подняться, и терять её из-за ненайденной третьей неправильно.
  menu.units_count = activeUnits();
  ee_store_field(EE_OFF_UNITS_COUNT, menu.units_count);
  if (menu.number_controller >= menu.units_count) {
    menu.number_controller = menu.units_count - 1;
    ee_store_field(EE_OFF_CONTROLLER_CHOICE, menu.number_controller);
  }
  s_state = UnitHotplugState::Failed;
  s_resultUntilMs = now + RESULT_HOLD_MS;
  DEBUG_W("unit %u not found, units_count reverted to %u", (unsigned)(s_nextIdx + 1), menu.units_count);
}

// Модуль на месте (воздух читается), но термистор нагревателя молчит: обрыв,
// КЗ или не та сборка. Включать камеру нельзя — нагрев остался бы без обратной
// связи. Сообщение отдельное, чтобы не выдавать реальную неисправность за
// «модуль не подключён».
void finishFailedTemp(uint32_t now) {
  menu.units_count = activeUnits();
  ee_store_field(EE_OFF_UNITS_COUNT, menu.units_count);
  if (menu.number_controller >= menu.units_count) {
    menu.number_controller = menu.units_count - 1;
    ee_store_field(EE_OFF_CONTROLLER_CHOICE, menu.number_controller);
  }
  s_state = UnitHotplugState::FailedTemp;
  s_resultUntilMs = now + RESULT_HOLD_MS;
  DEBUG_W("unit %u: heater thermistor not readable, units_count reverted to %u", (unsigned)(s_nextIdx + 1), menu.units_count);
}

} // namespace

void unitHotplugRequest(uint8_t targetUnits, uint8_t prevUnits, uint32_t now) {
  (void)prevUnits; // откатываемся к фактически поднятому, а не к исходному
  s_targetUnits = targetUnits;
  s_state = UnitHotplugState::Waiting;
  beginUnitSearch(activeUnits(), now); // поднимаем камеры по очереди, снизу вверх
  DEBUG_I("waiting for unit %u (target %u, timeout %lus)", (unsigned)(s_nextIdx + 1), (unsigned)targetUnits,
          (unsigned long)(WAIT_TIMEOUT_MS / 1000));
}

void unitHotplugTick(uint32_t now) {
  switch (s_state) {
  case UnitHotplugState::Idle:
    return;

  case UnitHotplugState::Waiting: {
    Sht31Sensor *air = get_air_sensor(s_nextIdx);
    if (!air) {
      finishFailed(now);
      return;
    }

    if (!s_sensorAcked) {
      // Шаг 1: датчик должен подтвердить свой адрес на шине. Проба дешёвая
      // (одна I2C-транзакция), но раз в PROBE_PERIOD_MS — незачем занимать шину.
      if ((int32_t)(now - s_nextProbeMs) >= 0) {
        s_nextProbeMs = now + PROBE_PERIOD_MS;
        if (air->begin()) {
          air->setRateHz(10.0f);
          s_sensorAcked = true;
          s_dataDeadlineMs = now + DATA_WAIT_MS;
        }
      }
    } else if (!s_airReady) {
      // Шаг 2: ждём первое валидное измерение воздуха. Без delay() — тикаем
      // датчик прямо из loop, иначе на всё время поиска встало бы
      // регулирование первой камеры.
      air->tick(now);
      if (air->get().ok) {
        s_airReady = true;
        ThermistorSensor *heat = get_heater_sensor(s_nextIdx);
        if (heat) {
          heat->begin();
          heat->setRateHz(SAMPLE_RATE_HZ);
        }
        s_thermDeadlineMs = now + THERM_WAIT_MS;
      } else if ((int32_t)(now - s_dataDeadlineMs) >= 0) {
        s_sensorAcked = false; // адрес ответил, а данных нет — начинаем сначала
      }
    } else {
      // Шаг 3: термистор нагревателя. Без него камеру не включаем — нагрев
      // остался бы без обратной связи.
      ThermistorSensor *heat = get_heater_sensor(s_nextIdx);
      if (heat) heat->tick(now);
      const bool thermOk = heat && heat->get().ok;

      if (thermOk) {
        if (bringUpUnit(s_nextIdx, now)) {
          setActiveUnits(s_nextIdx + 1); // опрос увидит камеру только теперь
          DEBUG_I("unit %u is up, active units = %u", (unsigned)(s_nextIdx + 1), activeUnits());
          if (activeUnits() >= s_targetUnits) {
            // Портал узнаёт состав камер только из Hello, поэтому переобъявляемся
            // здесь — когда всё запрошенное поднято, а не на каждой камере.
            announceUnitsCount();
            s_state = UnitHotplugState::Success;
            s_resultUntilMs = now + RESULT_HOLD_MS;
            return;
          }
          beginUnitSearch(activeUnits(), now); // следующая камера
          return;
        }
        s_sensorAcked = false; // не удалось поднять — пробуем заново
        s_airReady = false;
      } else if ((int32_t)(now - s_thermDeadlineMs) >= 0) {
        finishFailedTemp(now);
        return;
      }
    }

    if ((int32_t)(now - s_deadlineMs) >= 0) finishFailed(now);
    return;
  }

  case UnitHotplugState::Success:
  case UnitHotplugState::Failed:
  case UnitHotplugState::FailedTemp:
    if ((int32_t)(now - s_resultUntilMs) >= 0) s_state = UnitHotplugState::Idle;
    return;
  }
}

bool unitHotplugBusy() { return s_state != UnitHotplugState::Idle; }

UnitHotplugSnapshot unitHotplugGetSnapshot(uint32_t now) {
  UnitHotplugSnapshot s{};
  s.state = s_state;
  s.visible = (s_state != UnitHotplugState::Idle);
  s.unitNumber = (uint8_t)(s_nextIdx + 1);
  s.unitsCount = activeUnits();

  if (s_state == UnitHotplugState::Waiting) {
    const int32_t leftMs = (int32_t)(s_deadlineMs - now);
    s.remainingSeconds = (leftMs > 0) ? (uint8_t)((leftMs + 999) / 1000) : 0;
  }
  return s;
}
