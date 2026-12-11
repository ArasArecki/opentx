/*
 * Copyright (C) OpenTX
 *
 * Based on code named
 *   th9x - http://google.com
 *   er9x - http://google.com
 *   gruvin9x - http://google.com
 *
 * License GPLv2: http://gnu.org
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
  else if (result == STR_VIEW_NOTES) {
    pushModelNotes();
  }
  else if (result == STR_RESET_SUBMENU) {
    POPUP_MENU_START(onMainViewMenu, 5, STR_RESET_FLIGHT, STR_RESET_TIMER1, STR_RESET_TIMER2, STR_RESET_TIMER3, STR_RESET_TELEMETRY);
  }
  else if (result == STR_RESET_TELEMETRY) {
    telemetryReset();
  }
  else if (result == STR_RESET_FLIGHT) {
    flightReset();
  }
  else if (result == STR_STATISTICS) {
    chainMenu(menuStatisticsView);
  }
#if defined(CPUARM)
  else if (result == STR_ABOUT_US) {
    chainMenu(menuAboutView);
  }
#endif
}

// Rysowanie małych ikonek (nowa satelita 8x8 px, bateria TX, antena)
void drawSmallIcons()
{
  // 1. Ikonka satelity 8x8 px (X: 50..57, Y: 0..7)
  lcdDrawSolidFilledRect(51, 0, 2, 2);
  lcdDrawSolidFilledRect(51, 2, 4, 1);
  lcdDrawSolidFilledRect(53, 3, 2, 2);
  lcdDrawPoint(56, 2);
  lcdDrawPoint(51, 4);
  lcdDrawSolidFilledRect(53, 5, 4, 1);
  lcdDrawSolidFilledRect(55, 6, 2, 2);

  // 2. Ikonka baterii radia TX (X: 73..84)
  lcdDrawRect(73, 1, 10, 6);
  lcdDrawSolidFilledRect(83, 2, 2, 4);
  lcdDrawSolidFilledRect(75, 3, 2, 2);
  lcdDrawSolidFilledRect(78, 3, 2, 2);

  // 3. Ikonka antenki przy sygnale RX (X: 109..113)
  lcdDrawSolidVerticalLine(111, 2, 5);
  lcdDrawLine(109, 1, 111, 3);
  lcdDrawLine(113, 1, 111, 3);
}

// Nowy kształt łódki katamaranu (28x31 px, X: 50..77, Y: 19..49) z obsługą klapy i świateł LED
void drawBaitBoat(bool klapaZamknieta, bool ledWlaczone)
{
  const coord_t x0 = 50; // lewa krawędź kadłuba (50..77 -> środek 64)
const coord_t y0 = 19; // górny czubek dziobu (19..49)
// --- LEWY PŁYWAK (X = x0..x0+5) ---
lcdDrawPoint(x0 + 3, y0 + 0);
lcdDrawLine(x0 + 2, y0 + 1, x0 + 4, y0 + 1);
lcdDrawLine(x0 + 2, y0 + 2, x0 + 4, y0 + 2);
lcdDrawLine(x0 + 1, y0 + 3, x0 + 5, y0 + 3);
lcdDrawLine(x0 + 1, y0 + 4, x0 + 5, y0 + 4);
lcdDrawSolidVerticalLine(x0 + 0, y0 + 5, 22);
lcdDrawSolidVerticalLine(x0 + 5, y0 + 5, 22);
lcdDrawRect(x0 + 2, y0 + 8, 2, 15);
lcdDrawLine(x0 + 1, y0 + 27, x0 + 4, y0 + 27);
lcdDrawLine(x0 + 1, y0 + 28, x0 + 4, y0 + 28);
lcdDrawLine(x0 + 2, y0 + 29, x0 + 3, y0 + 29);
// --- PRAWY PŁYWAK (X = x0+22..x0+27) ---
lcdDrawPoint(x0 + 24, y0 + 0);
lcdDrawLine(x0 + 23, y0 + 1, x0 + 25, y0 + 1);
lcdDrawLine(x0 + 23, y0 + 2, x0 + 25, y0 + 2);
lcdDrawLine(x0 + 22, y0 + 3, x0 + 26, y0 + 3);
lcdDrawLine(x0 + 22, y0 + 4, x0 + 26, y0 + 4);
lcdDrawSolidVerticalLine(x0 + 22, y0 + 5, 22);
lcdDrawSolidVerticalLine(x0 + 27, y0 + 5, 22);
lcdDrawRect(x0 + 24, y0 + 8, 2, 15);
lcdDrawLine(x0 + 23, y0 + 27, x0 + 26, y0 + 27);
lcdDrawLine(x0 + 23, y0 + 28, x0 + 26, y0 + 28);
lcdDrawLine(x0 + 24, y0 + 29, x0 + 25, y0 + 29);
// --- POKŁAD I BELKA RUFOWA ---
lcdDrawSolidHorizontalLine(x0 + 6, y0 + 5, 16);
lcdDrawSolidHorizontalLine(x0 + 6, y0 + 26, 16);
lcdDrawLine(x0 + 6, y0 + 27, x0 + 8, y0 + 29);
lcdDrawLine(x0 + 8, y0 + 29, x0 + 10, y0 + 29);
lcdDrawLine(x0 + 10, y0 + 29, x0 + 11, y0 + 30);
lcdDrawSolidHorizontalLine(x0 + 11, y0 + 30, 6);
lcdDrawLine(x0 + 16, y0 + 30, x0 + 17, y0 + 29);
lcdDrawLine(x0 + 17, y0 + 29, x0 + 19, y0 + 29);
lcdDrawLine(x0 + 19, y0 + 29, x0 + 21, y0 + 27);
// --- CENTRALNA KOMORA ZANĘTOWA ---
lcdDrawRect(x0 + 7, y0 + 8, 14, 16);
if (klapaZamknieta) {
lcdDrawSolidFilledRect(x0 + 9, y0 + 10, 10, 12); // KLAPA: CLOSED -> zapełniona
} else {
lcdDrawRect(x0 + 9, y0 + 10, 10, 12);            // KLAPA: OPEN -> pusta
}
// --- PROMIENIE ŚWIATEŁ PRZY LED:ON ---
if (ledWlaczone) {
// Przednie światła
lcdDrawLine(x0 - 2, y0 + 3, x0 - 4, y0 + 1);
lcdDrawLine(x0 - 2, y0 + 6, x0 - 5, y0 + 6);
lcdDrawLine(x0 + 29, y0 + 3, x0 + 31, y0 + 1);
lcdDrawLine(x0 + 29, y0 + 6, x0 + 32, y0 + 6);
// Tylne światła
lcdDrawLine(x0 - 2, y0 + 24, x0 - 5, y0 + 24);
lcdDrawLine(x0 - 2, y0 + 27, x0 - 4, y0 + 29);
lcdDrawLine(x0 + 29, y0 + 24, x0 + 32, y0 + 24);
lcdDrawLine(x0 + 29, y0 + 27, x0 + 31, y0 + 29);
}
}
// Główny ekran Aras Fishboat — wycentrowany co do 1 piksela
void displayArasFishboatScreen()
{
// ==========================================
// 1. GÓRNY PASEK STATUSU (Y: 0..8)
// ==========================================
lcdDrawText(1, 0, g_model.header.name, 0);
drawSmallIcons();
lcdDrawNumber(59, 0, 0, LEFT); // Liczba satelitów GPS
// Napięcie radia (TX)
putsVBat(86, 0, LEFT);
// Słupki sygnału RX
for (uint8_t i = 0; i < 4; i++) {
lcdDrawSolidFilledRect(114 + i * 2, 6 - i, 1, i + 1);
}
lcdDrawText(123, 0, "%", SMLSIZE);
lcdDrawSolidHorizontalLine(0, 8, LCD_W);
// ==========================================
// 2. LEWA KOLUMNA (X: 1..43, szerokość 43px, środek X=22)
// ==========================================
// Odczyt Łowiska (GV1) i Punktu (GV2) z trymerów lewego drążka (0..9, start od 0)
int16_t lowisko = g_model.flightModeData[0].gvars[0];
int16_t punkt   = g_model.flightModeData[0].gvars[1];
if (lowisko < 0) { lowisko = 0; g_model.flightModeData[0].gvars[0] = 0; }
else if (lowisko > 9) { lowisko = 9; g_model.flightModeData[0].gvars[0] = 9; }
if (punkt < 0) { punkt = 0; g_model.flightModeData[0].gvars[1] = 0; }
else if (punkt > 9) { punkt = 9; g_model.flightModeData[0].gvars[1] = 9; }
// Ramka 1: ŁOWISKO (wiersz nagłówka Y = 12)
lcdDrawRect(1, 10, 43, 21);
const char* lowiskoLbl = "LOWISKO";
uint8_t lowiskoW = getTextWidth(lowiskoLbl, strlen(lowiskoLbl), SMLSIZE);
lcdDrawText(22 - (lowiskoW / 2), 12, lowiskoLbl, SMLSIZE);
lcdDrawNumber(22, 18, lowisko, DBLSIZE | CENTERED);
// Ramka 2: PUNKT (wiersz nagłówka Y = 35)
lcdDrawRect(1, 33, 43, 21);
const char* punktLbl = "PUNKT";
uint8_t punktW = getTextWidth(punktLbl, strlen(punktLbl), SMLSIZE);
lcdDrawText(22 - (punktW / 2), 35, punktLbl, SMLSIZE);
lcdDrawNumber(22, 41, punkt, DBLSIZE | CENTERED );
// Prędkość łódki wycentrowana w lewej kolumnie (X = 22)
const char* speedText = "0.0m/s";
uint8_t speedW = getTextWidth(speedText, strlen(speedText), SMLSIZE);
lcdDrawText(22 - (speedW / 2), 56, speedText, SMLSIZE);
// ==========================================
// 3. ŚRODKOWA KOLUMNA (X: 44..83, środek ekranu X=64)
// ==========================================
const char* trybText = "RECZNY";
if (channelOutputs[8] > 300) trybText = "HOME";
else if (channelOutputs[8] > -300) trybText = "AUTO";
uint8_t textWidth = getTextWidth(trybText, strlen(trybText), MIDSIZE);
lcdDrawText(64 - (textWidth / 2), 9, trybText, MIDSIZE);
// Stan klapy (CH6) oraz świateł LED (CH8)
bool klapaZamknieta = (channelOutputs[5] <= 0);
bool ledWlaczone = (channelOutputs[7] > 0);
// Katamaran z promieniami świateł po bokach przy LED:ON
drawBaitBoat(klapaZamknieta, ledWlaczone);
// Dolna ramka LED:ON / LED:OFF wycentrowana w pionie (Y=55) i poziomie (X=64)
const char* ledText = ledWlaczone ? "LED:ON" : "LED:OFF";
lcdDrawRect(45, 52, 38, 11);
uint8_t ledWidth = getTextWidth(ledText, strlen(ledText), SMLSIZE);
lcdDrawText(64 - (ledWidth / 2), 55, ledText, SMLSIZE);
// ==========================================
// 4. PRAWA KOLUMNA (X: 84..126, szerokość 43px, środek X=105)
// ==========================================
// Ramka 1: HOME (nagłówek Y = 12 — równo z LOWISKO, środek X = 105)
lcdDrawRect(84, 10, 43, 21);
const char* homeLbl = "HOME:";
uint8_t homeLblW = getTextWidth(homeLbl, strlen(homeLbl), SMLSIZE);
lcdDrawText(105 - (homeLblW / 2), 12, homeLbl, SMLSIZE);
const char* distText = "0m";
uint8_t distW = getTextWidth(distText, strlen(distText), 0);
lcdDrawText(105 - (distW / 2), 21, distText, 0);
// Ramka 2: Bateria łódki (15px wysokości: Y=33..47 -> równe 3px luzu góra/dół dla tekstu Y=37)
lcdDrawRect(84, 33, 39, 15);
lcdDrawSolidFilledRect(123, 37, 3, 7); // Biegun + wycentrowany względem 15px baterii
const char* voltText = "0.0V";
uint8_t voltW = getTextWidth(voltText, strlen(voltText), 0);
lcdDrawText(103 - (voltW / 2), 37, voltText, 0);
// Napis KLAPA: CLOSED / OPEN wycentrowany pod baterią (środek X = 105)
const char* klapaLbl = "KLAPA:";
uint8_t klapaLblW = getTextWidth(klapaLbl, strlen(klapaLbl), SMLSIZE);
lcdDrawText(105 - (klapaLblW / 2), 49, klapaLbl, SMLSIZE);
const char* klapaStatus = klapaZamknieta ? "CLOSED" : "OPEN";
uint8_t klapaWidth = getTextWidth(klapaStatus, strlen(klapaStatus), SMLSIZE);
lcdDrawText(105 - (klapaWidth / 2), 56, klapaStatus, SMLSIZE);
}
void menuMainView(event_t event)
{
uint8_t view = g_eeGeneral.view;
uint8_t view_base = view & 0x0f;
switch (event) {
case EVT_ENTRY:
killEvents(KEY_EXIT);
killEvents(KEY_UP);
killEvents(KEY_DOWN);
break;
case EVT_KEY_NEXT_VIEW:
if (view_base <= VIEW_INPUTS) {
if (view_base == VIEW_INPUTS)
g_eeGeneral.view ^= ALTERNATE_VIEW;
else
g_eeGeneral.view = (view & ALTERNATE_VIEW) + ((view_base + 1) % VIEW_COUNT);
storageDirty(EE_GENERAL);
AUDIO_KEY_PRESS();
}
break;
case EVT_KEY_PREVIOUS_VIEW:
if (view_base <= VIEW_INPUTS) {
if (view_base == VIEW_OUTPUTS_VALUES)
g_eeGeneral.view ^= ALTERNATE_VIEW;
else
g_eeGeneral.view = (view & ALTERNATE_VIEW) + ((view_base + VIEW_COUNT - 1) % VIEW_COUNT);
storageDirty(EE_GENERAL);
AUDIO_KEY_PRESS();
}
break;
case EVT_KEY_CONTEXT_MENU:
killEvents(event);
POPUP_MENU_START(onMainViewMenu, 3, STR_VIEW_NOTES, STR_RESET_SUBMENU, STR_STATISTICS);
break;
case EVT_KEY_MODEL_MENU:
pushMenu(menuModelSelect);
break;
case EVT_KEY_GENERAL_MENU:
pushMenu(menuRadioSetup);
break;
#if defined(EVT_KEY_TELEMETRY)
case EVT_KEY_TELEMETRY:
chainMenu(menuViewTelemetry);
break;
#endif
#if defined(EVT_KEY_STATISTICS)
case EVT_KEY_STATISTICS:
chainMenu(menuStatisticsView);
break;
#endif
}
if (view_base == VIEW_OUTPUTS_VALUES) {
displayArasFishboatScreen();
return;
}
 // Standardowy widok główny OpenTX dla pozostałych ekranów
  doMainScreenGraphics();

  uint8_t phase = mixerCurrentFlightMode;
  if (g_model.flightModeData[phase].name[0] != '\0') {
    lcdDrawSizedText(PHASE_X, PHASE_Y, g_model.flightModeData[phase].name, sizeof(g_model.flightModeData[phase].name), ZCHAR | PHASE_FLAGS);
  }

  for (uint8_t i=0; i<2; i++) {
    if (g_model.timers[i].mode) {
      uint8_t y = (i == 0 ? 16 : 36);
      drawTimerWithMode(1, y, i, RIGHT | DBLSIZE);
    }
  }

  displayBattVoltage();
  drawExternalAntennaAndRSSI();

  lcdDrawText(MODELNAME_X, MODELNAME_Y, g_model.header.name, ZCHAR | BIGSIZE);

  displayTrims(phase);
}
