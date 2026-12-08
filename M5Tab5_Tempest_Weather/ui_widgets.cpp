#include "ui_widgets.h"
#include "storage.h"
#include "astro.h"


bool hasSmoothFont(UiFontSlot slot) {
  int idx = (int)slot;
  return (idx >= 0 && idx < UI_FONT_COUNT && vlwFontBuf[idx] != nullptr);
}

void setUiFont(UiFontSlot slot) {
  static int  activeSlot = -1;
  static bool activeVlw  = false;

  int idx = (int)slot;
  if (idx < 0 || idx >= UI_FONT_COUNT) idx = (int)UI_FONT_12;
  if (activeSlot == idx) return;

  if (vlwFontBuf[idx] != nullptr) {
    canvas.loadFont(vlwFontBuf[idx]);
    activeVlw = true;
  } else {
    if (activeVlw) {
      canvas.unloadFont();
      activeVlw = false;
    }
    static const lgfx::GFXfont* const kFallback[UI_FONT_COUNT] = {
      &fonts::FreeSans9pt7b,
      &fonts::FreeSansBold9pt7b,
      &fonts::FreeSans12pt7b,
      &fonts::FreeSansBold12pt7b,
      &fonts::FreeSans18pt7b,
      &fonts::FreeSansBold18pt7b,
      &fonts::FreeSansBold24pt7b,
      &fonts::FreeSansBold24pt7b
    };
    canvas.setFont(kFallback[idx]);
  }
  activeSlot = idx;
}

void drawTimeXAxis(int px, int py, int pw, int ph, int spanMins, int tickCount) {
  if (tickCount < 2) tickCount = 2;
  if (spanMins < 1)  spanMins  = 1;

  char tBuf[16];
  setUiFont(UI_FONT_9);
  for (int t = 0; t < tickCount; t++) {
    float frac = (float)t / (float)(tickCount - 1);
    int gx = px + (int)roundf(frac * (float)pw);
    int minsAgo = (int)roundf((1.0f - frac) * (float)spanMins);

    // Subtle vertical grid line for interior ticks
    if (t > 0 && t < tickCount - 1) {
      canvas.drawFastVLine(gx, py, ph, COL_BORDER);
    }

    formatTimeAgo(tBuf, sizeof(tBuf), minsAgo);
    canvas.setTextColor(t == tickCount - 1 ? COL_TEXT : COL_MUTED);
    canvas.setTextDatum(t == 0 ? TL_DATUM : (t == tickCount - 1 ? TR_DATUM : TC_DATUM));
    canvas.drawString(tBuf, gx, py + ph + 10);
  }

  // Distinct vertical bar at local midnight (00:00) whenever it falls inside the chart window
  time_t nowUtc = time(nullptr);
  if (nowUtc >= 1700000000L) {
    time_t localNow = nowUtc + tzOffsetSec;
    struct tm tmNow;
    gmtime_r(&localNow, &tmNow);
    int minsSinceMidnight = tmNow.tm_hour * 60 + tmNow.tm_min;
    if (minsSinceMidnight > 0 && minsSinceMidnight < spanMins) {
      float midFrac = 1.0f - ((float)minsSinceMidnight / (float)spanMins);
      int mx = px + (int)roundf(midFrac * (float)pw);
      if (mx > px + 2 && mx < px + pw - 2) {
        // 2px dashed vertical bar in COL_MUTED (stands out clearly from COL_BORDER in Dark & Light themes)
        for (int dy = 2; dy < ph - 2; dy += 8) {
          int segH = min(5, (ph - 2) - dy);
          canvas.fillRect(mx, py + dy, 2, segH, COL_MUTED);
        }
        // Compact "00:00" tag near top of the bar (auto-flipped left if near right edge)
        setUiFont(UI_FONT_9);
        canvas.setTextColor(COL_MUTED);
        if (mx < px + pw - 54) {
          canvas.setTextDatum(TL_DATUM);
          canvas.drawString("00:00", mx + 5, py + 4);
        } else {
          canvas.setTextDatum(TR_DATUM);
          canvas.drawString("00:00", mx - 4, py + 4);
        }
      }
    }
  }
}

// ---------------- Vector Degree & Gear Icons ----------------

void drawDegree(int x, int y, int r, uint32_t color) {
  canvas.drawCircle(x, y, r, color);
  if (r >= 3) canvas.drawCircle(x, y, r - 1, color);
}

void drawLabeledTemp(int x, int y, const char* prefix, float tempVal, uint32_t color) {
  char buf[32];
  snprintf(buf, sizeof(buf), "%s%.1f", prefix, tempVal);
  canvas.setTextDatum(TL_DATUM);
  canvas.setTextColor(color);
  canvas.drawString(buf, x, y);
  int w = canvas.textWidth(buf);
  drawDegree(x + w + 6, y + 4, 3, color);
  canvas.drawString(useMetric ? "C" : "F", x + w + 12, y);
}

void drawGearIcon(int cx, int cy, int r, uint32_t color, uint32_t holeColor) {
  for (int i = 0; i < 8; i++) {
    float rad = i * 45.0f * DEG_TO_RAD;
    int tx = cx + (int)roundf(cosf(rad) * (r + 2));
    int ty = cy + (int)roundf(sinf(rad) * (r + 2));
    canvas.fillCircle(tx, ty, max(2, r / 4), color);
  }
  canvas.fillCircle(cx, cy, r, color);
  canvas.fillCircle(cx, cy, max(3, r / 2), holeColor);
}

// ---------------- Vector Icons (Wi-Fi, Battery, Weather) ----------------

void drawWifiIndicator(int x, int y) {
  bool connected = (WiFi.status() == WL_CONNECTED);
  int rssi = connected ? WiFi.RSSI() : -100;
  int bars = 0;
  if (connected) {
    if (rssi >= -55)      bars = 4;
    else if (rssi >= -67) bars = 3;
    else if (rssi >= -78) bars = 2;
    else                  bars = 1;
  }

  uint32_t barCol = (bars >= 3) ? COL_GREEN : (bars == 2 ? COL_YELLOW : COL_RED);
  for (int i = 0; i < 4; i++) {
    int bh = 6 + i * 5;
    int bx = x + i * 7;
    int by = y + (21 - bh);
    canvas.fillRoundRect(bx, by, 5, bh, 1, (i < bars) ? barCol : COL_BORDER);
  }

  char buf[32];
  setUiFont(UI_FONT_9);
  canvas.setTextDatum(ML_DATUM);
  if (connected) {
    canvas.setTextColor(COL_TEXT);
    snprintf(buf, sizeof(buf), "Wi-Fi %d dBm", rssi);
  } else {
    canvas.setTextColor(COL_RED);
    snprintf(buf, sizeof(buf), tr("Offline", "Hors ligne"));
  }
  canvas.drawString(buf, x + 34, y + 11);
}

void drawLightningBolt(int cx, int cy, int h, uint32_t color) {
  int hh = h / 2;
  int w  = max(4, (h * 3) / 8);
  // Upper shard (top-right down to mid-left)
  canvas.fillTriangle(cx + w / 2,  cy - hh,
                      cx - w,      cy + 1,
                      cx + 1,      cy + 1, color);
  // Lower shard (mid-right down to bottom-left)
  canvas.fillTriangle(cx - 1,      cy - 1,
                      cx + w,      cy - 1,
                      cx - w / 2,  cy + hh, color);
}

void drawTab5Battery(int x, int y) {
  int pct = M5.Power.getBatteryLevel();
  bool charging = M5.Power.isCharging();
  if (pct < 0) pct = 0;
  if (pct > 100) pct = 100;

  bool active = (currentPage == PAGE_BATTERY);
  uint32_t fillCol   = charging ? COL_GREEN : (pct > 30 ? COL_GREEN : (pct > 15 ? COL_YELLOW : COL_RED));
  uint32_t borderCol = (active || charging) ? COL_YELLOW : COL_MUTED;

  canvas.drawRoundRect(x, y, 40, 20, 4, borderCol);
  canvas.fillRect(x + 40, y + 5, 4, 10, borderCol);

  int fw = (int)(34.0f * (pct / 100.0f));
  if (fw > 0) canvas.fillRoundRect(x + 3, y + 3, fw, 14, 2, fillCol);

  char buf[16];
  snprintf(buf, sizeof(buf), "%d%%", pct);
  setUiFont(UI_FONT_9);
  canvas.setTextDatum(ML_DATUM);
  canvas.setTextColor((active || charging) ? COL_YELLOW : COL_TEXT);
  canvas.drawString(buf, x + 48, y + 10);

  if (charging) {
    int tw = canvas.textWidth(buf);
    drawLightningBolt(x + 48 + tw + 9, y + 10, 20, COL_YELLOW);
  }
}

void drawCloudShape(int cx, int cy, uint32_t color) {
  canvas.fillCircle(cx - 14, cy + 4, 12, color);
  canvas.fillCircle(cx + 2,  cy - 2, 15, color);
  canvas.fillCircle(cx + 16, cy + 5, 11, color);
  canvas.fillRoundRect(cx - 18, cy + 4, 38, 12, 5, color);
}

void drawSunShape(int cx, int cy, int r) {
  canvas.fillCircle(cx, cy, r, COL_YELLOW);
  for (int a = 0; a < 360; a += 45) {
    float rad = a * DEG_TO_RAD;
    int x1 = cx + cosf(rad) * (r + 4);
    int y1 = cy + sinf(rad) * (r + 4);
    int x2 = cx + cosf(rad) * (r + 10);
    int y2 = cy + sinf(rad) * (r + 10);
    canvas.drawLine(x1, y1, x2, y2, COL_YELLOW);
  }
}

void drawWeatherIcon(int cx, int cy, const char* icon) {
  if (strstr(icon, "clear")) {
    drawSunShape(cx, cy, 15);
  } else if (strstr(icon, "partly-cloudy")) {
    drawSunShape(cx - 10, cy - 8, 11);
    drawCloudShape(cx + 4, cy + 6, COL_MUTED);
  } else if (strstr(icon, "thunder")) {
    drawCloudShape(cx, cy - 8, COL_MUTED);
    canvas.fillTriangle(cx + 2, cy + 6, cx - 8, cy + 20, cx + 1, cy + 20, COL_YELLOW);
    canvas.fillTriangle(cx - 1, cy + 18, cx + 8, cy + 18, cx - 3, cy + 32, COL_YELLOW);
  } else if (strstr(icon, "rain") || strstr(icon, "sleet")) {
    drawCloudShape(cx, cy - 8, COL_MUTED);
    for (int i = -12; i <= 12; i += 12) {
      canvas.drawLine(cx + i, cy + 12, cx + i - 4, cy + 24, COL_TEXT);
      canvas.drawLine(cx + i + 1, cy + 12, cx + i - 3, cy + 24, COL_TEXT);
    }
  } else if (strstr(icon, "snow")) {
    drawCloudShape(cx, cy - 8, COL_MUTED);
    canvas.fillCircle(cx - 10, cy + 18, 3, COL_TEXT);
    canvas.fillCircle(cx + 2,  cy + 22, 3, COL_TEXT);
    canvas.fillCircle(cx + 14, cy + 18, 3, COL_TEXT);
  } else if (strstr(icon, "fog")) {
    drawCloudShape(cx, cy - 10, COL_MUTED);
    canvas.fillRoundRect(cx - 20, cy + 10, 40, 3, 1, COL_MUTED);
    canvas.fillRoundRect(cx - 16, cy + 18, 32, 3, 1, COL_MUTED);
  } else {
    drawCloudShape(cx, cy, COL_MUTED);
  }
}

void drawMiniWeatherIcon(int cx, int cy, const char* icon) {
  auto miniCloud = [&](int x, int y, uint32_t col) {
    canvas.fillCircle(x - 9, y + 3, 8, col);
    canvas.fillCircle(x + 1, y - 1, 10, col);
    canvas.fillCircle(x + 10, y + 3, 7, col);
    canvas.fillRoundRect(x - 12, y + 3, 25, 8, 4, col);
  };
  auto miniSun = [&](int x, int y, int r) {
    canvas.fillCircle(x, y, r, COL_YELLOW);
    for (int a = 0; a < 360; a += 45) {
      float rad = a * DEG_TO_RAD;
      canvas.drawLine(x + cosf(rad) * (r + 3), y + sinf(rad) * (r + 3),
                      x + cosf(rad) * (r + 7), y + sinf(rad) * (r + 7), COL_YELLOW);
    }
  };

  if (strstr(icon, "clear")) {
    miniSun(cx, cy, 9);
  } else if (strstr(icon, "partly-cloudy")) {
    miniSun(cx - 7, cy - 5, 7);
    miniCloud(cx + 3, cy + 4, COL_MUTED);
  } else if (strstr(icon, "thunder")) {
    miniCloud(cx, cy - 5, COL_MUTED);
    canvas.fillTriangle(cx + 1, cy + 4, cx - 5, cy + 13, cx + 1, cy + 13, COL_YELLOW);
    canvas.fillTriangle(cx, cy + 12, cx + 5, cy + 12, cx - 2, cy + 20, COL_YELLOW);
  } else if (strstr(icon, "rain") || strstr(icon, "sleet")) {
    miniCloud(cx, cy - 5, COL_MUTED);
    for (int i = -8; i <= 8; i += 8) {
      canvas.drawLine(cx + i, cy + 8, cx + i - 3, cy + 16, COL_TEXT);
    }
  } else if (strstr(icon, "snow")) {
    miniCloud(cx, cy - 5, COL_MUTED);
    canvas.fillCircle(cx - 6, cy + 12, 2, COL_TEXT);
    canvas.fillCircle(cx + 1, cy + 15, 2, COL_TEXT);
    canvas.fillCircle(cx + 8, cy + 12, 2, COL_TEXT);
  } else {
    miniCloud(cx, cy, COL_MUTED);
  }
}

// ---------------- Shared Top Bar, Card & Chart Helpers ----------------

void drawTopBar() {
  if (!isWifiReady()) return;

  canvas.fillRect(0, 0, 1280, 64, COL_TOPBAR);
  canvas.drawFastHLine(0, 64, 1280, COL_BORDER);

  // 1. Live Status Dot & Location / Lat-Lon (x: 20..248)
  bool live = (wx.hasRapid && (millis() - wx.lastRapidMs < 15000)) ||
              (wx.hasObs   && (millis() - wx.lastObsMs   < 120000));
  canvas.fillCircle(30, 32, 7, live ? COL_GREEN : COL_YELLOW);

  String title = (wx.townName.length() > 0)     ? wx.townName :
                 (wx.locationName.length() > 0) ? wx.locationName : "TEMPEST";
  if (title.length() > 13) title = title.substring(0, 12) + ".";

  canvas.setTextDatum(ML_DATUM);
  if (wx.hasCoords) {
    setUiFont(UI_FONT_BOLD_12);
    canvas.setTextColor(COL_TEXT);
    canvas.drawString(title.c_str(), 50, 21);

    char coordBuf[48];
    snprintf(coordBuf, sizeof(coordBuf), "Lat %.4f Lon %.4f", wx.latitude, wx.longitude);
    setUiFont(UI_FONT_9);
    canvas.setTextColor(COL_MUTED);
    canvas.drawString(coordBuf, 50, 46);
  } else {
    setUiFont(UI_FONT_BOLD_12);
    canvas.setTextColor(COL_TEXT);
    canvas.drawString(title.c_str(), 50, 32);
  }

  // 2a. MAP Button (x: 265..357, w: 92, h: 44) — equidistant between Location (248) and Alerts (373)
  bool onMap = (currentPage == PAGE_MAP);
  canvas.fillRoundRect(265, 10, 92, 44, 11, COL_TILE);
  canvas.drawRoundRect(265, 10, 92, 44, 11, onMap ? COL_YELLOW : COL_BORDER);
  setUiFont(UI_FONT_BOLD_12);
  canvas.setTextDatum(MC_DATUM);
  canvas.setTextColor(onMap ? COL_YELLOW : COL_TEXT);
  canvas.drawString(tr("MAP", "CARTE"), 311, 32);

  // 2b. Alert Pill (x: 373..513, w: 140, h: 44) — equidistant between MAP (357) and Time (530)
  bool recentStrike = alertLightningOn && (wx.lastStrikeMs > 0) && (millis() - wx.lastStrikeMs < 1800000UL);
  bool hasOfficial  = alertOfficialOn && (activeAlertCount > 0);
  uint8_t topSev = 0;
  if (hasOfficial) {
    for (int i = 0; i < activeAlertCount; i++) {
      if (activeAlerts[i].severity > topSev) topSev = activeAlerts[i].severity;
    }
  }
  uint32_t alertCol = COL_BORDER;
  uint32_t alertTxt = COL_MUTED;
  char alertLbl[20];
  snprintf(alertLbl, sizeof(alertLbl), "%s", tr("ALERTS", "ALERTES"));
  if (hasOfficial) {
    alertCol = (topSev >= 3) ? COL_RED : (topSev == 2 ? COL_ORANGE : COL_YELLOW);
    alertTxt = alertCol;
    snprintf(alertLbl, sizeof(alertLbl), "! %d %s", activeAlertCount,
             activeAlertCount == 1 ? tr("ALERT", "ALERTE") : tr("ALERTS", "ALERTES"));
  } else if (recentStrike) {
    alertCol = COL_PURPLE;
    alertTxt = COL_PURPLE;
    snprintf(alertLbl, sizeof(alertLbl), "%s", tr("LIGHTNING!", "FOUDRE!"));
  } else if (currentPage == PAGE_ALERTS) {
    alertCol = COL_YELLOW;
    alertTxt = COL_YELLOW;
  }

  canvas.fillRoundRect(373, 10, 140, 44, 11, COL_TILE);
  canvas.drawRoundRect(373, 10, 140, 44, 11, alertCol);
  setUiFont(UI_FONT_BOLD_12);
  canvas.setTextDatum(MC_DATUM);
  canvas.setTextColor(alertTxt);
  canvas.drawString(alertLbl, 443, 32);

  // 3. Centered Time & Date Pill (x: 530..750, centered at x=640) -> Tap opens Large Clock
  struct tm tNow;
  if (getLocalTimeNow(tNow)) {
    static const char* dowEn[] = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
    static const char* dowFr[] = { "Dim", "Lun", "Mar", "Mer", "Jeu", "Ven", "Sam" };
    static const char* monEn[] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                   "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
    static const char* monFr[] = { "Jan", "Fev", "Mar", "Avr", "Mai", "Juin",
                                   "Juil", "Aout", "Sep", "Oct", "Nov", "Dec" };
    char clkBuf[16];
    char dateBuf[24];
    snprintf(clkBuf, sizeof(clkBuf), "%02d:%02d", tNow.tm_hour, tNow.tm_min);
    if (useFrench) {
      snprintf(dateBuf, sizeof(dateBuf), "%s %d %s",
               dowFr[constrain(tNow.tm_wday, 0, 6)],
               tNow.tm_mday,
               monFr[constrain(tNow.tm_mon, 0, 11)]);
    } else {
      snprintf(dateBuf, sizeof(dateBuf), "%s %s %d",
               dowEn[constrain(tNow.tm_wday, 0, 6)],
               monEn[constrain(tNow.tm_mon, 0, 11)],
               tNow.tm_mday);
    }

    bool clkActive = (currentPage == PAGE_CLOCK) || isNightDimmed;
    canvas.fillRoundRect(530, 7, 220, 50, 11, COL_TILE);
    canvas.drawRoundRect(530, 7, 220, 50, 11, clkActive ? COL_YELLOW : COL_BORDER);

    canvas.setTextDatum(MC_DATUM);
    setUiFont(UI_FONT_BOLD_12);
    canvas.setTextColor(clkActive ? COL_YELLOW : COL_TEXT);
    canvas.drawString(clkBuf, 640, 22);

    setUiFont(UI_FONT_9);
    canvas.setTextColor(COL_MUTED);
    canvas.drawString(dateBuf, 640, 45);
  }

  // 3b. Solar & Lunar Icon Pair (x: 778..862) — equidistant between Time (750) and Wi-Fi (891)
  bool onSolar = (currentPage == PAGE_SOLAR);
  canvas.fillRoundRect(778, 10, 40, 44, 10, COL_TILE);
  canvas.drawRoundRect(778, 10, 40, 44, 10, onSolar ? COL_YELLOW : COL_BORDER);
  {
    int sx = 798, sy = 32;
    uint32_t sCol = onSolar ? COL_YELLOW : COL_ORANGE;
    canvas.fillCircle(sx, sy, 6, sCol);
    for (int a = 0; a < 360; a += 45) {
      float r = a * DEG_TO_RAD;
      canvas.drawLine(sx + (int)roundf(cosf(r) * 9.0f),  sy + (int)roundf(sinf(r) * 9.0f),
                      sx + (int)roundf(cosf(r) * 12.0f), sy + (int)roundf(sinf(r) * 12.0f), sCol);
    }
  }

  bool onLunar = (currentPage == PAGE_LUNAR);
  canvas.fillRoundRect(822, 10, 40, 44, 10, COL_TILE);
  canvas.drawRoundRect(822, 10, 40, 44, 10, onLunar ? COL_YELLOW : COL_BORDER);
  {
    int mx = 842, my = 32;
    uint32_t mCol = onLunar ? COL_YELLOW : (uint32_t)0xE2E8F0UL;
    canvas.fillCircle(mx, my, 9, mCol);
    canvas.fillCircle(mx + 4, my - 2, 8, COL_TILE);
  }

  // 4. Wi-Fi (x: 891..1035) & Tab5 Battery (x: 1064..1168) — equidistant to Gear (1196)
  if (currentPage == PAGE_BATTERY) {
    canvas.fillRoundRect(881, 11, 300, 42, 10, COL_TILE);
    canvas.drawRoundRect(881, 11, 300, 42, 10, COL_YELLOW);
  }
  drawWifiIndicator(891, 21);
  drawTab5Battery(1064, 22);

  // 5. Settings Gear Icon (x: 1196..1260)
  bool inSettings = (currentPage == PAGE_SETTINGS ||
                     currentPage == PAGE_WIFI_SETUP ||
                     currentPage == PAGE_STATION_SETUP);
  canvas.fillRoundRect(1196, 10, 64, 44, 10, COL_TILE);
  canvas.drawRoundRect(1196, 10, 64, 44, 10, inSettings ? COL_YELLOW : COL_BORDER);
  drawGearIcon(1228, 32, 13, inSettings ? COL_YELLOW : COL_TEXT, COL_TILE);
}

void drawDetailHeader(const char* title) {
  setUiFont(UI_FONT_BOLD_12);
  canvas.setTextDatum(TL_DATUM);
  canvas.setTextColor(COL_TEXT);
  canvas.drawString(title, 24, 90);

  setUiFont(UI_FONT_9);
  canvas.setTextDatum(TR_DATUM);
  canvas.setTextColor(COL_MUTED);
  canvas.drawString(tr("Tap anywhere to return", "Toucher pour revenir"), 1256, 93);
}

void drawCard(int x, int y, int w, int h, const char* title) {
  canvas.fillRoundRect(x, y, w, h, 16, COL_CARD);
  canvas.drawRoundRect(x, y, w, h, 16, COL_BORDER);
  setUiFont(UI_FONT_BOLD_12);
  canvas.setTextColor(COL_MUTED);
  canvas.setTextDatum(TL_DATUM);
  canvas.drawString(title, x + 20, y + 16);
}

void drawKey(int x, int y, int w, int h, const char* label, uint32_t bg, uint32_t border, uint32_t fg) {
  canvas.fillRoundRect(x, y, w, h, 8, bg);
  canvas.drawRoundRect(x, y, w, h, 8, border);
  setUiFont(UI_FONT_BOLD_12);
  canvas.setTextDatum(MC_DATUM);
  canvas.setTextColor(fg);
  canvas.drawString(label, x + w / 2, y + h / 2);
}

void drawWindDirArrow(int cx, int cy, int deg, uint32_t col) {
  // 0 deg = North pointing straight up, 90 = East (right), 180 = South (down), 270 = West (left)
  float rad = (deg - 90.0f) * DEG_TO_RAD;
  float ca = cosf(rad);
  float sa = sinf(rad);
  float px = -sa;
  float py =  ca;

  int tipX  = cx + (int)roundf(ca * 7.5f);
  int tipY  = cy + (int)roundf(sa * 7.5f);
  int tailX = cx - (int)roundf(ca * 6.5f);
  int tailY = cy - (int)roundf(sa * 6.5f);
  int baseX = cx + (int)roundf(ca * 1.5f);
  int baseY = cy + (int)roundf(sa * 1.5f);

  int wing1X = baseX + (int)roundf(px * 4.2f);
  int wing1Y = baseY + (int)roundf(py * 4.2f);
  int wing2X = baseX - (int)roundf(px * 4.2f);
  int wing2Y = baseY - (int)roundf(py * 4.2f);

  canvas.drawLine(tailX, tailY, baseX, baseY, col);
  canvas.fillTriangle(tipX, tipY, wing1X, wing1Y, wing2X, wing2Y, col);
}

void drawLineChart(int x, int y, int w, int h, const char* title,
                   const float* data1, uint32_t col1, const char* label1,
                   const float* data2, uint32_t col2, const char* label2,
                   float (*transform)(float), const char* unit, int decimals,
                   bool fixedRange, float minFixed, float maxFixed,
                   const int16_t* windDirOverlay) {
  drawCard(x, y, w, h, title);

  int dirBandH = windDirOverlay ? 32 : 0;
  int px = x + 76;
  int boxY = y + 54;
  int boxH = h - 94;
  int py = boxY + dirBandH;
  int pw = w - 98;
  int ph = boxH - dirBandH;

  canvas.fillRoundRect(px, boxY, pw, boxH, 8, COL_BG);

  if (hist.count < 2) {
    setUiFont(UI_FONT_12);
    canvas.setTextDatum(MC_DATUM);
    canvas.setTextColor(COL_MUTED);
    canvas.drawString(tr("Collecting 24h history (updates every 1 min)...", "Collecte historique 24h (1 min)..."), px + pw / 2, py + ph / 2);
    return;
  }

  float actualMin = 1e9f;
  float actualMax = -1e9f;
  for (int i = 0; i < hist.count; i++) {
    int k = hist.idx(i);
    float v1 = transform ? transform(data1[k]) : data1[k];
    if (v1 < actualMin) actualMin = v1;
    if (v1 > actualMax) actualMax = v1;
    if (data2) {
      float v2 = transform ? transform(data2[k]) : data2[k];
      if (v2 < actualMin) actualMin = v2;
      if (v2 > actualMax) actualMax = v2;
    }
  }

  char buf[48];
  setUiFont(UI_FONT_9);
  canvas.setTextDatum(TR_DATUM);
  int legX = x + w - 20;
  if (data2 && label2) {
    canvas.setTextColor(col2);
    canvas.drawString(label2, legX, y + 18);
    legX -= canvas.textWidth(label2) + 18;
  }
  if (label1) {
    canvas.setTextColor(col1);
    canvas.drawString(label1, legX, y + 18);
    legX -= canvas.textWidth(label1) + 24;
  }
  snprintf(buf, sizeof(buf), "Min: %.*f  |  Max: %.*f", decimals, actualMin, decimals, actualMax);
  canvas.setTextColor(COL_TEXT);
  canvas.drawString(buf, legX, y + 18);

  float vmin = minFixed, vmax = maxFixed;
  if (!fixedRange) {
    vmin = actualMin;
    vmax = actualMax;
    float span = vmax - vmin;
    float minSpan = (decimals >= 2) ? 0.04f : ((decimals == 1) ? 0.4f : 4.0f);
    if (span < minSpan) {
      float pad = (minSpan - span) * 0.5f + minSpan * 0.12f;
      vmin -= pad;
      vmax += pad;
    } else {
      // 12% top & bottom padding -> data fills ~80.6% of Y-axis (>= 75%)
      float pad = span * 0.12f;
      vmin -= pad;
      vmax += pad;
    }
  }

  setUiFont(UI_FONT_9);
  canvas.setTextDatum(MR_DATUM);
  for (int g = 0; g <= 4; g++) {
    int gy = py + (ph * g) / 4;
    canvas.drawFastHLine(px, gy, pw, COL_BORDER);
    float val = vmax - (vmax - vmin) * (g / 4.0f);
    snprintf(buf, sizeof(buf), "%.*f", decimals, val);
    canvas.setTextColor(COL_MUTED);
    canvas.drawString(buf, px - 8, gy);
  }

  drawTimeXAxis(px, py, pw, ph, hist.count - 1, 5);

  int step = max(1, hist.count / max(1, pw));
  auto plotSeries = [&](const float* arr, uint32_t col) {
    int prevX = -1, prevY = -1;
    for (int i = 0; i < hist.count; i += step) {
      int k = hist.idx(i);
      float v = transform ? transform(arr[k]) : arr[k];
      float norm = constrain((v - vmin) / (vmax - vmin), 0.0f, 1.0f);
      int cx = px + (int)((float)i / (hist.count - 1) * (pw - 4)) + 2;
      int cy = py + ph - (int)(norm * (ph - 4)) - 2;
      if (prevX >= 0) {
        canvas.drawLine(prevX, prevY, cx, cy, col);
        canvas.drawLine(prevX, prevY + 1, cx, cy + 1, col);
      }
      prevX = cx;
      prevY = cy;
    }
    // Guarantee the latest sample is always plotted
    if ((hist.count - 1) % step != 0) {
      int k = hist.idx(hist.count - 1);
      float v = transform ? transform(arr[k]) : arr[k];
      float norm = constrain((v - vmin) / (vmax - vmin), 0.0f, 1.0f);
      int cx = px + pw - 2;
      int cy = py + ph - (int)(norm * (ph - 4)) - 2;
      if (prevX >= 0) {
        canvas.drawLine(prevX, prevY, cx, cy, col);
        canvas.drawLine(prevX, prevY + 1, cx, cy + 1, col);
      }
      prevX = cx;
      prevY = cy;
    }
    if (prevX >= 0) canvas.fillCircle(prevX, prevY, 4, col);
  };

  if (data2) plotSeries(data2, col2);
  plotSeries(data1, col1);

  if (windDirOverlay && hist.count >= 2) {
    int stripCy = boxY + dirBandH / 2;
    canvas.drawFastHLine(px, py, pw, COL_BORDER);

    // Small "N" + upward arrow legend on the left margin of the direction band
    setUiFont(UI_FONT_BOLD_9);
    canvas.setTextDatum(MR_DATUM);
    canvas.setTextColor(COL_GREEN);
    canvas.drawString("N", px - 22, stripCy);
    drawWindDirArrow(px - 12, stripCy, 0, COL_GREEN);

    // Overlay direction arrows aligned with measurements (auto-spaced >= 20px so they stay legible)
    int lastArrowX = -1000;
    for (int i = 0; i < hist.count; i++) {
      int k = hist.idx(i);
      int wd = windDirOverlay[k];
      if (wd < 0 || wd > 360) continue;

      int cx = px + (int)((float)i / (hist.count - 1) * (pw - 24)) + 12;
      bool isLast = (i == hist.count - 1);
      if (isLast || (cx - lastArrowX >= 20)) {
        if (isLast && (cx - lastArrowX < 16) && lastArrowX > px) {
          // Erase tiny overlap only if previous arrow is very close to the final point
          canvas.fillRect(cx - 10, boxY + 2, 20, dirBandH - 4, COL_BG);
        }
        drawWindDirArrow(cx, stripCy, wd, isLast ? COL_YELLOW : COL_GREEN);
        lastArrowX = cx;
      }
    }
  }

}

void drawBarChart(int x, int y, int w, int h, const char* title,
                  const float* data, uint32_t col, float (*transform)(float),
                  const char* unit, int decimals) {
  drawCard(x, y, w, h, title);

  int px = x + 76;
  int py = y + 54;
  int pw = w - 98;
  int ph = h - 94;

  canvas.fillRoundRect(px, py, pw, ph, 8, COL_BG);

  if (hist.count < 1) {
    setUiFont(UI_FONT_12);
    canvas.setTextDatum(MC_DATUM);
    canvas.setTextColor(COL_MUTED);
    canvas.drawString("Waiting for observation data...", px + pw / 2, py + ph / 2);
    return;
  }

  float actualMin = 1e9f;
  float actualMax = 0.0f;
  for (int i = 0; i < hist.count; i++) {
    float v = transform ? transform(data[hist.idx(i)]) : data[hist.idx(i)];
    if (v < actualMin) actualMin = v;
    if (v > actualMax) actualMax = v;
  }
  // Dynamic scale: tallest rain bar fills 80% of Y-axis (>= 75%); compact floor only when completely dry
  float vmax = (actualMax > 0.0001f) ? (actualMax / 0.80f) : (useMetric ? 0.20f : 0.01f);
  int axisDec = (vmax < 0.1f) ? max(decimals, 3) : decimals;

  char buf[48];
  setUiFont(UI_FONT_9);
  canvas.setTextDatum(TR_DATUM);
  canvas.setTextColor(COL_TEXT);
  snprintf(buf, sizeof(buf), "Min: %.*f  |  Max: %.*f %s", decimals, actualMin, decimals, actualMax, unit);
  canvas.drawString(buf, x + w - 20, y + 18);

  canvas.setTextDatum(MR_DATUM);
  for (int g = 0; g <= 4; g++) {
    int gy = py + (ph * g) / 4;
    canvas.drawFastHLine(px, gy, pw, COL_BORDER);
    float val = vmax * (1.0f - g / 4.0f);
    snprintf(buf, sizeof(buf), "%.*f", axisDec, val);
    canvas.setTextColor(COL_MUTED);
    canvas.drawString(buf, px - 8, gy);
  }

  int slots = max(hist.count, 30);
  drawTimeXAxis(px, py, pw, ph, slots, 5);
  float slotW = (float)(pw - 8) / slots;
  int barW = max(1, (int)slotW - 1);
  int startSlot = slots - hist.count;

  for (int i = 0; i < hist.count; i++) {
    float v = transform ? transform(data[hist.idx(i)]) : data[hist.idx(i)];
    int bh = (int)((v / vmax) * (ph - 6));
    if (bh > 0) {
      int bx = px + 4 + (int)((startSlot + i) * slotW);
      int by = py + ph - bh - 2;
      canvas.fillRect(bx, by, barW, bh, col);
    }
  }

}

void drawCompass(int cx, int cy, int r, int deg, float windSpeedMs) {
  canvas.drawCircle(cx, cy, r, COL_BORDER);
  canvas.drawCircle(cx, cy, r - 2, COL_BORDER);

  for (int a = 0; a < 360; a += 30) {
    float rad = (a - 90) * DEG_TO_RAD;
    int x1 = cx + cosf(rad) * (r - 10);
    int y1 = cy + sinf(rad) * (r - 10);
    int x2 = cx + cosf(rad) * (r - 2);
    int y2 = cy + sinf(rad) * (r - 2);
    canvas.drawLine(x1, y1, x2, y2, (a % 90 == 0) ? COL_TEXT : COL_MUTED);
  }

  setUiFont(UI_FONT_BOLD_9);
  canvas.setTextDatum(MC_DATUM);
  canvas.setTextColor(COL_YELLOW);
  canvas.drawString("N", cx, cy - r + 22);
  canvas.setTextColor(COL_MUTED);
  canvas.drawString("E", cx + r - 20, cy);
  canvas.drawString("S", cx, cy + r - 20);
  canvas.drawString("W", cx - r + 20, cy);

  float dirRad = (deg - 90) * DEG_TO_RAD;
  int px = cx + cosf(dirRad) * (r - 12);
  int py = cy + sinf(dirRad) * (r - 12);
  int lx = cx + cosf(dirRad + 0.16f) * (r - 32);
  int ly = cy + sinf(dirRad + 0.16f) * (r - 32);
  int rx = cx + cosf(dirRad - 0.16f) * (r - 32);
  int ry = cy + sinf(dirRad - 0.16f) * (r - 32);
  canvas.fillTriangle(px, py, lx, ly, rx, ry, COL_YELLOW);

  char buf[24];
  snprintf(buf, sizeof(buf), "%.1f", displayWind(windSpeedMs));
  setUiFont(UI_FONT_BOLD_24);
  canvas.setTextColor(COL_TEXT);
  canvas.drawString(buf, cx, cy - 8);

  setUiFont(UI_FONT_9);
  canvas.setTextColor(COL_MUTED);
  snprintf(buf, sizeof(buf), "%s  %s (%d", useMetric ? "km/h" : "mph", degreesToCardinal(deg), deg);
  int tw = canvas.textWidth(buf);
  int startX = cx - (tw + 14) / 2;
  canvas.setTextDatum(TL_DATUM);
  canvas.drawString(buf, startX, cy + 20);
  drawDegree(startX + tw + 4, cy + 24, 2, COL_MUTED);
  canvas.drawString(")", startX + tw + 8, cy + 20);
}

void drawBatteryChart(int x, int y, int w, int h, const char* title,
                      const float* data, uint32_t lineCol, const char* unit,
                      int decimals, bool fixedRange, float minFixed, float maxFixed,
                      bool showChargingBand) {
  // Compact card header (9pt bold title) so title never overlaps Min/Max on narrow 402px charts
  canvas.fillRoundRect(x, y, w, h, 16, COL_CARD);
  canvas.drawRoundRect(x, y, w, h, 16, COL_BORDER);
  setUiFont(UI_FONT_BOLD_9);
  canvas.setTextColor(COL_MUTED);
  canvas.setTextDatum(TL_DATUM);
  canvas.drawString(title, x + 16, y + 16);

  int px = x + 68;
  int py = y + 48;
  int pw = w - 86;
  int ph = h - 86;

  canvas.fillRoundRect(px, py, pw, ph, 8, COL_BG);

  if (batHist.count < 2) {
    setUiFont(UI_FONT_9);
    canvas.setTextDatum(MC_DATUM);
    canvas.setTextColor(COL_MUTED);
    canvas.drawString("Collecting history (1 min)...", px + pw / 2, py + ph / 2);
    return;
  }

  float actualMin = 1e9f;
  float actualMax = -1e9f;
  for (int i = 0; i < batHist.count; i++) {
    float v = data[batHist.idx(i)];
    if (v < actualMin) actualMin = v;
    if (v > actualMax) actualMax = v;
  }

  char buf[48];
  setUiFont(UI_FONT_9);
  canvas.setTextDatum(TR_DATUM);
  int legX = x + w - 16;
  if (showChargingBand) {
    canvas.setTextColor(COL_YELLOW);
    canvas.drawString("Chg", legX, y + 16);
    legX -= canvas.textWidth("Chg") + 12;
  }
  snprintf(buf, sizeof(buf), "Min:%.*f Max:%.*f", decimals, actualMin, decimals, actualMax);
  canvas.setTextColor(COL_TEXT);
  canvas.drawString(buf, legX, y + 16);

  float vmin = minFixed, vmax = maxFixed;
  if (!fixedRange) {
    vmin = actualMin;
    vmax = actualMax;
    float span = vmax - vmin;
    float minSpan = (decimals >= 2) ? 0.04f : 0.4f;
    if (span < minSpan) {
      float pad = (minSpan - span) * 0.5f + minSpan * 0.12f;
      vmin -= pad;
      vmax += pad;
    } else {
      float pad = span * 0.12f;
      vmin -= pad;
      vmax += pad;
    }
  }

  setUiFont(UI_FONT_9);
  canvas.setTextDatum(MR_DATUM);
  for (int g = 0; g <= 4; g++) {
    int gy = py + (ph * g) / 4;
    canvas.drawFastHLine(px, gy, pw, COL_BORDER);
    float val = vmax - (vmax - vmin) * (g / 4.0f);
    snprintf(buf, sizeof(buf), "%.*f", decimals, val);
    canvas.setTextColor(COL_MUTED);
    canvas.drawString(buf, px - 8, gy);
  }

  drawTimeXAxis(px, py, pw, ph, batHist.count - 1, 3);

  int step = max(1, batHist.count / max(1, pw));

  // Optional charging indicator bar along the bottom edge of the plot
  if (showChargingBand) {
    for (int i = 0; i < batHist.count; i += step) {
      int k = batHist.idx(i);
      if (batHist.charging[k]) {
        int cx = px + (int)((float)i / (batHist.count - 1) * (pw - 4)) + 2;
        canvas.fillRect(cx - 1, py + ph - 6, 3, 5, COL_YELLOW);
      }
    }
  }

  int prevX = -1, prevY = -1;
  uint32_t lastCol = lineCol;
  for (int i = 0; i < batHist.count; i += step) {
    int k = batHist.idx(i);
    float v = data[k];
    float norm = constrain((v - vmin) / (vmax - vmin), 0.0f, 1.0f);
    int cx = px + (int)((float)i / (batHist.count - 1) * (pw - 4)) + 2;
    int cy = py + ph - (int)(norm * (ph - 8)) - 4;
    uint32_t segCol = (showChargingBand && batHist.charging[k]) ? COL_YELLOW : lineCol;
    if (prevX >= 0) {
      canvas.drawLine(prevX, prevY, cx, cy, segCol);
      canvas.drawLine(prevX, prevY + 1, cx, cy + 1, segCol);
    }
    prevX = cx;
    prevY = cy;
    lastCol = segCol;
  }
  if ((batHist.count - 1) % step != 0) {
    int k = batHist.idx(batHist.count - 1);
    float v = data[k];
    float norm = constrain((v - vmin) / (vmax - vmin), 0.0f, 1.0f);
    int cx = px + pw - 2;
    int cy = py + ph - (int)(norm * (ph - 8)) - 4;
    uint32_t segCol = (showChargingBand && batHist.charging[k]) ? COL_YELLOW : lineCol;
    if (prevX >= 0) {
      canvas.drawLine(prevX, prevY, cx, cy, segCol);
      canvas.drawLine(prevX, prevY + 1, cx, cy + 1, segCol);
    }
    prevX = cx;
    prevY = cy;
    lastCol = segCol;
  }
  if (prevX >= 0) canvas.fillCircle(prevX, prevY, 4, lastCol);

}

void drawNetworkChart(int x, int y, int w, int h) {
  drawCard(x, y, w, h, tr("NETWORK: RSSI, UDP & TCP/MIN (24H)", "RESEAU: RSSI, UDP & TCP/MIN (24H)"));

  int px = x + 76;
  int py = y + 54;
  int pw = w - 134;  // Leave room on right for UDP/TCP pkt/min Y-axis
  int ph = h - 94;

  canvas.fillRoundRect(px, py, pw, ph, 8, COL_BG);

  if (batHist.count < 2) {
    setUiFont(UI_FONT_12);
    canvas.setTextDatum(MC_DATUM);
    canvas.setTextColor(COL_MUTED);
    canvas.drawString(tr("Collecting network history (updates every 1 min)...",
                         "Collecte historique reseau (1 min)..."), px + pw / 2, py + ph / 2);
    return;
  }

  float minRssi = 0.0f, maxRssi = -120.0f;
  float maxPkts = 25.0f;
  for (int i = 0; i < batHist.count; i++) {
    int k = batHist.idx(i);
    float r = batHist.rssi[k];
    float u = batHist.udpPkts[k];
    float t = batHist.tcpPkts[k];
    if (r < minRssi) minRssi = r;
    if (r > maxRssi) maxRssi = r;
    if (u > maxPkts) maxPkts = u;
    if (t > maxPkts) maxPkts = t;
  }
  maxPkts = ceilf(maxPkts / 10.0f) * 10.0f;
  if (maxPkts < 20.0f) maxPkts = 20.0f;

  // Legend in card header (right-to-left: TCP, UDP, RSSI)
  char buf[64];
  setUiFont(UI_FONT_9);
  canvas.setTextDatum(TR_DATUM);
  int legX = x + w - 20;

  snprintf(buf, sizeof(buf), "TCP %lu/m", (unsigned long)tcpPktsLastMin);
  canvas.setTextColor(COL_PURPLE);
  canvas.drawString(buf, legX, y + 18);
  legX -= canvas.textWidth(buf) + 14;

  snprintf(buf, sizeof(buf), "UDP %lu/m", (unsigned long)udpPktsLastMin);
  canvas.setTextColor(COL_YELLOW);
  canvas.drawString(buf, legX, y + 18);
  legX -= canvas.textWidth(buf) + 14;

  int liveRssi = (WiFi.status() == WL_CONNECTED) ? WiFi.RSSI() : -100;
  snprintf(buf, sizeof(buf), "%d dBm", liveRssi);
  canvas.setTextColor((uint32_t)0x38BDF8UL);
  canvas.drawString(buf, legX, y + 18);

  // Grid & Left Y-axis (RSSI: -95 to -35 dBm) + Right Y-axis (UDP/TCP pkts/min: 0 to maxPkts)
  const float rMin = -95.0f;
  const float rMax = -35.0f;

  setUiFont(UI_FONT_9);
  for (int g = 0; g <= 4; g++) {
    int gy = py + (ph * g) / 4;
    canvas.drawFastHLine(px, gy, pw, COL_BORDER);

    float rVal = rMax - (rMax - rMin) * (g / 4.0f);
    snprintf(buf, sizeof(buf), "%.0f", rVal);
    canvas.setTextDatum(MR_DATUM);
    canvas.setTextColor((uint32_t)0x38BDF8UL);
    canvas.drawString(buf, px - 8, gy);

    float uVal = maxPkts * (1.0f - g / 4.0f);
    snprintf(buf, sizeof(buf), "%.0f", uVal);
    canvas.setTextDatum(ML_DATUM);
    canvas.setTextColor(COL_MUTED);
    canvas.drawString(buf, px + pw + 8, gy);
  }

  drawTimeXAxis(px, py, pw, ph, batHist.count - 1, 5);

  int step = max(1, batHist.count / max(1, pw));

  // Plot UDP (yellow, left bar) and TCP (purple, right bar) packets/min side-by-side
  for (int i = 0; i < batHist.count; i += step) {
    int k = batHist.idx(i);
    int cx = px + (int)((float)i / (batHist.count - 1) * (pw - 6)) + 3;

    float u = batHist.udpPkts[k];
    if (u > 0.0f) {
      float normU = constrain(u / maxPkts, 0.0f, 1.0f);
      int bh = max(2, (int)(normU * (ph - 8)));
      canvas.fillRect(cx - 2, py + ph - bh - 2, 2, bh, (uint32_t)0x713F12UL);
      canvas.fillRect(cx - 2, py + ph - bh - 2, 2, 3, COL_YELLOW);
    }

    float t = batHist.tcpPkts[k];
    if (t > 0.0f) {
      float normT = constrain(t / maxPkts, 0.0f, 1.0f);
      int bh = max(2, (int)(normT * (ph - 8)));
      canvas.fillRect(cx + 1, py + ph - bh - 2, 2, bh, (uint32_t)0x581C87UL);
      canvas.fillRect(cx + 1, py + ph - bh - 2, 2, 3, COL_PURPLE);
    }
  }

  // Plot Wi-Fi RSSI (dBm) as crisp cyan line on top
  int prevX = -1, prevY = -1;
  for (int i = 0; i < batHist.count; i += step) {
    int k = batHist.idx(i);
    float normR = constrain((batHist.rssi[k] - rMin) / (rMax - rMin), 0.0f, 1.0f);
    int cx = px + (int)((float)i / (batHist.count - 1) * (pw - 6)) + 3;
    int cy = py + ph - (int)(normR * (ph - 8)) - 4;
    if (prevX >= 0) {
      canvas.drawLine(prevX, prevY, cx, cy, (uint32_t)0x38BDF8UL);
      canvas.drawLine(prevX, prevY + 1, cx, cy + 1, (uint32_t)0x38BDF8UL);
    }
    prevX = cx;
    prevY = cy;
  }
  if ((batHist.count - 1) % step != 0) {
    int k = batHist.idx(batHist.count - 1);
    float normR = constrain((batHist.rssi[k] - rMin) / (rMax - rMin), 0.0f, 1.0f);
    int cx = px + pw - 3;
    int cy = py + ph - (int)(normR * (ph - 8)) - 4;
    if (prevX >= 0) {
      canvas.drawLine(prevX, prevY, cx, cy, (uint32_t)0x38BDF8UL);
      canvas.drawLine(prevX, prevY + 1, cx, cy + 1, (uint32_t)0x38BDF8UL);
    }
    prevX = cx;
    prevY = cy;
  }
  if (prevX >= 0) canvas.fillCircle(prevX, prevY, 4, (uint32_t)0x38BDF8UL);

}

int drawWrappedText(int x, int y, int maxW, int lineH, int maxLines, const char* text, uint32_t color) {
  setUiFont(UI_FONT_9);
  canvas.setTextDatum(TL_DATUM);
  canvas.setTextColor(color);

  String s(text);
  int line = 0;
  int pos = 0;
  int len = s.length();

  while (pos < len && line < maxLines) {
    while (pos < len && s[pos] == ' ') pos++;
    if (pos >= len) break;

    int end = pos;
    int lastSpace = -1;
    while (end < len) {
      if (s[end] == ' ') lastSpace = end;
      String sub = s.substring(pos, end + 1);
      if (canvas.textWidth(sub.c_str()) > maxW) {
        break;
      }
      end++;
    }

    int lineEnd = end;
    if (end < len && lastSpace > pos) {
      lineEnd = lastSpace;
    }
    String out = s.substring(pos, lineEnd);
    out.trim();
    if (line == maxLines - 1 && lineEnd < len && out.length() > 3) {
      out = out.substring(0, out.length() - 3) + "...";
    }
    canvas.drawString(out.c_str(), x, y + line * lineH);
    pos = lineEnd;
    line++;
  }
  return line;
}

void drawMoonDisc(int cx, int cy, int r, float phase) {
  // Explicit uint32_t RGB888 neutral greys & white (prevents LovyanGFX int->RGB565 greenish tint)
  const uint32_t MOON_HALO   = 0x4A4A4AUL;
  const uint32_t MOON_DARK   = 0x303030UL;
  const uint32_t MOON_LIT    = 0xFFFFFFUL;
  const uint32_t MOON_MARIA  = 0xD0D0D0UL;
  const uint32_t MOON_RIM    = 0x909090UL;

  canvas.drawCircle(cx, cy, r + 3, MOON_HALO);
  canvas.fillCircle(cx, cy, r, MOON_DARK);

  // Pixel-accurate illuminated terminator
  // phase: 0=New, 0.25=First Quarter (right lit), 0.5=Full, 0.75=Last Quarter (left lit)
  float cosP = cosf(phase * 2.0f * (float)M_PI);
  bool waxing = (phase < 0.5f);

  for (int dy = -r; dy <= r; dy++) {
    float halfW = sqrtf(max(0.0f, (float)(r * r - dy * dy)));
    if (halfW < 0.5f) continue;

    float termX = cosP * halfW;
    int xStart = 0, xEnd = -1;
    if (waxing) {
      xStart = (int)ceilf(termX);
      xEnd   = (int)floorf(halfW);
    } else {
      xStart = (int)ceilf(-halfW);
      xEnd   = (int)floorf(-termX);
    }

    if (xEnd >= xStart) {
      canvas.drawFastHLine(cx + xStart, cy + dy, xEnd - xStart + 1, MOON_LIT);
    }
  }

  // Subtle neutral-grey maria shading on illuminated side
  if (r >= 30) {
    auto crater = [&](float fx, float fy, float fr) {
      int px = cx + (int)(fx * r);
      int py = cy + (int)(fy * r);
      int cr = max(2, (int)(fr * r));
      float dy = py - cy;
      float halfW = sqrtf(max(0.0f, (float)(r * r - dy * dy)));
      float termX = cosP * halfW;
      float dx = px - cx;
      bool lit = waxing ? (dx >= termX + cr * 0.5f) : (dx <= -termX - cr * 0.5f);
      if (lit) {
        canvas.fillCircle(px, py, cr, MOON_MARIA);
      }
    };
    crater(-0.28f, -0.22f, 0.18f);
    crater( 0.22f, -0.15f, 0.14f);
    crater( 0.10f,  0.22f, 0.16f);
    crater(-0.32f,  0.25f, 0.10f);
    crater( 0.38f,  0.12f, 0.11f);
  }

  canvas.drawCircle(cx, cy, r, MOON_RIM);
}

void drawAstroArcChart(int x, int y, int w, int h, const char* title,
                       const float* altCurve, float curAltDeg,
                       int riseSec, int setSec, int peakSec, float peakAltDeg,
                       bool isSolar) {
  drawCard(x, y, w, h, title);

  int px = x + 64;
  int py = y + 50;
  int pw = w - 86;
  int ph = h - 86;

  canvas.fillRoundRect(px, py, pw, ph, 8, COL_BG);

  // Determine symmetric or padded vertical range covering -90..+90 cleanly
  float vmin = -30.0f, vmax = 30.0f;
  for (int i = 0; i <= 96; i++) {
    if (altCurve[i] < vmin) vmin = altCurve[i];
    if (altCurve[i] > vmax) vmax = altCurve[i];
  }
  vmin = floorf((vmin - 6.0f) / 15.0f) * 15.0f;
  vmax = ceilf((vmax + 6.0f) / 15.0f) * 15.0f;
  if (vmin > -24.0f) vmin = -24.0f;
  if (vmax < 24.0f)  vmax = 24.0f;

  auto altToY = [&](float deg) -> int {
    float norm = constrain((deg - vmin) / (vmax - vmin), 0.0f, 1.0f);
    return py + ph - (int)(norm * (ph - 8)) - 4;
  };
  auto secToX = [&](int sec) -> int {
    return px + (int)((float)constrain(sec, 0, 86400) / 86400.0f * (pw - 4)) + 2;
  };

  int yHoriz = altToY(0.0f);

  // Solar twilight horizontal guide bands (-6, -12, -18)
  if (isSolar) {
    int yCiv  = altToY(-6.0f);
    int yNaut = altToY(-12.0f);
    int yAst  = altToY(-18.0f);
    if (yCiv > yHoriz)  canvas.fillRect(px + 1, yHoriz, pw - 2, max(0, yCiv - yHoriz), (uint32_t)0x1E293BUL);
    if (yNaut > yCiv)   canvas.fillRect(px + 1, yCiv,   pw - 2, max(0, yNaut - yCiv), (uint32_t)0x172033UL);
    if (yAst > yNaut)   canvas.fillRect(px + 1, yNaut,  pw - 2, max(0, yAst - yNaut), (uint32_t)0x0F172AUL);
  }

  // Vertical time gridlines (00, 06, 12, 18, 24)
  char buf[32];
  setUiFont(UI_FONT_9);
  for (int hMark = 0; hMark <= 24; hMark += 6) {
    int gx = secToX(hMark * 3600);
    if (hMark > 0 && hMark < 24) {
      canvas.drawFastVLine(gx, py, ph, COL_BORDER);
    }
    snprintf(buf, sizeof(buf), "%02d:00", hMark);
    canvas.setTextDatum(hMark == 0 ? TL_DATUM : (hMark == 24 ? TR_DATUM : TC_DATUM));
    canvas.setTextColor(COL_MUTED);
    canvas.drawString(buf, gx, py + ph + 8);
  }

  // Horizontal Y-axis labels (top, 0 deg horizon, bottom)
  canvas.setTextDatum(MR_DATUM);
  snprintf(buf, sizeof(buf), "+%.0f", vmax);
  canvas.setTextColor(COL_MUTED);
  canvas.drawString(buf, px - 8, py + 8);

  canvas.setTextColor(COL_TEXT);
  canvas.drawString("0", px - 8, yHoriz);

  snprintf(buf, sizeof(buf), "%.0f", vmin);
  canvas.setTextColor(COL_MUTED);
  canvas.drawString(buf, px - 8, py + ph - 6);

  // Horizon line
  canvas.drawFastHLine(px, yHoriz, pw, COL_MUTED);

  // Plot 97-point elevation curve
  uint32_t aboveCol = isSolar ? COL_YELLOW : (uint32_t)0x38BDF8UL;
  uint32_t belowCol = isSolar ? (uint32_t)0x64748BUL   : (uint32_t)0x475569UL;

  int prevX = -1, prevY = -1;
  for (int i = 0; i <= 96; i++) {
    int cx = secToX(i * 900);
    int cy = altToY(altCurve[i]);
    uint32_t col = (altCurve[i] >= 0.0f) ? aboveCol : belowCol;
    if (prevX >= 0) {
      canvas.drawLine(prevX, prevY, cx, cy, col);
      canvas.drawLine(prevX, prevY + 1, cx, cy + 1, col);
    }
    prevX = cx;
    prevY = cy;
  }

  // Rise & Set crossing markers on horizon
  if (riseSec >= 0) canvas.fillCircle(secToX(riseSec), yHoriz, 5, COL_GREEN);
  if (setSec >= 0)  canvas.fillCircle(secToX(setSec),  yHoriz, 5, COL_ORANGE);

  // Peak label in header right
  if (peakSec >= 0) {
    char pTime[12];
    formatSecOfDayHHMM(peakSec, pTime, sizeof(pTime));
    snprintf(buf, sizeof(buf), "%s %s (%.1f deg)", isSolar ? "Noon" : "Peak", pTime, peakAltDeg);
    setUiFont(UI_FONT_9);
    canvas.setTextDatum(TR_DATUM);
    canvas.setTextColor(aboveCol);
    canvas.drawString(buf, x + w - 20, y + 18);
  }

  // Live current position dot
  struct tm tNow;
  if (getLocalTimeNow(tNow)) {
    int nowSec = tNow.tm_hour * 3600 + tNow.tm_min * 60 + tNow.tm_sec;
    int nx = secToX(nowSec);
    int ny = altToY(curAltDeg);
    canvas.fillCircle(nx, ny, 9, COL_BG);
    canvas.fillCircle(nx, ny, 6, aboveCol);
    canvas.fillCircle(nx, ny, 2, COL_TEXT);
  }
}
