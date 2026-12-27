#pragma once

// Свой ли link подключён. Модуль для сушилки и для iHeater один, а прошивки разные.
// Тип приходит в Hello от link. Старый link тип не сообщает: он считается своим.
// Старшая версия — версия меню. Если у своего link она другая, номера пунктов
// могут не совпасть: до обновления меню и запуск нагрева для него закрыты.
// Без Arduino, чтобы логику можно было проверить на компьютере.

#include <uart/uart_protocol.h>

class LinkIdentity {
public:
  void onHello(idryer::UartDeviceType type, bool sameMajor) {
    foreign_ = type != idryer::UartDeviceType::Unknown && type != idryer::UartDeviceType::Heater;
    mismatch_ = !foreign_ && !sameMajor;
  }
  bool foreign() const { return foreign_; }
  bool mismatch() const { return mismatch_; }
  // Можно ли обмениваться пунктами меню.
  bool menuAllowed() const { return !foreign_ && !mismatch_; }
  // «Стоп» принимаем всегда, от чужого link — только его.
  bool allows(idryer::UartCmdCode cmd) const {
    if (cmd == idryer::UartCmdCode::Stop) return true;
    if (foreign_) return false;
    return !mismatch_ || (cmd != idryer::UartCmdCode::Start && cmd != idryer::UartCmdCode::GetConfig);
  }

private:
  bool foreign_ = false;
  bool mismatch_ = false;
};
