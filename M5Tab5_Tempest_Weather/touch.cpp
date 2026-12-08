#include "touch.h"
#include "storage.h"
#include "net_tasks.h"
#include "ui_pages.h"

void openWifiSetup() {
  editField0  = wifiSsid;
  editField1  = wifiPass;
  activeField = 0;
  kbMode      = 0;
  showSecret  = true;
  currentPage = PAGE_WIFI_SETUP;
  needsRedraw = true;
}

void openStationSetup() {
  editField0  = stationId;
  editField1  = stationToken;
  activeField = 0;
  kbMode      = 0;
  showSecret  = true;
  currentPage = PAGE_STATION_SETUP;
  needsRedraw = true;
}

void handleSettingsTouch(int x, int y) {
  // Capture All Screenshots -> microSD button (x: 820..1084, y: 74..116)
  if (x >= 820 && x <= 1084 && y >= 74 && y <= 116) {
    captureAllScreenshotsToSD();
    return;
  }
  // BACK button
  if (x >= 1100 && x <= 1256 && y >= 74 && y <= 116) {
    currentPage = isWifiReady() ? PAGE_MAIN : PAGE_WIFI_NEEDED;
    applyEffectiveBrightness(false);
    needsRedraw = true;
    return;
  }
  // Configure Wi-Fi card
  if (x >= 24 && x <= 628 && y >= 126 && y <= 312) {
    openWifiSetup();
    return;
  }
  // Configure Station card
  if (x >= 652 && x <= 1256 && y >= 126 && y <= 312) {
    openStationSetup();
    return;
  }
  // Brightness - button
  if (x >= 48 && x <= 178 && y >= 446 && y <= 496) {
    brightness = (brightness > 55) ? (brightness - 25) : 30;
    applyEffectiveBrightness(true);
    saveDisplayPrefs();
    needsRedraw = true;
    return;
  }
  // Auto Night Dim toggle button
  if (x >= 194 && x <= 458 && y >= 446 && y <= 496) {
    autoNightDim = !autoNightDim;
    applyEffectiveBrightness(false);
    saveDisplayPrefs();
    needsRedraw = true;
    return;
  }
  // Brightness + button
  if (x >= 474 && x <= 604 && y >= 446 && y <= 496) {
    brightness = (brightness < 230) ? (brightness + 25) : 255;
    applyEffectiveBrightness(true);
    saveDisplayPrefs();
    needsRedraw = true;
    return;
  }
  // Card 4 Row 1: Theme DARK / LIGHT (y: 368..406)
  if (y >= 368 && y <= 406) {
    if (x >= 676 && x <= 940) {
      applyTheme(true);
      saveDisplayPrefs();
      needsRedraw = true;
      return;
    }
    if (x >= 968 && x <= 1232) {
      applyTheme(false);
      saveDisplayPrefs();
      needsRedraw = true;
      return;
    }
  }
  // Card 4 Row 2: Units METRIC / IMPERIAL (y: 414..452)
  if (y >= 414 && y <= 452) {
    if (x >= 676 && x <= 940 && !useMetric) {
      useMetric = true;
      saveDisplayPrefs();
      needsRedraw = true;
      return;
    }
    if (x >= 968 && x <= 1232 && useMetric) {
      useMetric = false;
      saveDisplayPrefs();
      needsRedraw = true;
      return;
    }
  }
  // Card 4 Row 3: Language ENGLISH / FRANCAIS (y: 460..498)
  if (y >= 460 && y <= 498) {
    if (x >= 676 && x <= 940 && useFrench) {
      useFrench = false;
      saveDisplayPrefs();
      if (alertCountry == 0 && alertOfficialOn) forceAlertsRefresh = true;
      needsRedraw = true;
      return;
    }
    if (x >= 968 && x <= 1232 && !useFrench) {
      useFrench = true;
      saveDisplayPrefs();
      if (alertCountry == 0 && alertOfficialOn) forceAlertsRefresh = true;
      needsRedraw = true;
      return;
    }
  }
  // Weather Alerts & Chime Row (y: 612..676)
  if (y >= 612 && y <= 676) {
    if (x >= 48 && x <= 204) {
      if (alertCountry != 0) {
        alertCountry = 0;
        lastNotifiedAlertId = "";
        saveDisplayPrefs();
        forceAlertsRefresh = true;
        needsRedraw = true;
      }
      return;
    }
    if (x >= 216 && x <= 340) {
      if (alertCountry != 1) {
        alertCountry = 1;
        lastNotifiedAlertId = "";
        saveDisplayPrefs();
        forceAlertsRefresh = true;
        needsRedraw = true;
      }
      return;
    }
    if (x >= 364 && x <= 596) {
      alertOfficialOn = !alertOfficialOn;
      saveDisplayPrefs();
      if (alertOfficialOn) forceAlertsRefresh = true;
      else activeAlertCount = 0;
      needsRedraw = true;
      return;
    }
    if (x >= 612 && x <= 852) {
      alertLightningOn = !alertLightningOn;
      saveDisplayPrefs();
      needsRedraw = true;
      return;
    }
    if (x >= 868 && x <= 1074) {
      alertChimeOn = !alertChimeOn;
      saveDisplayPrefs();
      needsRedraw = true;
      return;
    }
    if (x >= 1090 && x <= 1232) {
      pendingChimeType = 3;
      return;
    }
  }
}

void handleKeyboardTouch(int x, int y, bool isWifi) {
  String& target = (activeField == 0) ? editField0 : editField1;
  const size_t maxLen = 48;

  if (y >= 112 && y <= 172) {
    if (x >= 24 && x <= 624)       activeField = 0;
    else if (x >= 656 && x <= 1256) activeField = 1;
    needsRedraw = true;
    return;
  }

  if (y >= 188 && y <= 236) {
    if (x >= 24 && x <= 164) {
      editField0 = "";
      editField1 = "";
      activeField = 0;
      needsRedraw = true;
    } else if (x >= 180 && x <= 370) {
      showSecret = !showSecret;
      needsRedraw = true;
    } else if (x >= 816 && x <= 996) {
      currentPage = PAGE_SETTINGS;
      needsRedraw = true;
    } else if (x >= 1012 && x <= 1256) {
      if (isWifi) {
        saveWifiPrefs(editField0, editField1);
        if (editField0.length() == 0) {
          WiFi.disconnect(false);
          currentPage = PAGE_WIFI_NEEDED;
          needsRedraw = true;
        } else {
          connectWiFiWithUI();
        }
      } else {
        editField0.trim();
        editField1.trim();
        saveStationPrefs(editField0, editField1);

        if (xSemaphoreTake(wxMutex, pdMS_TO_TICKS(200)) == pdTRUE) {
          wx.hasForecast    = false;
          wx.forecastCount  = 0;
          wx.forecastStatus = isStationConfigured() ? "Fetching forecast..." : "Station not configured";
          wx.lastForecastMs = 0;
          wx.hasElevation   = false;
          wx.hasCoords      = false;
          wx.townName       = "";
          wx.locationName   = "";
          mapReady          = false;
          mapLoadedZoom     = -1;
          xSemaphoreGive(wxMutex);
        }

        currentPage = isWifiReady() ? PAGE_MAIN : PAGE_SETTINGS;
        if (isWifiReady() && isStationConfigured()) {
          forceForecastRefresh = true;
          if (!forecastFetching) {
            forceForecastRefresh = false;
            fetchForecast();
          }
        }
        needsRedraw = true;
      }
    }
    return;
  }

  if (y >= 256 && y <= 332) {
    for (int i = 0; i < 12; i++) {
      int kx = 24 + i * 103;
      if (x >= kx && x <= kx + 95) {
        if (target.length() < maxLen) target += KB_ROW0[kbMode][i];
        needsRedraw = true;
        return;
      }
    }
  }

  if (y >= 344 && y <= 420) {
    for (int i = 0; i < 10; i++) {
      int kx = 24 + i * 124;
      if (x >= kx && x <= kx + 116) {
        if (target.length() < maxLen) target += KB_ROW1[kbMode][i];
        needsRedraw = true;
        return;
      }
    }
  }

  if (y >= 432 && y <= 508) {
    for (int i = 0; i < 9; i++) {
      int kx = 86 + i * 124;
      if (x >= kx && x <= kx + 116) {
        if (target.length() < maxLen) target += KB_ROW2[kbMode][i];
        needsRedraw = true;
        return;
      }
    }
  }

  if (y >= 520 && y <= 596) {
    if (x >= 24 && x <= 198) {
      kbMode = (kbMode == 1) ? 0 : 1;
      needsRedraw = true;
      return;
    }
    for (int i = 0; i < 7; i++) {
      int kx = 210 + i * 124;
      if (x >= kx && x <= kx + 116) {
        if (target.length() < maxLen) target += KB_ROW3[kbMode][i];
        needsRedraw = true;
        return;
      }
    }
    if (x >= 1082 && x <= 1256) {
      if (target.length() > 0) target.remove(target.length() - 1);
      needsRedraw = true;
      return;
    }
  }

  if (y >= 608 && y <= 684) {
    if (x >= 24 && x <= 198) {
      kbMode = (kbMode == 2) ? 0 : 2;
    } else if (x >= 210 && x <= 740) {
      if (target.length() < maxLen) target += ' ';
    } else if (x >= 752 && x <= 848) {
      if (target.length() < maxLen) target += '.';
    } else if (x >= 860 && x <= 956) {
      if (target.length() < maxLen) target += '-';
    } else if (x >= 968 && x <= 1064) {
      if (target.length() < maxLen) target += '_';
    } else if (x >= 1076 && x <= 1256) {
      activeField = (activeField == 0) ? 1 : 0;
    }
    needsRedraw = true;
  }
}

void handleTouch() {
  static unsigned long lastTouchMs = 0;
  static bool wasDown = false;

  auto t = M5.Touch.getDetail();
  bool down = t.isPressed();

  if (!down) {
    wasDown = false;
    return;
  }
  if (wasDown || (millis() - lastTouchMs < 200)) {
    return;
  }

  wasDown = true;
  lastTouchMs = millis();

  if (isWifiReady()) {
    // 1 & 2a. Location / MAP Button (x: 20..364) -> toggle Map page
    if (t.x >= 20 && t.x <= 364 && t.y >= 0 && t.y <= 64) {
      if (currentPage == PAGE_MAP) {
        currentPage = PAGE_MAIN;
        needsRedraw = true;
      } else {
        currentPage = PAGE_MAP;
        needsRedraw = true;
        if (wx.hasCoords && (!mapReady || mapLoadedZoom != mapZoom)) {
          startMapFetch(mapZoom);
        }
      }
      return;
    }

    // 2b. Alert Pill (x: 366..522) -> toggle Alerts & Lightning page
    if (t.x >= 366 && t.x <= 522 && t.y >= 0 && t.y <= 64) {
      currentPage = (currentPage == PAGE_ALERTS) ? PAGE_MAIN : PAGE_ALERTS;
      if (currentPage == PAGE_ALERTS && isWifiReady() && wx.hasCoords &&
          alertOfficialOn && !alertsFetching && lastAlertsFetchMs == 0) {
        fetchAlerts();
      }
      needsRedraw = true;
      return;
    }

    // 3. Centered Time & Date Pill (x: 525..755) -> toggle Large Clock page
    if (t.x >= 525 && t.x <= 755 && t.y >= 0 && t.y <= 64) {
      currentPage = (currentPage == PAGE_CLOCK) ? PAGE_MAIN : PAGE_CLOCK;
      lastClockSecond = -1;
      needsRedraw = true;
      return;
    }

    // 3b. Solar Icon Pill (x: 774..820) -> toggle Solar Ephemeris page
    if (t.x >= 774 && t.x <= 820 && t.y >= 0 && t.y <= 64) {
      currentPage = (currentPage == PAGE_SOLAR) ? PAGE_MAIN : PAGE_SOLAR;
      needsRedraw = true;
      return;
    }

    // 3c. Lunar Icon Pill (x: 821..868) -> toggle Lunar Ephemeris page
    if (t.x >= 821 && t.x <= 868 && t.y >= 0 && t.y <= 64) {
      currentPage = (currentPage == PAGE_LUNAR) ? PAGE_MAIN : PAGE_LUNAR;
      needsRedraw = true;
      return;
    }

    // 4. Wi-Fi & Tab5 Battery Cluster (x: 878..1188) -> toggle Tab5 System, Power & Network page
    if (t.x >= 878 && t.x <= 1188 && t.y >= 0 && t.y <= 64) {
      currentPage = (currentPage == PAGE_BATTERY) ? PAGE_MAIN : PAGE_BATTERY;
      if (currentPage == PAGE_BATTERY) {
        updateSDCardInfo();
      }
      needsRedraw = true;
      return;
    }

    // 5. Top-bar Gear Icon (x: 1196..1260) -> Settings Menu
    if (t.x >= 1196 && t.x <= 1260 && t.y >= 10 && t.y <= 56) {
      if (currentPage == PAGE_SETTINGS) {
        currentPage = PAGE_MAIN;
      } else {
        currentPage = PAGE_SETTINGS;
      }
      needsRedraw = true;
      return;
    }
  }

  if (currentPage == PAGE_WIFI_NEEDED) {
    if (t.x >= 520 && t.x <= 760 && t.y >= 405 && t.y <= 473) {
      currentPage = PAGE_SETTINGS;
      needsRedraw = true;
    }
    return;
  }

  if (currentPage == PAGE_SETTINGS) {
    handleSettingsTouch(t.x, t.y);
    return;
  }

  if (currentPage == PAGE_WIFI_SETUP) {
    handleKeyboardTouch(t.x, t.y, true);
    return;
  }

  if (currentPage == PAGE_STATION_SETUP) {
    handleKeyboardTouch(t.x, t.y, false);
    return;
  }

  if (currentPage == PAGE_MAP) {
    // Zoom In (+)
    if (t.x >= 1084 && t.x <= 1156 && t.y >= 146 && t.y <= 190) {
      if (!mapFetching && mapZoom < 16) startMapFetch(mapZoom + 1);
      return;
    }
    // Zoom Out (-)
    if (t.x >= 1168 && t.x <= 1240 && t.y >= 146 && t.y <= 190) {
      if (!mapFetching && mapZoom > 6) startMapFetch(mapZoom - 1);
      return;
    }
    // Instant RADAR ON / OFF toggle
    if (t.x >= 1084 && t.x <= 1240 && t.y >= 224 && t.y <= 266) {
      radarEnabled = !radarEnabled;
      saveDisplayPrefs();
      needsRedraw = true;
      return;
    }
    // Radar Loop PLAY / PAUSE toggle
    if (t.x >= 1084 && t.x <= 1240 && t.y >= 274 && t.y <= 316) {
      if (radarEnabled) {
        radarPlaying = !radarPlaying;
        lastRadarStepMs = millis();
        needsRedraw = true;
      }
      return;
    }
    // Instant METAR ON / OFF toggle
    if (t.x >= 1084 && t.x <= 1240 && t.y >= 324 && t.y <= 366) {
      metarEnabled = !metarEnabled;
      saveDisplayPrefs();
      needsRedraw = true;
      return;
    }
    // REFRESH button
    if (t.x >= 1084 && t.x <= 1240 && t.y >= 582 && t.y <= 634) {
      if (!mapFetching && wx.hasCoords) startMapFetch(mapZoom);
      return;
    }
    if (t.y > 64) {
      currentPage = PAGE_MAIN;
      needsRedraw = true;
    }
    return;
  }

  if (currentPage != PAGE_MAIN) {
    if (currentPage == PAGE_SOLAR && t.x >= 890 && t.x <= 1026 && t.y >= 74 && t.y <= 116) {
      currentPage = PAGE_LUNAR;
      needsRedraw = true;
      return;
    }
    if (currentPage == PAGE_LUNAR && t.x >= 890 && t.x <= 1026 && t.y >= 74 && t.y <= 116) {
      currentPage = PAGE_SOLAR;
      needsRedraw = true;
      return;
    }
    if (currentPage == PAGE_RECORDS && t.x >= 866 && t.x <= 1026 && t.y >= 74 && t.y <= 116) {
      if (isWifiReady() && isStationConfigured() && !recordsFetching) {
        fetchMonthlyRecords();
      }
      needsRedraw = true;
      return;
    }
    if (currentPage == PAGE_ALERTS) {
      // Refresh Official Alerts button
      if (t.x >= 42 && t.x <= 398 && t.y >= 526 && t.y <= 582) {
        if (isWifiReady() && wx.hasCoords && !alertsFetching) {
          forceAlertsRefresh = true;
          fetchAlerts();
        }
        needsRedraw = true;
        return;
      }
      // Reset Lightning Count button
      if (t.x >= 42 && t.x <= 398 && t.y >= 602 && t.y <= 658) {
        if (xSemaphoreTake(wxMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
          wx.lightningCount = 0;
          wx.lastStrikeMs   = 0;
          xSemaphoreGive(wxMutex);
        }
        needsRedraw = true;
        return;
      }
    }
    if (currentPage == PAGE_RAIN &&
        t.x >= 42 && t.x <= 398 && t.y >= 600 && t.y <= 666) {
      if (xSemaphoreTake(wxMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
        wx.rainSession = 0.0f;
        xSemaphoreGive(wxMutex);
      }
      needsRedraw = true;
      return;
    }
    if (t.y > 64) {
      currentPage = PAGE_MAIN;
      needsRedraw = true;
    }
    return;
  }

  // Main Dashboard card hitboxes
  if (t.y >= 80 && t.y <= 390) {
    if (t.x >= 20 && t.x <= 420)        currentPage = PAGE_TEMP;
    else if (t.x >= 440 && t.x <= 840)  currentPage = PAGE_WIND;
    else if (t.x >= 860 && t.x <= 1260) currentPage = PAGE_PRESSURE;
    needsRedraw = true;
  } else if (t.y >= 410 && t.y <= 700) {
    if (t.x >= 20 && t.x <= 340) {
      currentPage = PAGE_RAIN;
    } else if (t.x >= 360 && t.x <= 920) {
      if (!isStationConfigured()) {
        openStationSetup();
      } else {
        currentPage = PAGE_FORECAST;
        if (!wx.hasForecast) fetchForecast();
      }
    } else if (t.x >= 940 && t.x <= 1260) {
      if (t.y >= 628 && t.y <= 700) {
        currentPage = PAGE_RECORDS;
        if (isWifiReady() && isStationConfigured() && !recordsFetching &&
            (!recordsReady || lastRecordsFetchMs == 0)) {
          fetchMonthlyRecords();
        }
      } else {
        currentPage = PAGE_STATUS;
      }
    }
    needsRedraw = true;
  }
}
