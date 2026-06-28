#include "helpers.h"

int8_t teamCount() {
  int8_t n = 0;
  for (int i = 0; i < MAX_TEAMS; i++) if (T[i].active) n++;
  return n;
}

int8_t nthTeam(int8_t n) {
  int8_t c = 0;
  for (int i = 0; i < MAX_TEAMS; i++)
    if (T[i].active) { if (c == n) return i; c++; }
  return -1;
}

void sep() { Serial.println(F("================================")); }
void lin() { Serial.println(F("--------------------------------")); }
void clr() { for (int i = 0; i < 20; i++) Serial.println(); }
