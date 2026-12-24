#include "session/session_counters.h"

#include <Arduino.h>
#include <EEPROM.h>

#include <stddef.h>
#include <string.h>

#include "menu/menu_eeprom.h"
#include "menu/menu_ids.h"

namespace {

// Резервная запись в конце EEPROM переживает смену раскладки меню.
// Неполный час хранится только здесь: в меню — целые часы.
struct SessionBackupRecord {
  uint32_t magic;
  uint16_t version;
  uint16_t sessions;
  uint16_t hours;
  uint16_t minutes; // 0..59, неполный час
  uint32_t checksum;
};

constexpr uint32_t SESSION_BACKUP_MAGIC = 0x49485343u; // "IHSC"
constexpr uint16_t SESSION_BACKUP_VERSION = 1u;
constexpr size_t SESSION_BACKUP_GUARD_BYTES = 16u;

uint16_t g_minutes = 0;  // неполный час, минуты
uint32_t g_msAcc = 0;    // неполная минута
uint32_t g_lastMs = 0;
bool g_wasHeating = false;

size_t backupOffset() { return EEPROM.length() - sizeof(SessionBackupRecord); }

bool backupStorageAvailable() {
  const size_t len = EEPROM.length();
  return len >= sizeof(SessionBackupRecord) && backupOffset() >= (size_t)EE_TOTAL_SIZE + SESSION_BACKUP_GUARD_BYTES;
}

uint32_t calcChecksum(const SessionBackupRecord &rec) { // FNV-1a
  const uint8_t *data = reinterpret_cast<const uint8_t *>(&rec);
  uint32_t hash = 2166136261u;
  for (size_t i = 0; i < offsetof(SessionBackupRecord, checksum); ++i) {
    hash ^= data[i];
    hash *= 16777619u;
  }
  return hash;
}

bool readBackup(SessionBackupRecord &rec) {
  if (!backupStorageAvailable()) return false;
  EEPROM.get(backupOffset(), rec);
  return rec.magic == SESSION_BACKUP_MAGIC && rec.version == SESSION_BACKUP_VERSION && rec.checksum == calcChecksum(rec) && rec.minutes < 60;
}

// EEPROM.put/commit на RP2040 пропускают запись, если данные не изменились.
void save(const MenuState &menu) {
  EEPROM.put(EE_OFF_HEAT_SESSION_COUNT, menu.heat_session_count);
  EEPROM.put(EE_OFF_HEAT_HOURS, menu.heat_hours);
  if (backupStorageAvailable()) {
    SessionBackupRecord rec{};
    rec.magic = SESSION_BACKUP_MAGIC;
    rec.version = SESSION_BACKUP_VERSION;
    rec.sessions = menu.heat_session_count;
    rec.hours = menu.heat_hours;
    rec.minutes = g_minutes;
    rec.checksum = calcChecksum(rec);
    EEPROM.put(backupOffset(), rec);
  }
  EEPROM.commit();
}

} // namespace

bool sessionCountersRestoreFromBackup(MenuState &menu, bool layoutValid) {
  SessionBackupRecord rec{};
  if (!readBackup(rec)) return false;

  g_minutes = rec.minutes;
  const uint16_t sessions = (layoutValid && menu.heat_session_count > rec.sessions) ? menu.heat_session_count : rec.sessions;
  const uint16_t hours = (layoutValid && menu.heat_hours > rec.hours) ? menu.heat_hours : rec.hours;
  const bool changed = (sessions != menu.heat_session_count) || (hours != menu.heat_hours);
  menu.heat_session_count = sessions;
  menu.heat_hours = hours;
  return changed;
}

uint16_t sessionCountersIncrement(MenuState &menu) {
  if (menu.heat_session_count < UINT16_MAX) menu.heat_session_count++;
  save(menu);
  return menu.heat_session_count;
}

void sessionCountersTick(MenuState &menu, bool heating, uint32_t nowMs) {
  const uint32_t dt = nowMs - g_lastMs;
  g_lastMs = nowMs;

  if (heating && g_wasHeating) {
    g_msAcc += dt;
    while (g_msAcc >= 60000u) {
      g_msAcc -= 60000u;
      if (++g_minutes >= 60) {
        g_minutes = 0;
        if (menu.heat_hours < UINT16_MAX) menu.heat_hours++;
        save(menu);
      }
    }
  } else if (!heating && g_wasHeating) {
    save(menu);
  }
  g_wasHeating = heating;
}

uint16_t sessionCountersNumber(const MenuState &menu) { return menu.heat_session_count; }

bool isReadOnlyMenuId(uint16_t id) { return id == MENU_HEAT_SESSION_COUNT || id == MENU_HEAT_HOURS; }
