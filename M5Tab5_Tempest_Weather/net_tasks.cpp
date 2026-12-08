#include "net_tasks.h"
#include "storage.h"
#include "ui_widgets.h"
#include "touch.h"
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

void recordsTask(void* param) {
  String stId = "";
  String stTok = "";
  struct tm tNow;
  bool hasTime = getLocalTimeNow(tNow);

  if (xSemaphoreTake(wxMutex, pdMS_TO_TICKS(1000)) == pdTRUE) {
    stId  = stationId;
    stTok = stationToken;
    recordsStatus = tr("Loading 12-month Tempest stats...", "Chargement stats Tempest 12 mois...");
    xSemaphoreGive(wxMutex);
  } else {
    recordsFetching = false;
    vTaskDelete(NULL);
    return;
  }

  if (WiFi.status() != WL_CONNECTED || !hasTime) {
    if (xSemaphoreTake(wxMutex, pdMS_TO_TICKS(500)) == pdTRUE) {
      recordsStatus = tr("Waiting for Wi-Fi / NTP time...", "En attente Wi-Fi / heure NTP...");
      needsRedraw = true;
      xSemaphoreGive(wxMutex);
    }
    recordsFetching = false;
    vTaskDelete(NULL);
    return;
  }

  if (stId.length() == 0 || stTok.length() == 0) {
    if (xSemaphoreTake(wxMutex, pdMS_TO_TICKS(500)) == pdTRUE) {
      recordsStatus = tr("Configure Station ID & Token in Settings", "Configurer ID & Jeton dans Parametres");
      needsRedraw = true;
      xSemaphoreGive(wxMutex);
    }
    recordsFetching = false;
    vTaskDelete(NULL);
    return;
  }

  int curY = tNow.tm_year + 1900;
  int curM = tNow.tm_mon + 1;

  int startY = curY;
  int startM = curM - 11;
  while (startM <= 0) { startM += 12; startY--; }

  // Build 12 target slots (oldest to newest)
  MonthlyRecord fetched[RECORD_MONTHS];
  for (int i = 0; i < RECORD_MONTHS; i++) {
    int m = startM + i;
    int y = startY;
    while (m > 12) { m -= 12; y++; }
    fetched[i].year  = y;
    fetched[i].month = m;
  }

  // Tempest Cloud API: Station Daily Statistics (stats_day array)
  String url = "https://swd.weatherflow.com/swd/rest/stats/station/" + stId + "?token=" + stTok;

  WiFiClientSecure client;
  client.setInsecure();
  client.setTimeout(15);

  HTTPClient http;
  http.useHTTP10(true);

  bool ok = false;
  int  daysParsed = 0;
  String errStatus = "";

  if (http.begin(client, url)) {
    http.setUserAgent("M5Tab5Tempest/1.0 (ESP32-P4)");
    http.addHeader("Accept-Encoding", "identity");
    http.setTimeout(15000);

    int code = http.GET();
    if (code == 200) {
      String payload = http.getString();
      http.end();
      client.stop();
      recordTcpPackets(payload.length(), true);

      // Lightweight row-by-row parser on "stats_day":[ ... ] (zero extra JSON heap overhead)
      // Each row: ["YYYY-MM-DD", pAvg, pHi, pLo, tAvg, tHi(5), tLo(6), ..., wGust(20), ..., rainToday(28), rainFinal(29), ...]
      int sdPos = payload.indexOf("\"stats_day\"");
      if (sdPos >= 0) {
        int arrStart = payload.indexOf('[', sdPos);
        if (arrStart >= 0) {
          int pos = arrStart + 1;
          int pLen = payload.length();

          while (pos < pLen) {
            // Find next row '[' or end of stats_day ']'
            while (pos < pLen && payload[pos] != '[' && payload[pos] != ']') pos++;
            if (pos >= pLen || payload[pos] == ']') break;

            int rowEnd = payload.indexOf(']', pos + 1);
            if (rowEnd < 0) break;

            // Parse date "YYYY-MM-DD" at index 0
            int q1 = payload.indexOf('"', pos + 1);
            int q2 = (q1 >= 0 && q1 < rowEnd) ? payload.indexOf('"', q1 + 1) : -1;
            if (q1 >= 0 && q2 > q1) {
              int dy = 0, dm = 0;
              if (sscanf(payload.c_str() + q1 + 1, "%d-%d", &dy, &dm) == 2) {
                int slot = (dy - startY) * 12 + (dm - startM);
                if (slot >= 0 && slot < RECORD_MONTHS) {
                  MonthlyRecord& rec = fetched[slot];
                  bool hasAny = false;
                  bool hasRainRaw = false, hasRainFinal = false;
                  float rainRaw = 0.0f, rainFinal = 0.0f;

                  // Walk comma-separated fields from index 1..29
                  int col = 0;
                  int fStart = q2 + 1;
                  while (fStart < rowEnd && col < 30) {
                    int comma = payload.indexOf(',', fStart);
                    if (comma < 0 || comma > rowEnd) break;
                    col++;
                    int valStart = comma + 1;
                    int nextComma = payload.indexOf(',', valStart);
                    int valEnd = (nextComma >= 0 && nextComma < rowEnd) ? nextComma : rowEnd;

                    if (col == 5 || col == 6 || col == 20 || col == 28 || col == 29) {
                      while (valStart < valEnd && payload[valStart] == ' ') valStart++;
                      if (valStart < valEnd && payload[valStart] != 'n' && payload[valStart] != 'N') {
                        float v = strtof(payload.c_str() + valStart, nullptr);
                        if (col == 5) {
                          if (!rec.valid || v > rec.maxTempC) rec.maxTempC = v;
                          hasAny = true;
                        } else if (col == 6) {
                          if (!rec.valid || v < rec.minTempC) rec.minTempC = v;
                          hasAny = true;
                        } else if (col == 20) {
                          if (v > rec.maxGustMs) rec.maxGustMs = v;
                          hasAny = true;
                        } else if (col == 28) {
                          rainRaw = max(0.0f, v);
                          hasRainRaw = true;
                        } else if (col == 29) {
                          rainFinal = max(0.0f, v);
                          hasRainFinal = true;
                        }
                      }
                    }
                    fStart = valEnd;
                  }

                  if (hasRainFinal || hasRainRaw) {
                    float dayRain = hasRainFinal ? rainFinal : rainRaw;
                    rec.precipSumMm += dayRain;
                    if (dayRain > rec.maxDayRainMm) rec.maxDayRainMm = dayRain;
                    hasAny = true;
                  }
                  if (hasAny) {
                    rec.valid = true;
                    daysParsed++;
                  }
                }
              }
            }
            pos = rowEnd + 1;
          }
          ok = true;
        } else {
          errStatus = tr("No stats_day array in response", "Aucun tableau stats_day");
        }
      } else {
        errStatus = tr("No stats_day in Tempest API", "Pas de stats_day dans l'API Tempest");
      }
    } else {
      http.end();
      client.stop();
      errStatus = String("Tempest API HTTP ") + String(code);
    }
  } else {
    errStatus = "Tempest HTTP begin failed";
  }

  if (xSemaphoreTake(wxMutex, pdMS_TO_TICKS(500)) == pdTRUE) {
    if (ok) {
      // Merge with any existing local Tempest extremes so today's live peaks are preserved
      for (int i = 0; i < RECORD_MONTHS; i++) {
        MonthlyRecord& f = fetched[i];
        MonthlyRecord  existing;
        for (int j = 0; j < RECORD_MONTHS; j++) {
          if (monthlyRecs[j].valid &&
              monthlyRecs[j].year == f.year &&
              monthlyRecs[j].month == f.month) {
            existing = monthlyRecs[j];
            break;
          }
        }
        if (f.valid && existing.valid) {
          if (existing.maxTempC     > f.maxTempC)     f.maxTempC     = existing.maxTempC;
          if (existing.minTempC     < f.minTempC)     f.minTempC     = existing.minTempC;
          if (existing.maxGustMs    > f.maxGustMs)    f.maxGustMs    = existing.maxGustMs;
          if (existing.precipSumMm  > f.precipSumMm)  f.precipSumMm  = existing.precipSumMm;
          if (existing.maxDayRainMm > f.maxDayRainMm) f.maxDayRainMm = existing.maxDayRainMm;
          if (f.precipSumMm < f.maxDayRainMm) f.precipSumMm = f.maxDayRainMm;
        } else if (!f.valid && existing.valid) {
          f = existing;
        }
        monthlyRecs[i] = f;
      }
      recordsReady       = true;
      lastRecordsFetchMs = millis();
      recordsStatus      = "";
      saveSDMonthlyRecords();
    } else {
      recordsStatus = errStatus;
    }
    needsRedraw = true;
    xSemaphoreGive(wxMutex);
  }

  Serial.printf("[RECORDS] Tempest stats ok=%d days=%d status=%s\n", ok ? 1 : 0, daysParsed, errStatus.c_str());
  recordsFetching = false;
  vTaskDelete(NULL);
}

void fetchMonthlyRecords() {
  if (recordsFetching) return;
  recordsFetching = true;

  BaseType_t ok = xTaskCreatePinnedToCore(
    recordsTask, "RecordsTask", 16384, nullptr, 1, nullptr, 0
  );
  if (ok != pdPASS) {
    recordsFetching = false;
  }
}

bool connectWiFiWithUI() {
  if (wifiSsid.length() == 0) {
    currentPage = PAGE_WIFI_NEEDED;
    needsRedraw = true;
    return false;
  }

  WiFi.mode(WIFI_STA);
  if (WiFi.status() == WL_CONNECTED) {
    WiFi.disconnect(false);
    delay(100);
  }
  WiFi.begin(wifiSsid.c_str(), wifiPass.length() > 0 ? wifiPass.c_str() : nullptr);

  unsigned long startMs = millis();
  int dotCount = 0;
  unsigned long lastAnimMs = 0;
  bool timedOut = false;

  while (true) {
    M5.update();
    auto t = M5.Touch.getDetail();
    if (t.isPressed()) {
      if (!timedOut) {
        if (t.x >= 520 && t.x <= 760 && t.y >= 410 && t.y <= 478) {
          WiFi.disconnect(false);
          openWifiSetup();
          return false;
        }
      } else {
        if (t.x >= 390 && t.x <= 630 && t.y >= 410 && t.y <= 478) {
          WiFi.disconnect(false);
          openWifiSetup();
          return false;
        }
        if (t.x >= 650 && t.x <= 890 && t.y >= 410 && t.y <= 478) {
          WiFi.begin(wifiSsid.c_str(), wifiPass.length() > 0 ? wifiPass.c_str() : nullptr);
          startMs = millis();
          timedOut = false;
          lastAnimMs = 0;
        }
      }
    }

    wl_status_t st = WiFi.status();
    if (!timedOut && st == WL_CONNECTED) {
      udp.begin(UDP_PORT);
      syncNtpTime();
      currentPage = PAGE_MAIN;
      if (isStationConfigured()) {
        fetchForecast();
      }
      needsRedraw = true;
      return true;
    }

    unsigned long elapsed = millis() - startMs;
    if (!timedOut && (elapsed >= WIFI_CONNECT_TIMEOUT_MS)) {
      timedOut = true;
      WiFi.disconnect(false);
      lastAnimMs = 0;
    }

    if (lastAnimMs == 0 || (millis() - lastAnimMs >= 350)) {
      lastAnimMs = millis();
      dotCount = (dotCount + 1) % 4;

      canvas.fillScreen(COL_BG);
      setUiFont(UI_FONT_BOLD_24);
      canvas.setTextDatum(MC_DATUM);

      if (!timedOut) {
        String msg = "Connecting to Wi-Fi";
        for (int i = 0; i < dotCount; i++) msg += ".";
        canvas.setTextColor(COL_TEXT);
        canvas.drawString(msg.c_str(), 640, 275);

        int secsLeft = max(0, (int)((WIFI_CONNECT_TIMEOUT_MS - elapsed) / 1000UL));
        char sub[96];
        snprintf(sub, sizeof(sub), "Network: %s  (%ds)  [%s]",
                 wifiSsid.c_str(), secsLeft, wifiStatusText(st));
        setUiFont(UI_FONT_12);
        canvas.setTextColor(COL_MUTED);
        canvas.drawString(sub, 640, 335);

        canvas.fillRoundRect(520, 410, 240, 68, 14, COL_TILE);
        canvas.drawRoundRect(520, 410, 240, 68, 14, COL_BORDER);
        drawGearIcon(564, 444, 13, COL_YELLOW, COL_TILE);

        setUiFont(UI_FONT_BOLD_12);
        canvas.setTextDatum(ML_DATUM);
        canvas.setTextColor(COL_TEXT);
        canvas.drawString("Wi-Fi Setup", 595, 444);
      } else {
        canvas.setTextColor(COL_RED);
        canvas.drawString("Wi-Fi Connection Timed Out", 640, 275);

        char sub[96];
        snprintf(sub, sizeof(sub), "Could not connect to \"%s\" (%s)",
                 wifiSsid.c_str(), wifiStatusText(st));
        setUiFont(UI_FONT_12);
        canvas.setTextColor(COL_MUTED);
        canvas.drawString(sub, 640, 335);

        canvas.fillRoundRect(390, 410, 240, 68, 14, COL_TILE);
        canvas.drawRoundRect(390, 410, 240, 68, 14, COL_YELLOW);
        drawGearIcon(434, 444, 13, COL_YELLOW, COL_TILE);
        setUiFont(UI_FONT_BOLD_12);
        canvas.setTextDatum(ML_DATUM);
        canvas.setTextColor(COL_TEXT);
        canvas.drawString("Wi-Fi Setup", 465, 444);

        canvas.fillRoundRect(650, 410, 240, 68, 14, COL_TILE);
        canvas.drawRoundRect(650, 410, 240, 68, 14, COL_GREEN);
        setUiFont(UI_FONT_BOLD_12);
        canvas.setTextDatum(MC_DATUM);
        canvas.setTextColor(COL_GREEN);
        canvas.drawString("Retry", 770, 444);
      }

      canvas.pushSprite(0, 0);
    }
    delay(20);
  }
}

// ---------------- Background OpenStreetMap + METAR Loader ----------------

void mapTask(void* param) {
  int z = (int)(intptr_t)param;
  double lat = 0.0, lon = 0.0;
  bool hasC = false;

  if (xSemaphoreTake(wxMutex, pdMS_TO_TICKS(500)) == pdTRUE) {
    lat  = wx.latitude;
    lon  = wx.longitude;
    hasC = wx.hasCoords;
    mapStatus   = "Loading map, radar & METARs...";
    metarStatus = "METAR (...)";
    radarStatus = "Radar: ...";
    baseMapCanvas.fillScreen(COL_BG);
    mapReady        = false;
    radarReady      = false;
    radarFrameCount = 0;
    radarAnimIdx    = 0;
    for (int f = 0; f < RADAR_FRAMES; f++) {
      radarFrameValid[f] = false;
      radarFrameTime[f]  = 0;
    }
    metarCount  = 0;
    needsRedraw = true;
    xSemaphoreGive(wxMutex);
  }

  if (!hasC || WiFi.status() != WL_CONNECTED) {
    if (xSemaphoreTake(wxMutex, pdMS_TO_TICKS(500)) == pdTRUE) {
      mapStatus   = hasC ? "Wi-Fi not connected" : "Configure Station ID & Token first";
      metarStatus = "METAR (0)";
      needsRedraw = true;
      xSemaphoreGive(wxMutex);
    }
    mapFetching = false;
    vTaskDelete(NULL);
    return;
  }

  double centerPxX = 0.0, centerPxY = 0.0;
  latLonToWorldPx(lat, lon, z, centerPxX, centerPxY);

  double viewLeftPx = centerPxX - (MAP_W / 2.0);
  double viewTopPx  = centerPxY - (MAP_H / 2.0);

  if (xSemaphoreTake(wxMutex, pdMS_TO_TICKS(500)) == pdTRUE) {
    mapViewLeftPx = viewLeftPx;
    mapViewTopPx  = viewTopPx;
    mapLoadedZoom = z;
    xSemaphoreGive(wxMutex);
  }

  // 1. Fetch nearby public METAR stations FIRST using a dedicated WiFiClientSecure
  //    (avoids reusing OSM's TLS client across different hosts & retries once on cold DNS)
  double n = pow(2.0, z);
  double minLon = (viewLeftPx / 256.0) / n * 360.0 - 180.0;
  double maxLon = ((viewLeftPx + MAP_W) / 256.0) / n * 360.0 - 180.0;
  double yTop   = (viewTopPx / 256.0) / n;
  double yBot   = ((viewTopPx + MAP_H) / 256.0) / n;
  double maxLat = atan(sinh(M_PI * (1.0 - 2.0 * yTop))) * 180.0 / M_PI;
  double minLat = atan(sinh(M_PI * (1.0 - 2.0 * yBot))) * 180.0 / M_PI;

  MetarStation tempMetars[MAX_METARS];
  int tempCount = 0;
  int lastMetarCode = 0;
  bool metarOk = false;

  char mUrl[192];
  // AviationWeather.gov API v4.37+ limits bbox coordinates to max 3 decimal places
  snprintf(mUrl, sizeof(mUrl),
           "https://aviationweather.gov/api/data/metar?bbox=%.3f,%.3f,%.3f,%.3f&format=json",
           minLat, minLon, maxLat, maxLon);

  for (int attempt = 0; attempt < 2 && !metarOk; attempt++) {
    if (attempt > 0) delay(300);

    WiFiClientSecure mClient;
    mClient.setInsecure();
    mClient.setTimeout(15);

    HTTPClient mHttp;
    mHttp.useHTTP10(true);
    if (mHttp.begin(mClient, mUrl)) {
      mHttp.setUserAgent("M5Tab5Tempest/1.0 (ESP32-P4)");
      mHttp.addHeader("Accept-Encoding", "identity");
      mHttp.setTimeout(15000);

      lastMetarCode = mHttp.GET();
      if (lastMetarCode == 200) {
        String mPayload = mHttp.getString();
        recordTcpPackets(mPayload.length(), true);
        mHttp.end();
        mClient.stop();

        JsonDocument mFilter;
        mFilter[0]["icaoId"] = true;
        mFilter[0]["name"]   = true;
        mFilter[0]["lat"]    = true;
        mFilter[0]["lon"]    = true;
        mFilter[0]["temp"]   = true;
        mFilter[0]["wspd"]   = true;

        JsonDocument mDoc;
        if (!deserializeJson(mDoc, mPayload, DeserializationOption::Filter(mFilter))) {
          JsonArray arr = mDoc.as<JsonArray>();
          tempCount = 0;
          for (JsonObject obj : arr) {
            if (tempCount >= MAX_METARS) break;
            if (obj["lat"].isNull() || obj["lon"].isNull()) continue;

            double mLat = obj["lat"].as<double>();
            double mLon = obj["lon"].as<double>();

            // Verify station lands inside the visible 1024x512 map frame
            double mPxX = 0.0, mPxY = 0.0;
            latLonToWorldPx(mLat, mLon, z, mPxX, mPxY);
            int relX = (int)round(mPxX - viewLeftPx);
            int relY = (int)round(mPxY - viewTopPx);
            if (relX < 4 || relX > MAP_W - 4 || relY < 4 || relY > MAP_H - 4) {
              continue;
            }

            MetarStation& m = tempMetars[tempCount];
            strncpy(m.icao, obj["icaoId"] | "----", sizeof(m.icao) - 1);
            m.icao[sizeof(m.icao) - 1] = '\0';

            String rawName = obj["name"] | "";
            int sep = rawName.indexOf(',');
            if (sep > 0) rawName = rawName.substring(0, sep);
            sep = rawName.indexOf('/');
            if (sep > 0) rawName = rawName.substring(0, sep);
            rawName.trim();
            if (rawName.length() > 14) rawName = rawName.substring(0, 14);
            strncpy(m.name, rawName.c_str(), sizeof(m.name) - 1);
            m.name[sizeof(m.name) - 1] = '\0';

            m.lat  = mLat;
            m.lon  = mLon;
            m.relX = relX;
            m.relY = relY;
            m.hasTemp = false;
            m.hasWind = false;
            if (!obj["temp"].isNull()) {
              m.tempC   = obj["temp"].as<float>();
              m.hasTemp = true;
            }
            if (!obj["wspd"].isNull()) {
              m.windMs  = obj["wspd"].as<float>() * 0.514444f;
              m.hasWind = true;
            }
            tempCount++;
          }
          metarOk = true;
        }
      } else if (lastMetarCode == 204) {
        // 204 No Content = valid response, simply 0 METAR stations in this bbox
        mHttp.end();
        mClient.stop();
        tempCount = 0;
        metarOk = true;
      } else {
        mHttp.end();
        mClient.stop();
      }
    }
  }

  // Publish METAR results immediately so pins appear as soon as tiles start drawing
  if (xSemaphoreTake(wxMutex, pdMS_TO_TICKS(500)) == pdTRUE) {
    for (int i = 0; i < tempCount; i++) {
      metars[i] = tempMetars[i];
    }
    metarCount = tempCount;
    if (metarOk) {
      metarStatus = "METAR (" + String(metarCount) + ")";
    } else {
      metarStatus = "METAR err " + String(lastMetarCode);
    }
    needsRedraw = true;
    xSemaphoreGive(wxMutex);
  }
  Serial.printf("[MAP] z=%d metarOk=%d code=%d count=%d\n", z, metarOk, lastMetarCode, tempCount);
  for (int i = 0; i < tempCount; i++) {
    Serial.printf("  METAR[%d] %s (%s) rel=(%d,%d)\n", i, tempMetars[i].icao, tempMetars[i].name, tempMetars[i].relX, tempMetars[i].relY);
  }

  // 2. Fetch Map Tiles with HTTP/1.1 Keep-Alive (reuses 1 TLS connection for Esri)
  //    and batched row redraws for 2x-4x faster loading
  int minTileX = (int)floor(viewLeftPx / 256.0);
  int maxTileX = (int)floor((viewLeftPx + MAP_W - 1.0) / 256.0);
  int minTileY = (int)floor(viewTopPx / 256.0);
  int maxTileY = (int)floor((viewTopPx + MAP_H - 1.0) / 256.0);
  int maxTile  = (int)pow(2.0, z);

  int tilesLoaded = 0;
  int tilesFailed = 0;

  WiFiClientSecure esriClient;
  esriClient.setInsecure();
  esriClient.setTimeout(12);

  HTTPClient esriHttp;
  esriHttp.setReuse(true);
  esriHttp.setTimeout(10000);

  for (int ty = minTileY; ty <= maxTileY; ty++) {
    if (ty < 0 || ty >= maxTile) continue;
    bool rowUpdated = false;

    for (int txRaw = minTileX; txRaw <= maxTileX; txRaw++) {
      int tx = txRaw % maxTile;
      if (tx < 0) tx += maxTile;

      int drawX = (int)round(txRaw * 256.0 - viewLeftPx);
      int drawY = (int)round(ty * 256.0 - viewTopPx);

      bool tileOk    = false;
      int  lastCode  = 0;
      int  lastRead  = 0;
      int  lastLen   = 0;
      bool lastPngOk = false;

      // Attempt 0: Esri over reused Keep-Alive TLS | Attempt 1: Esri fresh TLS | Attempt 2: OSM fallback
      for (int attempt = 0; attempt < 3 && !tileOk; attempt++) {
        if (attempt > 0) delay(150 * attempt);

        char url[160];
        bool useEsri = (attempt < 2);
        if (useEsri) {
          snprintf(url, sizeof(url),
                   "https://server.arcgisonline.com/ArcGIS/rest/services/World_Street_Map/MapServer/tile/%d/%d/%d",
                   z, ty, tx);
          if (attempt == 1) {
            esriHttp.end();
            esriClient.stop();
          }
        } else {
          snprintf(url, sizeof(url),
                   "https://tile.openstreetmap.org/%d/%d/%d.png",
                   z, tx, ty);
        }

        WiFiClientSecure osmClient;
        HTTPClient osmHttp;
        if (!useEsri) {
          osmClient.setInsecure();
          osmClient.setTimeout(12);
          osmHttp.useHTTP10(true);
          osmHttp.setTimeout(10000);
        }

        WiFiClientSecure& cli  = useEsri ? esriClient : osmClient;
        HTTPClient&       http = useEsri ? esriHttp   : osmHttp;

        if (http.begin(cli, url)) {
          http.setUserAgent("M5Tab5Tempest/1.0 (ESP32-P4)");
          http.addHeader("Accept-Encoding", "identity");

          lastCode = http.GET();
          if (lastCode == 200) {
            int contentLen = http.getSize();
            lastLen = contentLen;
            int allocSize  = (contentLen > 0 && contentLen < 200000) ? contentLen : 131072;
            uint8_t* imgBuf = (uint8_t*)ps_malloc(allocSize);
            if (imgBuf) {
              WiFiClient* stream = http.getStreamPtr();
              int readTotal = 0;
              unsigned long t0 = millis();
              while ((millis() - t0 < 8000) && (readTotal < allocSize)) {
                if (contentLen > 0 && readTotal >= contentLen) break;
                int avail = stream->available();
                if (avail > 0) {
                  int toRead = (contentLen > 0)
                                 ? min(avail, contentLen - readTotal)
                                 : min(avail, allocSize - readTotal);
                  int r = stream->readBytes(imgBuf + readTotal, toRead);
                  if (r > 0) {
                    readTotal += r;
                    t0 = millis();
                  }
                } else if (!stream->connected()) {
                  break;
                } else {
                  delay(2);
                }
              }
              lastRead = readTotal;
              recordTcpPackets(readTotal, !useEsri || attempt > 0);

              bool lenOk = (contentLen > 0) ? (readTotal == contentLen) : (readTotal > 64);
              bool isPng = (readTotal > 8 && imgBuf[0] == 0x89 && imgBuf[1] == 0x50 &&
                            imgBuf[2] == 0x4E && imgBuf[3] == 0x47);
              bool isJpg = (readTotal > 4 && imgBuf[0] == 0xFF && imgBuf[1] == 0xD8);

              if (lenOk && (isPng || isJpg)) {
                if (xSemaphoreTake(wxMutex, pdMS_TO_TICKS(500)) == pdTRUE) {
                  tileSprite.fillScreen(COL_BG);
                  lastPngOk = isJpg ? tileSprite.drawJpg(imgBuf, readTotal, 0, 0)
                                    : tileSprite.drawPng(imgBuf, readTotal, 0, 0);
                  if (lastPngOk) {
                    tileSprite.pushSprite(&baseMapCanvas, drawX, drawY);
                    tilesLoaded++;
                    mapReady = true;
                    mapLoadedZoom = z;
                    rowUpdated = true;
                    tileOk = true;
                  }
                  xSemaphoreGive(wxMutex);
                }
              }
              free(imgBuf);
            }
          }
          http.end();
        }
        if (!useEsri) {
          osmClient.stop();
        } else if (!tileOk) {
          esriClient.stop();
        }
      }

      if (!tileOk) {
        tilesFailed++;
        Serial.printf("[MAP] Tile %d/%d/%d failed (HTTP %d, read %d/%d, pngOk=%d)\n",
                      z, tx, ty, lastCode, lastRead, lastLen, lastPngOk ? 1 : 0);
      }
    }

    // Batch screen updates once per completed tile row to avoid PSRAM contention
    if (rowUpdated) {
      needsRedraw = true;
    }
  }
  esriHttp.end();
  esriClient.stop();

  // 3. Fetch last RADAR_FRAMES (5) RainViewer frames using HTTP/1.1 Keep-Alive
  int loadedFrames = 0;
  int targetFrames = 0;
  String rHost = "";
  String framePaths[RADAR_FRAMES];
  long   frameTimes[RADAR_FRAMES] = { 0 };
  int rMetaCode = 0;

  if (tilesLoaded > 0) {
    WiFiClientSecure rClient;
    rClient.setInsecure();
    rClient.setTimeout(15);

    HTTPClient rMetaHttp;
    rMetaHttp.useHTTP10(true);
    if (rMetaHttp.begin(rClient, "https://api.rainviewer.com/public/weather-maps.json")) {
      rMetaHttp.setUserAgent("M5Tab5Tempest/1.0 (ESP32-P4)");
      rMetaHttp.addHeader("Accept-Encoding", "identity");
      rMetaHttp.setTimeout(10000);
      rMetaCode = rMetaHttp.GET();
      if (rMetaCode == 200) {
        String rPayload = rMetaHttp.getString();
        recordTcpPackets(rPayload.length(), true);
        rMetaHttp.end();
        rClient.stop();

        JsonDocument rFilter;
        rFilter["host"] = true;
        rFilter["radar"]["past"][0]["path"] = true;
        rFilter["radar"]["past"][0]["time"] = true;

        JsonDocument rDoc;
        if (!deserializeJson(rDoc, rPayload, DeserializationOption::Filter(rFilter))) {
          rHost = rDoc["host"] | "https://tilecache.rainviewer.com";
          JsonArray past = rDoc["radar"]["past"];
          int totalPast = (int)past.size();
          targetFrames = min(totalPast, RADAR_FRAMES);
          int startIdx = totalPast - targetFrames;
          for (int i = 0; i < targetFrames; i++) {
            framePaths[i] = past[startIdx + i]["path"] | "";
            frameTimes[i] = past[startIdx + i]["time"] | 0L;
          }
        }
      } else {
        rMetaHttp.end();
        rClient.stop();
      }
    }

    if (rHost.length() > 0 && targetFrames > 0) {
      int radarZ = min(z, 7);
      float radarScale = powf(2.0f, (float)(z - radarZ));
      int rMaxTile = (int)pow(2.0, radarZ);

      double rViewLeft  = viewLeftPx / radarScale;
      double rViewTop   = viewTopPx / radarScale;
      double rViewRight = (viewLeftPx + MAP_W) / radarScale;
      double rViewBot   = (viewTopPx + MAP_H) / radarScale;

      int rMinX = (int)floor(rViewLeft / 256.0);
      int rMaxX = (int)floor((rViewRight - 0.001) / 256.0);
      int rMinY = (int)floor(rViewTop / 256.0);
      int rMaxY = (int)floor((rViewBot - 0.001) / 256.0);

      WiFiClientSecure rTileClient;
      rTileClient.setInsecure();
      rTileClient.setTimeout(12);

      HTTPClient rHttp;
      rHttp.setReuse(true);
      rHttp.setTimeout(10000);

      // Load newest frame FIRST (targetFrames - 1) down to 0 so live radar shows immediately
      for (int fi = targetFrames - 1; fi >= 0; fi--) {
        if (framePaths[fi].length() == 0) continue;

        if (xSemaphoreTake(wxMutex, pdMS_TO_TICKS(500)) == pdTRUE) {
          baseMapCanvas.pushSprite(&radarFrames[fi], 0, 0);
          xSemaphoreGive(wxMutex);
        }

        int tilesExpected  = 0;
        int tilesSucceeded = 0;

        for (int rty = rMinY; rty <= rMaxY; rty++) {
          if (rty < 0 || rty >= rMaxTile) continue;
          for (int rtxRaw = rMinX; rtxRaw <= rMaxX; rtxRaw++) {
            int rtx = rtxRaw % rMaxTile;
            if (rtx < 0) rtx += rMaxTile;
            tilesExpected++;

            int drawX = (int)round(rtxRaw * 256.0 * radarScale - viewLeftPx);
            int drawY = (int)round(rty * 256.0 * radarScale - viewTopPx);

            String rUrl = rHost + framePaths[fi] + "/256/" + String(radarZ) + "/"
                        + String(rtx) + "/" + String(rty) + "/2/1_1.png";

            bool rTileOk   = false;
            int  rLastCode = 0;

            // Up to 3 attempts with gentle pacing & backoff so RainViewer doesn't rate-limit or drop frames
            for (int rTry = 0; rTry < 3 && !rTileOk; rTry++) {
              if (rTry == 0) {
                delay(50);
              } else {
                rHttp.end();
                rTileClient.stop();
                delay(rLastCode == 429 ? 900 : (300 * rTry));
              }

              if (rHttp.begin(rTileClient, rUrl)) {
                rHttp.setUserAgent("M5Tab5Tempest/1.0 (ESP32-P4)");
                rHttp.addHeader("Accept-Encoding", "identity");

                rLastCode = rHttp.GET();
                if (rLastCode == 200) {
                  int contentLen = rHttp.getSize();
                  int allocSize  = (contentLen > 0 && contentLen < 200000) ? contentLen : 131072;
                  uint8_t* pngBuf = (uint8_t*)ps_malloc(allocSize);
                  if (pngBuf) {
                    WiFiClient* stream = rHttp.getStreamPtr();
                    int readTotal = 0;
                    unsigned long t0 = millis();
                    while ((millis() - t0 < 8000) && (readTotal < allocSize)) {
                      if (contentLen > 0 && readTotal >= contentLen) break;
                      int avail = stream->available();
                      if (avail > 0) {
                        int toRead = (contentLen > 0)
                                       ? min(avail, contentLen - readTotal)
                                       : min(avail, allocSize - readTotal);
                        int r = stream->readBytes(pngBuf + readTotal, toRead);
                        if (r > 0) {
                          readTotal += r;
                          t0 = millis();
                        }
                      } else if (!stream->connected()) {
                        break;
                      } else {
                        delay(2);
                      }
                    }

                    recordTcpPackets(readTotal, rTry > 0);
                    bool lenOk = (contentLen > 0) ? (readTotal == contentLen) : (readTotal > 32);
                    bool isPng = (readTotal > 8 && pngBuf[0] == 0x89 && pngBuf[1] == 0x50 &&
                                  pngBuf[2] == 0x4E && pngBuf[3] == 0x47);
                    if (lenOk && isPng) {
                      if (xSemaphoreTake(wxMutex, pdMS_TO_TICKS(500)) == pdTRUE) {
                        radarFrames[fi].drawPng(pngBuf, readTotal, drawX, drawY, 0, 0, 0, 0, radarScale, radarScale);
                        xSemaphoreGive(wxMutex);
                      }
                      tilesSucceeded++;
                      rTileOk = true;
                    }
                    free(pngBuf);
                  }
                } else if (rLastCode == 204 || rLastCode == 404) {
                  // Empty/clear-sky tile is valid (nothing to draw on base map)
                  tilesSucceeded++;
                  rTileOk = true;
                }
                rHttp.end();
              }
            }

            if (!rTileOk) {
              Serial.printf("[RADAR] Frame %d tile %d/%d/%d failed (HTTP %d)\n",
                            fi, radarZ, rtx, rty, rLastCode);
            }
          }
        }

        if (tilesExpected > 0 && tilesSucceeded > 0) {
          loadedFrames++;
          if (xSemaphoreTake(wxMutex, pdMS_TO_TICKS(500)) == pdTRUE) {
            radarFrameTime[fi]  = frameTimes[fi];
            radarFrameValid[fi] = true;
            radarFrameCount     = targetFrames;
            if (!radarReady) {
              radarAnimIdx = fi;
              radarReady   = true;
            }
            radarStatus = "Radar: " + String(loadedFrames) + "/" + String(targetFrames);
            needsRedraw = true;
            xSemaphoreGive(wxMutex);
          }
        }
      }
      rHttp.end();
      rTileClient.stop();
    }
  }

  Serial.printf("[MAP] z=%d tiles=%d failed=%d radarFrames=%d/%d rMetaCode=%d\n",
                z, tilesLoaded, tilesFailed, loadedFrames, targetFrames, rMetaCode);

  mapFetching = false;
  if (xSemaphoreTake(wxMutex, pdMS_TO_TICKS(500)) == pdTRUE) {
    mapStatus = (tilesLoaded == 0) ? "Failed to load map tiles" : "";
    if (loadedFrames > 0) {
      radarStatus = "Radar: " + String(loadedFrames) + " frm";
    } else if (rMetaCode != 200 && rMetaCode != 0) {
      radarStatus = "Radar err " + String(rMetaCode);
    } else {
      radarStatus = "Radar: N/A";
    }
    needsRedraw = true;
    xSemaphoreGive(wxMutex);
  }

  vTaskDelete(NULL);
}

void startMapFetch(int zoom) {
  if (mapFetching) return;
  mapZoom = constrain(zoom, 6, 16);
  mapFetching = true;

  BaseType_t ok = xTaskCreatePinnedToCore(
    mapTask, "MapTask", 20480, (void*)(intptr_t)mapZoom, 1, nullptr, 0
  );
  if (ok != pdPASS) {
    mapFetching = false;
  }
}

// ---------------- Speaker Chime & Official Weather Alerts Task ----------------

void playAlertChime(int chimeType) {
  if (!alertChimeOn && chimeType != 3) return;
  if (!M5.Speaker.isEnabled()) return;

  if (chimeType == 1) {
    // Official Weather Alert: 3-tone ascending chime
    chimeFreqs[0] = 880;  chimeDurs[0] = 140; chimeGaps[0] = 160;
    chimeFreqs[1] = 1175; chimeDurs[1] = 140; chimeGaps[1] = 160;
    chimeFreqs[2] = 1319; chimeDurs[2] = 260; chimeGaps[2] = 280;
    chimeStepCount = 3;
  } else if (chimeType == 2) {
    // Lightning Strike: crisp 2-tone chime
    chimeFreqs[0] = 1047; chimeDurs[0] = 110; chimeGaps[0] = 130;
    chimeFreqs[1] = 784;  chimeDurs[1] = 200; chimeGaps[1] = 220;
    chimeStepCount = 2;
  } else if (chimeType == 3) {
    // Settings Test Chime
    chimeFreqs[0] = 988;  chimeDurs[0] = 120; chimeGaps[0] = 140;
    chimeFreqs[1] = 1319; chimeDurs[1] = 180; chimeGaps[1] = 200;
    chimeStepCount = 2;
  } else {
    return;
  }

  chimeStepIdx = 0;
  chimeNextMs  = 0;
}

void updateAlertChime() {
  if (chimeStepIdx >= chimeStepCount) return;
  unsigned long now = millis();
  if (chimeNextMs == 0 || now >= chimeNextMs) {
    M5.Speaker.tone(chimeFreqs[chimeStepIdx], chimeDurs[chimeStepIdx]);
    chimeNextMs = now + chimeGaps[chimeStepIdx];
    chimeStepIdx++;
  }
}

void cleanAlertText(String& s) {
  s.replace("\r", " ");
  s.replace("\n", " ");
  // Normalize UTF-8 French accents to clean ASCII for 7-bit FreeSans fonts
  s.replace("\xC3\xA9", "e"); s.replace("\xC3\xA8", "e"); s.replace("\xC3\xAA", "e"); s.replace("\xC3\xAB", "e");
  s.replace("\xC3\xA0", "a"); s.replace("\xC3\xA2", "a"); s.replace("\xC3\xA4", "a");
  s.replace("\xC3\xA7", "c"); s.replace("\xC3\xAE", "i"); s.replace("\xC3\xAF", "i");
  s.replace("\xC3\xB4", "o"); s.replace("\xC3\xB6", "o");
  s.replace("\xC3\xB9", "u"); s.replace("\xC3\xBB", "u"); s.replace("\xC3\xBC", "u");
  s.replace("\xC3\x89", "E"); s.replace("\xC3\x88", "E"); s.replace("\xC3\x8A", "E");
  s.replace("\xC3\x80", "A"); s.replace("\xC3\x82", "A"); s.replace("\xC3\x87", "C");
  s.replace("\xC3\x8E", "I"); s.replace("\xC3\x94", "O"); s.replace("\xC3\x99", "U");
  s.replace("\xE2\x80\x99", "'"); s.replace("\xE2\x80\x93", "-"); s.replace("\xE2\x80\x94", "-");
  while (s.indexOf("  ") >= 0) s.replace("  ", " ");
  s.trim();
}

void alertsTask(void* param) {
  double lat = 0.0, lon = 0.0;
  bool hasC = false;
  bool stCfg = false;
  uint8_t country = 0;
  bool enabled = true;

  if (xSemaphoreTake(wxMutex, pdMS_TO_TICKS(2000)) == pdTRUE) {
    lat     = wx.latitude;
    lon     = wx.longitude;
    hasC    = wx.hasCoords;
    stCfg   = isStationConfigured();
    country = alertCountry;
    enabled = alertOfficialOn;
    if (enabled && hasC) alertStatusMsg = tr("Checking official alerts...", "Verification des alertes...");
    xSemaphoreGive(wxMutex);
  } else {
    // Mutex busy; abort cleanly so loop() retries shortly
    alertsFetching = false;
    vTaskDelete(NULL);
    return;
  }

  OfficialAlert fetched[MAX_ALERTS];
  int fetchedCount = 0;
  String statusMsg = "";
  bool updateTimestamp = true;

  if (!enabled) {
    statusMsg = tr("Official alerts disabled in Settings", "Alertes officielles desactivees");
  } else if (WiFi.status() != WL_CONNECTED) {
    statusMsg = tr("Wi-Fi not connected", "Wi-Fi non connecte");
    updateTimestamp = false;
  } else if (!hasC) {
    if (stCfg) {
      statusMsg = tr("Fetching station coordinates...", "Chargement des coordonnees...");
      forceForecastRefresh = true;
    } else {
      statusMsg = tr("Configure Station ID & Token in Settings", "Configurer ID & Jeton dans Parametres");
    }
    updateTimestamp = false;
  } else {
    WiFiClientSecure client;
    client.setInsecure();
    client.setTimeout(15);

    HTTPClient http;
    http.useHTTP10(true);

    char url[240];
    if (country == 0) {
      // Canada: Environment and Climate Change Canada (ECCC MSC GeoMet OGC API)
      snprintf(url, sizeof(url),
               "https://api.weather.gc.ca/collections/weather-alerts/items?f=json&bbox=%.4f,%.4f,%.4f,%.4f&limit=5",
               lon - 0.02, lat - 0.02, lon + 0.02, lat + 0.02);
    } else {
      // USA: National Weather Service (NWS) Active Alerts API
      snprintf(url, sizeof(url),
               "https://api.weather.gov/alerts/active?point=%.4f,%.4f",
               lat, lon);
    }

    if (http.begin(client, url)) {
      http.setUserAgent("M5Tab5Tempest/1.0 (ESP32-P4)");
      http.addHeader("Accept-Encoding", "identity");
      if (country == 1) http.addHeader("Accept", "application/geo+json");
      http.setTimeout(15000);

      int code = http.GET();
      if (code == 200) {
        String payload = http.getString();
        recordTcpPackets(payload.length(), true);
        http.end();
        client.stop();

        JsonDocument filter;
        if (country == 0) {
          filter["features"][0]["id"] = true;
          filter["features"][0]["properties"]["alert_id"]            = true;
          filter["features"][0]["properties"]["alert_name_en"]       = true;
          filter["features"][0]["properties"]["alert_short_name_en"] = true;
          filter["features"][0]["properties"]["alert_name_fr"]       = true;
          filter["features"][0]["properties"]["alert_short_name_fr"] = true;
          filter["features"][0]["properties"]["alert_type"]          = true;
          filter["features"][0]["properties"]["risk_colour_en"]      = true;
          filter["features"][0]["properties"]["feature_name_en"]     = true;
          filter["features"][0]["properties"]["feature_name_fr"]     = true;
          filter["features"][0]["properties"]["alert_text_en"]       = true;
          filter["features"][0]["properties"]["alert_text_fr"]       = true;
        } else {
          filter["features"][0]["id"] = true;
          filter["features"][0]["properties"]["id"]          = true;
          filter["features"][0]["properties"]["event"]       = true;
          filter["features"][0]["properties"]["severity"]    = true;
          filter["features"][0]["properties"]["headline"]    = true;
          filter["features"][0]["properties"]["areaDesc"]    = true;
          filter["features"][0]["properties"]["description"] = true;
        }

        JsonDocument doc;
        DeserializationError err = deserializeJson(doc, payload, DeserializationOption::Filter(filter));
        if (!err) {
          JsonArray feats = doc["features"];
          for (JsonObject f : feats) {
            if (fetchedCount >= MAX_ALERTS) break;
            JsonObject p = f["properties"];
            if (p.isNull()) continue;

            OfficialAlert& a = fetched[fetchedCount];
            if (country == 0) {
              String idStr = p["alert_id"] | (f["id"] | "");
              String title = useFrench
                               ? (p["alert_name_fr"] | (p["alert_short_name_fr"] | (p["alert_name_en"] | "Alerte Meteo")))
                               : (p["alert_name_en"] | (p["alert_short_name_en"] | "Weather Alert"));
              String aType = p["alert_type"] | "alert";
              String rCol  = p["risk_colour_en"] | "";
              String area  = useFrench
                               ? (p["feature_name_fr"] | (p["feature_name_en"] | ""))
                               : (p["feature_name_en"] | "");
              String desc  = useFrench
                               ? (p["alert_text_fr"] | (p["alert_text_en"] | ""))
                               : (p["alert_text_en"] | "");

              cleanAlertText(title);
              cleanAlertText(area);
              cleanAlertText(desc);

              aType.toUpperCase();
              rCol.toLowerCase();

              uint8_t sev = 1;
              if (rCol.indexOf("red") >= 0 || aType.indexOf("WARNING") >= 0)       sev = 3;
              else if (rCol.indexOf("orange") >= 0 || aType.indexOf("WATCH") >= 0) sev = 2;
              else                                                                 sev = 1;

              if (idStr.length() == 0) idStr = title + "_" + area;
              strncpy(a.id,    idStr.c_str(), sizeof(a.id) - 1);
              strncpy(a.title, title.c_str(), sizeof(a.title) - 1);
              strncpy(a.type,  aType.c_str(), sizeof(a.type) - 1);
              strncpy(a.area,  area.c_str(),  sizeof(a.area) - 1);
              strncpy(a.desc,  desc.c_str(),  sizeof(a.desc) - 1);
              a.severity = sev;
            } else {
              String idStr = p["id"] | (f["id"] | "");
              String title = p["event"] | "Weather Alert";
              String sevS  = p["severity"] | "Moderate";
              String area  = p["areaDesc"] | "";
              String desc  = p["description"] | (p["headline"] | "");

              cleanAlertText(title);
              cleanAlertText(area);
              cleanAlertText(desc);

              String sevUp = sevS;
              sevUp.toUpperCase();

              uint8_t sev = 1;
              if (sevUp.indexOf("EXTREME") >= 0 || sevUp.indexOf("SEVERE") >= 0) sev = 3;
              else if (sevUp.indexOf("MODERATE") >= 0)                           sev = 2;
              else                                                               sev = 1;

              if (idStr.length() == 0) idStr = title + "_" + area;
              strncpy(a.id,    idStr.c_str(), sizeof(a.id) - 1);
              strncpy(a.title, title.c_str(), sizeof(a.title) - 1);
              strncpy(a.type,  sevUp.c_str(), sizeof(a.type) - 1);
              strncpy(a.area,  area.c_str(),  sizeof(a.area) - 1);
              strncpy(a.desc,  desc.c_str(),  sizeof(a.desc) - 1);
              a.severity = sev;
            }
            fetchedCount++;
          }
          statusMsg = (fetchedCount == 0) ? tr("No Active Official Weather Alerts", "Aucune alerte meteo active") : "";
        } else {
          statusMsg = String("Alert JSON err: ") + err.c_str();
        }
      } else {
        http.end();
        client.stop();
        statusMsg = String("Alert HTTP Error: ") + String(code);
      }
    } else {
      statusMsg = "Alert HTTP begin failed";
    }
  }

  if (xSemaphoreTake(wxMutex, pdMS_TO_TICKS(500)) == pdTRUE) {
    for (int i = 0; i < fetchedCount; i++) {
      activeAlerts[i] = fetched[i];
    }
    activeAlertCount  = fetchedCount;
    alertStatusMsg    = statusMsg;
    if (updateTimestamp) {
      lastAlertsFetchMs = millis();
    }

    if (fetchedCount > 0) {
      String topId = String(activeAlerts[0].id);
      if (topId.length() > 0 && topId != lastNotifiedAlertId) {
        lastNotifiedAlertId = topId;
        if (alertChimeOn) pendingChimeType = 1;
      }
    }
    needsRedraw = true;
    xSemaphoreGive(wxMutex);
  }

  Serial.printf("[ALERTS] country=%s count=%d status=%s\n",
                country == 0 ? "CA" : "US", fetchedCount, statusMsg.c_str());

  alertsFetching = false;
  vTaskDelete(NULL);
}

void fetchAlerts() {
  if (alertsFetching) return;
  alertsFetching = true;

  BaseType_t ok = xTaskCreatePinnedToCore(
    alertsTask, "AlertsTask", 16384, nullptr, 1, nullptr, 0
  );
  if (ok != pdPASS) {
    alertsFetching = false;
  }
}

// ---------------- Background FreeRTOS Forecast & Location Task ----------------

void forecastTask(void* param) {
  String status = "Fetching forecast...";
  DailyForecast  tempForecast[7];
  int            tempCount = 0;
  HourlyForecast tempHourly[12];
  int            tempHourlyCount = 0;
  long           fetchedTzSec = 0;
  bool           gotTz = false;
  bool           success = false;
  String locName = "";
  String fetchedTown = "";
  double fetchedLat = 0.0;
  double fetchedLon = 0.0;
  bool   gotCoords  = false;
  float  fetchedElevM = 0.0f;
  bool   gotElev = false;

  String stId, stTok;
  bool needMeta = false;
  if (xSemaphoreTake(wxMutex, pdMS_TO_TICKS(200)) == pdTRUE) {
    stId     = stationId;
    stTok    = stationToken;
    needMeta = (!wx.hasElevation || !wx.hasCoords);
    xSemaphoreGive(wxMutex);
  }

  if (WiFi.status() != WL_CONNECTED) {
    status = "Wi-Fi not connected";
  } else if (stId.length() == 0 || stTok.length() == 0) {
    status = "Station not configured";
  } else {
    WiFiClientSecure client;
    client.setInsecure();
    client.setTimeout(15);

    if (needMeta) {
      HTTPClient sHttp;
      sHttp.useHTTP10(true);
      String sUrl = "https://swd.weatherflow.com/swd/rest/stations/" + stId + "?token=" + stTok;

      if (sHttp.begin(client, sUrl)) {
        sHttp.addHeader("Accept-Encoding", "identity");
        sHttp.setTimeout(10000);
        if (sHttp.GET() == 200) {
          String sPayload = sHttp.getString();
          recordTcpPackets(sPayload.length(), true);
          sHttp.end();

          JsonDocument sFilter;
          sFilter["stations"][0]["latitude"]                  = true;
          sFilter["stations"][0]["longitude"]                 = true;
          sFilter["stations"][0]["station_meta"]["elevation"] = true;

          JsonDocument sDoc;
          if (!deserializeJson(sDoc, sPayload, DeserializationOption::Filter(sFilter))) {
            JsonObject st = sDoc["stations"][0];
            if (!st["station_meta"]["elevation"].isNull()) {
              fetchedElevM = st["station_meta"]["elevation"].as<float>();
              gotElev = true;
            }
            if (!st["latitude"].isNull() && !st["longitude"].isNull()) {
              fetchedLat = st["latitude"].as<double>();
              fetchedLon = st["longitude"].as<double>();
              gotCoords  = true;

              HTTPClient gHttp;
              gHttp.useHTTP10(true);
              String gUrl = "https://api.bigdatacloud.net/data/reverse-geocode-client?latitude="
                          + String(fetchedLat, 6) + "&longitude=" + String(fetchedLon, 6)
                          + "&localityLanguage=en";
              if (gHttp.begin(client, gUrl)) {
                gHttp.addHeader("Accept-Encoding", "identity");
                gHttp.setTimeout(10000);
                if (gHttp.GET() == 200) {
                  String gPayload = gHttp.getString();
                  recordTcpPackets(gPayload.length(), true);
                  JsonDocument gFilter;
                  gFilter["locality"] = true;
                  gFilter["city"]     = true;
                  JsonDocument gDoc;
                  if (!deserializeJson(gDoc, gPayload, DeserializationOption::Filter(gFilter))) {
                    String town = gDoc["locality"] | "";
                    if (town.length() == 0) town = gDoc["city"] | "";
                    if (town.length() > 0) fetchedTown = town;
                  }
                }
                gHttp.end();
              }
            }
          }
        } else {
          sHttp.end();
        }
      }
    }

    HTTPClient http;
    http.useHTTP10(true);

    String url = "https://swd.weatherflow.com/swd/rest/better_forecast?station_id="
               + stId + "&token=" + stTok + "&units_temp=c";

    if (http.begin(client, url)) {
      http.addHeader("Accept-Encoding", "identity");
      http.setTimeout(15000);
      int code = http.GET();

      if (code == 200) {
        String payload = http.getString();
        recordTcpPackets(payload.length(), true);
        http.end();

        JsonDocument filter;
        filter["location_name"]           = true;
        filter["timezone_offset_minutes"] = true;
        filter["forecast"]["daily"][0]["day_start_local"]    = true;
        filter["forecast"]["daily"][0]["icon"]               = true;
        filter["forecast"]["daily"][0]["conditions"]         = true;
        filter["forecast"]["daily"][0]["air_temp_high"]      = true;
        filter["forecast"]["daily"][0]["air_temp_low"]       = true;
        filter["forecast"]["daily"][0]["precip_probability"] = true;
        filter["forecast"]["hourly"][0]["time"]               = true;
        filter["forecast"]["hourly"][0]["icon"]               = true;
        filter["forecast"]["hourly"][0]["air_temperature"]    = true;
        filter["forecast"]["hourly"][0]["precip_probability"] = true;

        JsonDocument doc;
        DeserializationError err = deserializeJson(doc, payload,
                                                   DeserializationOption::Filter(filter));
        if (!err) {
          locName = doc["location_name"] | "";
          if (!doc["timezone_offset_minutes"].isNull()) {
            fetchedTzSec = doc["timezone_offset_minutes"].as<long>() * 60L;
            gotTz = true;
          }
          long tzSecLocal = gotTz ? fetchedTzSec : tzOffsetSec;
          JsonArray daily = doc["forecast"]["daily"];
          static const char* dow[] = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };

          for (int i = 0; i < 7 && i < (int)daily.size(); i++) {
            JsonObject d = daily[i];
            long ts = d["day_start_local"].as<long>() + tzSecLocal;
            int dayIdx = (int)(((ts / 86400L) + 4L) % 7L);
            if (dayIdx < 0) dayIdx += 7;

            strncpy(tempForecast[i].dayName, (i == 0) ? "Today" : dow[dayIdx],
                    sizeof(tempForecast[i].dayName) - 1);
            tempForecast[i].dayName[sizeof(tempForecast[i].dayName) - 1] = '\0';

            strncpy(tempForecast[i].icon, d["icon"] | "cloudy",
                    sizeof(tempForecast[i].icon) - 1);
            tempForecast[i].icon[sizeof(tempForecast[i].icon) - 1] = '\0';

            strncpy(tempForecast[i].conditions, d["conditions"] | "",
                    sizeof(tempForecast[i].conditions) - 1);
            tempForecast[i].conditions[sizeof(tempForecast[i].conditions) - 1] = '\0';

            tempForecast[i].highC     = d["air_temp_high"] | 0.0f;
            tempForecast[i].lowC      = d["air_temp_low"]  | 0.0f;
            tempForecast[i].precipPct = d["precip_probability"] | 0;
            tempForecast[i].valid     = true;
            tempCount++;
          }

          JsonArray hourlyArr = doc["forecast"]["hourly"];
          for (int i = 0; i < 12 && i < (int)hourlyArr.size(); i++) {
            JsonObject h = hourlyArr[i];
            tempHourly[i].epoch     = h["time"].as<long>();
            strncpy(tempHourly[i].icon, h["icon"] | "cloudy", sizeof(tempHourly[i].icon) - 1);
            tempHourly[i].icon[sizeof(tempHourly[i].icon) - 1] = '\0';
            tempHourly[i].tempC     = h["air_temperature"] | 0.0f;
            tempHourly[i].precipPct = h["precip_probability"] | 0;
            tempHourly[i].valid     = true;
            tempHourlyCount++;
          }

          if (tempCount > 0) {
            success = true;
          } else {
            status = "No daily data in response";
          }
        } else {
          status = String("JSON: ") + err.c_str() + " (" + String(payload.length()) + "B)";
        }
      } else {
        http.end();
        status = String("HTTP Error: ") + String(code);
      }
    } else {
      status = "HTTP begin failed";
    }
  }

  if (xSemaphoreTake(wxMutex, pdMS_TO_TICKS(500)) == pdTRUE) {
    if (gotElev) {
      wx.elevationM   = fetchedElevM;
      wx.hasElevation = true;
      if (wx.hasObs) {
        wx.pressure = calcSeaLevelPressure(wx.stationPress, wx.tempC, wx.elevationM);
        wx.prevPressure = wx.pressure;
      }
    }
    if (gotCoords) {
      bool coordsChanged = (!wx.hasCoords || fabs(wx.latitude - fetchedLat) > 0.0001 || fabs(wx.longitude - fetchedLon) > 0.0001);
      wx.latitude  = fetchedLat;
      wx.longitude = fetchedLon;
      wx.hasCoords = true;
      if (coordsChanged) {
        saveDisplayPrefs();
        forceAlertsRefresh = true;
      }
    }
    if (fetchedTown.length() > 0) wx.townName = fetchedTown;
    if (locName.length() > 0)     wx.locationName = locName;
    bool tzChanged = false;
    if (gotTz && fetchedTzSec != tzOffsetSec) {
      tzOffsetSec = fetchedTzSec;
      tzChanged = true;
    }
    if (success) {
      for (int i = 0; i < tempCount; i++) {
        wx.forecast[i] = tempForecast[i];
      }
      wx.forecastCount = tempCount;
      for (int i = 0; i < tempHourlyCount; i++) {
        wx.hourly[i] = tempHourly[i];
      }
      wx.hourlyCount    = tempHourlyCount;
      wx.hasForecast    = true;
      wx.lastForecastMs = millis();
    } else {
      wx.forecastStatus = status;
    }
    if (tzChanged) {
      saveDisplayPrefs();
      syncNtpTime();
    }
    needsRedraw = true;
    xSemaphoreGive(wxMutex);
  }

  forecastFetching = false;
  vTaskDelete(NULL);
}

void fetchForecast() {
  if (forecastFetching || !isStationConfigured()) return;
  forecastFetching = true;

  BaseType_t ok = xTaskCreatePinnedToCore(
    forecastTask, "ForecastTask", 16384, nullptr, 1, nullptr, 0
  );
  if (ok != pdPASS) {
    forecastFetching = false;
  }
}

// ---------------- UDP Packet Parser ----------------

void processUdpPacket() {
  if (WiFi.status() != WL_CONNECTED) return;

  int packetSize = udp.parsePacket();
  if (packetSize <= 0) return;

  static char buf[1024];
  int len = udp.read(buf, sizeof(buf) - 1);
  if (len <= 0) return;
  buf[len] = '\0';

  JsonDocument doc;
  if (deserializeJson(doc, buf)) return;

  const char* type = doc["type"];
  if (!type) return;

  udpPktsThisMin++;
  udpPktsTotal++;

  if (xSemaphoreTake(wxMutex, pdMS_TO_TICKS(50)) != pdTRUE) return;

  if (doc["serial_number"].is<const char*>()) wx.serialNumber = doc["serial_number"].as<const char*>();
  if (doc["hub_sn"].is<const char*>())        wx.hubSerial    = doc["hub_sn"].as<const char*>();

  if (strcmp(type, "rapid_wind") == 0) {
    JsonArray ob = doc["ob"];
    if (ob.size() >= 3) {
      wx.rapidWindSpeed = ob[1].as<float>();
      wx.rapidWindDir   = ob[2].as<int>();
      wx.lastRapidMs    = millis();
      wx.hasRapid       = true;
      if (currentPage == PAGE_MAIN) {
        needsWindRedraw = true;
      } else if (currentPage == PAGE_WIND || currentPage == PAGE_MAP) {
        needsRedraw = true;
      }
    }
  } else if (strcmp(type, "obs_st") == 0) {
    JsonArray obsList = doc["obs"];
    if (obsList.size() > 0) {
      JsonArray o = obsList[0];
      if (o.size() >= 18) {
        if (wx.hasObs) wx.prevPressure = wx.pressure;
        wx.windLull     = o[1].as<float>();
        wx.windAvg      = o[2].as<float>();
        wx.windGust     = o[3].as<float>();
        wx.windDir      = o[4].as<int>();
        wx.stationPress = o[6].as<float>();
        wx.tempC        = o[7].as<float>();
        wx.pressure     = wx.hasElevation
                            ? calcSeaLevelPressure(wx.stationPress, wx.tempC, wx.elevationM)
                            : wx.stationPress;
        wx.humidity     = o[8].as<float>();
        wx.illuminance  = o[9].as<int>();
        wx.uvIndex      = o[10].as<float>();
        wx.solarRad     = o[11].as<int>();
        wx.rain1Min     = o[12].as<float>();
        wx.rainSession += wx.rain1Min;
        wx.precipType   = o[13].as<int>();
        wx.batteryV     = o[16].as<float>();
        wx.lastObsMs    = millis();
        if (!wx.hasObs) wx.prevPressure = wx.pressure;
        wx.hasObs       = true;

        hist.push(wx.tempC, wx.humidity, wx.windAvg, wx.windGust,
                  wx.pressure, (float)wx.solarRad, wx.rain1Min, wx.batteryV, wx.windDir);
        updateCurrentMonthFromLiveObs(wx.tempC, wx.windGust, wx.rain1Min);
        needsRedraw = true;

        float sdT = wx.tempC, sdH = wx.humidity, sdWa = wx.windAvg, sdWg = wx.windGust;
        float sdP = wx.pressure, sdS = (float)wx.solarRad, sdR = wx.rain1Min, sdB = wx.batteryV;
        int   sdWd = wx.windDir;
        xSemaphoreGive(wxMutex);
        appendHistoryToSD(sdT, sdH, sdWa, sdWg, sdP, sdS, sdR, sdB, sdWd);
        return;
      }
    }
  } else if (strcmp(type, "evt_precip") == 0) {
    wx.lastRainEvtMs = millis();
    needsRedraw = true;
  } else if (strcmp(type, "evt_strike") == 0) {
    JsonArray evt = doc["evt"];
    if (evt.size() >= 3) {
      wx.lastStrikeDistKm = evt[1].as<int>();
      wx.lastStrikeEnergy = evt[2].as<int>();
      wx.lastStrikeMs     = millis();
      wx.lightningCount++;
      if (alertLightningOn && alertChimeOn &&
          (lastStrikeChimeMs == 0 || millis() - lastStrikeChimeMs >= 30000UL)) {
        lastStrikeChimeMs = millis();
        pendingChimeType  = 2;
      }
      needsRedraw = true;
    }
  }

  xSemaphoreGive(wxMutex);
}
