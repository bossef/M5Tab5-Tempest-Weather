#pragma once
#ifndef M5TAB5_TOUCH_H_GUARD
#define M5TAB5_TOUCH_H_GUARD

#include "app_state.h"

void openWifiSetup();
void openStationSetup();
void handleSettingsTouch(int x, int y);
void handleKeyboardTouch(int x, int y, bool isWifi);
void handleTouch();

#endif // M5TAB5_TOUCH_H_GUARD
