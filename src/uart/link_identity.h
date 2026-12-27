#pragma once

// Свой ли link подключён. Модуль для сушилки и для iHeater один, а прошивки разные.
// Тип приходит в Hello от link. Старый link тип не сообщает: он считается своим.
// Без Arduino, чтобы логику можно было проверить на компьютере.

#include <uart/uart_protocol.h>

class LinkIdentity {
public:
  void onHello(idryer::UartDeviceType type) {
    foreign_ = type != idryer::UartDeviceType::Unknown && type != idryer::UartDeviceType::Heater;
  }
  bool foreign() const { return foreign_; }
  // От чужого link принимаем только «Стоп».
  bool allows(idryer::UartCmdCode cmd) const { return !foreign_ || cmd == idryer::UartCmdCode::Stop; }

private:
  bool foreign_ = false;
};
