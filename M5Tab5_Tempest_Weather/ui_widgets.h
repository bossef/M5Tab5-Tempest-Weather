#pragma once
#ifndef M5TAB5_UI_WIDGETS_H_GUARD
#define M5TAB5_UI_WIDGETS_H_GUARD

#include "app_state.h"

bool hasSmoothFont(UiFontSlot slot);
void setUiFont(UiFontSlot slot);
void drawTimeXAxis(int px, int py, int pw, int ph, int spanMins, int tickCount);
void drawDegree(int x, int y, int r, uint32_t color);
void drawLabeledTemp(int x, int y, const char* prefix, float tempVal, uint32_t color);
void drawGearIcon(int cx, int cy, int r, uint32_t color, uint32_t holeColor);
void drawWifiIndicator(int x, int y);
void drawLightningBolt(int cx, int cy, int h, uint32_t color);
void drawTab5Battery(int x, int y);
void drawCloudShape(int cx, int cy, uint32_t color);
void drawSunShape(int cx, int cy, int r);
void drawWeatherIcon(int cx, int cy, const char* icon);
void drawMiniWeatherIcon(int cx, int cy, const char* icon);
void drawTopBar();
void drawDetailHeader(const char* title);
void drawCard(int x, int y, int w, int h, const char* title);
void drawKey(int x, int y, int w, int h, const char* label, uint32_t bg, uint32_t border, uint32_t fg);
void drawWindDirArrow(int cx, int cy, int deg, uint32_t col);
void drawLineChart(int x, int y, int w, int h, const char* title,
                   const float* data1, uint32_t col1, const char* label1,
                   const float* data2, uint32_t col2, const char* label2,
                   float (*transform)(float), const char* unit, int decimals,
                   bool fixedRange = false, float minFixed = 0.0f, float maxFixed = 100.0f,
                   const int16_t* windDirOverlay = nullptr);
void drawBarChart(int x, int y, int w, int h, const char* title,
                  const float* data, uint32_t col, float (*transform)(float),
                  const char* unit, int decimals);
void drawCompass(int cx, int cy, int r, int deg, float windSpeedMs);
void drawBatteryChart(int x, int y, int w, int h, const char* title,
                      const float* data, uint32_t lineCol, const char* unit,
                      int decimals, bool fixedRange, float minFixed, float maxFixed,
                      bool showChargingBand);
void drawNetworkChart(int x, int y, int w, int h);
int  drawWrappedText(int x, int y, int maxW, int lineH, int maxLines, const char* text, uint32_t color);
void drawMoonDisc(int cx, int cy, int r, float phase);
void drawAstroArcChart(int x, int y, int w, int h, const char* title,
                       const float* altCurve, float curAltDeg,
                       int riseSec, int setSec, int peakSec, float peakAltDeg,
                       bool isSolar);

#endif // M5TAB5_UI_WIDGETS_H_GUARD
