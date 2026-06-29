#pragma once
#include <Arduino.h>
#include "types.h"

void pMenu();
void pTeams();
void pDetail(int8_t ti);
void pPick(bool reassign);
void pSections(int8_t pi);
void pGame();
void pLBT();
void pLBP();
void pHist();
void pHistDet(int8_t idx);
void pWin(uint8_t wt);