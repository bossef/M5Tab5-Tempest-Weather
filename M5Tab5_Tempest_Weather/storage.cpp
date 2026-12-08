#include "storage.h"
#include "ui_pages.h"
#include <SPI.h>
#include <SD.h>

// ---------------- Theme & Settings Persistence ----------------

void applyTheme(bool dark) {
  useDarkTheme = dark;
  if (dark) {
    COL_BG     = 0x12161F;
    COL_TOPBAR = 0x263145;
    COL_CARD   = 0x1B2230;
    COL_TILE   = 0x222B3C;
    COL_BORDER = 0x2C3649;
    COL_TEXT   = 0xF1F5F9;
    COL_MUTED  = 0x94A3B8;
    COL_GREEN  = 0x22C55E;
    COL_YELLOW = 0xEAB308;
    COL_ORANGE = 0xFB923C;
    COL_RED    = 0xEF4444;
    COL_PURPLE = 0xA855F7;
  } else {
    COL_BG     = (uint32_t)0xE2E8F0UL;
    COL_TOPBAR = 0xFFFFFF;
    COL_CARD   = 0xFFFFFF;
    COL_TILE   = 0xF1F5F9;
    COL_BORDER = 0xCBD5E1;
    COL_TEXT   = (uint32_t)0x0F172AUL;
    COL_MUTED  = (uint32_t)0x64748BUL;
    COL_GREEN  = 0x16A34A;
    COL_YELLOW = 0xCA8A04;
    COL_ORANGE = 0xEA580C;
    COL_RED    = 0xDC2626;
    COL_PURPLE = 0x9333EA;
  }
}

void loadAllPrefs() {
  prefs.begin("tempest_cfg", true);
  wifiSsid     = prefs.getString("ssid", "");
  wifiPass     = prefs.getString("pass", "");
  stationId    = prefs.getString("st_id", "");
  stationToken = prefs.getString("st_tok", "");
  useMetric    = prefs.getBool("metric", true);
  useDarkTheme = prefs.getBool("dark", true);
  useFrench    = prefs.getBool("lang_fr", false);
  radarEnabled     = prefs.getBool("radar", true);
  metarEnabled     = prefs.getBool("metar", true);
  autoNightDim     = prefs.getBool("night_dim", true);
  alertCountry     = prefs.getUChar("alrt_ctry", 0);  // 0 = Canada (default), 1 = USA
  if (alertCountry > 1) alertCountry = 0;
  alertOfficialOn  = prefs.getBool("alrt_off", true);
  alertLightningOn = prefs.getBool("alrt_ltg", true);
  alertChimeOn     = prefs.getBool("alrt_snd", true);
  brightness   = prefs.getUChar("bright", 200);
  tzOffsetSec  = prefs.getLong("tz_off", 0);
  if (prefs.getBool("st_hasc", false)) {
    wx.latitude  = prefs.getDouble("st_lat", 0.0);
    wx.longitude = prefs.getDouble("st_lon", 0.0);
    if (wx.latitude != 0.0 || wx.longitude != 0.0) {
      wx.hasCoords = true;
    }
  }
  prefs.end();

  if (brightness < 30) brightness = 30;
  applyTheme(useDarkTheme);
  M5.Display.setBrightness(brightness);
}

void saveWifiPrefs(const String& ssid, const String& pass) {
  prefs.begin("tempest_cfg", false);
  prefs.putString("ssid", ssid);
  prefs.putString("pass", pass);
  prefs.end();
  wifiSsid = ssid;
  wifiPass = pass;
}

void saveStationPrefs(const String& id, const String& tok) {
  prefs.begin("tempest_cfg", false);
  prefs.putString("st_id", id);
  prefs.putString("st_tok", tok);
  prefs.putBool("st_hasc", false);
  prefs.end();
  stationId    = id;
  stationToken = tok;
}

void saveDisplayPrefs() {
  prefs.begin("tempest_cfg", false);
  prefs.putBool("metric", useMetric);
  prefs.putBool("dark", useDarkTheme);
  prefs.putBool("lang_fr", useFrench);
  prefs.putBool("radar", radarEnabled);
  prefs.putBool("metar", metarEnabled);
  prefs.putBool("night_dim", autoNightDim);
  prefs.putUChar("alrt_ctry", alertCountry);
  prefs.putBool("alrt_off", alertOfficialOn);
  prefs.putBool("alrt_ltg", alertLightningOn);
  prefs.putBool("alrt_snd", alertChimeOn);
  prefs.putUChar("bright", brightness);
  prefs.putLong("tz_off", tzOffsetSec);
  if (wx.hasCoords) {
    prefs.putBool("st_hasc", true);
    prefs.putDouble("st_lat", wx.latitude);
    prefs.putDouble("st_lon", wx.longitude);
  }
  prefs.end();
}

// ---------------- Local Clock, Auto Night-Dim & microSD History ----------------

void syncNtpTime() {
  configTime(tzOffsetSec, 0, "pool.ntp.org", "time.nist.gov");
  ntpStarted = true;
}

bool getLocalTimeNow(struct tm& tmOut) {
  time_t now = time(nullptr);
  if (now < 1700000000L) return false;
  localtime_r(&now, &tmOut);
  return true;
}

void applyEffectiveBrightness(bool previewDaytime) {
  uint8_t target = brightness;
  bool dimmed = false;
  if (!previewDaytime && autoNightDim) {
    struct tm tNow;
    if (getLocalTimeNow(tNow)) {
      if (tNow.tm_hour >= NIGHT_START_HOUR || tNow.tm_hour < NIGHT_END_HOUR) {
        target = min(brightness, NIGHT_DIM_BRIGHTNESS);
        dimmed = true;
      }
    }
  }
  isNightDimmed = dimmed;
  M5.Display.setBrightness(target);
}

void compactSDHistoryFile() {
  if (!sdReady || hist.count == 0) return;
  File f = SD.open(SD_HIST_PATH, FILE_WRITE);
  if (!f) return;
  f.println("epoch,tempC,hum,windAvg,windGust,press,solar,rain1m,batV,windDir");
  for (int i = 0; i < hist.count; i++) {
    int k = hist.idx(i);
    f.printf("0,%.2f,%.1f,%.2f,%.2f,%.2f,%.0f,%.3f,%.2f,%d\n",
             hist.tempC[k], hist.humidity[k], hist.windAvg[k], hist.windGust[k],
             hist.pressure[k], hist.solarRad[k], hist.rain1Min[k], hist.batteryV[k],
             (int)hist.windDir[k]);
  }
  f.close();
}

void formatBytes(uint64_t bytes, char* out, size_t sz) {
  if (bytes >= 1073741824ULL) {
    snprintf(out, sz, "%.1f GB", bytes / 1073741824.0);
  } else if (bytes >= 1048576ULL) {
    snprintf(out, sz, "%.1f MB", bytes / 1048576.0);
  } else if (bytes >= 1024ULL) {
    snprintf(out, sz, "%.0f KB", bytes / 1024.0);
  } else {
    snprintf(out, sz, "%llu B", (unsigned long long)bytes);
  }
}

void updateSDCardInfo() {
  if (!sdReady) {
    sdTotalBytes    = 0;
    sdUsedBytes     = 0;
    sdHistFileBytes = 0;
    sdBatFileBytes  = 0;
    return;
  }
  sdTotalBytes = SD.totalBytes();
  if (sdTotalBytes == 0) sdTotalBytes = SD.cardSize();
  sdUsedBytes  = SD.usedBytes();

  sdHistFileBytes = 0;
  if (SD.exists(SD_HIST_PATH)) {
    File f = SD.open(SD_HIST_PATH, FILE_READ);
    if (f) { sdHistFileBytes = (uint32_t)f.size(); f.close(); }
  }
  sdBatFileBytes = 0;
  if (SD.exists(SD_BAT_PATH)) {
    File f = SD.open(SD_BAT_PATH, FILE_READ);
    if (f) { sdBatFileBytes = (uint32_t)f.size(); f.close(); }
  }
}

void initSDAndLoadHistory() {
  SPI.begin(SD_SPI_SCK_PIN, SD_SPI_MISO_PIN, SD_SPI_MOSI_PIN, SD_SPI_CS_PIN);
  if (!SD.begin(SD_SPI_CS_PIN, SPI, 25000000)) {
    if (!SD.begin(SD_SPI_CS_PIN, SPI, 10000000)) {
      sdReady = false;
      Serial.println("[SD] No microSD card detected");
      return;
    }
  }
  sdReady = true;
  Serial.println("[SD] microSD mounted");

  if (!SD.exists(SD_HIST_PATH)) return;

  File f = SD.open(SD_HIST_PATH, FILE_READ);
  if (!f) return;

  size_t fileSize = f.size();
  int loaded = 0;
  char line[140];
  while (f.available()) {
    int len = f.readBytesUntil('\n', line, sizeof(line) - 1);
    if (len <= 0) continue;
    line[len] = '\0';
    if (line[0] == 'e' || line[0] == '#' || len < 10) continue; // skip header

    long ep = 0;
    float t, h, wa, wg, p, s, r, b;
    int wd = -1;
    int parsed = sscanf(line, "%ld,%f,%f,%f,%f,%f,%f,%f,%f,%d",
                        &ep, &t, &h, &wa, &wg, &p, &s, &r, &b, &wd);
    if (parsed >= 9) {
      hist.push(t, h, wa, wg, p, s, r, b, (parsed >= 10) ? wd : -1);
      loaded++;
    }
  }
  f.close();

  sdLoadedCount = min(loaded, HIST_LEN);
  Serial.printf("[SD] Loaded %d history samples (file %u B)\n", sdLoadedCount, (unsigned)fileSize);

  // Compact CSV if it grew beyond ~250 KB so boot stays fast
  if (fileSize > 250000) {
    compactSDHistoryFile();
    Serial.println("[SD] Compacted history CSV to last 24h");
  }
}

void appendHistoryToSD(float t, float h, float wa, float wg, float p, float s, float r, float b, int wd) {
  if (!sdReady) return;
  bool needHeader = !SD.exists(SD_HIST_PATH);
  File f = SD.open(SD_HIST_PATH, FILE_APPEND);
  if (!f) return;
  if (needHeader) {
    f.println("epoch,tempC,hum,windAvg,windGust,press,solar,rain1m,batV,windDir");
  }
  long ep = (long)time(nullptr);
  f.printf("%ld,%.2f,%.1f,%.2f,%.2f,%.2f,%.0f,%.3f,%.2f,%d\n",
           ep, t, h, wa, wg, p, s, r, b, wd);
  f.close();
}

void compactSDBatteryFile() {
  if (!sdReady || batHist.count == 0) return;
  File f = SD.open(SD_BAT_PATH, FILE_WRITE);
  if (!f) return;
  f.println("epoch,pct,voltage,charging,rssi,udpPkts,tcpPkts");
  for (int i = 0; i < batHist.count; i++) {
    int k = batHist.idx(i);
    f.printf("0,%.1f,%.3f,%d,%.0f,%.0f,%.0f\n",
             batHist.pct[k], batHist.voltage[k], (int)batHist.charging[k],
             batHist.rssi[k], batHist.udpPkts[k], batHist.tcpPkts[k]);
  }
  f.close();
}

void loadSDBatteryHistory() {
  if (!sdReady || !SD.exists(SD_BAT_PATH)) return;
  File f = SD.open(SD_BAT_PATH, FILE_READ);
  if (!f) return;

  size_t fileSize = f.size();
  int loaded = 0;
  char line[112];
  while (f.available()) {
    int len = f.readBytesUntil('\n', line, sizeof(line) - 1);
    if (len <= 0) continue;
    line[len] = '\0';
    if (line[0] == 'e' || line[0] == '#' || len < 5) continue;

    long ep = 0;
    float p = 0.0f, v = 0.0f, rssiVal = -100.0f, uPktsVal = 0.0f, tPktsVal = 0.0f;
    int chg = 0;
    int parsed = sscanf(line, "%ld,%f,%f,%d,%f,%f,%f",
                        &ep, &p, &v, &chg, &rssiVal, &uPktsVal, &tPktsVal);
    if (parsed >= 4) {
      batHist.push(p, v, chg != 0,
                   (parsed >= 5) ? rssiVal  : -100.0f,
                   (parsed >= 6) ? uPktsVal : 0.0f,
                   (parsed >= 7) ? tPktsVal : 0.0f);
      loaded++;
    }
  }
  f.close();

  Serial.printf("[SD] Loaded %d Tab5 battery/net samples (file %u B)\n", min(loaded, HIST_LEN), (unsigned)fileSize);
  if (fileSize > 200000) {
    compactSDBatteryFile();
  }
}

void appendBatteryToSD(float p, float v, bool chg, float rssiVal, float uPktsVal, float tPktsVal) {
  if (!sdReady) return;
  bool needHeader = !SD.exists(SD_BAT_PATH);
  File f = SD.open(SD_BAT_PATH, FILE_APPEND);
  if (!f) return;
  if (needHeader) {
    f.println("epoch,pct,voltage,charging,rssi,udpPkts,tcpPkts");
  }
  long ep = (long)time(nullptr);
  f.printf("%ld,%.1f,%.3f,%d,%.0f,%.0f,%.0f\n", ep, p, v, chg ? 1 : 0, rssiVal, uPktsVal, tPktsVal);
  f.close();
}

void sampleTab5Battery() {
  int pct = constrain(M5.Power.getBatteryLevel(), 0, 100);
  float voltV = M5.Power.getBatteryVoltage() / 1000.0f;
  bool chg = M5.Power.isCharging();
  float rssiVal = (WiFi.status() == WL_CONNECTED) ? (float)WiFi.RSSI() : -100.0f;

  float uPktsVal = (float)udpPktsThisMin;
  udpPktsLastMin = udpPktsThisMin;
  udpPktsThisMin = 0;

  portENTER_CRITICAL(&netMux);
  uint32_t tcpSnap = tcpPktsThisMin;
  tcpPktsThisMin   = 0;
  portEXIT_CRITICAL(&netMux);
  tcpPktsLastMin = tcpSnap;
  float tPktsVal = (float)tcpSnap;

  if (xSemaphoreTake(wxMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
    batHist.push((float)pct, voltV, chg, rssiVal, uPktsVal, tPktsVal);
    if (currentPage == PAGE_BATTERY) {
      needsRedraw = true;
    }
    xSemaphoreGive(wxMutex);
  }
  appendBatteryToSD((float)pct, voltV, chg, rssiVal, uPktsVal, tPktsVal);
  lastBatSampleMs = millis();
}

void initMonthlySlots() {
  struct tm tNow;
  if (!getLocalTimeNow(tNow)) return;

  int curY = tNow.tm_year + 1900;
  int curM = tNow.tm_mon + 1;  // 1..12

  // Preserve any existing records matching the rolling 12-month window
  MonthlyRecord oldCopy[RECORD_MONTHS];
  for (int i = 0; i < RECORD_MONTHS; i++) oldCopy[i] = monthlyRecs[i];

  for (int i = 0; i < RECORD_MONTHS; i++) {
    int offset = i - (RECORD_MONTHS - 1);  // -11 .. 0
    int m = curM + offset;
    int y = curY;
    while (m <= 0) { m += 12; y--; }
    while (m > 12) { m -= 12; y++; }

    MonthlyRecord fresh;
    fresh.year  = y;
    fresh.month = m;

    for (int j = 0; j < RECORD_MONTHS; j++) {
      if (oldCopy[j].valid && oldCopy[j].year == y && oldCopy[j].month == m) {
        fresh = oldCopy[j];
        break;
      }
    }
    monthlyRecs[i] = fresh;
  }
}

void saveSDMonthlyRecords() {
  if (!sdReady) return;
  File f = SD.open(SD_REC_PATH, FILE_WRITE);
  if (!f) return;
  f.println("year,month,maxTempC,minTempC,maxGustMs,precipSumMm,maxDayRainMm");
  for (int i = 0; i < RECORD_MONTHS; i++) {
    const MonthlyRecord& r = monthlyRecs[i];
    if (!r.valid || r.year <= 0 || r.month <= 0) continue;
    f.printf("%d,%d,%.2f,%.2f,%.2f,%.2f,%.2f\n",
             r.year, r.month, r.maxTempC, r.minTempC,
             r.maxGustMs, r.precipSumMm, r.maxDayRainMm);
  }
  f.close();
  monthlyRecordsDirty = false;
  lastRecordsSaveMs   = millis();
}

void loadSDMonthlyRecords() {
  if (!sdReady || !SD.exists(SD_REC_PATH)) return;
  File f = SD.open(SD_REC_PATH, FILE_READ);
  if (!f) return;

  initMonthlySlots();
  int loaded = 0;
  char line[128];
  while (f.available()) {
    int len = f.readBytesUntil('\n', line, sizeof(line) - 1);
    if (len <= 0) continue;
    line[len] = '\0';
    if (line[0] == 'y' || line[0] == '#' || len < 8) continue;

    int y = 0, m = 0;
    float mxT = 0, mnT = 0, mxG = 0, pSum = 0, mxD = 0;
    if (sscanf(line, "%d,%d,%f,%f,%f,%f,%f", &y, &m, &mxT, &mnT, &mxG, &pSum, &mxD) == 7) {
      // Match into current 12-month slots, or fill sequentially if NTP time isn't synced yet
      int targetIdx = -1;
      for (int i = 0; i < RECORD_MONTHS; i++) {
        if (monthlyRecs[i].year == y && monthlyRecs[i].month == m) {
          targetIdx = i;
          break;
        }
      }
      if (targetIdx < 0 && loaded < RECORD_MONTHS && monthlyRecs[loaded].year == 0) {
        targetIdx = loaded;
      }
      if (targetIdx >= 0) {
        monthlyRecs[targetIdx].year         = y;
        monthlyRecs[targetIdx].month        = m;
        monthlyRecs[targetIdx].valid        = true;
        monthlyRecs[targetIdx].maxTempC     = mxT;
        monthlyRecs[targetIdx].minTempC     = mnT;
        monthlyRecs[targetIdx].maxGustMs    = mxG;
        monthlyRecs[targetIdx].precipSumMm  = pSum;
        monthlyRecs[targetIdx].maxDayRainMm = mxD;
        loaded++;
      }
    }
  }
  f.close();

  if (loaded > 0) {
    recordsReady = true;
    Serial.printf("[SD] Loaded %d monthly weather record rows\n", loaded);
  }
}

void updateCurrentMonthFromLiveObs(float tempC, float gustMs, float rain1MinMm) {
  struct tm tNow;
  if (!getLocalTimeNow(tNow)) return;

  int curY = tNow.tm_year + 1900;
  int curM = tNow.tm_mon + 1;

  if (monthlyRecs[RECORD_MONTHS - 1].year != curY ||
      monthlyRecs[RECORD_MONTHS - 1].month != curM) {
    initMonthlySlots();
  }

  MonthlyRecord& cur = monthlyRecs[RECORD_MONTHS - 1];
  bool changed = false;

  if (!cur.valid) {
    cur.year         = curY;
    cur.month        = curM;
    cur.valid        = true;
    cur.maxTempC     = tempC;
    cur.minTempC     = tempC;
    cur.maxGustMs    = gustMs;
    cur.precipSumMm  = max(0.0f, rain1MinMm);
    cur.maxDayRainMm = max(0.0f, rain1MinMm);
    changed = true;
  } else {
    if (tempC > cur.maxTempC)  { cur.maxTempC  = tempC;  changed = true; }
    if (tempC < cur.minTempC)  { cur.minTempC  = tempC;  changed = true; }
    if (gustMs > cur.maxGustMs){ cur.maxGustMs = gustMs; changed = true; }
    if (rain1MinMm > 0.0f) {
      cur.precipSumMm += rain1MinMm;
      float r24 = hist.rain24h();
      if (r24 > cur.maxDayRainMm) cur.maxDayRainMm = r24;
      if (cur.precipSumMm < cur.maxDayRainMm) cur.precipSumMm = cur.maxDayRainMm;
      changed = true;
    }
  }

  if (changed) {
    recordsReady        = true;
    monthlyRecordsDirty = true;
  }
}

// ---------------- Full-App Screenshot Exporter (24-bit BMP -> microSD) ----------------

bool saveCanvasToBmp(const char* path) {
  if (!sdReady) return false;

  const int32_t w = canvas.width();
  const int32_t h = canvas.height();
  if (w <= 0 || h <= 0) return false;

  const uint32_t rowBytes = ((uint32_t)w * 3U + 3U) & ~3U;
  const uint32_t imgBytes = rowBytes * (uint32_t)h;
  const uint32_t fileSize = 54U + imgBytes;

  uint8_t* rowBuf = (uint8_t*)malloc(rowBytes);
  if (!rowBuf) return false;

  File f = SD.open(path, FILE_WRITE);
  if (!f) {
    free(rowBuf);
    return false;
  }

  // Standard 54-byte 24-bit uncompressed BMP header (bottom-up rows)
  uint8_t hdr[54] = { 0 };
  hdr[0] = 'B';
  hdr[1] = 'M';
  hdr[2] = (uint8_t)(fileSize & 0xFF);
  hdr[3] = (uint8_t)((fileSize >> 8) & 0xFF);
  hdr[4] = (uint8_t)((fileSize >> 16) & 0xFF);
  hdr[5] = (uint8_t)((fileSize >> 24) & 0xFF);
  hdr[10] = 54;  // Pixel data offset
  hdr[14] = 40;  // DIB header size (BITMAPINFOHEADER)
  hdr[18] = (uint8_t)(w & 0xFF);
  hdr[19] = (uint8_t)((w >> 8) & 0xFF);
  hdr[20] = (uint8_t)((w >> 16) & 0xFF);
  hdr[21] = (uint8_t)((w >> 24) & 0xFF);
  hdr[22] = (uint8_t)(h & 0xFF);
  hdr[23] = (uint8_t)((h >> 8) & 0xFF);
  hdr[24] = (uint8_t)((h >> 16) & 0xFF);
  hdr[25] = (uint8_t)((h >> 24) & 0xFF);
  hdr[26] = 1;   // Planes
  hdr[28] = 24;  // Bits per pixel (BGR888)
  hdr[34] = (uint8_t)(imgBytes & 0xFF);
  hdr[35] = (uint8_t)((imgBytes >> 8) & 0xFF);
  hdr[36] = (uint8_t)((imgBytes >> 16) & 0xFF);
  hdr[37] = (uint8_t)((imgBytes >> 24) & 0xFF);

  bool ok = (f.write(hdr, sizeof(hdr)) == sizeof(hdr));
  if (ok) {
    // Zero any trailing row padding bytes
    for (uint32_t p = (uint32_t)w * 3U; p < rowBytes; p++) rowBuf[p] = 0;

    for (int32_t y = h - 1; y >= 0; y--) {
      canvas.readRectRGB(0, y, w, 1, rowBuf);
      // Convert RGB888 -> BGR888 in-place for BMP
      for (int32_t x = 0; x < w; x++) {
        uint32_t idx = (uint32_t)x * 3U;
        uint8_t tmp     = rowBuf[idx];
        rowBuf[idx]     = rowBuf[idx + 2];
        rowBuf[idx + 2] = tmp;
      }
      if (f.write(rowBuf, rowBytes) != rowBytes) {
        ok = false;
        break;
      }
      if ((y & 63) == 0) yield();
    }
  }

  f.close();
  free(rowBuf);
  return ok;
}

int captureAllScreenshotsToSD() {
  if (!sdReady) {
    screenshotStatus = tr("No microSD card detected", "Aucune carte microSD");
    return 0;
  }

  if (!SD.exists("/screenshots")) {
    SD.mkdir("/screenshots");
  }

  struct ShotEntry {
    Page        page;
    const char* filename;
  };
  static const ShotEntry kShots[] = {
    { PAGE_MAIN,     "/screenshots/01_main.bmp"     },
    { PAGE_TEMP,     "/screenshots/02_temp.bmp"     },
    { PAGE_WIND,     "/screenshots/03_wind.bmp"     },
    { PAGE_PRESSURE, "/screenshots/04_pressure.bmp" },
    { PAGE_RAIN,     "/screenshots/05_rain.bmp"     },
    { PAGE_FORECAST, "/screenshots/06_forecast.bmp" },
    { PAGE_STATUS,   "/screenshots/07_status.bmp"   },
    { PAGE_MAP,      "/screenshots/08_map.bmp"      },
    { PAGE_CLOCK,    "/screenshots/09_clock.bmp"    },
    { PAGE_BATTERY,  "/screenshots/10_battery.bmp"  },
    { PAGE_ALERTS,   "/screenshots/11_alerts.bmp"   },
    { PAGE_SOLAR,    "/screenshots/12_solar.bmp"    },
    { PAGE_LUNAR,    "/screenshots/13_lunar.bmp"    },
    { PAGE_RECORDS,  "/screenshots/14_records.bmp"  },
    { PAGE_SETTINGS, "/screenshots/15_settings.bmp" }
  };

  const int total = (int)(sizeof(kShots) / sizeof(kShots[0]));
  Page savedPage = currentPage;
  int savedCount = 0;

  // Clear previous status banner before capturing PAGE_SETTINGS
  screenshotStatus = "";

  for (int i = 0; i < total; i++) {
    currentPage = kShots[i].page;
    drawCurrentView();
    if (saveCanvasToBmp(kShots[i].filename)) {
      savedCount++;
      Serial.printf("[SHOT] Saved %s (%d/%d)\n", kShots[i].filename, savedCount, total);
    } else {
      Serial.printf("[SHOT] Failed %s\n", kShots[i].filename);
    }
    yield();
  }

  currentPage = savedPage;
  updateSDCardInfo();

  char msg[64];
  snprintf(msg, sizeof(msg),
           tr("Saved %d/%d -> /screenshots", "%d/%d -> /screenshots"),
           savedCount, total);
  screenshotStatus = msg;
  needsRedraw = true;
  return savedCount;
}

// ---------------- Optional Anti-Aliased VLW Smooth Fonts (/fonts on microSD -> PSRAM) ----------------

void loadSmoothFontsFromSD() {
  smoothFontsLoaded = 0;
  for (int i = 0; i < UI_FONT_COUNT; i++) {
    if (vlwFontBuf[i]) {
      free(vlwFontBuf[i]);
      vlwFontBuf[i] = nullptr;
    }
  }

  if (!sdReady || !SD.exists("/fonts")) {
    Serial.println("[FONT] /fonts not found on microSD -> using built-in FreeSans fonts");
    return;
  }

  static const char* const kFontPaths[UI_FONT_COUNT] = {
    "/fonts/ui_reg_16.vlw",
    "/fonts/ui_bold_16.vlw",
    "/fonts/ui_reg_22.vlw",
    "/fonts/ui_bold_22.vlw",
    "/fonts/ui_reg_32.vlw",
    "/fonts/ui_bold_32.vlw",
    "/fonts/ui_bold_44.vlw",
    "/fonts/ui_bold_88.vlw"
  };

  size_t totalBytes = 0;
  for (int i = 0; i < UI_FONT_COUNT; i++) {
    if (!SD.exists(kFontPaths[i])) continue;
    File f = SD.open(kFontPaths[i], FILE_READ);
    if (!f) continue;

    size_t sz = f.size();
    if (sz >= 64 && sz <= 262144) {
      uint8_t* buf = (uint8_t*)ps_malloc(sz);
      if (buf) {
        size_t got = f.read(buf, sz);
        uint32_t gCount  = ((uint32_t)buf[0] << 24) | ((uint32_t)buf[1] << 16) | ((uint32_t)buf[2] << 8) | buf[3];
        uint32_t version = ((uint32_t)buf[4] << 24) | ((uint32_t)buf[5] << 16) | ((uint32_t)buf[6] << 8) | buf[7];
        bool validHeader = (got == sz && version == 11 && gCount > 0 && gCount < 1000 && sz >= (24 + gCount * 28));
        uint32_t maxGlyphBytes = 0;
        if (validHeader) {
          for (uint32_t g = 0; g < gCount; g++) {
            const uint8_t* gp = buf + 24 + g * 28;
            uint32_t gh = ((uint32_t)gp[4] << 24) | ((uint32_t)gp[5] << 16) | ((uint32_t)gp[6] << 8) | gp[7];
            uint32_t gw = ((uint32_t)gp[8] << 24) | ((uint32_t)gp[9] << 16) | ((uint32_t)gp[10] << 8) | gp[11];
            uint32_t px = gw * gh;
            if (px > maxGlyphBytes) maxGlyphBytes = px;
          }
        }
        // LovyanGFX unpacks each VLW glyph onto the task stack via alloca(w * h); cap at 6 KB for safety
        if (validHeader && maxGlyphBytes <= 6144) {
          vlwFontBuf[i] = buf;
          smoothFontsLoaded++;
          totalBytes += sz;
        } else {
          Serial.printf("[FONT] Skipped %s (maxGlyph=%u B)\n", kFontPaths[i], (unsigned)maxGlyphBytes);
          free(buf);
        }
      }
    }
    f.close();
  }

  Serial.printf("[FONT] Loaded %d/%d smooth VLW fonts into PSRAM (%u KB)\n",
                smoothFontsLoaded, (int)UI_FONT_COUNT, (unsigned)(totalBytes / 1024));
}
