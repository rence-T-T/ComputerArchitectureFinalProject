#include <EEPROM.h>
#include "globals.h"
#include "storage.h"
#include "hardware.h"

void saveAll() {
  tftLoading(F("Saving..."));
  EEPROM.update(0, (uint8_t)EEPROM_MAGIC);
  EEPROM.update(1, (uint8_t)EEPROM_VER);
  int addr = 2;
  for (int i = 0; i < MAX_TEAMS;   i++) { EEPROM.put(addr, T[i]); addr += sizeof(Team);     }
  for (int i = 0; i < MAX_PLAYERS; i++) { EEPROM.put(addr, P[i]); addr += sizeof(Player);   }
  for (int i = 0; i < MAX_HIST;    i++) { EEPROM.put(addr, H[i]); addr += sizeof(MatchRec); }
  EEPROM.update(addr, (uint8_t)histHead); addr++;
  EEPROM.update(addr, histCnt);
  Serial.println(F("[EEPROM] Saved"));
}

void loadAll() {
  tftLoading(F("Loading..."));
  if (EEPROM.read(0) != EEPROM_MAGIC || EEPROM.read(1) != EEPROM_VER) {
    Serial.println(F("[EEPROM] No valid save - starting fresh")); return;
  }
  int addr = 2;
  for (int i = 0; i < MAX_TEAMS;   i++) { EEPROM.get(addr, T[i]); addr += sizeof(Team);     }
  for (int i = 0; i < MAX_PLAYERS; i++) { EEPROM.get(addr, P[i]); addr += sizeof(Player);   }
  for (int i = 0; i < MAX_HIST;    i++) { EEPROM.get(addr, H[i]); addr += sizeof(MatchRec); }
  histHead = (int8_t)EEPROM.read(addr); addr++;
  histCnt  = EEPROM.read(addr);
  Serial.println(F("[EEPROM] Loaded"));
}