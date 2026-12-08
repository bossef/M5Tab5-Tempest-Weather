#pragma once
#ifndef M5TAB5_UI_PAGES_H_GUARD
#define M5TAB5_UI_PAGES_H_GUARD

#include "app_state.h"

void drawSettingsPage();
void drawWifiNeededPage();
void drawKeyboardPage(bool isWifi);
void drawLiveWindCard();
void drawDashboard();
void drawTempDetailPage();
void drawWindDetailPage();
void drawPressureDetailPage();
void drawRainDetailPage();
void drawSevenDayPage();
void drawStatusDetailPage();
void drawMapBadge(int pinX, int pinY, int mx, int my,
                  const char* title, bool hasTemp, float tempC,
                  bool hasWind, float windMs, uint32_t accentCol, bool isHome);
void drawMapViewport(int mx, int my);
void drawMapPage();
void drawClockDigits(const struct tm& tNow);
void drawClockPage();
void drawBatteryDetailPage();
void drawAlertsPage();
void drawSolarPage();
void drawLunarPage();
void drawRecordsPage();
void drawCurrentView();

#endif // M5TAB5_UI_PAGES_H_GUARD
