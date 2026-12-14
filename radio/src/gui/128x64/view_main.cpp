/*
 * Copyright (C) OpenTX
 *
 * Based on code named
 *   th9x - http://code.google.com/p/th9x
 *   er9x - http://code.google.com/p/er9x
 *   gruvin9x - http://code.google.com/p/gruvin9x
 *
 * License GPLv2: http://www.gnu.org/licenses/gpl-2.0.html
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#include "opentx.h"

#define BIGSIZE       DBLSIZE
#if defined (PCBTARANIS) || defined(PCBI6X)
  #define LBOX_CENTERX  (LCD_W/4 + 14)
  #define RBOX_CENTERX  (3*LCD_W/4 - 13)
#else
  #define LBOX_CENTERX  (LCD_W/4 + 10)
  #define RBOX_CENTERX  (3*LCD_W/4 - 10)
#endif
#define MODELNAME_X   (2*FW-2)
#define MODELNAME_Y   (0)
#define PHASE_X       (6*FW-2)
#define PHASE_Y       (2*FH)
#define PHASE_FLAGS   0
#define VBATT_X       (6*FW-1)
#define VBATT_Y       (2*FH)
#define VBATTUNIT_Y   (3*FH)
#define REBOOT_X      (2)
#define BAR_HEIGHT    (BOX_WIDTH-1l) // don't remove the l here to force 16bits maths on 9X
#define TRIM_LEN      21
#define TRIM_LH_X     (TRIM_LEN+4)
#define TRIM_LV_X     3
#define TRIM_RV_X     (LCD_W-4)
#define TRIM_RH_X     (LCD_W-TRIM_LEN-5)
#define TRIM_LH_NEG   (TRIM_LH_X+3*FW+1)
#define TRIM_LH_POS   (TRIM_LH_X-4*FW+3)
#define TRIM_RH_NEG   (TRIM_RH_X+3*FW+1)
#define TRIM_RH_POS   (TRIM_RH_X-4*FW+3)
#define RSSSI_X       (30)
#define RSSSI_Y       (31)
#if defined(PCBI6X)
  #define RSSI_MAX      100
#else
  #define RSSI_MAX      105
#endif
#define CLOCK_X       53
#define CLOCK_Y       57


void drawExternalAntennaAndRSSI()
{
#if defined(INTERNAL_MODULE_PXX1) && defined(EXTERNAL_ANTENNA)
  if (isModuleXJT(INTERNAL_MODULE) && isExternalAntennaEnabled()) {
    lcdDrawText(VBATT_X-1, VBATT_Y+8, "E", TINSIZE);
  }
#endif

  if (TELEMETRY_RSSI() > 0) {
    auto warningRSSI = g_model.rfAlarms.warning;
    int8_t value = TELEMETRY_RSSI() - warningRSSI;
    uint8_t step = (RSSI_MAX - warningRSSI) / 4;
    for (uint8_t i = 1; i < 5; i++) {
      if (value > step * (i - 1)) {
        lcdDrawFilledRect(RSSSI_X + i * 4, RSSSI_Y - 2 * i + 1, 3, 2 * i - 1, SOLID, 0);
      }
    }
  }
}

void drawPotsBars()
{
  // Optimization by Mike Blandford
  for (uint8_t x=LCD_W/2 - (NUM_POTS+NUM_SLIDERS-1) * 5 / 2, i=NUM_STICKS; i<NUM_STICKS+NUM_POTS+NUM_SLIDERS; x+=5, i++) {
    if (IS_POT_SLIDER_AVAILABLE(i)) {
      uint8_t len = ((calibratedAnalogs[i]+RESX)*BAR_HEIGHT/(RESX*2))+1l;  // calculate once per loop
      V_BAR(x, LCD_H-8, len);
    }
  }
}

void doMainScreenGraphics()
{
  int16_t calibStickVert = calibratedAnalogs[CONVERT_MODE(1)];
  if (g_model.throttleReversed && CONVERT_MODE(1) == THR_STICK)
    calibStickVert = -calibStickVert;
  drawStick(LBOX_CENTERX, calibratedAnalogs[CONVERT_MODE(0)], calibStickVert);

  calibStickVert = calibratedAnalogs[CONVERT_MODE(2)];
  if (g_model.throttleReversed && CONVERT_MODE(2) == THR_STICK)
    calibStickVert = -calibStickVert;
  drawStick(RBOX_CENTERX, calibratedAnalogs[CONVERT_MODE(3)], calibStickVert);

  drawPotsBars();
}

void displayTrims(uint8_t phase)
{
  static uint8_t x[4] = {TRIM_LH_X, TRIM_LV_X, TRIM_RV_X, TRIM_RH_X};
  static uint8_t vert[4] = {0, 1, 1, 0};

  for (uint8_t i = 0; i < 4; i++) {

    if (getRawTrimValue(phase, i).mode == TRIM_MODE_NONE)
      continue;

    coord_t ym;
    uint8_t stickIndex = CONVERT_MODE(i);
    coord_t xm = x[stickIndex];
    uint8_t att = ROUND;
    int16_t val = getTrimValue(phase, i);

    int16_t dir = val;
    bool exttrim = false;
    if (val < TRIM_MIN || val > TRIM_MAX) {
      exttrim = true;
    }
    val = (val * TRIM_LEN) / TRIM_MAX;
    if (val < -TRIM_LEN) {
      val = -TRIM_LEN;
    }
    else if (val > TRIM_LEN) {
      val = TRIM_LEN;
    }

    if (vert[i]) {
      ym = 31;
      lcdDrawSolidVerticalLine(xm, ym - TRIM_LEN, TRIM_LEN * 2 + 1);
      if (i!=2 || !g_model.thrTrim) {
        lcdDrawSolidVerticalLine(xm-1, ym-1,  3);
        lcdDrawSolidVerticalLine(xm+1, ym-1,  3);
      }
      ym -= val;
      lcdDrawFilledRect(xm-3, ym-3, 7, 7, SOLID, att|ERASE);
      if (dir >= 0) {
        lcdDrawSolidHorizontalLine(xm-1, ym-1,  3);
      }
      if (dir <= 0) {
        lcdDrawSolidHorizontalLine(xm-1, ym+1,  3);
      }
      if (exttrim) {
        lcdDrawSolidHorizontalLine(xm-1, ym,  3);
      }
      if (g_model.displayTrims != DISPLAY_TRIMS_NEVER && dir != 0) {
        if (g_model.displayTrims == DISPLAY_TRIMS_ALWAYS || (trimsDisplayTimer > 0 && (trimsDisplayMask & (1<<i)))) {
          lcdDrawNumber(dir>0 ? 12 : 40, xm-2, -abs(dir/5), TINSIZE|VERTICAL);
        }
      }
    }
    else {
      ym = 60;
      lcdDrawSolidHorizontalLine(xm - TRIM_LEN, ym, TRIM_LEN * 2 + 1);
      lcdDrawSolidHorizontalLine(xm-1, ym-1,  3);
      lcdDrawSolidHorizontalLine(xm-1, ym+1,  3);
      xm += val;
      lcdDrawFilledRect(xm-3, ym-3, 7, 7, SOLID, att|ERASE);
      if (dir >= 0) {
        lcdDrawSolidVerticalLine(xm+1, ym-1,  3);
      }
      if (dir <= 0) {
        lcdDrawSolidVerticalLine(xm-1, ym-1,  3);
      }
      if (exttrim) {
        lcdDrawSolidVerticalLine(xm, ym-1,  3);
      }
      if (g_model.displayTrims != DISPLAY_TRIMS_NEVER && dir != 0) {
        if (g_model.displayTrims == DISPLAY_TRIMS_ALWAYS || (trimsDisplayTimer > 0 && (trimsDisplayMask & (1<<i)))) {
          lcdDrawNumber((stickIndex==0 ? (dir>0 ? TRIM_LH_POS : TRIM_LH_NEG) : (dir>0 ? TRIM_RH_POS : TRIM_RH_NEG)), ym-2, -abs(dir/5), TINSIZE);
        }
      }
    }
    lcdDrawSquare(xm-3, ym-3, 7, att);
  }
}

void displayBattVoltage()
{
#if defined(BATTGRAPH)
  putsVBat(VBATT_X-8, VBATT_Y+1, RIGHT);
  lcdDrawSolidFilledRect(VBATT_X-25, VBATT_Y+9, 21, 5);
  lcdDrawSolidVerticalLine(VBATT_X-4, VBATT_Y+10, 3);
  uint8_t count = GET_TXBATT_BARS();
  for (uint32_t i=0; i<count; i+=2)
    lcdDrawSolidVerticalLine(VBATT_X-24+i, VBATT_Y+10, 3);
  if (!IS_TXBATT_WARNING() || BLINK_ON_PHASE)
    lcdDrawSolidFilledRect(VBATT_X-26, VBATT_Y, 24, 15);
#else
  LcdFlags att = (IS_TXBATT_WARNING() ? BLINK|INVERS : 0) | BIGSIZE;
  putsVBat(VBATT_X-1, VBATT_Y, att|NO_UNIT);
  lcdDrawChar(VBATT_X, VBATTUNIT_Y, 'V');
#endif
}

#define displayVoltageOrAlarm() displayBattVoltage()

#if defined(PCBX7)
  #define EVT_KEY_CONTEXT_MENU           EVT_KEY_LONG(KEY_ENTER)
  #define EVT_KEY_NEXT_VIEW              EVT_KEY_BREAK(KEY_PAGE)
  #define EVT_KEY_NEXT_PAGE              EVT_ROTARY_RIGHT
  #define EVT_KEY_PREVIOUS_PAGE          EVT_ROTARY_LEFT
  #define EVT_KEY_MODEL_MENU             EVT_KEY_BREAK(KEY_MENU)
  #define EVT_KEY_GENERAL_MENU           EVT_KEY_LONG(KEY_MENU)
  #define EVT_KEY_TELEMETRY              EVT_KEY_LONG(KEY_PAGE)
#elif defined(PCBXLITE)
  #define EVT_KEY_CONTEXT_MENU           EVT_KEY_LONG(KEY_ENTER)
  #define EVT_KEY_PREVIOUS_VIEW          EVT_KEY_BREAK(KEY_UP)
  #define EVT_KEY_NEXT_VIEW              EVT_KEY_BREAK(KEY_DOWN)
  #define EVT_KEY_NEXT_PAGE              EVT_KEY_BREAK(KEY_RIGHT)
  #define EVT_KEY_PREVIOUS_PAGE          EVT_KEY_BREAK(KEY_LEFT)
  #define EVT_KEY_MODEL_MENU             EVT_KEY_LONG(KEY_RIGHT)
  #define EVT_KEY_GENERAL_MENU           EVT_KEY_LONG(KEY_LEFT)
  #define EVT_KEY_TELEMETRY              EVT_KEY_LONG(KEY_DOWN)
  #define EVT_KEY_STATISTICS             EVT_KEY_LONG(KEY_UP)
#else
  #define EVT_KEY_CONTEXT_MENU           EVT_KEY_BREAK(KEY_MENU)
  #define EVT_KEY_PREVIOUS_VIEW          EVT_KEY_BREAK(KEY_UP)
  #define EVT_KEY_NEXT_VIEW              EVT_KEY_BREAK(KEY_DOWN)
  #define EVT_KEY_NEXT_PAGE              EVT_KEY_BREAK(KEY_RIGHT)
  #define EVT_KEY_PREVIOUS_PAGE          EVT_KEY_BREAK(KEY_LEFT)
  #if defined(PCBI6X)
    #define EVT_KEY_GENERAL_MENU           EVT_KEY_LONG(KEY_RIGHT)
    #define EVT_KEY_MODEL_MENU             EVT_KEY_LONG(KEY_MENU)
  #else
    #define EVT_KEY_GENERAL_MENU           EVT_KEY_LONG(KEY_LEFT)
    #define EVT_KEY_MODEL_MENU             EVT_KEY_LONG(KEY_RIGHT)
    #define EVT_KEY_LAST_MENU              EVT_KEY_LONG(KEY_MENU)
  #endif
  #define EVT_KEY_TELEMETRY              EVT_KEY_LONG(KEY_DOWN)
  #define EVT_KEY_STATISTICS             EVT_KEY_LONG(KEY_UP)
#endif

void onMainViewMenu(const char *result)
{
  if (result == STR_RESET_TIMER1) {
    timerReset(0);
  }
  else if (result == STR_RESET_TIMER2) {
    timerReset(1);
  }
#if TIMERS > 2
  else if (result == STR_RESET_TIMER3) {
    timerReset(2);
  }
#endif
#if defined(SDCARD)
  else if (result == STR_VIEW_NOTES) {
    pushModelNotes();
  }
#endif
  else if (result == STR_RESET_SUBMENU) {
    POPUP_MENU_START(onMainViewMenu, 5, STR_RESET_FLIGHT, STR_RESET_TIMER1, STR_RESET_TIMER2, STR_RESET_TIMER3, STR_RESET_TELEMETRY);
  }
#if defined(TELEMETRY_FRSKY)
  else if (result == STR_RESET_TELEMETRY) {
    telemetryReset();
  }
#endif
  else if (result == STR_RESET_FLIGHT) {
    flightReset();
  }
  else if (result == STR_STATISTICS) {
    chainMenu(menuStatisticsView);
  }
#if defined(PWR_BUTTON_SWITCH) && !defined(PWR_BUTTON_EMULATED)
  else if (result == STR_SAVEALLDATA) {
    watchdogSuspend(200); // 2s
    saveAllData();
  }
#endif
#if !defined(PCBI6X)
  else if (result == STR_ABOUT_US) {
    chainMenu(menuAboutView);
  }
#endif
}
// Rysowanie małych ikonek (dynamiczna bateria TX, 4 słupki sygnału RX)
void drawSmallIcons()
{
  // 1. Dynamiczna ikonka baterii radia TX (X: 64..75, Y: 0..5)
  lcdDrawRect(64, 0, 10, 6);
  lcdDrawSolidFilledRect(74, 1, 2, 4); // Biegun +
  int bars = (g_vbat100mV - 42) / 2;   // 4.2V..5.8V -> 0..8 pionowych kresek
  if (bars < 0) bars = 0;
  if (bars > 8) bars = 8;
  for (int i = 0; i < bars; i++) {
    lcdDrawSolidVerticalLine(65 + i, 1, 4);
  }

  // 2. 4 wzrastające kreski sygnału RX (X: 101..107, Y: 0..5)
  lcdDrawSolidVerticalLine(101, 3, 3);
  lcdDrawSolidVerticalLine(103, 2, 4);
  lcdDrawSolidVerticalLine(105, 1, 5);
  lcdDrawSolidVerticalLine(107, 0, 6);
}

// Rysowanie nowej łódki z pełnymi dziobami, krzyżykami światełek, pełną klapą i promieniami LED
void drawBaitBoat(bool klapaZamknieta, bool ledWlaczone)
{
  // --- DZIOBY PŁYWAKÓW I KRZYŻYKI ŚWIATEŁEK (1:1 z bitmapy Lopaka, Y: 14..22) ---
  // Lewy pływak - dziób i zewnętrzna krawędź (X: 51..57)
  lcdDrawPoint(53, 14); lcdDrawPoint(54, 14);
  lcdDrawPoint(52, 15); lcdDrawPoint(55, 15);
  lcdDrawPoint(52, 16); lcdDrawPoint(55, 16);
  lcdDrawPoint(51, 17); lcdDrawPoint(56, 17);
  lcdDrawPoint(51, 18); lcdDrawPoint(56, 18);
  lcdDrawPoint(51, 19); lcdDrawPoint(54, 19); lcdDrawPoint(57, 19);
  lcdDrawPoint(51, 20); lcdDrawPoint(53, 20); lcdDrawPoint(54, 20); lcdDrawPoint(55, 20); lcdDrawPoint(57, 20);
  lcdDrawPoint(51, 21); lcdDrawPoint(54, 21); lcdDrawPoint(57, 21);
  lcdDrawPoint(51, 22); lcdDrawPoint(56, 22); lcdDrawPoint(57, 22);

  // Prawy pływak - dziób i zewnętrzna krawędź (X: 71..77)
  lcdDrawPoint(74, 14); lcdDrawPoint(75, 14);
  lcdDrawPoint(73, 15); lcdDrawPoint(76, 15);
  lcdDrawPoint(73, 16); lcdDrawPoint(76, 16);
  lcdDrawPoint(72, 17); lcdDrawPoint(77, 17);
  lcdDrawPoint(72, 18); lcdDrawPoint(77, 18);
  lcdDrawPoint(71, 19); lcdDrawPoint(74, 19); lcdDrawPoint(77, 19);
  lcdDrawPoint(71, 20); lcdDrawPoint(73, 20); lcdDrawPoint(74, 20); lcdDrawPoint(75, 20); lcdDrawPoint(77, 20);
  lcdDrawPoint(71, 21); lcdDrawPoint(74, 21); lcdDrawPoint(77, 21);
  lcdDrawPoint(71, 22); lcdDrawPoint(72, 22); lcdDrawPoint(77, 22);

  // --- BURTY PŁYWAKÓW (ciągłe linie bez dziur) ---
  lcdDrawSolidVerticalLine(51, 17, 31); // Lewy pływak zewn. (Y: 17..47)
  lcdDrawSolidVerticalLine(56, 23, 25); // Lewy pływak wewn. (Y: 23..47)
  lcdDrawSolidVerticalLine(72, 23, 25); // Prawy pływak wewn. (Y: 23..47)
  lcdDrawSolidVerticalLine(77, 17, 31); // Prawy pływak zewn. (Y: 17..47)

  // --- POKŁAD I RUFA ---
  lcdDrawSolidHorizontalLine(56, 23, 16); // Przednia belka pokładu (X: 56..71)
  lcdDrawSolidHorizontalLine(57, 47, 15); // Tylna belka pokładu (X: 57..71)

  // --- SILNIKI / RUFA PŁYWAKÓW ---
  lcdDrawSolidHorizontalLine(52, 48, 4);
  lcdDrawSolidHorizontalLine(52, 49, 4);
  lcdDrawSolidHorizontalLine(73, 48, 4);
  lcdDrawSolidHorizontalLine(73, 49, 4);

  // --- CENTRALNA KOMORA ZANĘTOWA (obrys 13x19 px, X: 58..70, Y: 25..43) ---
  lcdDrawRect(58, 25, 13, 19);
  if (klapaZamknieta) {
    // Pełne wypełnienie całego wnętrza komory (11x17 px, bez marginesu)
    lcdDrawSolidFilledRect(59, 26, 11, 17);
  }

  // --- 3 KRESKI ŚWIATEŁ LED PO LEWEJ I PRAWEJ (tylko gdy LED:ON) ---
  if (ledWlaczone) {
    // 3 promienie z lewej strony (dokładne współrzędne z Lopaka)
    lcdDrawLine(47, 16, 49, 17);
    lcdDrawLine(47, 19, 49, 19);
    lcdDrawLine(47, 22, 49, 21);

    // 3 promienie z prawej strony (dokładne współrzędne z Lopaka)
    lcdDrawLine(81, 16, 79, 17);
    lcdDrawLine(81, 19, 79, 19);
    lcdDrawLine(81, 22, 79, 21);
  }
}

// Ikonka domku przy dystansie HOME (9x8 px, X: 91, Y: 13)
void drawHomeIcon(coord_t x, coord_t y)
{
  lcdDrawPoint(x + 4, y + 0);
  lcdDrawSolidHorizontalLine(x + 3, y + 1, 3);
  lcdDrawSolidHorizontalLine(x + 2, y + 2, 5);
  lcdDrawSolidHorizontalLine(x + 1, y + 3, 7);
  lcdDrawSolidHorizontalLine(x + 0, y + 4, 9);
  lcdDrawSolidHorizontalLine(x + 1, y + 5, 7);
  lcdDrawSolidHorizontalLine(x + 1, y + 6, 2);
  lcdDrawSolidHorizontalLine(x + 6, y + 6, 2);
  lcdDrawSolidHorizontalLine(x + 1, y + 7, 2);
  lcdDrawSolidHorizontalLine(x + 6, y + 7, 2);
}

// Ikonka akumulatora łódki (11x8 px, X: 90, Y: 32)
void drawBatteryIcon(coord_t x, coord_t y)
{
  lcdDrawSolidHorizontalLine(x + 2, y + 0, 2);
  lcdDrawSolidHorizontalLine(x + 7, y + 0, 2);
  lcdDrawRect(x, y + 1, 11, 7);
  lcdDrawSolidHorizontalLine(x + 2, y + 4, 3);
  lcdDrawSolidVerticalLine(x + 3, y + 3, 3);
  lcdDrawSolidHorizontalLine(x + 7, y + 4, 2);
}

// Ikonka prędkościomierza (9x7 px, X: 91, Y: 52)
void drawSpeedIcon(coord_t x, coord_t y)
{
  lcdDrawSolidHorizontalLine(x + 2, y + 0, 5);
  lcdDrawPoint(x + 1, y + 1); lcdDrawPoint(x + 4, y + 1); lcdDrawPoint(x + 7, y + 1);
  lcdDrawPoint(x + 0, y + 2); lcdDrawPoint(x + 2, y + 2); lcdDrawPoint(x + 6, y + 2); lcdDrawPoint(x + 8, y + 2);
  lcdDrawPoint(x + 0, y + 3); lcdDrawPoint(x + 3, y + 3); lcdDrawPoint(x + 8, y + 3);
  lcdDrawPoint(x + 0, y + 4); lcdDrawPoint(x + 4, y + 4); lcdDrawPoint(x + 5, y + 4); lcdDrawPoint(x + 8, y + 4);
  lcdDrawPoint(x + 0, y + 5); lcdDrawPoint(x + 1, y + 5); lcdDrawPoint(x + 4, y + 5); lcdDrawPoint(x + 5, y + 5); lcdDrawPoint(x + 7, y + 5); lcdDrawPoint(x + 8, y + 5);
  lcdDrawPoint(x + 1, y + 6); lcdDrawPoint(x + 7, y + 6);
}

// Główny ekran Aras Fishboat z pełną telemetrią
void displayArasFishboatScreen()
{
  lcdClear();

  // --- ODCZYT CZUJNIKÓW Z TELEMETRII ---
  // Nr 8 na liście w radiu -> indeks 7 (Sats)
  int sats    = isTelemetryFieldAvailable(7) ? telemetryItems[7].value : 0;
  int rssiVal = TELEMETRY_RSSI();

  // ==========================================
  // 1. GÓRNY PASEK STATUSU (Y: 0..6, linia na Y=7)
  // ==========================================
  lcdDrawSizedText(1, 0, g_model.header.name, LEN_MODEL_NAME, ZCHAR);
  drawSmallIcons();

  // Sekcja 1: Satelity "S:" + dynamiczna wartość z czujnika nr 8 (indeks 7)
  lcdDrawText(42, 0, "S:", SMLSIZE);
  lcdDrawNumber(lcdLastRightPos, 0, sats, SMLSIZE | LEFT);

  // Sekcja 2: Napięcie baterii radia TX obok ikony baterii
  putsVBat(79, 0, SMLSIZE | LEFT);

  // Sekcja 3: Dynamiczny zasięg RX w % obok 4 kresek
  lcdDrawNumber(111, 0, rssiVal, SMLSIZE | LEFT);
  lcdDrawText(lcdLastRightPos, 0, "%", SMLSIZE);

  // Linia pozioma oddzielająca pasek statusu (Y = 7)
  lcdDrawSolidHorizontalLine(0, 7, LCD_W);

  // Linie pionowe dzielące ekran na 3 kolumny (X = 41 i X = 87)
  lcdDrawSolidVerticalLine(41, 8, LCD_H - 8);
  lcdDrawSolidVerticalLine(87, 8, LCD_H - 8);

  // ==========================================
  // 2. LEWA KOLUMNA (ŁOWISKO, PUNKT - wyśrodkowane w X: 0..40)
  // ==========================================
  int16_t lowisko = g_model.flightModeData[0].gvars[0];
  int16_t punkt   = g_model.flightModeData[0].gvars[1];
  if (lowisko < 0) { lowisko = 0; g_model.flightModeData[0].gvars[0] = 0; }
  else if (lowisko > 9) { lowisko = 9; g_model.flightModeData[0].gvars[0] = 9; }
  if (punkt < 0) { punkt = 0; g_model.flightModeData[0].gvars[1] = 0; }
  else if (punkt > 9) { punkt = 9; g_model.flightModeData[0].gvars[1] = 9; }

  // Pozioma linia oddzielająca ŁOWISKO od PUNKT (Y = 37)
  lcdDrawSolidHorizontalLine(0, 37, 41);

  // Sekcja ŁOWISKO (wyśrodkowany napis i pojedyncza cyfra)
  const char* lowiskoLbl = "LOWISKO";
  uint8_t lowiskoW = getTextWidth(lowiskoLbl, strlen(lowiskoLbl), SMLSIZE);
  lcdDrawText(20 - (lowiskoW / 2), 12, lowiskoLbl, SMLSIZE);
  lcdDrawNumber(17, 21, lowisko, MIDSIZE | LEFT);

  // Sekcja PUNKT (wyśrodkowany napis i pojedyncza cyfra)
  const char* punktLbl = "PUNKT";
  uint8_t punktW = getTextWidth(punktLbl, strlen(punktLbl), SMLSIZE);
  lcdDrawText(20 - (punktW / 2), 42, punktLbl, SMLSIZE);
  lcdDrawNumber(17, 51, punkt, MIDSIZE | LEFT);

  // ==========================================
  // 3. ŚRODKOWA KOLUMNA (ŁÓDKA, ŚWIATŁA LED, TRYB)
  // ==========================================
  bool klapaZamknieta = (channelOutputs[5] <= 0);
  bool ledWlaczone    = (channelOutputs[7] > 0);

  drawBaitBoat(klapaZamknieta, ledWlaczone);

  // Tryb pracy na dole (SWC / CH5)
  const char* trybText = "RECZNY";
  int ch5 = channelOutputs[4];
  if (ch5 < -300) {
    trybText = "RECZNY";
  } else if (ch5 <= 300) {
    trybText = "ZAPIS";
  } else {
    trybText = "AUTO";
  }
  uint8_t textWidth = getTextWidth(trybText, strlen(trybText), BOLD);
  lcdDrawText(64 - (textWidth / 2), 54, trybText, BOLD);

  // ==========================================
  // 4. PRAWA KOLUMNA (DOMEK/HOME, AKUMULATOR A3, PRĘDKOŚĆ)
  // ==========================================
  lcdDrawSolidHorizontalLine(88, 26, LCD_W - 88);
  lcdDrawSolidHorizontalLine(88, 45, LCD_W - 88);

  // Sekcja 1: Domek + Dystans HOME (nr 27 na liście -> indeks 26)
  drawHomeIcon(91, 13);
  if (g_model.telemetrySensors[26].label[0] != 0) {
    drawSensorCustomValue(103, 15, 26, SMLSIZE | LEFT);
  } else {
    lcdDrawText(103, 15, "---", SMLSIZE);
  }

  // Sekcja 2: Akumulator + Napięcie baterii łódki A3 (nr 11 na liście -> indeks 10)
  drawBatteryIcon(90, 32);
  if (g_model.telemetrySensors[10].label[0] != 0) {
    drawSensorCustomValue(104, 34, 10, SMLSIZE | LEFT);
  } else {
    lcdDrawText(104, 34, "---", SMLSIZE);
  }

  // Sekcja 3: Prędkościomierz + Prędkość łódki GSpd (nr 2 na liście -> indeks 1)
  drawSpeedIcon(91, 52);
  if (g_model.telemetrySensors[1].label[0] != 0) {
    drawSensorCustomValue(102, 53, 1, SMLSIZE | LEFT);
  } else {
    lcdDrawText(102, 53, "---", SMLSIZE);
  }
}

void menuMainView(event_t event)
{
  uint8_t view = g_eeGeneral.view;
  uint8_t view_base = view & 0x0f;

  #define CHANNELS_PAGES ((MAX_OUTPUT_CHANNELS + 8 - 1) / 8)
  #define CHANNELS_SEGMENT_WIDTH (54 / CHANNELS_PAGES)

  switch (event) {
    case EVT_ENTRY:
      killEvents(KEY_EXIT);
      killEvents(KEY_UP);
      killEvents(KEY_DOWN);
      break;

    /* TODO if timer2 is OFF, it's possible to use this timer2 as in er9x...
    case EVT_KEY_BREAK(KEY_MENU):
      if (view_base == VIEW_TIMER2) {
        Timer2_running = !Timer2_running;
        AUDIO_KEY_PRESS();
      }
    break;
    */

    case EVT_KEY_NEXT_PAGE:
    // case EVT_KEY_PREVIOUS_PAGE: // PCBI6X: KEY_LEFT not present
            if (view_base == VIEW_INPUTS)
              g_eeGeneral.view ^= ALTERNATE_VIEW;
            else
              g_eeGeneral.view = (g_eeGeneral.view + (CHANNELS_PAGES*ALTERNATE_VIEW) + ((event==EVT_KEY_PREVIOUS_PAGE) ? -ALTERNATE_VIEW : ALTERNATE_VIEW)) % (CHANNELS_PAGES*ALTERNATE_VIEW);
      break;

    case EVT_KEY_CONTEXT_MENU:
      killEvents(event);
#if defined(PCBI6X)
      if (view_base == VIEW_CHAN_MONITOR) break;
#endif

#if defined(PWR_BUTTON_SWITCH) && !defined(PWR_BUTTON_EMULATED)
      POPUP_MENU_START(onMainViewMenu, 3, STR_SAVEALLDATA, STR_RESET_SUBMENU, STR_STATISTICS);
#else
      POPUP_MENU_START(onMainViewMenu, 2, STR_RESET_SUBMENU, STR_STATISTICS);
#endif
      break;

#if MENUS_LOCK != 2 /*no menus*/
#if defined(EVT_KEY_LAST_MENU)
    case EVT_KEY_LAST_MENU:
      pushMenu(lastPopMenu());
      killEvents(event);
      break;
#endif

    CASE_EVT_ROTARY_BREAK
    case EVT_KEY_MODEL_MENU:
      pushMenu(menuModelSelect);
      killEvents(event);
      break;

    CASE_EVT_ROTARY_LONG
    case EVT_KEY_GENERAL_MENU:
      pushMenu(menuTabGeneral[0]);
      killEvents(event);
      break;
#endif

#if defined(EVT_KEY_PREVIOUS_VIEW)
      // TODO try to split those 2 cases on 9X
    case EVT_KEY_PREVIOUS_VIEW:
    case EVT_KEY_NEXT_VIEW:
      // TODO try to split those 2 cases on 9X
      g_eeGeneral.view = (event == EVT_KEY_PREVIOUS_VIEW ? (view_base == VIEW_COUNT - 1 ? 0 : view_base + 1) : (view_base == 0 ? VIEW_COUNT - 1 : view_base - 1));
      // storageDirty(EE_GENERAL); // do not immediate store view change to prevent eeprom wear
      break;
#else
    case EVT_KEY_NEXT_VIEW:
      g_eeGeneral.view = (view_base == 0 ? VIEW_COUNT - 1 : view_base - 1);
      // storageDirty(EE_GENERAL); // do not immediate store view change to prevent eeprom wear
      break;
#endif

#if defined(EVT_KEY_STATISTICS)
    case EVT_KEY_STATISTICS:
      chainMenu(menuStatisticsView);
      killEvents(event);
      break;
#endif

    case EVT_KEY_TELEMETRY:
#if defined(TELEMETRY_FRSKY)
      chainMenu(menuViewTelemetry);
#else
      chainMenu(menuStatisticsDebug);
#endif
      killEvents(event);
      break;

    case EVT_KEY_FIRST(KEY_EXIT):
#if defined(GVARS) && !defined(PCBSTD)
      if (gvarDisplayTimer > 0) {
        gvarDisplayTimer = 0;
      }
#endif
      break;
  }
   if (view_base == 0) {
    displayArasFishboatScreen();
    return;
  }
  switch (view_base) {
    case VIEW_CHAN_MONITOR:
      menuChannelsViewCommon(event);
      break;
    case VIEW_OUTPUTS_VALUES:
    case VIEW_OUTPUTS_BARS:
      // scroll bar
      lcdDrawHorizontalLine(38, 34, 54, DOTTED);
      lcdDrawSolidHorizontalLine(38 + (g_eeGeneral.view / ALTERNATE_VIEW) * CHANNELS_SEGMENT_WIDTH, 34, CHANNELS_SEGMENT_WIDTH, SOLID);
      for (uint32_t i=0; i<8; i++) {
        uint8_t x0, y0;
        uint8_t chan = 8 * (g_eeGeneral.view / ALTERNATE_VIEW) + i;
        int16_t val = channelOutputs[chan];

        if (view_base == VIEW_OUTPUTS_VALUES) {
          x0 = (i % 4 * 9 + 3) * FW / 2;
          y0 = i / 4 * FH + 40;
          drawChannelValue(x0 + 4 * FW, y0, chan, val, RIGHT);
        }
        else {
          constexpr coord_t WBAR2 =  (50/2);
          x0 = i<4 ? LCD_W/4+2 : LCD_W*3/4-2;
          y0 = 38+(i%4)*5;

          const uint16_t lim = (g_model.extendedLimits ? (512 * (long)LIMIT_EXT_PERCENT / 100) : 512) * 2;
          int8_t len = (abs(val) * WBAR2 + lim/2) / lim;

          if (len>WBAR2)
            len = WBAR2; // prevent bars from going over the end - comment for debugging
          lcdDrawHorizontalLine(x0-WBAR2, y0, WBAR2*2+1, DOTTED);
          lcdDrawSolidVerticalLine(x0, y0-2,5 );
          if (val > 0)
            x0 += 1;
          else
            x0 -= len;
          lcdDrawSolidHorizontalLine(x0, y0+1, len);
          lcdDrawSolidHorizontalLine(x0, y0-1, len);
        }
      }
      break;

    case VIEW_TIMER2:
      drawTimerWithMode(87, 5 * FH, 1, RIGHT | DBLSIZE);
      break;

    case VIEW_INPUTS:
      if (view == VIEW_INPUTS) {
        // Sticks + Pots
        doMainScreenGraphics();

        // Switches
#if defined(PCBTARANIS)
        uint8_t switches = min((int)NUM_SWITCHES, 6);
        for (int i = 0; i < switches; ++i) {
          if (SWITCH_EXISTS(i)) {
            uint8_t x = 2 * FW - 2, y = 4 * FH + i * FH + 1;
            if (i >= switches / 2) {
              x = 16 * FW + 1;
              y -= (switches / 2) * FH;
            }
            getvalue_t val = getValue(MIXSRC_FIRST_SWITCH + i);
            getvalue_t sw = ((val < 0) ? 3 * i + 1 : ((val == 0) ? 3 * i + 2 : 3 * i + 3));
            drawSwitch(x, y, sw, 0, false);
          }
        }
#elif defined(PCBI6X)
        static const uint8_t x[NUM_SWITCHES] = {2 * FW - 2, 2 * FW - 2, 16 * FW + 1, 16 * FW + 1, 2 * FW - 2, 16 * FW + 1};
        static const uint8_t y[NUM_SWITCHES] = {4 * FH + 1, 5 * FH + 1,  4 * FH + 1,  5 * FH + 1, 6 * FH + 1,  6 * FH + 1};
        uint8_t switches = min((int)NUM_SWITCHES, 6);
        for (int i = 0; i < switches; ++i) {
          if (SWITCH_EXISTS(i)) {
            getvalue_t val = getValue(MIXSRC_FIRST_SWITCH + i);
            getvalue_t sw = ((val < 0) ? 3 * i + 1 : ((val == 0) ? 3 * i + 2 : 3 * i + 3));
            drawSwitch(x[i], y[i], sw, 0, false);
          }
        }
#endif
      }
      else {
        // Logical Switches
        uint8_t index = 0;
        uint8_t y = LCD_H - 20;
        const uint8_t LINE_WIDTH = 6;
        const uint8_t LINE_MARGIN = 1;
        // for (uint8_t line = 0; line < 2; line++) {
          for (uint8_t column = 0; column < MAX_LOGICAL_SWITCHES; column++) {
            int8_t len = getSwitch(SWSRC_SW1 + index) ? 10 : 1;
            uint8_t x = (16 + (LINE_WIDTH + LINE_MARGIN) * column);
            lcdDrawFilledRect(x - 1, y - len, LINE_WIDTH, len, SOLID, 0);
            index++;
          }
        // }
      }
      break;
  }

  if (view_base != VIEW_CHAN_MONITOR) {
    // Flight Mode Name
    uint8_t mode = mixerCurrentFlightMode;
    lcdDrawSizedText(PHASE_X, PHASE_Y, g_model.flightModeData[mode].name, sizeof(g_model.flightModeData[mode].name), ZCHAR | PHASE_FLAGS);

    // Model Name
    putsModelName(MODELNAME_X, MODELNAME_Y, g_model.header.name, g_eeGeneral.currModel, BIGSIZE);

    // Main Voltage (or alarm if any)
    displayVoltageOrAlarm();

    // Timer 1
    drawTimerWithMode(125, 2 * FH, 0, RIGHT | DBLSIZE);

    // Trims sliders
    displayTrims(mode);

    // RSSI gauge / external antenna
    drawExternalAntennaAndRSSI();

    // And ! in case of unexpected shutdown
    if (isAsteriskDisplayed()) {
      lcdDrawChar(REBOOT_X, 1, '!', INVERS | BLINK);
    }

#if defined(PWR_BUTTON_SWITCH) && !defined(PWR_BUTTON_EMULATED)
    // Add square icon in case of pending or ongoing eeprom write
    if (storageDirtyMsk || eepromIsWriting()) {
      lcdDrawRect(REBOOT_X + 2, 0 * FH, 4, 4);
    }
#endif
  }

#if defined(GVARS)
  if (gvarDisplayTimer > 0) {
    gvarDisplayTimer--;
    warningText = STR_GLOBAL_VAR;
    showMessageBox(warningText); // drawMessageBox(warningText);
    lcdDrawSizedText(16, 5 * FH, g_model.gvars[gvarLastChanged].name, LEN_GVAR_NAME, ZCHAR);
    lcdDrawText(16 + 6 * FW, 5 * FH, "[", BOLD);
    drawGVarValue(lcdLastRightPos, 5 * FH, gvarLastChanged, GVAR_VALUE(gvarLastChanged, getGVarFlightMode(mixerCurrentFlightMode, gvarLastChanged)),
                  LEFT | BOLD);
    if (g_model.gvars[gvarLastChanged].unit) {
      lcdDrawText(lcdLastRightPos, 5 * FH, "%", BOLD);
    }
    lcdDrawText(lcdLastRightPos, 5 * FH, "]", BOLD);
    warningText = nullptr;
  }
#endif

  if (view_base != VIEW_CHAN_MONITOR) {
    // Session timer instead of RTC
    drawTimer(CLOCK_X, CLOCK_Y, sessionTimer, LEFT);
  }
}

#undef EVT_KEY_CONTEXT_MENU
#undef EVT_KEY_PREVIOUS_VIEW
#undef EVT_KEY_NEXT_VIEW
#undef EVT_KEY_NEXT_PAGE
#undef EVT_KEY_PREVIOUS_PAGE
#undef EVT_KEY_MODEL_MENU
#undef EVT_KEY_GENERAL_MENU
#undef EVT_KEY_LAST_MENU
#undef EVT_KEY_TELEMETRY
#undef EVT_KEY_STATISTICS
