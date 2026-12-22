#pragma once

#include "Pn5180Defs.h"
#include <Arduino.h>
#include <SPI.h>

class Pn5180Bus {
public:
  Pn5180Bus(SPIClassRP2040 &spi, uint8_t nssPin, uint8_t busyPin, uint8_t rstPin,
            uint8_t misoPin, uint8_t mosiPin, uint8_t sckPin);

  bool begin();
  void hardReset(uint32_t lowMs = pn5180::kResetLowMs,
                 uint32_t settleMs = pn5180::kResetSettleMs);
  void setTestBusEnabled(bool enabled) { _testBusEnabled = enabled; }
  // верхнеуровневый контекст текущей операции, без SPI-действий.
  void setOperationContext(const char *operation) {
    _activeOperation = operation ? operation : "unknown";
    _activeRegisterValid = false;
  }
  // адрес уже запрошенного регистра, без SPI-действий.
  void setRegisterContext(uint8_t address) {
    _activeRegister = address;
    _activeRegisterValid = true;
  }

  pn5180::Status waitUntilReady(uint32_t timeoutMs = pn5180::kBusyTimeoutMs) const;
  pn5180::Status writeFrame(const uint8_t *data, size_t len,
                            uint32_t timeoutMs = pn5180::kBusyTimeoutMs);
  pn5180::Status readFrame(uint8_t *data, size_t len,
                           uint32_t timeoutMs = pn5180::kBusyTimeoutMs);

  pn5180::Status waitForBusyHigh(uint32_t timeoutMs = pn5180::kBusyTimeoutMs) const;
  bool isBusy() const { return digitalRead(_busyPin) == HIGH; }

private:
  SPIClassRP2040 &_spi;
  uint8_t _nssPin;
  uint8_t _busyPin;
  uint8_t _rstPin;
  uint8_t _misoPin;
  uint8_t _mosiPin;
  uint8_t _sckPin;
  bool _testBusEnabled = false;
  // контекст последнего BUSY timeout без дополнительных SPI-команд.
  mutable const char *_activeFrame = "none";
  mutable size_t _activeFrameLen = 0;
  mutable const char *_activeOperation = "unknown";
  mutable uint8_t _activeRegister = 0;
  mutable bool _activeRegisterValid = false;
  SPISettings _settings;

  pn5180::Status waitForBusyLevel(bool levelHigh, uint32_t timeoutMs,
                                  const char *phase) const;
  void select();
  void deselect();
};
