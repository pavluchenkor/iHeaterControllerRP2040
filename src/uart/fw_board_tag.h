#pragma once

// Метка платы внутри файла прошивки. Команда обновления не говорит, для какой
// платы файл, поэтому контроллер ищет метку в самом файле и не ставит прошивку
// без неё: например, прошивку сушилки.
// Без Arduino, чтобы логику можно было проверить на компьютере.

#include <stddef.h>
#include <stdint.h>

#ifndef HW_CTRL
#define HW_CTRL "iheater-r2.0"
#endif

namespace fw_board {

// Поиск идёт вместе с нулём в конце, иначе подошла бы «iheater-r2.01».
// Первая буква не должна повторяться в метке: на этом держится поиск ниже.
inline constexpr char TAG[] = "IDRYER_FW_BOARD=" HW_CTRL;

constexpr bool firstCharUnique() {
  for (size_t i = 1; i < sizeof(TAG); ++i)
    if (TAG[i] == TAG[0]) return false;
  return true;
}
static_assert(firstCharUnique(), "tag search needs a unique first character");

// Файл приходит кусками: метка может попасть на их стык.
class Scanner {
public:
  void reset() {
    matched_ = 0;
    found_ = false;
  }
  void feed(const uint8_t *data, size_t len) {
    for (size_t i = 0; i < len && !found_; ++i) {
      const char c = static_cast<char>(data[i]);
      if (c != TAG[matched_]) matched_ = 0;
      if (c == TAG[matched_]) ++matched_;
      found_ = matched_ == sizeof(TAG);
    }
  }
  bool found() const { return found_; }

private:
  size_t matched_ = 0;
  bool found_ = false;
};

} // namespace fw_board
