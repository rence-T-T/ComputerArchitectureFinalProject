// ================================================================
// PICKLEBALL SCORING SYSTEM — SERIAL + 1.44" TFT PROTOTYPE v3
// Arduino Uno | 115200 baud | Line ending: Newline
//
// GAME CONTROLS:
//   Team A  : W/S = P1 up/down   E/D = P2 up/down   Q = net toggle
//   Team B  : I/K = P3 up/down   O/L = P4 up/down   Y = net toggle
//   Always  : U = Undo   R = Reset
//   Menu    : W/S = nav   E = confirm   B = back
//
// 1.44" ST7735 TFT WIRING:
//   VCC   -> 5V      GND -> GND
//   CS    -> D10     RESET -> D8     A0(DC) -> D9
//   SDA   -> D11 (hardware MOSI)
//   SCK   -> D13 (hardware SCK)
//   LED   -> 5V
//
// HARDWARE SWAP NOTES:
//   pScore()      -> 74HC595 shiftOut
//   pFlags()      -> MCP23017 digitalWrite
//   audio()       -> DFPlayer Mini via SoftwareSerial (D4/D5) 
//   tftDrawGame() -> already real ST7735 draw calls (see hardware.cpp)
//   saveAll/loadAll -> 24LC256 I2C EEPROM
// ================================================================

#include <EEPROM.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include "config.h"
#include "types.h"
#include "globals.h"
#include "helpers.h"
#include "storage.h"
#include "hardware.h"
#include "ui.h"
#include "game.h"
#include "input.h"

void setup() {
  Serial.begin(115200);
  while (!Serial) {}
  randomSeed(analogRead(A0));   // unconnected pin noise -> seed for hit-type rolls
  tftInit();
  for (int i = 0; i < MAX_TEAMS;   i++) { T[i].active = false; T[i].p1 = -1; T[i].p2 = -1; }
  for (int i = 0; i < MAX_PLAYERS; i++) { P[i].active = false; }
  for (int i = 0; i < MAX_HIST;    i++) { H[i].valid  = false; }
  loadAll();
  dfInit();
  audio(F("BOOT"));
  pMenu();
}

void loop() {
  if (st == ST_GAME && gRun) {
    if (millis() - lastTick >= BALL_MS) {
      lastTick = millis();
      tickBall();
    }
  }
  if (!Serial.available()) return;
  char c = Serial.read();

  if (iMode) {
    if (c == '\r') return;
    if (c == '\n') {
      ibuf[ilen] = '\0'; iMode = false; Serial.println(); onText();
    } else if ((c == 8 || c == 127) && ilen > 0) {
      ilen--; Serial.print(F("\b \b"));
    } else if (ilen < NAME_LEN - 1 && c >= 32 && c <= 126) {
      ibuf[ilen++] = c; Serial.print(c);
    }
    return;
  }

  if (c == '\r' || c == '\n') return;
  uint8_t op = fetch(c);
  decode(op);
}