#include "Pn5180Bus.h"

#define KASYAK_FINDER 1
#define LOG_LEVEL LOG_LEVEL_INFO
#define LOG_TAG "PN5180BUS"
#include <debug_log.h>

namespace {
void logFramePreview(const char *prefix, const uint8_t *data, size_t len) {
  if (!data || len == 0) return;

  char line[96] = {};
  const size_t previewLen = len < 8 ? len : 8;
  size_t off = 0;
  off += snprintf(line + off, sizeof(line) - off, "%s len=%u data=",
                  prefix, static_cast<unsigned>(len));
  for (size_t i = 0; i < previewLen && off + 4 < sizeof(line); i++) {
    off += snprintf(line + off, sizeof(line) - off, "%s%02X",
                    i ? ":" : "", data[i]);
  }
  if (previewLen < len && off + 4 < sizeof(line)) {
    snprintf(line + off, sizeof(line) - off, "...");
  }
  DEBUG_D("%s", line);
}
} // namespace

Pn5180Bus::Pn5180Bus(SPIClassRP2040 &spi, uint8_t nssPin, uint8_t busyPin,
                     uint8_t rstPin, uint8_t misoPin, uint8_t mosiPin,
                     uint8_t sckPin)
    : _spi(spi), _nssPin(nssPin), _busyPin(busyPin), _rstPin(rstPin),
      _misoPin(misoPin), _mosiPin(mosiPin), _sckPin(sckPin),
      _settings(pn5180::kSpiClockHz, MSBFIRST, SPI_MODE0) {}

bool Pn5180Bus::begin() {
  pinMode(_nssPin, OUTPUT);
  digitalWrite(_nssPin, HIGH);

  // Официальная NxpNfcRdLib включает pull-up на BUSY.
  pinMode(_busyPin, INPUT_PULLUP);
  pinMode(_rstPin, OUTPUT);
  digitalWrite(_rstPin, HIGH);

  if (!_spi.setRX(_misoPin) || !_spi.setTX(_mosiPin) || !_spi.setSCK(_sckPin)) {
    DEBUG_E("invalid SPI pin mapping rx=%u tx=%u sck=%u",
            _misoPin, _mosiPin, _sckPin);
    return false;
  }

  _spi.begin();
  DEBUG_I("SPI ready nss=%u busy=%u rst=%u rx=%u tx=%u sck=%u",
          _nssPin, _busyPin, _rstPin, _misoPin, _mosiPin, _sckPin);
  return true;
}

void Pn5180Bus::hardReset(uint32_t lowMs, uint32_t settleMs) {
  DEBUG_I("hardReset low=%lums settle=%lums",
          static_cast<unsigned long>(lowMs),
          static_cast<unsigned long>(settleMs));
  // Точная последовательность из NxpNfcRdLib:
  // RESET HIGH ~2 ms -> LOW ~2 ms -> HIGH ~2 ms.
  digitalWrite(_rstPin, HIGH);
  delay(settleMs);
  digitalWrite(_rstPin, LOW);
  delay(lowMs);
  digitalWrite(_rstPin, HIGH);
  delay(settleMs);

  // Как в NxpNfcRdLib: до первой SPI-команды проверяем, не включён ли TestBus.
  // В обычном режиме ожидание BUSY=HIGH не требуется.
  select();
  delay(2);
  _testBusEnabled = digitalRead(_busyPin) == HIGH;
  deselect();
  DEBUG_I("TestBus probe enabled=%u", _testBusEnabled ? 1u : 0u);
}

pn5180::Status Pn5180Bus::waitForBusyLevel(bool levelHigh, uint32_t timeoutMs,
                                           const char *phase) const {
  // BUSY-хендшейк чипа — микросекундный (см. knowledge/pn5180_chip.md, п.7).
  // Ожидание с шагом delay(1) давало ~1 мс накладных на каждый SPI-кадр и
  // блокировало main loop на 20-70 мс за один poll.
  const uint32_t startedAtUs = micros();
  const uint32_t timeoutUs = timeoutMs * 1000u;
  const int targetLevel = levelHigh ? HIGH : LOW;
  while (digitalRead(_busyPin) != targetLevel) {
    if (micros() - startedAtUs >= timeoutUs) {
      // Порог достигнут (по умолчанию 500 мс) — чип реально завис, hard reset.
      // Короткие подвисания (<500 мс) сюда не доходят: цикл выходит раньше,
      // как только BUSY освободился, метка не прерывается.
      DEBUG_W("BUSY %s timeout pin=%u waited=%luus target=%s",
              phase ? phase : "state", _busyPin,
              static_cast<unsigned long>(micros() - startedAtUs),
              levelHigh ? "HIGH" : "LOW");
      // только логирование уже наблюдаемого BUSY timeout.
      DEBUG_W("BUSY timeout context operation=%s reg=%s%02X frame=%s frameLen=%u pinLevel=%u",
              _activeOperation ? _activeOperation : "unknown",
              _activeRegisterValid ? "0x" : "--",
              _activeRegister,
              _activeFrame ? _activeFrame : "none",
              static_cast<unsigned>(_activeFrameLen),
              digitalRead(_busyPin) == HIGH ? 1u : 0u);
      return pn5180::Status::BusyTimeout;
    }
    delayMicroseconds(10);
  }
  return pn5180::Status::Ok;
}

pn5180::Status Pn5180Bus::waitUntilReady(uint32_t timeoutMs) const {
  return waitForBusyLevel(false, timeoutMs, "ready");
}

pn5180::Status Pn5180Bus::waitForBusyHigh(uint32_t timeoutMs) const {
  return waitForBusyLevel(true, timeoutMs, "busy-high");
}

pn5180::Status Pn5180Bus::writeFrame(const uint8_t *data, size_t len,
                                     uint32_t timeoutMs) {
  if (!data || len == 0) {
    DEBUG_W("writeFrame invalid args len=%u", static_cast<unsigned>(len));
    return pn5180::Status::InvalidArg;
  }

  _activeFrame = "writeFrame";
  _activeFrameLen = len;
  pn5180::Status st = waitUntilReady(timeoutMs);
  if (st != pn5180::Status::Ok) {
    DEBUG_W("writeFrame wait-before failed st=%u", static_cast<unsigned>(st));
    return st;
  }

  logFramePreview("tx", data, len);

  _spi.beginTransaction(_settings);
  select();
  for (size_t i = 0; i < len; i++) {
    _spi.transfer(data[i]);
  }
  if (_testBusEnabled) (void)waitForBusyHigh(timeoutMs);
  deselect();
  _spi.endTransaction();

  st = waitUntilReady(timeoutMs);
  if (st != pn5180::Status::Ok) {
    DEBUG_W("writeFrame wait-after failed st=%u", static_cast<unsigned>(st));
  }
  return st;
}

pn5180::Status Pn5180Bus::readFrame(uint8_t *data, size_t len,
                                    uint32_t timeoutMs) {
  if (!data || len == 0) {
    DEBUG_W("readFrame invalid args len=%u", static_cast<unsigned>(len));
    return pn5180::Status::InvalidArg;
  }

  _activeFrame = "readFrame";
  _activeFrameLen = len;
  pn5180::Status st = waitUntilReady(timeoutMs);
  if (st != pn5180::Status::Ok) {
    DEBUG_W("readFrame wait-before failed st=%u", static_cast<unsigned>(st));
    return st;
  }

  _spi.beginTransaction(_settings);
  select();
  for (size_t i = 0; i < len; i++) {
    data[i] = _spi.transfer(0x00);
  }
  if (_testBusEnabled) (void)waitForBusyHigh(timeoutMs);
  deselect();
  _spi.endTransaction();

  st = waitUntilReady(timeoutMs);
  if (st != pn5180::Status::Ok) {
    DEBUG_W("readFrame wait-after failed st=%u", static_cast<unsigned>(st));
    return st;
  }

  logFramePreview("rx", data, len);
  return st;
}

void Pn5180Bus::select() {
  digitalWrite(_nssPin, LOW);
}

void Pn5180Bus::deselect() {
  digitalWrite(_nssPin, HIGH);
}
