// sensor/Sht31Sensor.h
#pragma once
#include "sensor/Sensor.h"
#include <Arduino.h>
#include <Wire.h>
#include <SHT31.h>
#include "error/error_post.h"      // post_err_ex, sensor_err_code_for
#include "error/error_defs.h"      // ErrSource/ErrCode/ERRSEV_*
#include "sensor/ThermistorSensor.h" // ThermErr enum для heater
#include "ema_filter.h"              // EmaFilter, ema_filter_init, ema_filter_update

/** Хелпер для печати ошибок **/
static const char* shtErrToStr(int e) {
  switch (e) {
    case 0:  return "OK";
    case 1:  return "NotFound";
    case 2:  return "NoData";
    case 3:  return "ReadFail";
    case 4:  return "OutOfRange";
    default: return "Unknown";
  }
}

/** Коды ошибок SHT31 **/
enum class ShtErr : uint8_t {
  OK          = 0,
  NotFound    = 1,  // begin() не увидел чип
  NoData      = 2,  // dataReady() = false слишком долго
  ReadFail    = 3,  // readData() = false
  OutOfRange  = 4   // температура или влажность вне диапазона
};

class Sht31Sensor : public ISensor {
public:
  Sht31Sensor(uint8_t addr, TwoWire* bus, 
              float minC=-40, float maxC=125, // max. values for T=-40°C … 125°C https://sensirion.com/media/documents/213E6A3B/63A5A569/Datasheet_SHT3x_DIS.pdf
              float minRH=0, float maxRH=100)
  : bus_(bus), dev_(addr, bus), 
    minC_(minC), maxC_(maxC), minRH_(minRH), maxRH_(maxRH) {
    ema_filter_init(&ema_t_, EMA_ALPHA);
    ema_filter_init(&ema_h_, EMA_ALPHA);
  }

  bool begin() override {
    if (!bus_)         {fillError(millis(), ShtErr::NotFound); return false; }  // если шина не передана
    if (!dev_.begin()) {fillError(millis(), ShtErr::NotFound); return false; } // если датчик не откликнулся
    last_ = {};
    dev_.requestData();                    // запустить первое измерение
    return true;                           // всё ок
  }

  void tick(uint32_t now_ms) override {
    const float period_ms = 1000.0f / (rate_hz_ > 0 ? rate_hz_ : 1.0f);
    if ((now_ms - prev_ms_) < period_ms) return;
    prev_ms_ = now_ms;

    if (!dev_.dataReady()) { fillError(now_ms, ShtErr::NoData); return;}

    // Чтение по I2C — единственная настоящая проверка живости датчика:
    // dataReady() лишь смотрит на таймер и отвал не заметит. Одиночная
    // неудача (нет ACK, битый CRC) — это помеха на шине, а не отказ, поэтому
    // считаем их подряд: ошибку поднимаем на READ_FAIL_LIMIT, снимаем только
    // когда счётчик вернётся к нулю, то есть после стольких же удачных чтений.
    // До порога данные не трогаем — держим прошлые, чтобы не рвать телеметрию
    // и не сбрасывать EMA на каждой помехе.
    if (!dev_.readData()) {
      dev_.requestData();                                   // повторить запрос
      if (read_fails_ < READ_FAIL_LIMIT) read_fails_++;
      if (read_fails_ >= READ_FAIL_LIMIT) {
        read_failed_ = true;
        fillError(now_ms, ShtErr::ReadFail);
      }
      return;
    }
    if (read_fails_) read_fails_--;
    if (read_failed_) {
      if (read_fails_) {                                    // ещё не набрали серию удачных
        fillError(now_ms, ShtErr::ReadFail);
        dev_.requestData();
        return;
      }
      read_failed_ = false;                                 // датчик вернулся
    }

    float tC = dev_.getTemperature();
    float h  = dev_.getHumidity();

    // Невалидный сэмпл (вне диапазона / NaN): фильтр НЕ кормим. fillError
    // сбросит EMA — следующий валидный сэмпл станет seed'ом (чистый рестарт).
    if (isnan(tC) || tC < minC_ || tC > maxC_ ||
        isnan(h)  || h  < minRH_ || h  > maxRH_) {
      fillError(now_ms, ShtErr::OutOfRange);
      dev_.requestData();
      return;
    }

    // Валидный сэмпл — EMA. Первый после старта/сбоя seed'ится реальным
    // значением (ema_filter, без прежнего костыля 1.0f/0.1f). Установившееся
    // сглаживание идентично прежнему (alpha=0.7).
    last_.temperature = ema_filter_update(&ema_t_, tC);
    last_.humidity    = ema_filter_update(&ema_h_, h);
    last_.pressure    = NAN;
    last_.ts_ms       = now_ms;
    last_.ok          = true;
    last_.err         = static_cast<int>(ShtErr::OK);

    dev_.requestData(); // новый цикл
  }

  SensorReading get() const override { return last_; }

private:
  void fillError(uint32_t now_ms, ShtErr e) {
    last_.temperature = NAN;
    last_.humidity    = NAN;
    last_.pressure    = NAN;
    last_.ts_ms       = now_ms;
    last_.ok          = false;
    last_.err         = static_cast<int>(e);
    // Сброс EMA: после сбоя/обрыва следующий валидный сэмпл станет seed'ом.
    ema_filter_init(&ema_t_, EMA_ALPHA);
    ema_filter_init(&ema_h_, EMA_ALPHA);
  }

  TwoWire* bus_;
  SHT31    dev_;
  static constexpr uint8_t READ_FAIL_LIMIT = 5;   // ~0.5 с при опросе 10 Гц
  uint8_t  read_fails_  = 0;                      // неудачных чтений подряд (с гистерезисом)
  bool     read_failed_ = false;                  // датчик признан отвалившимся

  float    minC_, maxC_;
  float    minRH_, maxRH_;
  uint32_t prev_ms_ = 0;
  mutable SensorReading last_;

  static constexpr float EMA_ALPHA = 0.7f; // прежний коэффициент сглаживания (динамика ПИД без изменений)
  EmaFilter ema_t_{};  // EMA температуры
  EmaFilter ema_h_{};  // EMA влажности
};