#include "helpers.h"
#include <stdlib.h>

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

// ── PRINTF-FREE STRING BUILDING ─────────────────────────────────
char* appendStr(char* dst, const char* src) {
  while ((*dst = *src++)) dst++;
  return dst;
}

char* appendStr_P(char* dst, PGM_P src) {
  char c;
  while ((c = pgm_read_byte(src++))) *dst++ = c;
  *dst = '\0';
  return dst;
}

char* appendPadStr(char* dst, const char* src, uint8_t width) {
  uint8_t n = 0;
  while (src[n]) { dst[n] = src[n]; n++; }
  while (n < width) dst[n++] = ' ';
  dst[n] = '\0';
  return dst + n;
}

char* appendInt(char* dst, int val) {
  itoa(val, dst, 10);
  return dst + strlen(dst);
}

char* appendUInt(char* dst, unsigned int val) {
  utoa(val, dst, 10);
  return dst + strlen(dst);
}

char* appendIntPadR(char* dst, int val, uint8_t width) {
  char tmp[7];
  itoa(val, tmp, 10);
  uint8_t len = strlen(tmp);
  uint8_t i = 0;
  while (len < width && i < (uint8_t)(width - len)) dst[i++] = ' ';
  strcpy(dst + i, tmp);
  return dst + i + len;
}

char* appendUIntPadL(char* dst, unsigned int val, uint8_t width) {
  utoa(val, dst, 10);
  uint8_t len = strlen(dst);
  uint8_t i = len;
  while (i < width) dst[i++] = ' ';
  dst[i] = '\0';
  return dst + i;
}