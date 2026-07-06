#pragma once
#include "globals.h"

int8_t teamCount();
int8_t nthTeam(int8_t n);

// ── PRINTF-FREE STRING BUILDING ─────────────────────────────────
// Each returns a pointer past what it just wrote, so calls chain:
//   char* p = appendStr(buf, name);
//   p = appendStr_P(p, PSTR(" W:"));
//   p = appendInt(p, wins);
char* appendStr(char* dst, const char* src);
char* appendStr_P(char* dst, PGM_P src);
char* appendPadStr(char* dst, const char* src, uint8_t width);      // left-justify string, space-pad right
char* appendInt(char* dst, int val);
char* appendUInt(char* dst, unsigned int val);
char* appendIntPadR(char* dst, int val, uint8_t width);             // right-justify number, space-pad left
char* appendUIntPadL(char* dst, unsigned int val, uint8_t width);   // left-justify number, space-pad right