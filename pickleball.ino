// ================================================================
// PICKLEBALL SCORING SYSTEM — BUTTON + 1.44" TFT PROTOTYPE v4
// Arduino Uno
//
// GAME CONTROLS (buttons, active-LOW via INPUT_PULLUP):
//   Pin 2  : Scroll  - short press = next/scroll   long press = Back
//   Pin 3  : Select  - short press = confirm        long press = finish name entry
//   Pin 6  : Undo
//   Pin 12 : Reset
//   Paddle movement: analog joysticks on A2-A5 (unchanged)
//
// 1.44" ST7735 TFT WIRING:
//   VCC   -> 5V      GND -> GND
//   CS    -> D10     RESET -> D8     A0(DC) -> D9
//   SDA   -> D11 (hardware MOSI)
//   SCK   -> D13 (hardware SCK)
//   LED   -> 5V
//
// HARDWARE SWAP NOTES:
//   pScore()      -> 74HC595 shiftOut (7-seg) - only Serial output kept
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
  Serial.begin(115200);   // kept only to feed pScore() / future 7-seg shift registers
  randomSeed(analogRead(A0));   // unconnected pin noise -> seed for hit-type rolls
  buttonsInit();
  tftInit();
  for (int i = 0; i < MAX_TEAMS;   i++) { T[i].active = false; T[i].p1 = -1; T[i].p2 = -1; }
  for (int i = 0; i < MAX_PLAYERS; i++) { P[i].active = false; }
  for (int i = 0; i < MAX_HIST;    i++) { H[i].valid  = false; }
  loadAll();
  dfInit();
  audio(SND_BOOT);
  pMenu();
}

void loop() {
  if (st == ST_GAME && gRun) {
    if (millis() - lastTick >= BALL_MS) {
      lastTick = millis();
      tickBall();
    }
  }
  pollButtons();
}