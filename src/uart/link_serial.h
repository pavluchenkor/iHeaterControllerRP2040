#pragma once

// Порт link. Если link не ответил при старте, контроллер ищет его и дальше:
// только слушает, link сам шлёт heartbeat каждые 5 с. Без Arduino, чтобы
// логику можно было проверить на компьютере.

#include <hal/hal_types.h>

class LinkSerial : public idryer::hal::ISerial {
public:
  explicit LinkSerial(idryer::hal::ISerial &port) : port_(port) {}

  // Поиск: ничего не передаём и читаем за проход loop() не больше
  // SEARCH_BYTES_PER_PASS. На входе без link возможны помехи, и ответы на
  // битые кадры задерживали бы нагрев и меню.
  void setSearching(bool searching) { searching_ = searching; }
  bool searching() const { return searching_; }
  void startPass() { budget_ = SEARCH_BYTES_PER_PASS; }

  void begin(uint32_t baudRate) override { port_.begin(baudRate); }
  int available() override {
    const int n = port_.available();
    return searching_ && n > budget_ ? budget_ : n;
  }
  int read() override {
    if (searching_ && budget_ > 0) budget_--;
    return port_.read();
  }
  size_t readBytes(uint8_t *buffer, size_t length) override { return port_.readBytes(buffer, length); }
  size_t write(const uint8_t *buffer, size_t length) override { return searching_ ? length : port_.write(buffer, length); }
  void flush() override {
    if (!searching_) port_.flush();
  }

  static constexpr int SEARCH_BYTES_PER_PASS = 64;

private:
  idryer::hal::ISerial &port_;
  bool searching_ = false;
  int budget_ = SEARCH_BYTES_PER_PASS;
};
