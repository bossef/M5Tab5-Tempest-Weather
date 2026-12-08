#pragma once
#ifndef M5TAB5_NET_TASKS_H_GUARD
#define M5TAB5_NET_TASKS_H_GUARD

#include "app_state.h"

bool connectWiFiWithUI();
void fetchMonthlyRecords();
void startMapFetch(int zoom);
void playAlertChime(int chimeType);
void updateAlertChime();
void cleanAlertText(String& s);
void fetchAlerts();
void fetchForecast();
void processUdpPacket();

#endif // M5TAB5_NET_TASKS_H_GUARD
