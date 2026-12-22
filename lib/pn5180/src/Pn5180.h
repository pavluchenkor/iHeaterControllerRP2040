#pragma once

#include "Pn5180Bus.h"

class Pn5180 {
public:
  Pn5180(SPIClassRP2040 &spi, uint8_t nssPin, uint8_t busyPin, uint8_t rstPin,
         uint8_t misoPin, uint8_t mosiPin, uint8_t sckPin);

  bool begin();
  void hardReset();

  pn5180::Status readRegister(uint8_t address, uint32_t &value);
  pn5180::Status writeRegister(uint8_t address, uint32_t value);
  pn5180::Status writeRegisterOrMask(uint8_t address, uint32_t mask);
  pn5180::Status writeRegisterAndMask(uint8_t address, uint32_t mask);
  pn5180::Status clearIrqStatus(uint32_t mask = pn5180::IRQ_ALL_CLEARABLE);
  pn5180::Status readEeprom(uint8_t address, uint8_t *data, size_t len);
  // Запись EEPROM персистентна (используется DPC-фиксом и LPCD-конфигурацией).
  pn5180::Status writeEeprom(uint8_t address, const uint8_t *data, size_t len);
  // LPCD (аппаратный автономный детект карты). Сейчас не используется:
  // на рабочей дистанции катушки изменение AGC тонет в шуме (см.
  // knowledge/presence_findings.md, действия 127-130). Оставлено для
  // будущей ревизии PCB с меткой ближе к антенне.
  pn5180::Status configureLpcdOfficialSelfCalibrationOnce();
  pn5180::Status startLpcd(uint16_t wakeupMs);

  pn5180::Status loadRfConfig(uint8_t txConfig, uint8_t rxConfig);
  // prepare Type A 106 kbit/s configuration once before polling.
  pn5180::Status loadTypeA106Config();
  pn5180::Status fieldOn();
  pn5180::Status fieldOff();
  // expose BUSY level for transaction diagnostics.
  bool isBusy() const { return _bus.isBusy(); }
  // Физический IRQ-пин чипа (уровень = есть событие из IRQ_ENABLE).
  // pinMask — какие флаги реально выведены на пин; ожидания других флагов
  // остаются на SPI-опросе с delay(1).
  void setIrqPin(int pin, uint32_t pinMask) {
    _irqPin = pin;
    _irqPinMask = pinMask;
  }
  pn5180::Status setIdle();
  pn5180::Status setTransceive();
  pn5180::Status sendData(const uint8_t *data, size_t len, uint8_t validBits = 0);
  pn5180::Status readData(uint8_t *data, size_t len);

  pn5180::Status inventory(pn5180::InventoryResponse &response,
                           uint32_t timeoutMs = pn5180::kCommandTimeoutMs);
  pn5180::Status pollTypeA(pn5180::TypeAResponse &response,
                           uint32_t timeoutMs = pn5180::kCommandTimeoutMs,
                           bool prepareRf = true);
  // Лёгкий пинг присутствия Type A: только WUPA/REQA → ATQA, без
  // антиколлизии и SELECT; UID не читается.
  pn5180::Status pingTypeA(pn5180::TypeAResponse &response,
                           uint32_t timeoutMs = pn5180::kCommandTimeoutMs);
  pn5180::Status pollTypeB(pn5180::TypeBResponse &response,
                           uint32_t timeoutMs = pn5180::kCommandTimeoutMs);
  pn5180::Status pollTypeF(pn5180::TypeFResponse &response,
                           uint32_t timeoutMs = pn5180::kCommandTimeoutMs);
  pn5180::Status readTypeAPage(uint8_t page, uint8_t *pageData,
                               uint32_t timeoutMs = pn5180::kCommandTimeoutMs);
  pn5180::Status writeTypeAPage(uint8_t page, const uint8_t *pageData,
                                uint32_t timeoutMs = pn5180::kCommandTimeoutMs);
  pn5180::Status getSystemInfo(const uint8_t *uid, pn5180::SystemInfo &info,
                               uint32_t timeoutMs = pn5180::kCommandTimeoutMs);
  pn5180::Status readSingleBlock(const uint8_t *uid, uint8_t blockNo,
                                 uint8_t *blockData, size_t blockSize = 4);
  pn5180::Status readMultipleBlocks(const uint8_t *uid, uint8_t firstBlock,
                                    uint8_t blockCount, uint8_t *data,
                                    size_t blockSize = 4);
  pn5180::Status writeSingleBlock(const uint8_t *uid, uint8_t blockNo,
                                  const uint8_t *blockData, size_t blockSize = 4);

  // MIFARE Classic
  pn5180::Status mifareAuthenticate(const uint8_t *key, uint8_t keyType,
                                    uint8_t blockAddr, const uint8_t *uid4);
  pn5180::Status readMifareBlock(uint8_t blockAddr, uint8_t *data16,
                                 uint32_t timeoutMs = pn5180::kCommandTimeoutMs);
  pn5180::Status writeMifareBlock(uint8_t blockAddr, const uint8_t *data16,
                                  uint32_t timeoutMs = pn5180::kCommandTimeoutMs);

private:
  Pn5180Bus _bus;
  bool _rfFieldEnabled = false;
  bool _recovering = false;
  int _irqPin = -1;
  uint32_t _irqPinMask = 0;

  // Один шаг ожидания IRQ-события внутри циклов transceive/waitForIrq.
  // waitMask — флаги, которые ждёт вызывающий цикл.
  void irqWaitStep(uint32_t waitMask, uint32_t startedAtMs,
                   uint32_t timeoutMs) const;
  // Последний загруженный RF-конфиг — для восстановления поля после
  // recoverBusFault (0xFF = ещё не загружался).
  uint8_t _lastTxConfig = 0xFF;
  uint8_t _lastRxConfig = 0xFF;

  pn5180::Status loadTypeB106Config();
  pn5180::Status loadTypeF212Config();
  pn5180::Status setCrcTx(bool enabled);
  pn5180::Status setCrcRx(bool enabled);
  pn5180::Status setRxParity(bool enabled);
  pn5180::Status sendCommand(pn5180::Command command,
                             const uint8_t *payload = nullptr,
                             size_t payloadLen = 0);
  pn5180::Status waitForIrq(uint32_t mask, uint32_t &irqStatus,
                            uint32_t timeoutMs = pn5180::kCommandTimeoutMs);
  pn5180::Status transceiveRaw(const uint8_t *command, size_t commandLen,
                               pn5180::Iso15693Response &response,
                               uint8_t validBits = 0,
                               bool logTimeout = true,
                               uint32_t timeoutMs = pn5180::kCommandTimeoutMs,
                               bool allowPartialRx = false);
  pn5180::Status transceiveIso15693(const uint8_t *command, size_t commandLen,
                                    pn5180::Iso15693Response &response,
                                    uint32_t timeoutMs = pn5180::kCommandTimeoutMs);
  void recoverBusFault(const char *context);
  static void writeLe32(uint8_t *dst, uint32_t value);
  static uint32_t readLe32(const uint8_t *src);
};
