// M5Stack Tab5 Tempest Weather Dashboard (Modular v38)
// Entry point: setup() and loop()

#include "app_state.h"
#include "storage.h"
#include "astro.h"
#include "net_tasks.h"
#include "ui_widgets.h"
#include "ui_pages.h"
#include "touch.h"

// Expand Arduino loopTask stack (default 8 KB) for large anti-aliased VLW glyphs
SET_LOOP_TASK_STACK_SIZE(32 * 1024);

void setup() {
  Serial.begin(115200);
  auto cfg = M5.config();
  M5.begin(cfg);

  wxMutex = xSemaphoreCreateMutex();

  M5.Speaker.begin();
  M5.Speaker.setVolume(140);

  M5.Display.setRotation(3);
  loadAllPrefs();

  canvas.setColorDepth(16);
  canvas.setPsram(true);
  canvas.createSprite(1280, 720);

  baseMapCanvas.setColorDepth(16);
  baseMapCanvas.setPsram(true);
  baseMapCanvas.createSprite(MAP_W, MAP_H);
  baseMapCanvas.fillScreen(COL_BG);

  tileSprite.setColorDepth(16);
  tileSprite.setPsram(true);
  tileSprite.createSprite(256, 256);

  for (int i = 0; i < RADAR_FRAMES; i++) {
    radarFrames[i].setColorDepth(16);
    radarFrames[i].setPsram(true);
    radarFrames[i].createSprite(MAP_W, MAP_H);
    radarFrames[i].fillScreen(COL_BG);
  }

  initSDAndLoadHistory();
  loadSmoothFontsFromSD();
  loadSDBatteryHistory();
  loadSDMonthlyRecords();
  sampleTab5Battery();
  updateSDCardInfo();

  if (wifiSsid.length() == 0) {
    currentPage = PAGE_WIFI_NEEDED;
  } else {
    connectWiFiWithUI();
  }

  applyEffectiveBrightness(false);
  drawCurrentView();
}

void loop() {
  M5.update();
  handleTouch();
  processUdpPacket();

  // Sample M5Tab5 battery every 60 seconds for 24h usage graph
  if (millis() - lastBatSampleMs >= 60000UL) {
    sampleTab5Battery();
  }

  // Local clock tick (1-second partial tick on Clock page, 1-minute full tick elsewhere) & night-dim check
  struct tm tNow;
  bool hasLocalTime = getLocalTimeNow(tNow);
  if (hasLocalTime) {
    if (tNow.tm_min != lastClockMinute) {
      lastClockMinute = tNow.tm_min;
      if (currentPage != PAGE_SETTINGS) {
        applyEffectiveBrightness(false);
      }
      needsRedraw = true;
    }
    if (currentPage == PAGE_CLOCK && tNow.tm_sec != lastClockSecond) {
      lastClockSecond = tNow.tm_sec;
      needsClockSecRedraw = true;
    }
  }

  // Animated Radar Loop frame advance on Map page (partial viewport redraw)
  if (currentPage == PAGE_MAP && radarEnabled && radarReady && radarPlaying && radarFrameCount > 1) {
    unsigned long stepDelay = (radarAnimIdx == radarFrameCount - 1) ? 1400UL : 650UL;
    if (millis() - lastRadarStepMs >= stepDelay) {
      lastRadarStepMs = millis();
      int nextIdx = radarAnimIdx;
      for (int step = 1; step <= radarFrameCount; step++) {
        int cand = (radarAnimIdx + step) % radarFrameCount;
        if (radarFrameValid[cand]) {
          nextIdx = cand;
          break;
        }
      }
      if (nextIdx != radarAnimIdx) {
        radarAnimIdx = nextIdx;
        needsRadarRedraw = true;
      }
    }
  }

  // Non-blocking speaker chime queue & state machine
  if (pendingChimeType != 0) {
    int cType = pendingChimeType;
    pendingChimeType = 0;
    playAlertChime(cType);
  }
  updateAlertChime();

  if (isWifiReady() &&
      isStationConfigured() &&
      !forecastFetching &&
      (forceForecastRefresh || (millis() - wx.lastForecastMs >= 900000UL))) {
    forceForecastRefresh = false;
    fetchForecast();
  }

  // Poll official government weather alerts every 10 minutes (or on forced refresh)
  if (isWifiReady() &&
      wx.hasCoords &&
      alertOfficialOn &&
      !alertsFetching &&
      (forceAlertsRefresh || lastAlertsFetchMs == 0 || (millis() - lastAlertsFetchMs >= 600000UL))) {
    forceAlertsRefresh = false;
    fetchAlerts();
  }

  // Fetch 12-month Tempest Cloud records once after boot (and refresh every 24h)
  if (isWifiReady() &&
      isStationConfigured() &&
      hasLocalTime &&
      !recordsFetching &&
      (forceRecordsRefresh || lastRecordsFetchMs == 0 || (millis() - lastRecordsFetchMs >= 86400000UL))) {
    forceRecordsRefresh = false;
    fetchMonthlyRecords();
  }

  // Periodically persist live Tempest monthly record updates to microSD (every 10 min if changed)
  if (monthlyRecordsDirty && sdReady && (millis() - lastRecordsSaveMs >= 600000UL)) {
    if (xSemaphoreTake(wxMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
      saveSDMonthlyRecords();
      xSemaphoreGive(wxMutex);
    }
  }

  if (needsRedraw || (millis() - lastDrawMs >= 10000)) {
    if (xSemaphoreTake(wxMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
      drawCurrentView();
      lastDrawMs          = millis();
      needsRedraw         = false;
      needsWindRedraw     = false;
      needsClockSecRedraw = false;
      needsRadarRedraw    = false;
      xSemaphoreGive(wxMutex);
    }
  } else if (needsWindRedraw && currentPage == PAGE_MAIN) {
    if (xSemaphoreTake(wxMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
      drawLiveWindCard();
      canvas.pushSprite(0, 0);
      needsWindRedraw = false;
      xSemaphoreGive(wxMutex);
    }
  } else if (needsClockSecRedraw && currentPage == PAGE_CLOCK && hasLocalTime) {
    if (xSemaphoreTake(wxMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
      drawClockDigits(tNow);
      canvas.pushSprite(0, 0);
      needsClockSecRedraw = false;
      xSemaphoreGive(wxMutex);
    }
  } else if (needsRadarRedraw && currentPage == PAGE_MAP) {
    if (xSemaphoreTake(wxMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
      drawMapViewport(24, 136);
      canvas.pushSprite(0, 0);
      needsRadarRedraw = false;
      xSemaphoreGive(wxMutex);
    }
  }

  delay(5);
}
