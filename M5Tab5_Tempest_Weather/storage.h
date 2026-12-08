#pragma once
#ifndef M5TAB5_STORAGE_H_GUARD
#define M5TAB5_STORAGE_H_GUARD

#include "app_state.h"

void applyTheme(bool dark);
void loadAllPrefs();
void saveWifiPrefs(const String& ssid, const String& pass);
void saveStationPrefs(const String& id, const String& tok);
void saveDisplayPrefs();

void syncNtpTime();
bool getLocalTimeNow(struct tm& tmOut);
void applyEffectiveBrightness(bool previewDaytime = false);

void compactSDHistoryFile();
void formatBytes(uint64_t bytes, char* out, size_t sz);
void updateSDCardInfo();
void initSDAndLoadHistory();
void appendHistoryToSD(float t, float h, float wa, float wg, float p, float s, float r, float b, int wd);

void compactSDBatteryFile();
void loadSDBatteryHistory();
void appendBatteryToSD(float p, float v, bool chg, float rssiVal, float uPktsVal, float tPktsVal);
void sampleTab5Battery();

void initMonthlySlots();
void saveSDMonthlyRecords();
void loadSDMonthlyRecords();
void updateCurrentMonthFromLiveObs(float tempC, float gustMs, float rain1MinMm);

bool saveCanvasToBmp(const char* path);
int  captureAllScreenshotsToSD();
void loadSmoothFontsFromSD();

#endif // M5TAB5_STORAGE_H_GUARD
