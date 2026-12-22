#include "session/session_counters.h"

#include <Arduino.h>
#include <EEPROM.h>

#include <algorithm>
#include <stddef.h>
#include <string.h>

#include "menu/menu_eeprom.h"

namespace {

// Счётчики ведутся по камерам: нагреватель, вентилятор и камера у каждого
// юнита свои, поэтому «сколько сушек отработал юнит» — это ресурс железа
// конкретной камеры, а не устройства целиком. Номер, который уезжает в MQTT,
// тоже обязан быть пер-юнитовым: бэкенд считает смену sessionNum при том же
// режиме признаком новой сессии, и общий на всё устройство счётчик рвал бы
// сессию юнита при старте сессии на соседнем.
struct SessionCounters {
  uint16_t drying[NUM_UNITS];
  uint16_t storage[NUM_UNITS];
  uint16_t profile[NUM_UNITS];
};

struct SessionBackupRecord {
  uint32_t magic;
  uint16_t version;
  uint16_t drying[NUM_UNITS];
  uint16_t storage[NUM_UNITS];
  uint16_t profile[NUM_UNITS];
  uint16_t reserved;
  uint32_t checksum;
};

constexpr uint32_t SESSION_BACKUP_MAGIC = 0x434F4F4Cu; // "SCNT"
// v2: счётчики стали пер-юнитовыми, layout записи изменился. Старые v1-бэкапы
// не читаются — вернутся нули, что честнее подставленного мусора.
constexpr uint16_t SESSION_BACKUP_VERSION = 2u;
constexpr size_t SESSION_BACKUP_GUARD_BYTES = 16u;

size_t backupOffset() {
  const size_t len = EEPROM.length();
  if (len < sizeof(SessionBackupRecord)) return 0u;
  return len - sizeof(SessionBackupRecord);
}

bool backupStorageAvailable() {
  const size_t len = EEPROM.length();
  if (len < sizeof(SessionBackupRecord)) return false;
  const size_t off = backupOffset();
  return off >= (size_t)EE_TOTAL_SIZE + SESSION_BACKUP_GUARD_BYTES;
}

uint32_t fnv1a32(const uint8_t *data, size_t len) {
  uint32_t hash = 2166136261u;
  for (size_t i = 0; i < len; ++i) {
    hash ^= data[i];
    hash *= 16777619u;
  }
  return hash;
}

uint32_t calcChecksum(const SessionBackupRecord &rec) { return fnv1a32(reinterpret_cast<const uint8_t *>(&rec), offsetof(SessionBackupRecord, checksum)); }

SessionCounters toCounters(const MenuState &menu) {
  SessionCounters c{};
  for (uint8_t u = 0; u < NUM_UNITS; ++u) {
    c.drying[u] = menu.drying_session_count[u];
    c.storage[u] = menu.storage_session_count[u];
    c.profile[u] = menu.profile_session_count[u];
  }
  return c;
}

void applyCounters(MenuState &menu, const SessionCounters &counters) {
  for (uint8_t u = 0; u < NUM_UNITS; ++u) {
    menu.drying_session_count[u] = counters.drying[u];
    menu.storage_session_count[u] = counters.storage[u];
    menu.profile_session_count[u] = counters.profile[u];
  }
}

bool equals(const SessionCounters &a, const SessionCounters &b) { return memcmp(&a, &b, sizeof(SessionCounters)) == 0; }

bool countersCorrupted(const SessionCounters &counters) {
  for (uint8_t u = 0; u < NUM_UNITS; ++u) {
    if (counters.drying[u] == UINT16_MAX || counters.storage[u] == UINT16_MAX || counters.profile[u] == UINT16_MAX) return true;
  }
  return false;
}

template <typename T> bool putIfChangedNoCommit(uint16_t addr, const T &val) {
  T cur{};
  EEPROM.get(addr, cur);
  if (memcmp(&cur, &val, sizeof(T)) == 0) return false;
  EEPROM.put(addr, val);
  return true;
}

SessionBackupRecord makeBackupRecord(const SessionCounters &counters) {
  SessionBackupRecord rec{};
  rec.magic = SESSION_BACKUP_MAGIC;
  rec.version = SESSION_BACKUP_VERSION;
  for (uint8_t u = 0; u < NUM_UNITS; ++u) {
    rec.drying[u] = counters.drying[u];
    rec.storage[u] = counters.storage[u];
    rec.profile[u] = counters.profile[u];
  }
  rec.reserved = 0u;
  rec.checksum = calcChecksum(rec);
  return rec;
}

bool readBackup(SessionCounters &out) {
  if (!backupStorageAvailable()) return false;
  SessionBackupRecord rec{};
  EEPROM.get((uint16_t)backupOffset(), rec);
  if (rec.magic != SESSION_BACKUP_MAGIC || rec.version != SESSION_BACKUP_VERSION) return false;
  if (rec.checksum != calcChecksum(rec)) return false;
  for (uint8_t u = 0; u < NUM_UNITS; ++u) {
    out.drying[u] = rec.drying[u];
    out.storage[u] = rec.storage[u];
    out.profile[u] = rec.profile[u];
  }
  return true;
}

bool writeBackupNoCommit(const SessionCounters &counters) {
  if (!backupStorageAvailable()) return false;
  const SessionBackupRecord rec = makeBackupRecord(counters);
  return putIfChangedNoCommit((uint16_t)backupOffset(), rec);
}

bool writePrimaryNoCommit(const SessionCounters &counters) {
  bool dirty = false;
  for (uint8_t u = 0; u < NUM_UNITS; ++u) {
    dirty |= putIfChangedNoCommit<uint16_t>(EE_OFF_DRYING_SESSION_COUNT(u), counters.drying[u]);
    dirty |= putIfChangedNoCommit<uint16_t>(EE_OFF_STORAGE_SESSION_COUNT(u), counters.storage[u]);
    dirty |= putIfChangedNoCommit<uint16_t>(EE_OFF_PROFILE_SESSION_COUNT(u), counters.profile[u]);
  }
  return dirty;
}

void commitIfDirty(bool dirty) {
  if (dirty) EEPROM.commit();
}

uint16_t incrementSaturating(uint16_t value) { return value == UINT16_MAX ? UINT16_MAX : (uint16_t)(value + 1u); }

} // namespace

bool sessionCountersRestoreFromBackup(MenuState &menu, bool layoutValid) {
  const SessionCounters menuCounters = toCounters(menu);
  SessionCounters backupCounters{};
  const bool hasBackup = readBackup(backupCounters);

  if (!hasBackup) {
    if (layoutValid && !countersCorrupted(menuCounters)) {
      const bool dirty = writeBackupNoCommit(menuCounters);
      commitIfDirty(dirty);
    }
    return false;
  }

  SessionCounters merged = menuCounters;
  if (!layoutValid || countersCorrupted(menuCounters)) {
    merged = backupCounters;
  } else {
    for (uint8_t u = 0; u < NUM_UNITS; ++u) {
      merged.drying[u] = std::max(menuCounters.drying[u], backupCounters.drying[u]);
      merged.storage[u] = std::max(menuCounters.storage[u], backupCounters.storage[u]);
      merged.profile[u] = std::max(menuCounters.profile[u], backupCounters.profile[u]);
    }
  }

  const bool changedMenu = !equals(merged, menuCounters);
  if (changedMenu) {
    applyCounters(menu, merged);
  }

  if (layoutValid) {
    bool dirty = false;
    dirty |= writePrimaryNoCommit(merged);
    dirty |= writeBackupNoCommit(merged);
    commitIfDirty(dirty);
  }

  return changedMenu;
}

uint16_t sessionCountersIncrement(MenuState &menu, uint8_t unitIndex, SessionCounterKind kind) {
  if (unitIndex >= NUM_UNITS) return 0u;

  SessionCounters counters = toCounters(menu);

  switch (kind) {
  case SessionCounterKind::Drying:
    counters.drying[unitIndex] = incrementSaturating(counters.drying[unitIndex]);
    break;
  case SessionCounterKind::Storage:
    counters.storage[unitIndex] = incrementSaturating(counters.storage[unitIndex]);
    break;
  case SessionCounterKind::Profile:
    counters.profile[unitIndex] = incrementSaturating(counters.profile[unitIndex]);
    break;
  default:
    break;
  }

  applyCounters(menu, counters);

  bool dirty = false;
  dirty |= writePrimaryNoCommit(counters);
  dirty |= writeBackupNoCommit(counters);
  commitIfDirty(dirty);

  switch (kind) {
  case SessionCounterKind::Drying:
    return counters.drying[unitIndex];
  case SessionCounterKind::Storage:
    return counters.storage[unitIndex];
  case SessionCounterKind::Profile:
    return counters.profile[unitIndex];
  default:
    return 0u;
  }
}

uint16_t sessionCountersNumber(const MenuState &menu, uint8_t unitIndex) {
  if (unitIndex >= NUM_UNITS) return 0u;
  return (uint16_t)(menu.drying_session_count[unitIndex] + menu.storage_session_count[unitIndex] + menu.profile_session_count[unitIndex]);
}
