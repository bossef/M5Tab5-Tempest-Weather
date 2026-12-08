#include "ui_pages.h"
#include "ui_widgets.h"
#include "storage.h"
#include "astro.h"

void drawSettingsPage() {
  canvas.fillScreen(COL_BG);
  drawTopBar();

  setUiFont(UI_FONT_BOLD_12);
  canvas.setTextDatum(TL_DATUM);
  canvas.setTextColor(COL_TEXT);
  canvas.drawString(tr("SETTINGS", "PARAMETRES"), 24, 84);

  // Optional screenshot status message in header bar
  if (screenshotStatus.length() > 0) {
    setUiFont(UI_FONT_9);
    canvas.setTextDatum(ML_DATUM);
    canvas.setTextColor(sdReady ? COL_GREEN : COL_YELLOW);
    canvas.drawString(screenshotStatus.c_str(), 220, 95);
  }

  // Capture All Screenshots to microSD button (x: 820..1084, y: 74..116)
  drawKey(820, 74, 264, 42,
          tr("SCREENSHOTS -> SD", "CAPTURES -> SD"),
          COL_TILE,
          sdReady ? COL_YELLOW : COL_BORDER,
          sdReady ? COL_YELLOW : COL_MUTED);

  // Back Button (x: 1100..1256, y: 74..116)
  drawKey(1100, 74, 156, 42, tr("BACK", "RETOUR"), COL_TILE, COL_BORDER, COL_TEXT);

  // --- Card 1: Wi-Fi Setup (x:24, y:126, w:604, h:186) ---
  drawCard(24, 126, 604, 186, tr("WI-FI NETWORK", "RESEAU WI-FI"));
  setUiFont(UI_FONT_12);
  canvas.setTextDatum(TL_DATUM);
  canvas.setTextColor(COL_TEXT);
  String sDisp = (wifiSsid.length() > 0) ? ("SSID: " + wifiSsid) : tr("SSID: Not Configured", "SSID: Non configure");
  canvas.drawString(sDisp.c_str(), 48, 174);

  canvas.setTextColor(isWifiReady() ? COL_GREEN : COL_YELLOW);
  canvas.drawString(isWifiReady() ? tr("Status: Connected", "Statut: Connecte")
                                  : tr("Status: Disconnected", "Statut: Deconnecte"), 48, 206);

  drawKey(48, 246, 280, 50, tr("CONFIGURE WI-FI", "CONFIGURER WI-FI"), COL_TILE, COL_YELLOW, COL_YELLOW);

  // --- Card 2: Tempest Station Info (x:652, y:126, w:604, h:186) ---
  drawCard(652, 126, 604, 186, tr("TEMPEST STATION INFO", "STATION TEMPEST"));
  setUiFont(UI_FONT_12);
  canvas.setTextDatum(TL_DATUM);
  canvas.setTextColor(COL_TEXT);
  String idDisp = (stationId.length() > 0) ? (String(tr("Station ID: ", "ID Station: ")) + stationId)
                                           : tr("Station ID: Not Configured", "ID Station: Non configure");
  canvas.drawString(idDisp.c_str(), 676, 174);

  canvas.setTextColor(stationToken.length() > 0 ? COL_GREEN : COL_YELLOW);
  canvas.drawString(stationToken.length() > 0 ? tr("API Token: Saved", "Jeton API: Enregistre")
                                              : tr("API Token: Not Set", "Jeton API: Non defini"), 676, 206);

  drawKey(676, 246, 300, 50, tr("CONFIGURE STATION", "CONFIGURER STATION"), COL_TILE, COL_YELLOW, COL_YELLOW);

  // --- Card 3: Display Brightness (x:24, y:326, w:604, h:186) ---
  drawCard(24, 326, 604, 186, tr("DISPLAY BRIGHTNESS", "LUMINOSITE ECRAN"));
  int bPct = (int)roundf((brightness / 255.0f) * 100.0f);
  char bBuf[24];
  snprintf(bBuf, sizeof(bBuf), "%d%%", bPct);
  setUiFont(UI_FONT_BOLD_18);
  canvas.setTextDatum(MC_DATUM);
  canvas.setTextColor(COL_TEXT);
  canvas.drawString(bBuf, 326, 386);

  canvas.fillRoundRect(48, 416, 556, 16, 8, COL_BG);
  int bw = constrain((int)(556.0f * (brightness / 255.0f)), 0, 556);
  canvas.fillRoundRect(48, 416, bw, 16, 8, COL_YELLOW);

  drawKey(48,  446, 130, 50, "-", COL_TILE, COL_BORDER, COL_TEXT);
  drawKey(194, 446, 264, 50,
          autoNightDim ? tr("NIGHT DIM: ON", "NUIT AUTO: OUI") : tr("NIGHT DIM: OFF", "NUIT AUTO: NON"),
          COL_TILE, autoNightDim ? COL_YELLOW : COL_BORDER,
          autoNightDim ? COL_YELLOW : COL_MUTED);
  drawKey(474, 446, 130, 50, "+", COL_TILE, COL_BORDER, COL_TEXT);

  // --- Card 4: Theme, Units & Language (x:652, y:326, w:604, h:186) ---
  drawCard(652, 326, 604, 186, tr("THEME, UNITS & LANGUAGE", "THEME, UNITES & LANGUE"));

  // Row 1: Theme DARK / LIGHT (y: 368..406)
  drawKey(676, 368, 264, 38, tr("DARK", "SOMBRE"),
          useDarkTheme ? COL_TILE : COL_BG,
          useDarkTheme ? COL_YELLOW : COL_BORDER,
          useDarkTheme ? COL_YELLOW : COL_MUTED);

  drawKey(968, 368, 264, 38, tr("LIGHT", "CLAIR"),
          !useDarkTheme ? COL_TILE : COL_BG,
          !useDarkTheme ? COL_YELLOW : COL_BORDER,
          !useDarkTheme ? COL_YELLOW : COL_MUTED);

  // Row 2: Units METRIC / IMPERIAL (y: 414..452)
  drawKey(676, 414, 264, 38, tr("METRIC", "METRIQUE"),
          useMetric ? COL_TILE : COL_BG,
          useMetric ? COL_YELLOW : COL_BORDER,
          useMetric ? COL_YELLOW : COL_MUTED);

  drawKey(968, 414, 264, 38, "IMPERIAL",
          !useMetric ? COL_TILE : COL_BG,
          !useMetric ? COL_YELLOW : COL_BORDER,
          !useMetric ? COL_YELLOW : COL_MUTED);

  // Row 3: Language ENGLISH (default) / FRANCAIS (y: 460..498)
  drawKey(676, 460, 264, 38, "ENGLISH",
          !useFrench ? COL_TILE : COL_BG,
          !useFrench ? COL_YELLOW : COL_BORDER,
          !useFrench ? COL_YELLOW : COL_MUTED);

  drawKey(968, 460, 264, 38, "FRANCAIS",
          useFrench ? COL_TILE : COL_BG,
          useFrench ? COL_YELLOW : COL_BORDER,
          useFrench ? COL_YELLOW : COL_MUTED);

  // --- Card 5: Weather Alerts & Speaker Chime (x:24, y:526, w:1232, h:174) ---
  drawCard(24, 526, 1232, 174, tr("WEATHER ALERTS & SPEAKER CHIME", "ALERTES METEO & CARILLON"));
  setUiFont(UI_FONT_9);
  canvas.setTextDatum(TL_DATUM);
  canvas.setTextColor(COL_MUTED);
  canvas.drawString(tr("Official Alert Source (Canada = ECCC, USA = NWS)  |  Tempest Lightning (UDP)  |  Built-in Speaker Chime",
                       "Source officielle (Canada = ECCC, USA = NWS)  |  Foudre Tempest (UDP)  |  Carillon haut-parleur"), 48, 574);

  // Region selector: CANADA (default) / USA
  drawKey(48,  612, 156, 64, "CANADA",
          alertCountry == 0 ? COL_TILE : COL_BG,
          alertCountry == 0 ? COL_YELLOW : COL_BORDER,
          alertCountry == 0 ? COL_YELLOW : COL_MUTED);

  drawKey(216, 612, 124, 64, "USA",
          alertCountry == 1 ? COL_TILE : COL_BG,
          alertCountry == 1 ? COL_YELLOW : COL_BORDER,
          alertCountry == 1 ? COL_YELLOW : COL_MUTED);

  // Official Alerts ON/OFF
  drawKey(364, 612, 232, 64,
          alertOfficialOn ? tr("OFFICIAL: ON", "OFFICIEL: OUI") : tr("OFFICIAL: OFF", "OFFICIEL: NON"),
          COL_TILE, alertOfficialOn ? COL_GREEN : COL_BORDER,
          alertOfficialOn ? COL_GREEN : COL_MUTED);

  // Lightning Alerts ON/OFF
  drawKey(612, 612, 240, 64,
          alertLightningOn ? tr("LIGHTNING: ON", "FOUDRE: OUI") : tr("LIGHTNING: OFF", "FOUDRE: NON"),
          COL_TILE, alertLightningOn ? COL_PURPLE : COL_BORDER,
          alertLightningOn ? COL_PURPLE : COL_MUTED);

  // Speaker Chime ON/OFF
  drawKey(868, 612, 206, 64,
          alertChimeOn ? tr("CHIME: ON", "SON: OUI") : tr("CHIME: OFF", "SON: NON"),
          COL_TILE, alertChimeOn ? COL_YELLOW : COL_BORDER,
          alertChimeOn ? COL_YELLOW : COL_MUTED);

  // Test Chime button
  drawKey(1090, 612, 142, 64, "TEST", COL_TILE, COL_BORDER, COL_TEXT);

  canvas.pushSprite(0, 0);
}

void drawWifiNeededPage() {
  canvas.fillScreen(COL_BG);

  setUiFont(UI_FONT_BOLD_24);
  canvas.setTextDatum(MC_DATUM);
  canvas.setTextColor(COL_TEXT);
  canvas.drawString(tr("Wi-Fi Not Configured", "Wi-Fi non configure"), 640, 275);

  setUiFont(UI_FONT_12);
  canvas.setTextColor(COL_MUTED);
  canvas.drawString(tr("Press the gear icon to open Settings and configure Wi-Fi.", "Ouvrez les Parametres pour configurer le Wi-Fi."), 640, 335);

  canvas.fillRoundRect(520, 405, 240, 68, 14, COL_TILE);
  canvas.drawRoundRect(520, 405, 240, 68, 14, COL_YELLOW);
  drawGearIcon(564, 439, 13, COL_YELLOW, COL_TILE);

  setUiFont(UI_FONT_BOLD_12);
  canvas.setTextDatum(ML_DATUM);
  canvas.setTextColor(COL_TEXT);
  canvas.drawString(tr("Settings", "Parametres"), 595, 439);

  canvas.pushSprite(0, 0);
}

void drawKeyboardPage(bool isWifi) {
  canvas.fillScreen(COL_BG);
  drawTopBar();

  setUiFont(UI_FONT_BOLD_12);
  canvas.setTextDatum(TL_DATUM);
  canvas.setTextColor(COL_TEXT);
  canvas.drawString(isWifi ? tr("WI-FI SETUP", "CONFIGURATION WI-FI") : tr("TEMPEST STATION SETUP", "CONFIGURATION STATION"), 24, 82);

  // Input Field 0 (x: 24..624, y: 112..172)
  canvas.fillRoundRect(24, 112, 600, 60, 10, COL_CARD);
  canvas.drawRoundRect(24, 112, 600, 60, 10, activeField == 0 ? COL_YELLOW : COL_BORDER);
  setUiFont(UI_FONT_9);
  canvas.setTextColor(COL_MUTED);
  canvas.drawString(isWifi ? tr("SSID (Network Name):", "SSID (Nom du reseau):") : tr("Station ID (e.g. 201313):", "ID Station (ex: 201313):"), 38, 119);
  setUiFont(UI_FONT_BOLD_12);
  canvas.setTextColor(COL_TEXT);
  String disp0 = editField0 + (activeField == 0 ? "_" : "");
  canvas.drawString(disp0.c_str(), 38, 144);

  // Input Field 1 (x: 656..1256, y: 112..172)
  canvas.fillRoundRect(656, 112, 600, 60, 10, COL_CARD);
  canvas.drawRoundRect(656, 112, 600, 60, 10, activeField == 1 ? COL_YELLOW : COL_BORDER);
  setUiFont(UI_FONT_9);
  canvas.setTextColor(COL_MUTED);
  canvas.drawString(isWifi ? tr("Password:", "Mot de passe:") : tr("Tempest API Token:", "Jeton API Tempest:"), 670, 119);

  String disp1 = "";
  if (showSecret) {
    disp1 = editField1;
  } else {
    for (size_t i = 0; i < editField1.length(); i++) disp1 += "*";
  }
  if (activeField == 1) disp1 += "_";
  setUiFont(disp1.length() > 26 ? UI_FONT_9 : UI_FONT_BOLD_12);
  canvas.setTextColor(COL_TEXT);
  canvas.drawString(disp1.c_str(), 670, disp1.length() > 26 ? 147 : 144);

  // Action Buttons Row (y: 188..236)
  drawKey(24,   188, 140, 48, tr("CLEAR", "EFFACER"),  COL_TILE, COL_BORDER, COL_MUTED);
  drawKey(180,  188, 190, 48, showSecret ? (isWifi ? "HIDE PW" : "HIDE TOK") : (isWifi ? "SHOW PW" : "SHOW TOK"),
          COL_TILE, COL_BORDER, COL_TEXT);
  drawKey(816,  188, 180, 48, tr("CANCEL", "ANNULER"), COL_TILE, COL_BORDER, COL_MUTED);
  drawKey(1012, 188, 244, 48, isWifi ? tr("SAVE & CONNECT", "SAUVER & CON.") : tr("SAVE STATION", "SAUVER STATION"), COL_TILE, COL_GREEN, COL_GREEN);

  char keyStr[2] = { 0, 0 };

  for (int i = 0; i < 12; i++) {
    keyStr[0] = KB_ROW0[kbMode][i];
    drawKey(24 + i * 103, 256, 95, 76, keyStr, COL_CARD, COL_BORDER, COL_TEXT);
  }

  for (int i = 0; i < 10; i++) {
    keyStr[0] = KB_ROW1[kbMode][i];
    drawKey(24 + i * 124, 344, 116, 76, keyStr, COL_CARD, COL_BORDER, COL_TEXT);
  }

  for (int i = 0; i < 9; i++) {
    keyStr[0] = KB_ROW2[kbMode][i];
    drawKey(86 + i * 124, 432, 116, 76, keyStr, COL_CARD, COL_BORDER, COL_TEXT);
  }

  drawKey(24, 520, 174, 76, kbMode == 1 ? "SHIFT ON" : "SHIFT",
          COL_TILE, kbMode == 1 ? COL_YELLOW : COL_BORDER, kbMode == 1 ? COL_YELLOW : COL_TEXT);
  for (int i = 0; i < 7; i++) {
    keyStr[0] = KB_ROW3[kbMode][i];
    drawKey(210 + i * 124, 520, 116, 76, keyStr, COL_CARD, COL_BORDER, COL_TEXT);
  }
  drawKey(1082, 520, 174, 76, "BKSP", COL_TILE, COL_BORDER, COL_YELLOW);

  drawKey(24,   608, 174, 76, kbMode == 2 ? "ABC" : "!@#",
          COL_TILE, kbMode == 2 ? COL_YELLOW : COL_BORDER, kbMode == 2 ? COL_YELLOW : COL_TEXT);
  drawKey(210,  608, 530, 76, "SPACE", COL_CARD, COL_BORDER, COL_MUTED);
  drawKey(752,  608, 96,  76, ".",     COL_CARD, COL_BORDER, COL_TEXT);
  drawKey(860,  608, 96,  76, "-",     COL_CARD, COL_BORDER, COL_TEXT);
  drawKey(968,  608, 96,  76, "_",     COL_CARD, COL_BORDER, COL_TEXT);
  drawKey(1076, 608, 180, 76, activeField == 0 ? "NEXT >" : "< PREV", COL_TILE, COL_YELLOW, COL_YELLOW);

  canvas.pushSprite(0, 0);
}

// ---------------- Main Dashboard Page ----------------

void drawLiveWindCard() {
  char buf[64];
  drawCard(440, 80, 400, 310, tr("LIVE WIND (3s)", "VENT DIRECT (3s)"));
  float liveSpd = wx.hasRapid ? wx.rapidWindSpeed : wx.windAvg;
  int   liveDir = wx.hasRapid ? wx.rapidWindDir   : wx.windDir;
  drawCompass(640, 215, 92, liveDir, liveSpd);

  setUiFont(UI_FONT_9);
  canvas.setTextDatum(MC_DATUM);
  canvas.setTextColor(COL_MUTED);
  snprintf(buf, sizeof(buf), tr("Lull %.1f   |   Avg %.1f   |   Gust %.1f %s", "Min %.1f   |   Moy %.1f   |   Raf %.1f %s"),
           displayWind(wx.windLull), displayWind(wx.windAvg),
           displayWind(wx.windGust), useMetric ? "km/h" : "mph");
  canvas.drawString(buf, 640, 356);
}

void drawDashboard() {
  canvas.fillScreen(COL_BG);
  drawTopBar();
  char buf[64];

  drawCard(20, 80, 400, 310, tr("TEMPERATURE", "TEMPERATURE"));
  if (wx.hasObs) {
    float feelsC = calcFeelsLikeC(wx.tempC, wx.humidity, wx.windAvg);
    float dewC   = calcDewPointC(wx.tempC, wx.humidity);

    snprintf(buf, sizeof(buf), "%.1f", displayTemp(wx.tempC));
    int numW = 0;
    if (hasSmoothFont(UI_FONT_BOLD_48)) {
      setUiFont(UI_FONT_BOLD_48);
      float sx = 1.45f;
      float sy = 1.50f;
      canvas.setTextSize(sx, sy);
      numW = canvas.textWidth(buf);
      if (numW > 304) {
        sx = 304.0f / (float)numW * sx;
        canvas.setTextSize(sx, sy);
        numW = canvas.textWidth(buf);
      }
    } else {
      setUiFont(UI_FONT_BOLD_24);
      // Adaptive large scale: ~3x height, auto-fitting 5-char temps (e.g. -12.5 or 102.4) inside card
      float sx = 2.9f;
      float sy = 3.0f;
      canvas.setTextSize(sx, sy);
      numW = canvas.textWidth(buf);
      if (numW > 304) {
        sx = 304.0f / (float)numW * sx;
        canvas.setTextSize(sx, sy);
        numW = canvas.textWidth(buf);
      }
    }

    canvas.setTextDatum(TL_DATUM);
    canvas.setTextColor(COL_TEXT);
    canvas.drawString(buf, 36, 122);
    canvas.setTextSize(1);

    drawDegree(36 + numW + 12, 136, 7, COL_YELLOW);
    setUiFont(UI_FONT_BOLD_24);
    canvas.setTextColor(COL_YELLOW);
    canvas.drawString(useMetric ? "C" : "F", 36 + numW + 25, 130);

    setUiFont(UI_FONT_12);
    drawLabeledTemp(40, 250, tr("Feels Like:  ", "Ressenti:    "), displayTemp(feelsC), COL_MUTED);
    drawLabeledTemp(40, 282, tr("Dew Point:   ", "Point rosee: "), displayTemp(dewC), COL_MUTED);

    snprintf(buf, sizeof(buf), tr("Humidity: %.0f%%", "Humidite: %.0f%%"), wx.humidity);
    canvas.setTextDatum(TL_DATUM);
    canvas.setTextColor(COL_TEXT);
    canvas.drawString(buf, 40, 318);
    canvas.fillRoundRect(40, 354, 360, 14, 7, COL_BG);
    int humW = constrain((int)(3.6f * wx.humidity), 0, 360);
    canvas.fillRoundRect(40, 354, humW, 14, 7, COL_GREEN);
  } else {
    setUiFont(UI_FONT_12);
    canvas.setTextDatum(MC_DATUM);
    canvas.setTextColor(COL_MUTED);
    canvas.drawString("Waiting for obs_st...", 220, 235);
  }

  drawLiveWindCard();

  drawCard(860, 80, 400, 310, wx.hasElevation ? tr("SEA-LEVEL PRESSURE", "PRESSION MER") : tr("PRESSURE & SOLAR", "PRESSION & SOLAIRE"));
  if (wx.hasObs) {
    float diff = wx.pressure - wx.prevPressure;
    const char* trend = (diff > 0.05f) ? tr("RISING", "EN HAUSSE") : (diff < -0.05f ? tr("FALLING", "EN BAISSE") : tr("STEADY", "STABLE"));
    uint32_t trendCol = (diff > 0.05f) ? COL_GREEN : (diff < -0.05f ? COL_YELLOW : COL_MUTED);

    snprintf(buf, sizeof(buf), useMetric ? "%.1f hPa" : "%.2f inHg", displayPress(wx.pressure));
    setUiFont(UI_FONT_BOLD_24);
    canvas.setTextDatum(TL_DATUM);
    canvas.setTextColor(COL_TEXT);
    canvas.drawString(buf, 885, 130);

    setUiFont(UI_FONT_BOLD_12);
    canvas.setTextColor(trendCol);
    canvas.drawString(trend, 885, 185);

    canvas.drawFastHLine(885, 222, 350, COL_BORDER);

    uint32_t uvc = uvColor(wx.uvIndex);
    setUiFont(UI_FONT_12);
    canvas.setTextColor(COL_MUTED);
    canvas.drawString(tr("UV Index", "Indice UV"), 885, 240);

    snprintf(buf, sizeof(buf), "%.1f", wx.uvIndex);
    setUiFont(UI_FONT_BOLD_18);
    canvas.setTextColor(uvc);
    canvas.drawString(buf, 885, 272);

    canvas.fillRoundRect(975, 274, 130, 30, 8, COL_TILE);
    canvas.drawRoundRect(975, 274, 130, 30, 8, uvc);
    setUiFont(UI_FONT_BOLD_9);
    canvas.setTextDatum(MC_DATUM);
    canvas.setTextColor(uvc);
    canvas.drawString(uvLabel(wx.uvIndex), 1040, 289);

    setUiFont(UI_FONT_12);
    canvas.setTextDatum(TL_DATUM);
    canvas.setTextColor(COL_TEXT);
    snprintf(buf, sizeof(buf), "Solar: %d W/m2   |   %d lux", wx.solarRad, wx.illuminance);
    canvas.drawString(buf, 885, 336);
  } else {
    setUiFont(UI_FONT_12);
    canvas.setTextDatum(MC_DATUM);
    canvas.setTextColor(COL_MUTED);
    canvas.drawString("Waiting for obs_st...", 1060, 235);
  }

  drawCard(20, 410, 320, 290, tr("PRECIPITATION", "PRECIPITATIONS"));

  canvas.setTextDatum(TL_DATUM);
  setUiFont(UI_FONT_BOLD_24);
  canvas.setTextColor(COL_TEXT);
  snprintf(buf, sizeof(buf), useMetric ? "%.2f mm" : "%.2f in", displayRain(hist.rain24h()));
  canvas.drawString(buf, 40, 475);

  setUiFont(UI_FONT_9);
  canvas.setTextColor(COL_MUTED);
  canvas.drawString(tr("24h total (tap for chart)", "Total 24h (toucher: graphe)"), 40, 530);

  setUiFont(UI_FONT_12);
  canvas.setTextColor(COL_TEXT);
  snprintf(buf, sizeof(buf), useMetric ? "1-Min: %.2f mm" : "1-Min: %.3f in", displayRain(wx.rain1Min));
  canvas.drawString(buf, 40, 575);

  const char* pTypes[] = { tr("None", "Aucune"), tr("Rain", "Pluie"), tr("Hail", "Grele"), tr("Rain + Hail", "Pluie + Grele") };
  int pt = constrain(wx.precipType, 0, 3);
  snprintf(buf, sizeof(buf), "Type: %s", pTypes[pt]);
  canvas.drawString(buf, 40, 615);

  bool recentRainEvt = (wx.lastRainEvtMs > 0) && (millis() - wx.lastRainEvtMs < 300000);
  if (recentRainEvt || wx.rain1Min > 0.0f) {
    canvas.fillRoundRect(40, 650, 140, 32, 8, COL_TILE);
    canvas.drawRoundRect(40, 650, 140, 32, 8, COL_YELLOW);
    setUiFont(UI_FONT_BOLD_9);
    canvas.setTextDatum(MC_DATUM);
    canvas.setTextColor(COL_YELLOW);
    canvas.drawString(tr("RAINING", "PLUIE"), 110, 666);
  }

  // --- Card 5: 3-Day Forecast (or Station Setup prompt if not configured) ---
  drawCard(360, 410, 560, 290, tr("3-DAY FORECAST", "PREVISIONS 3 JOURS"));
  if (!isStationConfigured()) {
    setUiFont(UI_FONT_12);
    canvas.setTextDatum(MC_DATUM);
    canvas.setTextColor(COL_MUTED);
    canvas.drawString("Station ID & Token required for forecast", 640, 520);

    drawKey(500, 566, 280, 60, "SETUP STATION", COL_TILE, COL_YELLOW, COL_YELLOW);
  } else {
    setUiFont(UI_FONT_9);
    canvas.setTextDatum(TR_DATUM);
    canvas.setTextColor(COL_MUTED);
    canvas.drawString("Tap for 7-day >", 900, 428);

    if (wx.hasForecast) {
      for (int i = 0; i < 3 && i < wx.forecastCount; i++) {
        int colX = 378 + i * 178;
        int colW = 166;
        int colCx = colX + colW / 2;

        canvas.fillRoundRect(colX, 462, colW, 220, 12, COL_TILE);
        canvas.drawRoundRect(colX, 462, colW, 220, 12, COL_BORDER);

        setUiFont(UI_FONT_BOLD_12);
        canvas.setTextDatum(MC_DATUM);
        canvas.setTextColor(i == 0 ? COL_YELLOW : COL_TEXT);
        canvas.drawString(wx.forecast[i].dayName, colCx, 486);

        drawWeatherIcon(colCx, 545, wx.forecast[i].icon);

        int hi = (int)roundf(displayTemp(wx.forecast[i].highC));
        int lo = (int)roundf(displayTemp(wx.forecast[i].lowC));

        setUiFont(UI_FONT_BOLD_12);
        snprintf(buf, sizeof(buf), "%d", hi);
        int hw = canvas.textWidth(buf);
        canvas.setTextDatum(TL_DATUM);
        canvas.setTextColor(COL_TEXT);
        canvas.drawString(buf, colCx - 42, 602);
        drawDegree(colCx - 42 + hw + 5, 606, 3, COL_TEXT);

        snprintf(buf, sizeof(buf), "/ %d", lo);
        int lw = canvas.textWidth(buf);
        canvas.setTextColor(COL_MUTED);
        canvas.drawString(buf, colCx - 42 + hw + 13, 602);
        drawDegree(colCx - 42 + hw + 13 + lw + 5, 606, 3, COL_MUTED);

        setUiFont(UI_FONT_9);
        canvas.setTextDatum(MC_DATUM);
        canvas.setTextColor(wx.forecast[i].precipPct >= 50 ? COL_YELLOW : COL_GREEN);
        snprintf(buf, sizeof(buf), "Rain: %d%%", wx.forecast[i].precipPct);
        canvas.drawString(buf, colCx, 654);
      }
    } else {
      setUiFont(UI_FONT_12);
      canvas.setTextDatum(MC_DATUM);
      canvas.setTextColor(COL_MUTED);
      canvas.drawString(wx.forecastStatus.c_str(), 640, 560);
    }
  }

  drawCard(940, 410, 320, 290, tr("STATION STATUS", "ETAT STATION"));
  canvas.setTextDatum(TL_DATUM);
  setUiFont(UI_FONT_12);
  canvas.setTextColor(COL_TEXT);

  snprintf(buf, sizeof(buf), "ID: %s", wx.serialNumber.c_str());
  canvas.drawString(buf, 960, 464);

  snprintf(buf, sizeof(buf), "Hub: %s", wx.hubSerial.c_str());
  canvas.drawString(buf, 960, 496);

  snprintf(buf, sizeof(buf), "Tempest Bat: %.2f V", wx.batteryV);
  canvas.drawString(buf, 960, 534);
  canvas.fillRoundRect(960, 566, 280, 14, 7, COL_BG);
  float batPct = constrain((wx.batteryV - 2.1f) / 0.7f, 0.0f, 1.0f);
  uint32_t batCol = (wx.batteryV >= 2.45f) ? COL_GREEN : (wx.batteryV >= 2.35f ? COL_YELLOW : COL_RED);
  canvas.fillRoundRect(960, 566, (int)(280 * batPct), 14, 7, batCol);

  setUiFont(UI_FONT_9);
  canvas.setTextColor(COL_MUTED);
  unsigned long obsAge = wx.hasObs ? (millis() - wx.lastObsMs) / 1000 : 0;
  unsigned long rapAge = wx.hasRapid ? (millis() - wx.lastRapidMs) / 1000 : 0;
  snprintf(buf, sizeof(buf), "obs: %lus  |  wind: %lus", obsAge, rapAge);
  canvas.drawString(buf, 960, 598);

  // Direct Main-Page button to 12-Month Weather Records (x: 960..1240, y: 634..682)
  drawKey(960, 634, 280, 48, tr("12M RECORDS >", "RECORDS 12M >"),
          COL_TILE, COL_YELLOW, COL_YELLOW);

  canvas.pushSprite(0, 0);
}

// ---------------- Detail Pages ----------------

void drawTempDetailPage() {
  canvas.fillScreen(COL_BG);
  drawTopBar();
  drawDetailHeader(tr("TEMPERATURE & HUMIDITY", "TEMPERATURE & HUMIDITE"));
  char buf[64];

  drawCard(20, 132, 400, 568, tr("CURRENT CONDITIONS", "CONDITIONS ACTUELLES"));
  if (wx.hasObs) {
    float feelsC = calcFeelsLikeC(wx.tempC, wx.humidity, wx.windAvg);
    float dewC   = calcDewPointC(wx.tempC, wx.humidity);

    snprintf(buf, sizeof(buf), "%.1f", displayTemp(wx.tempC));
    if (hasSmoothFont(UI_FONT_BOLD_48)) {
      setUiFont(UI_FONT_BOLD_48);
      canvas.setTextSize(1);
    } else {
      setUiFont(UI_FONT_BOLD_24);
      canvas.setTextSize(2);
    }
    canvas.setTextDatum(TL_DATUM);
    canvas.setTextColor(COL_TEXT);
    canvas.drawString(buf, 42, 195);
    int numW = canvas.textWidth(buf);
    canvas.setTextSize(1);

    drawDegree(42 + numW + 16, 210, 7, COL_YELLOW);
    setUiFont(UI_FONT_BOLD_24);
    canvas.setTextColor(COL_YELLOW);
    canvas.drawString(useMetric ? "C" : "F", 42 + numW + 30, 200);

    setUiFont(UI_FONT_BOLD_12);
    drawLabeledTemp(42, 330, tr("Feels Like:   ", "Ressenti:     "), displayTemp(feelsC), COL_TEXT);
    drawLabeledTemp(42, 375, tr("Dew Point:    ", "Point rosee:  "), displayTemp(dewC), COL_MUTED);

    canvas.drawFastHLine(42, 435, 356, COL_BORDER);

    setUiFont(UI_FONT_BOLD_18);
    canvas.setTextDatum(TL_DATUM);
    canvas.setTextColor(COL_GREEN);
    snprintf(buf, sizeof(buf), "Humidity: %.0f%%", wx.humidity);
    canvas.drawString(buf, 42, 465);

    canvas.fillRoundRect(42, 515, 356, 22, 10, COL_BG);
    int humW = constrain((int)(3.56f * wx.humidity), 0, 356);
    canvas.fillRoundRect(42, 515, humW, 22, 10, COL_GREEN);

    const char* comfort = (dewC < 10.0f) ? "Dry / Crisp" :
                          (dewC < 16.0f) ? "Comfortable" :
                          (dewC < 20.0f) ? "Humid" : "Oppressive";
    setUiFont(UI_FONT_12);
    canvas.setTextColor(COL_MUTED);
    snprintf(buf, sizeof(buf), "Comfort: %s", comfort);
    canvas.drawString(buf, 42, 570);
  }

  drawLineChart(440, 132, 820, 274, tr("TEMPERATURE (24H)", "TEMPERATURE (24H)"),
                hist.tempC, COL_YELLOW, "Temp",
                nullptr, 0, nullptr,
                displayTemp, useMetric ? "Celsius" : "Fahrenheit", 1);

  drawLineChart(440, 426, 820, 274, tr("HUMIDITY (24H)", "HUMIDITE (24H)"),
                hist.humidity, COL_GREEN, "RH %",
                nullptr, 0, nullptr,
                nullptr, "Percent (%)", 0, true, 0.0f, 100.0f);

  canvas.pushSprite(0, 0);
}

void drawWindDetailPage() {
  canvas.fillScreen(COL_BG);
  drawTopBar();
  drawDetailHeader(tr("WIND & DIRECTION", "VENT & DIRECTION"));
  char buf[64];

  drawCard(20, 132, 460, 568, tr("LIVE COMPASS (3s)", "BOUSSOLE DIRECTE (3s)"));
  float liveSpd = wx.hasRapid ? wx.rapidWindSpeed : wx.windAvg;
  int   liveDir = wx.hasRapid ? wx.rapidWindDir   : wx.windDir;
  drawCompass(250, 355, 145, liveDir, liveSpd);

  const char* labels[3] = { tr("LULL", "MIN"), tr("AVG", "MOY"), tr("GUST", "RAFALE") };
  float vals[3] = { displayWind(wx.windLull), displayWind(wx.windAvg), displayWind(wx.windGust) };
  uint32_t cols[3] = { COL_MUTED, COL_TEXT, COL_YELLOW };
  for (int i = 0; i < 3; i++) {
    int tx = 40 + i * 144;
    canvas.fillRoundRect(tx, 540, 132, 132, 12, COL_TILE);
    canvas.drawRoundRect(tx, 540, 132, 132, 12, COL_BORDER);
    setUiFont(UI_FONT_BOLD_9);
    canvas.setTextDatum(MC_DATUM);
    canvas.setTextColor(COL_MUTED);
    canvas.drawString(labels[i], tx + 66, 566);

    setUiFont(UI_FONT_BOLD_18);
    canvas.setTextColor(cols[i]);
    snprintf(buf, sizeof(buf), "%.1f", vals[i]);
    canvas.drawString(buf, tx + 66, 610);

    setUiFont(UI_FONT_9);
    canvas.setTextColor(COL_MUTED);
    canvas.drawString(useMetric ? "km/h" : "mph", tx + 66, 648);
  }

  drawLineChart(500, 132, 760, 568, tr("WIND & GUST (24H)", "VENT & RAFALES (24H)"),
                hist.windAvg, COL_TEXT, "Avg",
                hist.windGust, COL_YELLOW, "Gust",
                displayWind, useMetric ? "km/h" : "mph", 1,
                false, 0.0f, 100.0f, hist.windDir);

  canvas.pushSprite(0, 0);
}

void drawPressureDetailPage() {
  canvas.fillScreen(COL_BG);
  drawTopBar();
  drawDetailHeader(tr("PRESSURE, UV & SOLAR", "PRESSION, UV & SOLAIRE"));
  char buf[64];

  drawCard(20, 132, 400, 568, wx.hasElevation ? tr("SEA-LEVEL BAROMETER", "BAROMETRE MER") : tr("BAROMETER & SKY", "BAROMETRE & CIEL"));
  if (wx.hasObs) {
    float diff = wx.pressure - wx.prevPressure;
    const char* trend = (diff > 0.05f) ? "RISING" : (diff < -0.05f ? "FALLING" : "STEADY");
    uint32_t trendCol = (diff > 0.05f) ? COL_GREEN : (diff < -0.05f ? COL_YELLOW : COL_MUTED);

    snprintf(buf, sizeof(buf), useMetric ? "%.1f" : "%.2f", displayPress(wx.pressure));
    if (hasSmoothFont(UI_FONT_BOLD_48)) {
      setUiFont(UI_FONT_BOLD_48);
      canvas.setTextSize(1);
    } else {
      setUiFont(UI_FONT_BOLD_24);
      canvas.setTextSize(2);
    }
    canvas.setTextDatum(TL_DATUM);
    canvas.setTextColor(COL_TEXT);
    canvas.drawString(buf, 42, 190);
    canvas.setTextSize(1);

    setUiFont(UI_FONT_BOLD_18);
    canvas.setTextColor(COL_MUTED);
    canvas.drawString(useMetric ? "hPa" : "inHg", 42, 290);

    setUiFont(UI_FONT_BOLD_12);
    canvas.setTextColor(trendCol);
    canvas.drawString(trend, 160, 296);

    canvas.drawFastHLine(42, 355, 356, COL_BORDER);

    uint32_t uvc = uvColor(wx.uvIndex);
    setUiFont(UI_FONT_BOLD_12);
    canvas.setTextColor(COL_MUTED);
    canvas.drawString(tr("UV INDEX", "INDICE UV"), 42, 385);

    snprintf(buf, sizeof(buf), "%.1f", wx.uvIndex);
    setUiFont(UI_FONT_BOLD_24);
    canvas.setTextColor(uvc);
    canvas.drawString(buf, 42, 422);

    canvas.fillRoundRect(160, 428, 150, 38, 10, COL_TILE);
    canvas.drawRoundRect(160, 428, 150, 38, 10, uvc);
    setUiFont(UI_FONT_BOLD_12);
    canvas.setTextDatum(MC_DATUM);
    canvas.setTextColor(uvc);
    canvas.drawString(uvLabel(wx.uvIndex), 235, 447);

    canvas.drawFastHLine(42, 505, 356, COL_BORDER);

    canvas.setTextDatum(TL_DATUM);
    setUiFont(UI_FONT_BOLD_18);
    canvas.setTextColor(COL_YELLOW);
    snprintf(buf, sizeof(buf), "%d W/m2", wx.solarRad);
    canvas.drawString(buf, 42, 540);

    setUiFont(UI_FONT_12);
    canvas.setTextColor(COL_MUTED);
    snprintf(buf, sizeof(buf), "Illuminance: %d lux", wx.illuminance);
    canvas.drawString(buf, 42, 595);
  }

  drawLineChart(440, 132, 820, 274, tr("SEA-LEVEL PRESSURE (24H)", "PRESSION MER (24H)"),
                hist.pressure, COL_GREEN, "Press",
                nullptr, 0, nullptr,
                displayPress, useMetric ? "hPa" : "inHg", useMetric ? 1 : 2);

  drawLineChart(440, 426, 820, 274, tr("SOLAR RADIATION (24H)", "RAYONNEMENT SOLAIRE (24H)"),
                hist.solarRad, COL_YELLOW, "Solar",
                nullptr, 0, nullptr,
                nullptr, "W/m2", 0);

  canvas.pushSprite(0, 0);
}

void drawRainDetailPage() {
  canvas.fillScreen(COL_BG);
  drawTopBar();
  drawDetailHeader(tr("PRECIPITATION", "PRECIPITATIONS"));
  char buf[64];

  drawCard(20, 132, 400, 568, tr("RAINFALL SUMMARY", "RESUME PLUIE"));

  canvas.setTextDatum(TL_DATUM);
  if (hasSmoothFont(UI_FONT_BOLD_48)) {
    setUiFont(UI_FONT_BOLD_48);
    canvas.setTextSize(1);
  } else {
    setUiFont(UI_FONT_BOLD_24);
    canvas.setTextSize(2);
  }
  canvas.setTextColor(COL_TEXT);
  snprintf(buf, sizeof(buf), "%.2f", displayRain(wx.rainSession));
  canvas.drawString(buf, 42, 195);
  canvas.setTextSize(1);

  setUiFont(UI_FONT_BOLD_18);
  canvas.setTextColor(COL_YELLOW);
  canvas.drawString(useMetric ? "mm (session)" : "in (session)", 42, 295);

  canvas.drawFastHLine(42, 355, 356, COL_BORDER);

  setUiFont(UI_FONT_BOLD_12);
  canvas.setTextColor(COL_TEXT);
  snprintf(buf, sizeof(buf), useMetric ? "Last 1 Min:  %.2f mm" : "Last 1 Min:  %.3f in",
           displayRain(wx.rain1Min));
  canvas.drawString(buf, 42, 390);

  const char* pTypes[] = { "None", "Rain", "Hail", "Rain + Hail" };
  int pt = constrain(wx.precipType, 0, 3);
  snprintf(buf, sizeof(buf), "Type:        %s", pTypes[pt]);
  canvas.setTextColor(COL_MUTED);
  canvas.drawString(buf, 42, 435);

  snprintf(buf, sizeof(buf), useMetric ? "24h Total:   %.2f mm" : "24h Total:   %.2f in",
           displayRain(hist.rain24h()));
  canvas.setTextColor(COL_TEXT);
  canvas.drawString(buf, 42, 480);

  canvas.fillRoundRect(42, 600, 356, 66, 12, COL_TILE);
  canvas.drawRoundRect(42, 600, 356, 66, 12, COL_YELLOW);
  setUiFont(UI_FONT_BOLD_12);
  canvas.setTextDatum(MC_DATUM);
  canvas.setTextColor(COL_YELLOW);
  canvas.drawString(tr("RESET SESSION TOTAL", "REINIT. TOTAL SESSION"), 220, 633);

  drawBarChart(440, 132, 820, 568, tr("1-MINUTE RAINFALL (24H)", "PLUIE PAR MINUTE (24H)"),
               hist.rain1Min, COL_YELLOW, displayRain,
               useMetric ? "mm / min" : "in / min", useMetric ? 2 : 3);

  canvas.pushSprite(0, 0);
}

void drawSevenDayPage() {
  canvas.fillScreen(COL_BG);
  drawTopBar();
  drawDetailHeader(tr("7-DAY & 12-HOUR FORECAST", "PREVISIONS 7 JOURS & 12 HEURES"));
  char buf[64];

  if (wx.hasForecast && wx.forecastCount > 0) {
    // --- Upper Band: 7-Day Forecast Cards (y: 124..446) ---
    int count  = min(wx.forecastCount, 7);
    int colW   = 166;
    int gap    = 12;
    int startX = 23;

    for (int i = 0; i < count; i++) {
      int x  = startX + i * (colW + gap);
      int cx = x + colW / 2;

      canvas.fillRoundRect(x, 124, colW, 322, 14, COL_CARD);
      canvas.drawRoundRect(x, 124, colW, 322, 14, i == 0 ? COL_YELLOW : COL_BORDER);

      setUiFont(UI_FONT_BOLD_12);
      canvas.setTextDatum(MC_DATUM);
      canvas.setTextColor(i == 0 ? COL_YELLOW : COL_TEXT);
      canvas.drawString(wx.forecast[i].dayName, cx, 152);

      drawWeatherIcon(cx, 214, wx.forecast[i].icon);

      int hi = (int)roundf(displayTemp(wx.forecast[i].highC));
      int lo = (int)roundf(displayTemp(wx.forecast[i].lowC));

      setUiFont(UI_FONT_BOLD_18);
      snprintf(buf, sizeof(buf), "%d", hi);
      int hw = canvas.textWidth(buf);
      canvas.setTextDatum(TL_DATUM);
      canvas.setTextColor(COL_TEXT);
      canvas.drawString(buf, cx - (hw + 12) / 2, 268);
      drawDegree(cx - (hw + 12) / 2 + hw + 6, 274, 4, COL_TEXT);

      setUiFont(UI_FONT_BOLD_12);
      snprintf(buf, sizeof(buf), "%d", lo);
      int lw = canvas.textWidth(buf);
      canvas.setTextColor(COL_MUTED);
      canvas.drawString(buf, cx - (lw + 10) / 2, 312);
      drawDegree(cx - (lw + 10) / 2 + lw + 5, 316, 3, COL_MUTED);

      canvas.drawFastHLine(x + 18, 352, colW - 36, COL_BORDER);

      setUiFont(UI_FONT_BOLD_9);
      canvas.setTextDatum(MC_DATUM);
      canvas.setTextColor(wx.forecast[i].precipPct >= 50 ? COL_YELLOW : COL_GREEN);
      snprintf(buf, sizeof(buf), tr("Rain %d%%", "Pluie %d%%"), wx.forecast[i].precipPct);
      canvas.drawString(buf, cx, 380);

      String cond = String(wx.forecast[i].conditions);
      if (cond.length() > 14) cond = cond.substring(0, 13) + ".";
      setUiFont(UI_FONT_9);
      canvas.setTextColor(COL_MUTED);
      canvas.drawString(cond.c_str(), cx, 418);
    }

    // --- Lower Band: 12-Hour Forecast Strip (x: 23, y: 460, w: 1234, h: 242) ---
    drawCard(23, 460, 1234, 242, tr("NEXT 12 HOURS", "12 PROCHAINES HEURES"));
    if (wx.hourlyCount > 0) {
      int hCount  = min(wx.hourlyCount, 12);
      int hColW   = 96;
      int hGap    = 5;
      int hStartX = 36;

      for (int i = 0; i < hCount; i++) {
        int hx  = hStartX + i * (hColW + hGap);
        int hcx = hx + hColW / 2;

        canvas.fillRoundRect(hx, 506, hColW, 180, 10, COL_TILE);
        canvas.drawRoundRect(hx, 506, hColW, 180, 10, i == 0 ? COL_YELLOW : COL_BORDER);

        // Local hour label
        long localEp = wx.hourly[i].epoch + tzOffsetSec;
        int hr = (int)(((localEp % 86400L) + 86400L) % 86400L) / 3600;
        snprintf(buf, sizeof(buf), "%02d:00", hr);
        setUiFont(UI_FONT_BOLD_9);
        canvas.setTextDatum(MC_DATUM);
        canvas.setTextColor(i == 0 ? COL_YELLOW : COL_TEXT);
        canvas.drawString(buf, hcx, 526);

        drawMiniWeatherIcon(hcx, 574, wx.hourly[i].icon);

        int ht = (int)roundf(displayTemp(wx.hourly[i].tempC));
        snprintf(buf, sizeof(buf), "%d", ht);
        setUiFont(UI_FONT_BOLD_12);
        int tw = canvas.textWidth(buf);
        canvas.setTextDatum(TL_DATUM);
        canvas.setTextColor(COL_TEXT);
        canvas.drawString(buf, hcx - (tw + 8) / 2, 616);
        drawDegree(hcx - (tw + 8) / 2 + tw + 5, 620, 3, COL_TEXT);

        setUiFont(UI_FONT_9);
        canvas.setTextDatum(MC_DATUM);
        canvas.setTextColor(wx.hourly[i].precipPct >= 50 ? COL_YELLOW : COL_GREEN);
        snprintf(buf, sizeof(buf), "%d%%", wx.hourly[i].precipPct);
        canvas.drawString(buf, hcx, 666);
      }
    } else {
      setUiFont(UI_FONT_12);
      canvas.setTextDatum(MC_DATUM);
      canvas.setTextColor(COL_MUTED);
      canvas.drawString(tr("Hourly data unavailable", "Donnees horaires indisponibles"), 640, 585);
    }
  } else {
    setUiFont(UI_FONT_18);
    canvas.setTextDatum(MC_DATUM);
    canvas.setTextColor(COL_MUTED);
    canvas.drawString(wx.forecastStatus.c_str(), 640, 390);
  }

  canvas.pushSprite(0, 0);
}

void drawStatusDetailPage() {
  canvas.fillScreen(COL_BG);
  drawTopBar();
  drawDetailHeader(tr("TEMPEST STATION STATUS & POWER", "ETAT & ENERGIE STATION TEMPEST"));
  char buf[64];

  drawCard(20, 132, 400, 568, tr("OUTDOOR TEMPEST UNIT", "UNITE EXTERIEURE TEMPEST"));

  float batPct = constrain((wx.batteryV - 2.1f) / 0.7f, 0.0f, 1.0f);
  uint32_t batCol = (wx.batteryV >= 2.45f) ? COL_GREEN : (wx.batteryV >= 2.35f ? COL_YELLOW : COL_RED);

  canvas.setTextDatum(TL_DATUM);
  if (hasSmoothFont(UI_FONT_BOLD_48)) {
    setUiFont(UI_FONT_BOLD_48);
    canvas.setTextSize(1);
  } else {
    setUiFont(UI_FONT_BOLD_24);
    canvas.setTextSize(2);
  }
  canvas.setTextColor(batCol);
  snprintf(buf, sizeof(buf), "%.2f", wx.batteryV);
  canvas.drawString(buf, 42, 190);
  canvas.setTextSize(1);

  setUiFont(UI_FONT_BOLD_18);
  canvas.setTextColor(COL_MUTED);
  canvas.drawString("Volts (Tempest)", 42, 290);

  canvas.fillRoundRect(42, 340, 356, 22, 10, COL_BG);
  canvas.fillRoundRect(42, 340, (int)(356 * batPct), 22, 10, batCol);

  canvas.drawFastHLine(42, 390, 356, COL_BORDER);

  setUiFont(UI_FONT_12);
  canvas.setTextColor(COL_TEXT);
  snprintf(buf, sizeof(buf), "Device: %s", wx.serialNumber.c_str());
  canvas.drawString(buf, 42, 412);

  snprintf(buf, sizeof(buf), "Hub:    %s", wx.hubSerial.c_str());
  canvas.drawString(buf, 42, 448);

  if (wx.hasElevation) {
    snprintf(buf, sizeof(buf), "Elev:   %.0f m", wx.elevationM);
  } else {
    snprintf(buf, sizeof(buf), "Elev:   --");
  }
  canvas.drawString(buf, 42, 484);

  if (wx.hasCoords) {
    snprintf(buf, sizeof(buf), "Pos:    %.3f, %.3f", wx.latitude, wx.longitude);
  } else {
    snprintf(buf, sizeof(buf), "Pos:    --");
  }
  canvas.drawString(buf, 42, 520);

  snprintf(buf, sizeof(buf), "Strikes: %d (session)", wx.lightningCount);
  canvas.drawString(buf, 42, 556);

  unsigned long obsAge = wx.hasObs ? (millis() - wx.lastObsMs) / 1000 : 0;
  unsigned long rapAge = wx.hasRapid ? (millis() - wx.lastRapidMs) / 1000 : 0;
  setUiFont(UI_FONT_9);
  canvas.setTextColor(COL_MUTED);
  snprintf(buf, sizeof(buf), "obs_st: %lus ago   |   wind: %lus ago", obsAge, rapAge);
  canvas.drawString(buf, 42, 608);

  snprintf(buf, sizeof(buf), "Weather history: %d / %d samples", hist.count, HIST_LEN);
  canvas.drawString(buf, 42, 642);

  drawLineChart(440, 132, 820, 568, tr("TEMPEST BATTERY (24H)", "BATTERIE TEMPEST (24H)"),
                hist.batteryV, COL_GREEN, "Volts",
                nullptr, 0, nullptr,
                nullptr, "Volts", 2);

  canvas.pushSprite(0, 0);
}

void drawMapBadge(int pinX, int pinY, int mx, int my,
                  const char* title, bool hasTemp, float tempC,
                  bool hasWind, float windMs, uint32_t accentCol, bool isHome) {
  char line2[40];
  char tempStr[16] = "--";
  char windStr[16] = "--";
  if (hasTemp) snprintf(tempStr, sizeof(tempStr), "%.1f", displayTemp(tempC));
  if (hasWind) snprintf(windStr, sizeof(windStr), "%.0f %s", displayWind(windMs), useMetric ? "km/h" : "mph");

  setUiFont(UI_FONT_BOLD_9);
  int w1 = canvas.textWidth(title);
  setUiFont(UI_FONT_9);
  snprintf(line2, sizeof(line2), "%s %s  %s", tempStr, useMetric ? "C" : "F", windStr);
  int w2 = canvas.textWidth(line2) + 12;

  int bw = max(w1, w2) + 18;
  int bh = 44;

  int bx = constrain(pinX - bw / 2, mx + 4, mx + MAP_W - bw - 4);
  int by = pinY - bh - (isHome ? 16 : 11);
  if (by < my + 4) by = pinY + (isHome ? 16 : 11);

  canvas.fillRoundRect(bx, by, bw, bh, 7, isHome ? COL_BG : COL_CARD);
  canvas.drawRoundRect(bx, by, bw, bh, 7, accentCol);

  setUiFont(UI_FONT_BOLD_9);
  canvas.setTextDatum(TL_DATUM);
  canvas.setTextColor(accentCol);
  canvas.drawString(title, bx + 8, by + 5);

  setUiFont(UI_FONT_9);
  canvas.setTextColor(COL_TEXT);
  int tx = bx + 8;
  int ty = by + 24;
  canvas.drawString(tempStr, tx, ty);
  int tw = canvas.textWidth(tempStr);
  if (hasTemp) {
    drawDegree(tx + tw + 4, ty + 3, 2, COL_TEXT);
    canvas.drawString(useMetric ? "C" : "F", tx + tw + 8, ty);
    tw += 22;
  }
  if (hasWind) {
    canvas.setTextColor(COL_MUTED);
    canvas.drawString(windStr, tx + tw + 8, ty);
  }
}

void drawMapViewport(int mx, int my) {
  canvas.fillRect(mx, my, MAP_W, MAP_H, COL_CARD);
  if (mapReady) {
    if (radarEnabled && radarReady && radarFrameValid[radarAnimIdx]) {
      radarFrames[radarAnimIdx].pushSprite(&canvas, mx, my);
    } else {
      baseMapCanvas.pushSprite(&canvas, mx, my);
    }

    if (metarEnabled && mapLoadedZoom > 0) {
      for (int i = 0; i < metarCount; i++) {
        if (metars[i].relX < 4 || metars[i].relX > MAP_W - 4 ||
            metars[i].relY < 4 || metars[i].relY > MAP_H - 4) {
          continue;
        }
        int px = mx + metars[i].relX;
        int py = my + metars[i].relY;

        canvas.fillCircle(px, py, 10, COL_BG);
        canvas.fillCircle(px, py, 7,  COL_GREEN);
        canvas.fillCircle(px, py, 2,  COL_TEXT);

        char mTitle[32];
        if (strlen(metars[i].name) > 0) {
          snprintf(mTitle, sizeof(mTitle), "%s %s", metars[i].icao, metars[i].name);
        } else {
          snprintf(mTitle, sizeof(mTitle), "%s", metars[i].icao);
        }
        drawMapBadge(px, py, mx, my, mTitle,
                     metars[i].hasTemp, metars[i].tempC,
                     metars[i].hasWind, metars[i].windMs, COL_GREEN, false);
      }
    }

    int cx = mx + MAP_W / 2;
    int cy = my + MAP_H / 2;
    canvas.fillCircle(cx, cy, 13, COL_BG);
    canvas.fillCircle(cx, cy, 10, COL_YELLOW);
    canvas.fillCircle(cx, cy, 4,  COL_RED);

    String homeName = (wx.townName.length() > 0)     ? wx.townName :
                      (wx.locationName.length() > 0) ? wx.locationName : "MY TEMPEST";
    if (homeName.length() > 18) homeName = homeName.substring(0, 17) + ".";
    float liveWind = wx.hasRapid ? wx.rapidWindSpeed : wx.windAvg;
    drawMapBadge(cx, cy, mx, my, homeName.c_str(),
                 wx.hasObs, wx.tempC,
                 (wx.hasRapid || wx.hasObs), liveWind, COL_YELLOW, true);

    // Radar timeline & timestamp overlay pill (bottom-left of map)
    if (radarEnabled && radarReady && radarFrameCount > 0) {
      int pillW = 190;
      int pillH = 30;
      int pillX = mx + 12;
      int pillY = my + MAP_H - pillH - 10;
      canvas.fillRoundRect(pillX, pillY, pillW, pillH, 8, COL_BG);
      canvas.drawRoundRect(pillX, pillY, pillW, pillH, 8, COL_BORDER);

      char tBuf[20] = "RADAR";
      if (radarFrameTime[radarAnimIdx] > 0) {
        long localEp = radarFrameTime[radarAnimIdx] + tzOffsetSec;
        int hh = (int)(((localEp % 86400L) + 86400L) % 86400L) / 3600;
        int mm = (int)((((localEp % 3600L) + 3600L) % 3600L) / 60);
        snprintf(tBuf, sizeof(tBuf), "%02d:%02d", hh, mm);
      }
      setUiFont(UI_FONT_BOLD_9);
      canvas.setTextDatum(ML_DATUM);
      canvas.setTextColor(COL_TEXT);
      canvas.drawString(tBuf, pillX + 12, pillY + 15);

      for (int f = 0; f < radarFrameCount; f++) {
        int dx = pillX + 92 + f * 18;
        int dy = pillY + 15;
        uint32_t dCol = (f == radarAnimIdx) ? COL_YELLOW :
                        (radarFrameValid[f] ? (uint32_t)0x38BDF8UL : COL_BORDER);
        canvas.fillCircle(dx, dy, (f == radarAnimIdx) ? 5 : 3, dCol);
      }
    }
  } else {
    setUiFont(UI_FONT_12);
    canvas.setTextDatum(MC_DATUM);
    canvas.setTextColor(COL_MUTED);
    canvas.drawString(mapStatus.c_str(), mx + MAP_W / 2, my + MAP_H / 2);
  }
  canvas.drawRect(mx, my, MAP_W, MAP_H, COL_BORDER);
}

void drawMapPage() {
  canvas.fillScreen(COL_BG);
  drawTopBar();
  drawDetailHeader(tr("STATION & NEARBY METAR MAP", "CARTE RADAR & METAR"));

  const int mx = 24;
  const int my = 136;

  drawMapViewport(mx, my);

  setUiFont(UI_FONT_9);
  canvas.setTextDatum(TL_DATUM);
  canvas.setTextColor(COL_MUTED);
  canvas.drawString("Map: Esri / OSM  |  Radar: RainViewer  |  METAR: AviationWeather.gov", mx, my + MAP_H + 16);

  canvas.fillRoundRect(1068, my, 188, MAP_H, 14, COL_CARD);
  canvas.drawRoundRect(1068, my, 188, MAP_H, 14, COL_BORDER);

  // Zoom In (+) & Out (-) side-by-side (y: 146..190)
  drawKey(1084, 146, 72, 44, "+", COL_TILE, (mapZoom < 16) ? COL_YELLOW : COL_BORDER,
          (mapZoom < 16) ? COL_YELLOW : COL_MUTED);
  drawKey(1168, 146, 72, 44, "-", COL_TILE, (mapZoom > 6) ? COL_YELLOW : COL_BORDER,
          (mapZoom > 6) ? COL_YELLOW : COL_MUTED);

  char buf[32];
  snprintf(buf, sizeof(buf), "Zoom %d", mapZoom);
  setUiFont(UI_FONT_BOLD_12);
  canvas.setTextDatum(MC_DATUM);
  canvas.setTextColor(COL_TEXT);
  canvas.drawString(buf, 1162, 208);

  // Instant RADAR ON / OFF toggle button (y: 224..266)
  drawKey(1084, 224, 156, 42, radarEnabled ? tr("RADAR: ON", "RADAR: OUI") : tr("RADAR: OFF", "RADAR: NON"),
          COL_TILE, radarEnabled ? COL_YELLOW : COL_BORDER,
          radarEnabled ? COL_YELLOW : COL_MUTED);

  // Radar Loop PLAY / PAUSE toggle button (y: 274..316)
  drawKey(1084, 274, 156, 42, radarPlaying ? tr("PAUSE", "PAUSE") : tr("PLAY", "LIRE"),
          COL_TILE, (radarEnabled && radarPlaying) ? COL_GREEN : COL_BORDER,
          radarEnabled ? (radarPlaying ? COL_GREEN : COL_TEXT) : COL_MUTED);

  // Instant METAR ON / OFF toggle button (y: 324..366)
  drawKey(1084, 324, 156, 42, metarEnabled ? tr("METAR: ON", "METAR: OUI") : tr("METAR: OFF", "METAR: NON"),
          COL_TILE, metarEnabled ? COL_GREEN : COL_BORDER,
          metarEnabled ? COL_GREEN : COL_MUTED);

  canvas.drawFastHLine(1084, 378, 156, COL_BORDER);

  // Legend
  setUiFont(UI_FONT_9);
  canvas.setTextDatum(TL_DATUM);
  canvas.fillCircle(1092, 398, 5, COL_YELLOW);
  canvas.setTextColor(COL_TEXT);
  canvas.drawString(tr("My Tempest", "Ma Tempest"), 1106, 391);

  canvas.fillCircle(1092, 420, 5, COL_GREEN);
  canvas.setTextColor(metarEnabled ? COL_TEXT : COL_MUTED);
  if (!metarEnabled) {
    canvas.drawString("METAR: Off", 1106, 413);
  } else if (metarStatus.length() > 0) {
    canvas.drawString(metarStatus.c_str(), 1106, 413);
  } else {
    snprintf(buf, sizeof(buf), "METAR (%d)", metarCount);
    canvas.drawString(buf, 1106, 413);
  }

  canvas.fillCircle(1092, 442, 5, (uint32_t)0x38BDF8UL);
  canvas.setTextColor(radarEnabled ? COL_TEXT : COL_MUTED);
  if (!radarEnabled) {
    canvas.drawString("Radar: Off", 1106, 435);
  } else if (radarStatus.length() > 0) {
    canvas.drawString(radarStatus.c_str(), 1106, 435);
  } else {
    canvas.drawString("Radar: --", 1106, 435);
  }

  canvas.drawFastHLine(1084, 464, 156, COL_BORDER);

  canvas.setTextColor(COL_MUTED);
  snprintf(buf, sizeof(buf), "Lat: %.4f", wx.latitude);
  canvas.drawString(buf, 1084, 476);
  snprintf(buf, sizeof(buf), "Lon: %.4f", wx.longitude);
  canvas.drawString(buf, 1084, 498);

  if (wx.hasElevation) {
    snprintf(buf, sizeof(buf), "Elev: %.0f m", wx.elevationM);
    canvas.drawString(buf, 1084, 520);
  }

  if (mapFetching) {
    canvas.setTextColor(COL_YELLOW);
    canvas.setTextDatum(MC_DATUM);
    canvas.drawString(tr("Loading...", "Chargement..."), 1162, 608);
  } else {
    drawKey(1084, 582, 156, 52, tr("REFRESH", "ACTUALISER"), COL_TILE, COL_BORDER, COL_TEXT);
  }

  canvas.pushSprite(0, 0);
}

// ---------------- Detail Page 8: Large Clock & Date ----------------

void drawClockDigits(const struct tm& tNow) {
  canvas.fillRect(90, 210, 1100, 200, COL_CARD);

  char hmBuf[12];
  char secBuf[8];
  snprintf(hmBuf,  sizeof(hmBuf),  "%02d:%02d", tNow.tm_hour, tNow.tm_min);
  snprintf(secBuf, sizeof(secBuf), ":%02d",     tNow.tm_sec);

  if (hasSmoothFont(UI_FONT_BOLD_48)) {
    setUiFont(UI_FONT_BOLD_48);
    canvas.setTextSize(2);
  } else {
    setUiFont(UI_FONT_BOLD_24);
    canvas.setTextSize(4);
  }
  int wHM  = canvas.textWidth(hmBuf);
  int wSec = canvas.textWidth(secBuf);
  int startX = 640 - (wHM + wSec) / 2;
  int clockY = 230;

  canvas.setTextDatum(TL_DATUM);
  canvas.setTextColor(COL_TEXT);
  canvas.drawString(hmBuf, startX, clockY);
  canvas.setTextColor(COL_YELLOW);
  canvas.drawString(secBuf, startX + wHM, clockY);
  canvas.setTextSize(1);
}

void drawClockPage() {
  canvas.fillScreen(COL_BG);
  drawTopBar();
  drawDetailHeader(tr("CLOCK & DATE", "HORLOGE & DATE"));

  // Centered main clock card (x: 60, y: 136, w: 1160, h: 540)
  canvas.fillRoundRect(60, 136, 1160, 540, 20, COL_CARD);
  canvas.drawRoundRect(60, 136, 1160, 540, 20, COL_BORDER);

  struct tm tNow;
  if (getLocalTimeNow(tNow)) {
    static const char* dowFullEn[] = {
      "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"
    };
    static const char* dowFullFr[] = {
      "Dimanche", "Lundi", "Mardi", "Mercredi", "Jeudi", "Vendredi", "Samedi"
    };
    static const char* monFullEn[] = {
      "January", "February", "March", "April", "May", "June",
      "July", "August", "September", "October", "November", "December"
    };
    static const char* monFullFr[] = {
      "Janvier", "Fevrier", "Mars", "Avril", "Mai", "Juin",
      "Juillet", "Aout", "Septembre", "Octobre", "Novembre", "Decembre"
    };

    drawClockDigits(tNow);

    // Full date underneath, smaller
    char fullDate[64];
    if (useFrench) {
      snprintf(fullDate, sizeof(fullDate), "%s %d %s %d",
               dowFullFr[constrain(tNow.tm_wday, 0, 6)],
               tNow.tm_mday,
               monFullFr[constrain(tNow.tm_mon, 0, 11)],
               tNow.tm_year + 1900);
    } else {
      snprintf(fullDate, sizeof(fullDate), "%s, %s %d, %d",
               dowFullEn[constrain(tNow.tm_wday, 0, 6)],
               monFullEn[constrain(tNow.tm_mon, 0, 11)],
               tNow.tm_mday,
               tNow.tm_year + 1900);
    }

    setUiFont(UI_FONT_BOLD_24);
    canvas.setTextDatum(MC_DATUM);
    canvas.setTextColor(COL_MUTED);
    canvas.drawString(fullDate, 640, 470);

    // Subtle live weather summary strip along bottom of card
    if (wx.hasObs) {
      canvas.drawFastHLine(160, 540, 960, COL_BORDER);

      float liveSpd = wx.hasRapid ? wx.rapidWindSpeed : wx.windAvg;
      int   liveDir = wx.hasRapid ? wx.rapidWindDir   : wx.windDir;

      char wxLeft[32];
      char wxRight[64];
      snprintf(wxLeft, sizeof(wxLeft), "%.1f", displayTemp(wx.tempC));
      snprintf(wxRight, sizeof(wxRight), "%s   |   Humidity %.0f%%   |   Wind %.1f %s %s",
               useMetric ? "C" : "F",
               wx.humidity,
               displayWind(liveSpd),
               useMetric ? "km/h" : "mph",
               degreesToCardinal(liveDir));

      setUiFont(UI_FONT_BOLD_12);
      int wl = canvas.textWidth(wxLeft);
      int wr = canvas.textWidth(wxRight);
      int totalW = wl + 14 + wr;
      int sx = 640 - totalW / 2;
      int sy = 595;

      canvas.setTextDatum(TL_DATUM);
      canvas.setTextColor(COL_TEXT);
      canvas.drawString(wxLeft, sx, sy);
      drawDegree(sx + wl + 6, sy + 4, 3, COL_YELLOW);
      canvas.setTextColor(COL_MUTED);
      canvas.drawString(wxRight, sx + wl + 14, sy);
    }
  } else {
    setUiFont(UI_FONT_BOLD_18);
    canvas.setTextDatum(MC_DATUM);
    canvas.setTextColor(COL_MUTED);
    canvas.drawString(tr("Syncing time via NTP...", "Synchronisation NTP..."), 640, 400);
  }

  canvas.pushSprite(0, 0);
}

void drawBatteryDetailPage() {
  canvas.fillScreen(COL_BG);
  drawTopBar();
  drawDetailHeader(tr("TAB5 SYSTEM, POWER & NETWORK", "SYSTEME TAB5, BATTERIE & RESEAU"));
  char buf[72];

  int   pct      = constrain(M5.Power.getBatteryLevel(), 0, 100);
  bool  charging = M5.Power.isCharging();
  float voltV    = M5.Power.getBatteryVoltage() / 1000.0f;
  int   currMa   = M5.Power.getBatteryCurrent();

  uint32_t batCol = charging ? COL_YELLOW : (pct > 30 ? COL_GREEN : (pct > 15 ? COL_YELLOW : COL_RED));

  // --- Left Card: M5Tab5 Power, Hardware, Network & microSD (x:20, y:132, w:400, h:568) ---
  drawCard(20, 132, 400, 568, tr("TAB5 HARDWARE & POWER", "MATERIEL & ENERGIE TAB5"));

  // Compact Battery Header
  snprintf(buf, sizeof(buf), "%d%%", pct);
  canvas.setTextDatum(TL_DATUM);
  setUiFont(UI_FONT_BOLD_24);
  canvas.setTextColor(batCol);
  canvas.drawString(buf, 42, 182);

  // Charging / On Battery badge next to %
  canvas.fillRoundRect(176, 188, 162, 32, 8, COL_TILE);
  canvas.drawRoundRect(176, 188, 162, 32, 8, charging ? COL_YELLOW : COL_BORDER);
  setUiFont(UI_FONT_BOLD_9);
  canvas.setTextDatum(MC_DATUM);
  canvas.setTextColor(charging ? COL_YELLOW : COL_TEXT);
  if (charging) {
    drawLightningBolt(194, 204, 18, COL_YELLOW);
    canvas.drawString(tr("CHARGING", "EN CHARGE"), 267, 204);
  } else {
    canvas.drawString(tr("ON BATTERY", "SUR BATTERIE"), 257, 204);
  }

  // Battery level bar
  canvas.fillRoundRect(42, 236, 356, 16, 8, COL_BG);
  int barW = constrain((int)(3.56f * pct), 0, 356);
  if (barW > 0) canvas.fillRoundRect(42, 236, barW, 16, 8, batCol);

  // Power metrics (Voltage, Current, Rate)
  canvas.setTextDatum(TL_DATUM);
  setUiFont(UI_FONT_9);
  canvas.setTextColor(COL_TEXT);
  snprintf(buf, sizeof(buf), "Volt: %.2f V   |   Curr: %d mA", voltV, currMa);
  canvas.drawString(buf, 42, 266);

  if (batHist.count >= 10) {
    int windowMins = min(batHist.count - 1, 60);
    float oldPct = batHist.pct[batHist.idx(batHist.count - 1 - windowMins)];
    float newPct = batHist.pct[batHist.idx(batHist.count - 1)];
    float ratePerHr = (newPct - oldPct) * (60.0f / (float)windowMins);

    if (!charging && ratePerHr < -0.5f && (pct / (-ratePerHr)) < 99.0f) {
      snprintf(buf, sizeof(buf), "Rate: %+.1f %%/hr  (Est %.1fh left)", ratePerHr, pct / (-ratePerHr));
    } else if (charging && ratePerHr > 0.5f && pct < 100 && ((100 - pct) / ratePerHr) < 48.0f) {
      snprintf(buf, sizeof(buf), "Rate: %+.1f %%/hr  (%.1fh to full)", ratePerHr, (100 - pct) / ratePerHr);
    } else {
      snprintf(buf, sizeof(buf), "Rate: %+.1f %%/hr", ratePerHr);
    }
    canvas.setTextColor(ratePerHr >= 0.0f ? COL_GREEN : COL_MUTED);
    canvas.drawString(buf, 42, 294);
  } else {
    canvas.setTextColor(COL_MUTED);
    canvas.drawString("Rate: Calculating...", 42, 294);
  }

  canvas.drawFastHLine(42, 326, 356, COL_BORDER);

  // Tab5 Hardware & Network Info
  setUiFont(UI_FONT_9);
  canvas.setTextColor(COL_TEXT);
  snprintf(buf, sizeof(buf), "CPU: %s @ %u MHz", ESP.getChipModel(), (unsigned)ESP.getCpuFreqMHz());
  canvas.drawString(buf, 42, 340);

  float psramTotalMB = ESP.getPsramSize() / 1048576.0f;
  float psramUsedMB  = (ESP.getPsramSize() - ESP.getFreePsram()) / 1048576.0f;
  unsigned freeHeapKB = (unsigned)(ESP.getFreeHeap() / 1024);
  snprintf(buf, sizeof(buf), "PSRAM: %.1f/%.0f MB  |  Heap: %u KB", psramUsedMB, psramTotalMB, freeHeapKB);
  canvas.drawString(buf, 42, 368);

  unsigned long upSec = millis() / 1000UL;
  unsigned long upHr  = upSec / 3600UL;
  unsigned long upMin = (upSec % 3600UL) / 60UL;
  snprintf(buf, sizeof(buf), "Up: %luh %lum  |  Bright: %d%%%s",
           upHr, upMin,
           (int)roundf((brightness / 255.0f) * 100.0f),
           isNightDimmed ? " (Dim)" : "");
  canvas.drawString(buf, 42, 396);

  if (WiFi.status() == WL_CONNECTED) {
    String ss = wifiSsid;
    if (ss.length() > 16) ss = ss.substring(0, 15) + ".";
    snprintf(buf, sizeof(buf), "Wi-Fi: %s (%d dBm)", ss.c_str(), WiFi.RSSI());
    canvas.setTextColor(COL_GREEN);
  } else {
    snprintf(buf, sizeof(buf), "Wi-Fi: Offline");
    canvas.setTextColor(COL_RED);
  }
  canvas.drawString(buf, 42, 428);

  canvas.setTextColor(COL_MUTED);
  snprintf(buf, sizeof(buf), "IP: %s", WiFi.localIP().toString().c_str());
  canvas.drawString(buf, 42, 456);

  canvas.drawFastHLine(42, 488, 356, COL_BORDER);

  // microSD Card Storage Section
  setUiFont(UI_FONT_BOLD_9);
  if (sdReady && sdTotalBytes > 0) {
    char usedStr[20], totStr[20], wxSz[20], batSz[20];
    formatBytes(sdUsedBytes,     usedStr, sizeof(usedStr));
    formatBytes(sdTotalBytes,    totStr,  sizeof(totStr));
    formatBytes(sdHistFileBytes, wxSz,    sizeof(wxSz));
    formatBytes(sdBatFileBytes,  batSz,   sizeof(batSz));

    float usedPct = constrain((float)((double)sdUsedBytes * 100.0 / (double)sdTotalBytes), 0.0f, 100.0f);
    uint32_t sdCol = (usedPct < 70.0f) ? COL_GREEN : (usedPct < 90.0f ? COL_YELLOW : COL_RED);

    canvas.setTextColor(COL_TEXT);
    snprintf(buf, sizeof(buf), "microSD: %s / %s (%.1f%%)", usedStr, totStr, usedPct);
    canvas.drawString(buf, 42, 504);

    canvas.fillRoundRect(42, 532, 356, 16, 8, COL_BG);
    int sdBarW = max((usedPct > 0.0f) ? 6 : 0, (int)(3.56f * usedPct));
    if (sdBarW > 0) canvas.fillRoundRect(42, 532, min(sdBarW, 356), 16, 8, sdCol);

    setUiFont(UI_FONT_9);
    canvas.setTextColor(COL_MUTED);
    snprintf(buf, sizeof(buf), "Logs: wx %s   |   tab5 %s", wxSz, batSz);
    canvas.drawString(buf, 42, 562);
  } else {
    canvas.setTextColor(COL_MUTED);
    canvas.drawString("microSD: Not Detected", 42, 504);
    setUiFont(UI_FONT_9);
    canvas.drawString("Insert FAT32 microSD for 24h logs", 42, 534);
  }

  setUiFont(UI_FONT_9);
  canvas.setTextColor(COL_MUTED);
  snprintf(buf, sizeof(buf), "Samples: wx %d  |  tab5 %d / %d", hist.count, batHist.count, HIST_LEN);
  canvas.drawString(buf, 42, 600);

  snprintf(buf, sizeof(buf), "UDP: %lu/m (%lu)  |  TCP: %lu/m (%lu)",
           (unsigned long)udpPktsLastMin, (unsigned long)udpPktsTotal,
           (unsigned long)tcpPktsLastMin, (unsigned long)tcpPktsTotal);
  canvas.drawString(buf, 42, 630);

  if (smoothFontsLoaded > 0) {
    snprintf(buf, sizeof(buf), tr("Fonts: Smooth VLW (%d/%d)", "Polices: Lisses VLW (%d/%d)"),
             smoothFontsLoaded, (int)UI_FONT_COUNT);
    canvas.setTextColor(COL_GREEN);
  } else {
    snprintf(buf, sizeof(buf), "%s", tr("Fonts: Built-in (copy /fonts to SD)", "Polices: Integrees (/fonts sur SD)"));
    canvas.setTextColor(COL_MUTED);
  }
  canvas.drawString(buf, 42, 662);

  // --- Right Side: Battery Level, Battery Voltage, and Network Communication (24H) ---
  drawBatteryChart(440, 132, 402, 274, tr("BATTERY % (24H)", "BATTERIE % (24H)"),
                   batHist.pct, COL_GREEN, "Percent (%)",
                   0, true, 0.0f, 100.0f, true);

  drawBatteryChart(858, 132, 402, 274, tr("VOLTAGE (24H)", "TENSION (24H)"),
                   batHist.voltage, COL_YELLOW, "Volts (V)",
                   2, false, 0.0f, 10.0f, false);

  drawNetworkChart(440, 426, 820, 274);

  canvas.pushSprite(0, 0);
}

void drawAlertsPage() {
  canvas.fillScreen(COL_BG);
  drawTopBar();
  drawDetailHeader(tr("WEATHER ALERTS & LIGHTNING", "ALERTES METEO & FOUDRE"));
  char buf[64];

  // --- Left Card: Tempest Lightning Monitor (x: 20, y: 132, w: 400, h: 568) ---
  drawCard(20, 132, 400, 568, tr("TEMPEST LIGHTNING", "FOUDRE TEMPEST"));

  bool recentStrike = (wx.lastStrikeMs > 0) && (millis() - wx.lastStrikeMs < 1800000UL);
  uint32_t ltgCol = !alertLightningOn ? COL_MUTED : (recentStrike ? COL_PURPLE : COL_GREEN);

  canvas.fillRoundRect(42, 186, 220, 38, 10, COL_TILE);
  canvas.drawRoundRect(42, 186, 220, 38, 10, ltgCol);
  setUiFont(UI_FONT_BOLD_12);
  canvas.setTextDatum(MC_DATUM);
  canvas.setTextColor(ltgCol);
  canvas.drawString(!alertLightningOn ? tr("DISABLED", "DESACTIVE") : (recentStrike ? tr("STORM NEARBY", "ORAGE PROCHE") : tr("ALL CLEAR", "RAS")), 152, 205);

  canvas.setTextDatum(TL_DATUM);
  if (wx.lastStrikeMs > 0) {
    float distDisp = useMetric ? (float)wx.lastStrikeDistKm : (wx.lastStrikeDistKm * 0.621371f);
    snprintf(buf, sizeof(buf), "%.0f %s", distDisp, useMetric ? "km" : "mi");
    setUiFont(UI_FONT_BOLD_24);
    canvas.setTextColor(COL_TEXT);
    canvas.drawString(buf, 42, 250);

    unsigned long ageSec = (millis() - wx.lastStrikeMs) / 1000UL;
    if (ageSec < 60) snprintf(buf, sizeof(buf), "Last strike: %lus ago", ageSec);
    else             snprintf(buf, sizeof(buf), "Last strike: %lum ago", ageSec / 60UL);
    setUiFont(UI_FONT_12);
    canvas.setTextColor(COL_MUTED);
    canvas.drawString(buf, 42, 316);

    snprintf(buf, sizeof(buf), "Session strikes: %d", wx.lightningCount);
    canvas.setTextColor(COL_TEXT);
    canvas.drawString(buf, 42, 360);

    snprintf(buf, sizeof(buf), "Last energy: %d", wx.lastStrikeEnergy);
    canvas.setTextColor(COL_MUTED);
    canvas.drawString(buf, 42, 396);
  } else {
    setUiFont(UI_FONT_12);
    canvas.setTextColor(COL_MUTED);
    canvas.drawString(tr("No strikes detected", "Aucun eclair detecte"), 42, 265);
    canvas.drawString("Listening on UDP 50222", 42, 300);
  }

  canvas.drawFastHLine(42, 456, 356, COL_BORDER);

  setUiFont(UI_FONT_9);
  canvas.setTextColor(COL_MUTED);
  snprintf(buf, sizeof(buf), "Region: %s  |  Chime: %s",
           alertCountry == 0 ? "Canada (ECCC)" : "USA (NWS)",
           alertChimeOn ? "ON" : "OFF");
  canvas.drawString(buf, 42, 476);

  // Action buttons inside Left Card
  drawKey(42, 526, 356, 56, tr("REFRESH OFFICIAL ALERTS", "ACTUALISER ALERTES"), COL_TILE, COL_YELLOW, COL_YELLOW);
  drawKey(42, 602, 356, 56, tr("RESET LIGHTNING COUNT", "REINIT. COMPTEUR FOUDRE"), COL_TILE, COL_BORDER, COL_TEXT);

  // --- Right Card: Official Government Alerts (x: 440, y: 132, w: 820, h: 568) ---
  const char* cardTitle = (alertCountry == 0) ? tr("OFFICIAL ALERTS - CANADA (ECCC)", "ALERTES OFFICIELLES - CANADA (ECCC)")
                                              : tr("OFFICIAL ALERTS - USA (NWS)", "ALERTES OFFICIELLES - USA (NWS)");
  drawCard(440, 132, 820, 568, cardTitle);

  if (alertOfficialOn && activeAlertCount > 0) {
    int cardTop = 186;
    int slotH   = (activeAlertCount == 1) ? 490 : (activeAlertCount == 2 ? 238 : 156);
    int maxDescLines = (activeAlertCount == 1) ? 14 : (activeAlertCount == 2 ? 5 : 2);

    for (int i = 0; i < activeAlertCount; i++) {
      int y = cardTop + i * (slotH + 10);
      uint32_t sevCol = (activeAlerts[i].severity >= 3) ? COL_RED :
                        (activeAlerts[i].severity == 2 ? COL_ORANGE : COL_YELLOW);

      canvas.fillRoundRect(462, y, 776, slotH, 12, COL_TILE);
      canvas.drawRoundRect(462, y, 776, slotH, 12, sevCol);

      // Severity badge
      canvas.fillRoundRect(476, y + 12, 118, 28, 6, COL_BG);
      canvas.drawRoundRect(476, y + 12, 118, 28, 6, sevCol);
      setUiFont(UI_FONT_BOLD_9);
      canvas.setTextDatum(MC_DATUM);
      canvas.setTextColor(sevCol);
      const char* badgeTxt = (strlen(activeAlerts[i].type) > 0) ? activeAlerts[i].type : "ALERT";
      canvas.drawString(badgeTxt, 535, y + 26);

      // Alert Title
      setUiFont(UI_FONT_BOLD_12);
      canvas.setTextDatum(ML_DATUM);
      canvas.setTextColor(COL_TEXT);
      String tStr(activeAlerts[i].title);
      if (tStr.length() > 38) tStr = tStr.substring(0, 37) + ".";
      canvas.drawString(tStr.c_str(), 608, y + 26);

      int bodyY = y + 50;
      if (strlen(activeAlerts[i].area) > 0) {
        setUiFont(UI_FONT_9);
        canvas.setTextDatum(TL_DATUM);
        canvas.setTextColor(COL_MUTED);
        String aStr = String("Area: ") + activeAlerts[i].area;
        if (aStr.length() > 74) aStr = aStr.substring(0, 73) + ".";
        canvas.drawString(aStr.c_str(), 476, bodyY);
        bodyY += 22;
      }

      if (strlen(activeAlerts[i].desc) > 0) {
        drawWrappedText(476, bodyY, 748, 22, maxDescLines, activeAlerts[i].desc, COL_TEXT);
      }
    }
  } else {
    setUiFont(UI_FONT_BOLD_18);
    canvas.setTextDatum(MC_DATUM);
    canvas.setTextColor(alertOfficialOn ? COL_GREEN : COL_MUTED);
    canvas.drawString(alertStatusMsg.length() > 0 ? alertStatusMsg.c_str() : "No Active Official Weather Alerts",
                      850, 380);

    setUiFont(UI_FONT_12);
    canvas.setTextColor(COL_MUTED);
    if (lastAlertsFetchMs > 0) {
      unsigned long minsAgo = (millis() - lastAlertsFetchMs) / 60000UL;
      snprintf(buf, sizeof(buf), "Last checked: %lum ago  |  Auto-checks every 10 min", minsAgo);
      canvas.drawString(buf, 850, 430);
    }
  }

  canvas.pushSprite(0, 0);
}

void drawSolarPage() {
  updateAstroData();
  canvas.fillScreen(COL_BG);
  drawTopBar();
  drawDetailHeader(tr("SOLAR EPHEMERIS & DAYLIGHT", "EPHEMERIDES SOLAIRES & JOUR"));

  // Quick-switch button to Lunar page in header (x: 890..1026, y: 74..116 — clear of return text)
  drawKey(890, 74, 136, 42, tr("LUNAR >", "LUNE >"), COL_TILE, (uint32_t)0x38BDF8UL, (uint32_t)0x38BDF8UL);

  char buf[72];

  if (!solarInfo.valid) {
    setUiFont(UI_FONT_BOLD_18);
    canvas.setTextDatum(MC_DATUM);
    canvas.setTextColor(COL_MUTED);
    canvas.drawString("Waiting for NTP time & station coordinates...", 640, 390);
    canvas.pushSprite(0, 0);
    return;
  }

  // --- Left Card: Live Sun Position & Daylight Analytics (x:20, y:132, w:410, h:568) ---
  drawCard(20, 132, 410, 568, tr("LIVE SUN POSITION", "POSITION DU SOLEIL"));

  // Determine current sky phase
  const char* skyPhase = tr("NIGHT", "NUIT");
  uint32_t phaseCol = COL_MUTED;
  if (solarInfo.altDeg >= 6.0f)        { skyPhase = tr("DAYLIGHT", "JOUR");                 phaseCol = COL_YELLOW; }
  else if (solarInfo.altDeg >= -0.83f) { skyPhase = tr("GOLDEN HOUR", "HEURE DOREE");       phaseCol = COL_ORANGE; }
  else if (solarInfo.altDeg >= -6.0f)  { skyPhase = tr("CIVIL TWILIGHT", "CREPUSCULE CIVIL"); phaseCol = (uint32_t)0x38BDF8UL; }
  else if (solarInfo.altDeg >= -12.0f) { skyPhase = tr("NAUTICAL TWILIGHT", "CREP. NAUTIQUE"); phaseCol = (uint32_t)0x60A5FAUL; }
  else if (solarInfo.altDeg >= -18.0f) { skyPhase = tr("ASTRO TWILIGHT", "CREP. ASTRO");    phaseCol = COL_PURPLE; }

  canvas.fillRoundRect(42, 180, 210, 32, 8, COL_TILE);
  canvas.drawRoundRect(42, 180, 210, 32, 8, phaseCol);
  setUiFont(UI_FONT_BOLD_9);
  canvas.setTextDatum(MC_DATUM);
  canvas.setTextColor(phaseCol);
  canvas.drawString(skyPhase, 147, 196);

  // Elevation & Azimuth big readout
  canvas.setTextDatum(TL_DATUM);
  setUiFont(UI_FONT_BOLD_24);
  canvas.setTextColor(COL_TEXT);
  snprintf(buf, sizeof(buf), "%+.1f", solarInfo.altDeg);
  canvas.drawString(buf, 42, 224);
  int ew = canvas.textWidth(buf);
  drawDegree(42 + ew + 8, 232, 4, COL_YELLOW);

  setUiFont(UI_FONT_BOLD_12);
  canvas.setTextColor(COL_YELLOW);
  snprintf(buf, sizeof(buf), "Az %.0f %s", solarInfo.azDeg, degreesToCardinal((int)roundf(solarInfo.azDeg)));
  canvas.drawString(buf, 220, 238);

  setUiFont(UI_FONT_9);
  canvas.setTextColor(COL_MUTED);
  snprintf(buf, sizeof(buf), "Zenith: %.1f deg   |   Peak: %.1f deg",
           90.0f - solarInfo.altDeg, solarInfo.noonAltDeg);
  canvas.drawString(buf, 42, 280);

  // Daylight Progress Bar
  struct tm tNow;
  int nowSec = getLocalTimeNow(tNow) ? (tNow.tm_hour * 3600 + tNow.tm_min * 60 + tNow.tm_sec) : 0;
  float dayProg = 0.0f;
  char nextEvtStr[48] = "";
  if (solarInfo.sunriseSec >= 0 && solarInfo.sunsetSec > solarInfo.sunriseSec) {
    if (nowSec >= solarInfo.sunriseSec && nowSec <= solarInfo.sunsetSec) {
      dayProg = (float)(nowSec - solarInfo.sunriseSec) / (float)(solarInfo.sunsetSec - solarInfo.sunriseSec);
      char rem[20];
      formatDurationHM(solarInfo.sunsetSec - nowSec, rem, sizeof(rem));
      snprintf(nextEvtStr, sizeof(nextEvtStr), "Sunset in %s (%.0f%% day)", rem, dayProg * 100.0f);
    } else if (nowSec < solarInfo.sunriseSec) {
      char rem[20];
      formatDurationHM(solarInfo.sunriseSec - nowSec, rem, sizeof(rem));
      snprintf(nextEvtStr, sizeof(nextEvtStr), "Sunrise in %s", rem);
    } else {
      dayProg = 1.0f;
      char rem[20];
      formatDurationHM((86400 - nowSec) + solarInfo.sunriseSec, rem, sizeof(rem));
      snprintf(nextEvtStr, sizeof(nextEvtStr), "Next sunrise in ~%s", rem);
    }
  }
  canvas.fillRoundRect(42, 310, 366, 14, 7, COL_BG);
  int progW = constrain((int)(366.0f * dayProg), 0, 366);
  if (progW > 0) canvas.fillRoundRect(42, 310, progW, 14, 7, COL_YELLOW);

  setUiFont(UI_FONT_9);
  canvas.setTextColor(COL_TEXT);
  canvas.drawString(nextEvtStr, 42, 334);

  canvas.drawFastHLine(42, 364, 366, COL_BORDER);

  // Day / Night Length & Daily Change
  char dlBuf[20], nlBuf[20];
  formatDurationHM(solarInfo.dayLenSec, dlBuf, sizeof(dlBuf));
  formatDurationHM(86400 - solarInfo.dayLenSec, nlBuf, sizeof(nlBuf));
  int dAbs = abs(solarInfo.dayDeltaSec);
  snprintf(buf, sizeof(buf), "Daylight: %s  (%c%dm %02ds)",
           dlBuf, (solarInfo.dayDeltaSec >= 0) ? '+' : '-', dAbs / 60, dAbs % 60);
  canvas.setTextColor(COL_TEXT);
  canvas.drawString(buf, 42, 380);

  snprintf(buf, sizeof(buf), "Night:    %s", nlBuf);
  canvas.setTextColor(COL_MUTED);
  canvas.drawString(buf, 42, 408);

  // Ephemeris details
  snprintf(buf, sizeof(buf), "Declination: %+.2f deg", solarInfo.declDeg);
  canvas.setTextColor(COL_TEXT);
  canvas.drawString(buf, 42, 444);

  snprintf(buf, sizeof(buf), "Eq. of Time: %+.1f min", solarInfo.eotMin);
  canvas.drawString(buf, 42, 472);

  float distMkm = solarInfo.distAU * 149.59787f;
  if (useMetric) {
    snprintf(buf, sizeof(buf), "Distance: %.4f AU (%.1fM km)", solarInfo.distAU, distMkm);
  } else {
    snprintf(buf, sizeof(buf), "Distance: %.4f AU (%.1fM mi)", solarInfo.distAU, distMkm * 0.621371f);
  }
  canvas.drawString(buf, 42, 500);

  canvas.drawFastHLine(42, 536, 366, COL_BORDER);

  // Live Tempest Solar Sensor Readings
  setUiFont(UI_FONT_BOLD_9);
  canvas.setTextColor(COL_MUTED);
  canvas.drawString(tr("TEMPEST LIVE SOLAR SENSORS", "CAPTEURS SOLAIRES TEMPEST"), 42, 552);

  setUiFont(UI_FONT_9);
  canvas.setTextColor(COL_TEXT);
  snprintf(buf, sizeof(buf), "Solar Rad: %d W/m2   |   UV: %.1f", wx.solarRad, wx.uvIndex);
  canvas.drawString(buf, 42, 584);

  snprintf(buf, sizeof(buf), "Illuminance: %d lux", wx.illuminance);
  canvas.drawString(buf, 42, 612);

  snprintf(buf, sizeof(buf), "Coords: %.3f, %.3f", wx.latitude, wx.longitude);
  canvas.setTextColor(COL_MUTED);
  canvas.drawString(buf, 42, 646);

  // --- Right Top Card: 24h Solar Elevation Curve ---
  drawAstroArcChart(446, 132, 814, 278, tr("SUN PATH & ELEVATION (24H)", "TRAJECTOIRE SOLAIRE (24H)"),
                    solarInfo.altCurve, solarInfo.altDeg,
                    solarInfo.sunriseSec, solarInfo.sunsetSec,
                    solarInfo.solarNoonSec, solarInfo.noonAltDeg, true);

  // --- Right Bottom Card: Today's Solar Events Table (x:446, y:426, w:814, h:274) ---
  drawCard(446, 426, 814, 274, tr("TODAY'S SOLAR EVENTS & TWILIGHT", "EVENEMENTS SOLAIRES & CREPUSCULES"));

  struct EvRow { const char* label; int sec; uint32_t col; };
  EvRow leftCol[6] = {
    { tr("Astro Dawn (-18)", "Aube astro (-18)"),   solarInfo.astroDawnSec,   COL_PURPLE },
    { tr("Naut Dawn (-12)", "Aube naut. (-12)"),    solarInfo.nautDawnSec,    (uint32_t)0x60A5FAUL },
    { tr("Civil Dawn (-6)", "Aube civile (-6)"),     solarInfo.civilDawnSec,   (uint32_t)0x38BDF8UL },
    { tr("Sunrise", "Lever du soleil"),             solarInfo.sunriseSec,     COL_GREEN  },
    { tr("Golden Hour End", "Fin heure doree"),     solarInfo.goldenEndSec,   COL_YELLOW },
    { tr("Solar Noon", "Midi solaire"),             solarInfo.solarNoonSec,   COL_YELLOW }
  };
  EvRow rightCol[6] = {
    { tr("Solar Midnight", "Minuit solaire"),       solarInfo.nadirSec,       COL_MUTED  },
    { tr("Golden Hr Start", "Debut heure doree"),   solarInfo.goldenStartSec, COL_YELLOW },
    { tr("Sunset", "Coucher du soleil"),            solarInfo.sunsetSec,      COL_ORANGE },
    { tr("Civil Dusk (-6)", "Crep. civil (-6)"),     solarInfo.civilDuskSec,   (uint32_t)0x38BDF8UL },
    { tr("Naut Dusk (-12)", "Crep. naut. (-12)"),   solarInfo.nautDuskSec,    (uint32_t)0x60A5FAUL },
    { tr("Astro Dusk (-18)", "Crep. astro (-18)"),  solarInfo.astroDuskSec,   COL_PURPLE }
  };

  canvas.drawFastVLine(853, 476, 204, COL_BORDER);
  for (int i = 0; i < 6; i++) {
    int ry = 482 + i * 33;
    char tStr[12];

    // Left column
    setUiFont(UI_FONT_9);
    canvas.setTextDatum(TL_DATUM);
    canvas.setTextColor(COL_MUTED);
    canvas.drawString(leftCol[i].label, 468, ry);
    formatSecOfDayHHMM(leftCol[i].sec, tStr, sizeof(tStr));
    setUiFont(UI_FONT_BOLD_12);
    canvas.setTextDatum(TR_DATUM);
    canvas.setTextColor(leftCol[i].col);
    canvas.drawString(tStr, 830, ry - 2);

    // Right column
    setUiFont(UI_FONT_9);
    canvas.setTextDatum(TL_DATUM);
    canvas.setTextColor(COL_MUTED);
    canvas.drawString(rightCol[i].label, 876, ry);
    formatSecOfDayHHMM(rightCol[i].sec, tStr, sizeof(tStr));
    setUiFont(UI_FONT_BOLD_12);
    canvas.setTextDatum(TR_DATUM);
    canvas.setTextColor(rightCol[i].col);
    canvas.drawString(tStr, 1238, ry - 2);
  }

  canvas.pushSprite(0, 0);
}

void drawLunarPage() {
  updateAstroData();
  canvas.fillScreen(COL_BG);
  drawTopBar();
  drawDetailHeader(tr("LUNAR EPHEMERIS & PHASES", "EPHEMERIDES LUNAIRES & PHASES"));

  // Quick-switch button to Solar page in header (x: 890..1026, y: 74..116 — clear of return text)
  drawKey(890, 74, 136, 42, tr("< SOLAR", "< SOLEIL"), COL_TILE, COL_YELLOW, COL_YELLOW);

  char buf[72];

  if (!lunarInfo.valid) {
    setUiFont(UI_FONT_BOLD_18);
    canvas.setTextDatum(MC_DATUM);
    canvas.setTextColor(COL_MUTED);
    canvas.drawString("Waiting for NTP time & station coordinates...", 640, 390);
    canvas.pushSprite(0, 0);
    return;
  }

  // --- Left Card: Rendered Moon Phase Disc & Live Position (x:20, y:132, w:410, h:568) ---
  drawCard(20, 132, 410, 568, tr("MOON PHASE & POSITION", "PHASE & POSITION LUNAIRE"));

  // Rendered Moon Disc
  drawMoonDisc(120, 246, 56, lunarInfo.phase);

  // Phase Name, Illumination & Waxing/Waning right next to disc
  canvas.setTextDatum(TL_DATUM);
  setUiFont(UI_FONT_BOLD_12);
  canvas.setTextColor(COL_YELLOW);
  canvas.drawString(getMoonPhaseName(lunarInfo.phase), 196, 198);

  setUiFont(UI_FONT_BOLD_18);
  canvas.setTextColor(COL_TEXT);
  snprintf(buf, sizeof(buf), tr("%.1f%% Lit", "%.1f%% Ecl."), lunarInfo.illumPct);
  canvas.drawString(buf, 196, 232);

  setUiFont(UI_FONT_9);
  canvas.setTextColor((uint32_t)0x38BDF8UL);
  snprintf(buf, sizeof(buf), "%s  |  %.0f deg", lunarInfo.waxing ? tr("Waxing", "Croissante") : tr("Waning", "Decroiss."), lunarInfo.phaseAngleDeg);
  canvas.drawString(buf, 196, 272);

  // Synodic Cycle Bar
  canvas.fillRoundRect(42, 322, 366, 14, 7, COL_BG);
  int cycW = constrain((int)(366.0f * lunarInfo.phase), 0, 366);
  if (cycW > 0) canvas.fillRoundRect(42, 322, cycW, 14, 7, (uint32_t)0x38BDF8UL);

  setUiFont(UI_FONT_9);
  canvas.setTextColor(COL_MUTED);
  snprintf(buf, sizeof(buf), tr("Lunar Age: %.1f / 29.5 days (%.0f%% cycle)", "Age lunaire: %.1f / 29.5 j (%.0f%% cycle)"),
           lunarInfo.ageDays, lunarInfo.phase * 100.0f);
  canvas.drawString(buf, 42, 346);

  canvas.drawFastHLine(42, 378, 366, COL_BORDER);

  // Live Altitude, Azimuth & Horizon Status
  bool isUp = (lunarInfo.altDeg >= 0.0f);
  setUiFont(UI_FONT_BOLD_12);
  canvas.setTextColor(isUp ? COL_GREEN : COL_MUTED);
  canvas.drawString(isUp ? tr("ABOVE HORIZON", "AU-DESSUS HORIZON") : tr("BELOW HORIZON", "SOUS L'HORIZON"), 42, 394);

  setUiFont(UI_FONT_9);
  canvas.setTextColor(COL_TEXT);
  snprintf(buf, sizeof(buf), "Altitude: %+.1f deg   |   Az: %.0f %s",
           lunarInfo.altDeg, lunarInfo.azDeg, degreesToCardinal((int)roundf(lunarInfo.azDeg)));
  canvas.drawString(buf, 42, 428);

  // Distance + Perigee/Apogee proximity (356,500 km .. 406,700 km)
  const char* orbitTag = "Mid-Orbit";
  if (lunarInfo.distKm < 366000.0f)      orbitTag = "Near Perigee";
  else if (lunarInfo.distKm > 398000.0f) orbitTag = "Near Apogee";
  if (useMetric) {
    snprintf(buf, sizeof(buf), "Distance: %.0f km (%s)", lunarInfo.distKm, orbitTag);
  } else {
    snprintf(buf, sizeof(buf), "Distance: %.0f mi (%s)", lunarInfo.distKm * 0.621371f, orbitTag);
  }
  canvas.drawString(buf, 42, 456);

  canvas.drawFastHLine(42, 490, 366, COL_BORDER);

  // Today's Rise, Transit, Set
  char rStr[16], tStr[16], sStr[16];
  if (lunarInfo.alwaysUp)        { strcpy(rStr, "Always Up"); strcpy(sStr, "Always Up"); }
  else if (lunarInfo.alwaysDown) { strcpy(rStr, "Below Hor"); strcpy(sStr, "Below Hor"); }
  else {
    formatSecOfDayHHMM(lunarInfo.moonriseSec, rStr, sizeof(rStr));
    formatSecOfDayHHMM(lunarInfo.moonsetSec,  sStr, sizeof(sStr));
  }
  formatSecOfDayHHMM(lunarInfo.transitSec, tStr, sizeof(tStr));

  setUiFont(UI_FONT_BOLD_9);
  canvas.setTextColor(COL_MUTED);
  canvas.drawString(tr("TODAY'S LUNAR EVENTS", "EVENEMENTS LUNAIRES DU JOUR"), 42, 506);

  setUiFont(UI_FONT_12);
  canvas.setTextColor(COL_GREEN);
  snprintf(buf, sizeof(buf), tr("Moonrise: %s", "Lever:    %s"), rStr);
  canvas.drawString(buf, 42, 538);

  canvas.setTextColor((uint32_t)0x38BDF8UL);
  snprintf(buf, sizeof(buf), "Transit:  %s (%.1f deg)", tStr, lunarInfo.transitAltDeg);
  canvas.drawString(buf, 42, 574);

  canvas.setTextColor(COL_ORANGE);
  snprintf(buf, sizeof(buf), tr("Moonset:  %s", "Coucher:  %s"), sStr);
  canvas.drawString(buf, 42, 610);

  // --- Right Top Card: 24h Lunar Elevation Curve ---
  drawAstroArcChart(446, 132, 814, 278, tr("MOON PATH & ELEVATION (24H)", "TRAJECTOIRE LUNAIRE (24H)"),
                    lunarInfo.altCurve, lunarInfo.altDeg,
                    lunarInfo.moonriseSec, lunarInfo.moonsetSec,
                    lunarInfo.transitSec, lunarInfo.transitAltDeg, false);

  // --- Right Bottom Card: Upcoming Major Lunar Phases (x:446, y:426, w:814, h:274) ---
  drawCard(446, 426, 814, 274, tr("UPCOMING MAJOR LUNAR PHASES", "PROCHAINES PHASES LUNAIRES"));

  static const char* monShort[] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                    "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };

  struct PhaseCard {
    const char* title;
    float       drawPhase;
    LunarPhaseEvent ev;
    bool        isFull;
  };
  PhaseCard cards[4] = {
    { tr("NEW MOON", "NOUV. LUNE"),   0.00f, lunarInfo.nextNew,    false },
    { tr("FIRST QTR", "1ER QUART."),  0.25f, lunarInfo.nextFirstQ, false },
    { tr("FULL MOON", "PLEINE LUNE"), 0.50f, lunarInfo.nextFull,   true  },
    { tr("LAST QTR", "DERN. QUART."), 0.75f, lunarInfo.nextLastQ,  false }
  };

  int cardW = 184;
  int gap   = 12;
  int startX = 466;

  for (int i = 0; i < 4; i++) {
    int cx = startX + i * (cardW + gap);
    int midX = cx + cardW / 2;
    canvas.fillRoundRect(cx, 476, cardW, 206, 12, COL_TILE);
    canvas.drawRoundRect(cx, 476, cardW, 206, 12, cards[i].isFull ? COL_YELLOW : COL_BORDER);

    setUiFont(UI_FONT_BOLD_9);
    canvas.setTextDatum(MC_DATUM);
    canvas.setTextColor(cards[i].isFull ? COL_YELLOW : COL_TEXT);
    canvas.drawString(cards[i].title, midX, 496);

    drawMoonDisc(midX, 542, 24, cards[i].drawPhase);

    time_t localT = cards[i].ev.utcSec + tzOffsetSec;
    struct tm tmEv;
    gmtime_r(&localT, &tmEv);

    snprintf(buf, sizeof(buf), "%s %d", monShort[constrain(tmEv.tm_mon, 0, 11)], tmEv.tm_mday);
    setUiFont(UI_FONT_BOLD_12);
    canvas.setTextColor(COL_TEXT);
    canvas.drawString(buf, midX, 592);

    snprintf(buf, sizeof(buf), "%02d:%02d  (in %.0fd)", tmEv.tm_hour, tmEv.tm_min, cards[i].ev.daysAway);
    setUiFont(UI_FONT_9);
    canvas.setTextColor(COL_MUTED);
    canvas.drawString(buf, midX, 622);

    if (cards[i].isFull) {
      canvas.setTextColor(COL_YELLOW);
      canvas.drawString(getFullMoonTraditionalName(tmEv.tm_mon), midX, 654);
    }
  }

  canvas.pushSprite(0, 0);
}

// ---------------- Detail Page 13: 12-Month Weather Records ----------------

void drawRecordsPage() {
  canvas.fillScreen(COL_BG);
  drawTopBar();
  drawDetailHeader(tr("12-MONTH WEATHER RECORDS", "RECORDS METEO (12 MOIS)"));

  // Header REFRESH button (x: 866..1026, y: 74..116 — clear of "Tap anywhere to return")
  drawKey(866, 74, 160, 42,
          recordsFetching ? tr("LOADING...", "CHARGEMENT") : tr("REFRESH", "ACTUALISER"),
          COL_TILE, recordsFetching ? COL_BORDER : COL_YELLOW,
          recordsFetching ? COL_MUTED  : COL_YELLOW);

  static const char* monEn[] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                 "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
  static const char* monFr[] = { "Jan", "Fev", "Mar", "Avr", "Mai", "Juin",
                                 "Juil", "Aout", "Sep", "Oct", "Nov", "Dec" };
  auto monthShort = [&](int m1to12) -> const char* {
    int idx = constrain(m1to12 - 1, 0, 11);
    return useFrench ? monFr[idx] : monEn[idx];
  };

  // Compute 12-month overall extremes
  int validCount = 0;
  float recHiT = -999.0f, recLoT = 999.0f, recMaxG = -1.0f, recMaxP = -1.0f;
  float total12mRain = 0.0f;
  int idxHiT = -1, idxLoT = -1, idxMaxG = -1, idxMaxP = -1;

  for (int i = 0; i < RECORD_MONTHS; i++) {
    if (!monthlyRecs[i].valid) continue;
    validCount++;
    if (monthlyRecs[i].maxTempC > recHiT)    { recHiT  = monthlyRecs[i].maxTempC;    idxHiT  = i; }
    if (monthlyRecs[i].minTempC < recLoT)    { recLoT  = monthlyRecs[i].minTempC;    idxLoT  = i; }
    if (monthlyRecs[i].maxGustMs > recMaxG)  { recMaxG = monthlyRecs[i].maxGustMs;   idxMaxG = i; }
    if (monthlyRecs[i].precipSumMm > recMaxP){ recMaxP = monthlyRecs[i].precipSumMm; idxMaxP = i; }
    total12mRain += monthlyRecs[i].precipSumMm;
  }

  if (validCount == 0) {
    canvas.fillRoundRect(20, 132, 1240, 568, 16, COL_CARD);
    canvas.drawRoundRect(20, 132, 1240, 568, 16, COL_BORDER);
    setUiFont(UI_FONT_BOLD_18);
    canvas.setTextDatum(MC_DATUM);
    canvas.setTextColor(COL_MUTED);
    const char* msg = (recordsStatus.length() > 0)
                        ? recordsStatus.c_str()
                        : tr("Tap REFRESH to load 12-month records", "Toucher ACTUALISER pour charger 12 mois");
    canvas.drawString(msg, 640, 400);
    canvas.pushSprite(0, 0);
    return;
  }

  char buf[64], sub[40];

  // --- Top Strip: 4 All-Time 12-Month Summary Cards (y: 130..216, h: 86) ---
  auto drawKpi = [&](int x, const char* title, const char* valStr, const char* subStr, uint32_t col) {
    canvas.fillRoundRect(x, 130, 300, 86, 12, COL_CARD);
    canvas.drawRoundRect(x, 130, 300, 86, 12, COL_BORDER);
    setUiFont(UI_FONT_BOLD_9);
    canvas.setTextDatum(TL_DATUM);
    canvas.setTextColor(COL_MUTED);
    canvas.drawString(title, x + 14, 140);

    setUiFont(UI_FONT_BOLD_18);
    canvas.setTextColor(col);
    canvas.drawString(valStr, x + 14, 166);

    setUiFont(UI_FONT_9);
    canvas.setTextDatum(TR_DATUM);
    canvas.setTextColor(COL_TEXT);
    canvas.drawString(subStr, x + 286, 178);
  };

  // KPI 1: Warmest
  snprintf(buf, sizeof(buf), "%.1f%s", displayTemp(recHiT), useMetric ? "C" : "F");
  snprintf(sub, sizeof(sub), "%s %d", monthShort(monthlyRecs[idxHiT].month), monthlyRecs[idxHiT].year);
  drawKpi(20, tr("12M RECORD HIGH", "RECORD CHAUD 12M"), buf, sub, COL_ORANGE);

  // KPI 2: Coldest
  snprintf(buf, sizeof(buf), "%.1f%s", displayTemp(recLoT), useMetric ? "C" : "F");
  snprintf(sub, sizeof(sub), "%s %d", monthShort(monthlyRecs[idxLoT].month), monthlyRecs[idxLoT].year);
  drawKpi(333, tr("12M RECORD LOW", "RECORD FROID 12M"), buf, sub, (uint32_t)0x38BDF8UL);

  // KPI 3: Peak Wind Gust
  snprintf(buf, sizeof(buf), "%.0f %s", displayWind(recMaxG), useMetric ? "km/h" : "mph");
  snprintf(sub, sizeof(sub), "%s %d", monthShort(monthlyRecs[idxMaxG].month), monthlyRecs[idxMaxG].year);
  drawKpi(646, tr("12M MAX GUST", "RAFALE MAX 12M"), buf, sub, COL_YELLOW);

  // KPI 4: Wettest Month (+ 12M total)
  snprintf(buf, sizeof(buf), useMetric ? "%.0f mm" : "%.1f in", displayRain(recMaxP));
  snprintf(sub, sizeof(sub), "%s %d", monthShort(monthlyRecs[idxMaxP].month), monthlyRecs[idxMaxP].year);
  drawKpi(960, tr("WETTEST MONTH", "MOIS PLUS PLUV."), buf, sub, COL_GREEN);

  // --- Left Card: 12-Month Extremes Table (x: 20, y: 230, w: 696, h: 470) ---
  drawCard(20, 230, 696, 470, tr("MONTHLY EXTREMES (LAST 12 MONTHS)", "EXTREMES MENSUELS (12 DERNIERS MOIS)"));

  // Table Column Headers (y: 274)
  setUiFont(UI_FONT_BOLD_9);
  canvas.setTextColor(COL_MUTED);
  canvas.setTextDatum(TL_DATUM);
  canvas.drawString(tr("MONTH", "MOIS"), 38, 274);
  canvas.setTextDatum(TR_DATUM);
  canvas.drawString(useMetric ? tr("HIGH (C)", "MAX (C)") : tr("HIGH (F)", "MAX (F)"), 224, 274);
  canvas.drawString(useMetric ? tr("LOW (C)",  "MIN (C)") : tr("LOW (F)",  "MIN (F)"), 330, 274);
  canvas.drawString(useMetric ? tr("GUST km/h", "RAF km/h") : tr("GUST mph", "RAF mph"), 456, 274);
  canvas.drawString(useMetric ? tr("RAIN mm", "PLUIE mm") : tr("RAIN in", "PLUIE in"), 580, 274);
  canvas.drawString(tr("MAX DAY", "MAX JOUR"), 696, 274);

  canvas.drawFastHLine(34, 296, 668, COL_BORDER);

  for (int i = 0; i < RECORD_MONTHS; i++) {
    int ry = 302 + i * 32;
    bool isCur = (i == RECORD_MONTHS - 1);
    if (i % 2 == 0) {
      canvas.fillRoundRect(32, ry, 672, 30, 6, COL_TILE);
    }
    if (isCur) {
      canvas.drawRoundRect(32, ry, 672, 30, 6, COL_YELLOW);
    }

    const MonthlyRecord& r = monthlyRecs[i];
    int ty = ry + 15;

    // Month label
    setUiFont(UI_FONT_BOLD_9);
    canvas.setTextDatum(ML_DATUM);
    canvas.setTextColor(isCur ? COL_YELLOW : COL_TEXT);
    if (r.month >= 1 && r.month <= 12) {
      snprintf(buf, sizeof(buf), "%s %02d", monthShort(r.month), r.year % 100);
    } else {
      snprintf(buf, sizeof(buf), "--");
    }
    canvas.drawString(buf, 38, ty);

    setUiFont(UI_FONT_9);
    canvas.setTextDatum(MR_DATUM);

    if (r.valid) {
      // High Temp
      snprintf(buf, sizeof(buf), "%+.1f", displayTemp(r.maxTempC));
      canvas.setTextColor(i == idxHiT ? COL_RED : COL_ORANGE);
      canvas.drawString(buf, 224, ty);

      // Low Temp
      snprintf(buf, sizeof(buf), "%+.1f", displayTemp(r.minTempC));
      canvas.setTextColor(i == idxLoT ? (uint32_t)0x38BDF8UL : (uint32_t)0x60A5FAUL);
      canvas.drawString(buf, 330, ty);

      // Max Wind Gust
      snprintf(buf, sizeof(buf), "%.0f", displayWind(r.maxGustMs));
      canvas.setTextColor(i == idxMaxG ? COL_YELLOW : COL_TEXT);
      canvas.drawString(buf, 456, ty);

      // Monthly Total Precip
      snprintf(buf, sizeof(buf), useMetric ? "%.1f" : "%.2f", displayRain(r.precipSumMm));
      canvas.setTextColor(i == idxMaxP ? COL_GREEN : COL_TEXT);
      canvas.drawString(buf, 580, ty);

      // Wettest Single Day
      snprintf(buf, sizeof(buf), useMetric ? "%.1f" : "%.2f", displayRain(r.maxDayRainMm));
      canvas.setTextColor(COL_MUTED);
      canvas.drawString(buf, 696, ty);
    } else {
      canvas.setTextColor(COL_MUTED);
      canvas.drawString("--", 224, ty);
      canvas.drawString("--", 330, ty);
      canvas.drawString("--", 456, ty);
      canvas.drawString("--", 580, ty);
      canvas.drawString("--", 696, ty);
    }
  }

  // --- Right Top Card: 12-Month Temp Range Chart (x: 732, y: 230, w: 528, h: 228) ---
  {
    const int cx = 732, cy = 230, cw = 528, ch = 228;
    canvas.fillRoundRect(cx, cy, cw, ch, 16, COL_CARD);
    canvas.drawRoundRect(cx, cy, cw, ch, 16, COL_BORDER);
    setUiFont(UI_FONT_BOLD_9);
    canvas.setTextDatum(TL_DATUM);
    canvas.setTextColor(COL_MUTED);
    canvas.drawString(tr("TEMP RANGE (HIGH / LOW)", "PLAGE TEMP. (MAX / MIN)"), cx + 16, cy + 14);

    int px = cx + 56, py = cy + 40, pw = cw - 72, ph = ch - 72;
    canvas.fillRoundRect(px, py, pw, ph, 8, COL_BG);

    float vmin = floorf((displayTemp(recLoT) - 4.0f) / 5.0f) * 5.0f;
    float vmax = ceilf((displayTemp(recHiT) + 4.0f) / 5.0f) * 5.0f;
    if (vmax - vmin < 10.0f) { vmin -= 5.0f; vmax += 5.0f; }

    auto tToY = [&](float val) -> int {
      float n = constrain((val - vmin) / (vmax - vmin), 0.0f, 1.0f);
      return py + ph - (int)(n * (ph - 8)) - 4;
    };

    // Grid & Y labels
    setUiFont(UI_FONT_9);
    canvas.setTextDatum(MR_DATUM);
    for (int g = 0; g <= 3; g++) {
      int gy = py + (ph * g) / 3;
      canvas.drawFastHLine(px, gy, pw, COL_BORDER);
      float v = vmax - (vmax - vmin) * (g / 3.0f);
      snprintf(buf, sizeof(buf), "%.0f", v);
      canvas.setTextColor(COL_MUTED);
      canvas.drawString(buf, px - 6, gy);
    }

    // Freezing reference line (0 C / 32 F) if inside range
    float freezeVal = useMetric ? 0.0f : 32.0f;
    if (freezeVal > vmin && freezeVal < vmax) {
      int fy = tToY(freezeVal);
      canvas.drawFastHLine(px, fy, pw, (uint32_t)0x38BDF8UL);
    }

    int slotW = pw / RECORD_MONTHS;
    for (int i = 0; i < RECORD_MONTHS; i++) {
      int bx = px + i * slotW + slotW / 2;
      if (monthlyRecs[i].valid) {
        int yHi  = tToY(displayTemp(monthlyRecs[i].maxTempC));
        int yLo  = tToY(displayTemp(monthlyRecs[i].minTempC));
        int yMid = (yHi + yLo) / 2;
        int bw   = max(10, slotW - 14);

        if (yMid > yHi) canvas.fillRoundRect(bx - bw / 2, yHi,  bw, max(4, yMid - yHi + 2), 3, COL_ORANGE);
        if (yLo > yMid) canvas.fillRoundRect(bx - bw / 2, yMid, bw, max(4, yLo - yMid),     3, (uint32_t)0x38BDF8UL);
      }
      if (monthlyRecs[i].month >= 1 && monthlyRecs[i].month <= 12) {
        char ml[4];
        const char* ms = monthShort(monthlyRecs[i].month);
        ml[0] = ms[0]; ml[1] = '\0';
        setUiFont(UI_FONT_9);
        canvas.setTextDatum(TC_DATUM);
        canvas.setTextColor(i == RECORD_MONTHS - 1 ? COL_YELLOW : COL_MUTED);
        canvas.drawString(ml, bx, py + ph + 6);
      }
    }
  }

  // --- Right Bottom Card: 12-Month Precip Bars + Max Gust Line (x: 732, y: 472, w: 528, h: 228) ---
  {
    const int cx = 732, cy = 472, cw = 528, ch = 228;
    canvas.fillRoundRect(cx, cy, cw, ch, 16, COL_CARD);
    canvas.drawRoundRect(cx, cy, cw, ch, 16, COL_BORDER);
    setUiFont(UI_FONT_BOLD_9);
    canvas.setTextDatum(TL_DATUM);
    canvas.setTextColor(COL_MUTED);
    canvas.drawString(tr("PRECIP (BAR) & GUST (LINE)", "PLUIE (BAR) & RAFALE (LIGNE)"), cx + 16, cy + 14);

    int px = cx + 56, py = cy + 40, pw = cw - 104, ph = ch - 72;
    canvas.fillRoundRect(px, py, pw, ph, 8, COL_BG);

    float maxRainDisp = (displayRain(recMaxP) > 0.01f) ? (displayRain(recMaxP) / 0.82f) : (useMetric ? 10.0f : 0.5f);
    float maxGustDisp = max(useMetric ? 40.0f : 25.0f, ceilf(displayWind(recMaxG) / 10.0f) * 10.0f);

    setUiFont(UI_FONT_9);
    for (int g = 0; g <= 3; g++) {
      int gy = py + (ph * g) / 3;
      canvas.drawFastHLine(px, gy, pw, COL_BORDER);

      float rv = maxRainDisp * (1.0f - g / 3.0f);
      snprintf(buf, sizeof(buf), useMetric ? "%.0f" : "%.1f", rv);
      canvas.setTextDatum(MR_DATUM);
      canvas.setTextColor(COL_GREEN);
      canvas.drawString(buf, px - 6, gy);

      float gv = maxGustDisp * (1.0f - g / 3.0f);
      snprintf(buf, sizeof(buf), "%.0f", gv);
      canvas.setTextDatum(ML_DATUM);
      canvas.setTextColor(COL_YELLOW);
      canvas.drawString(buf, px + pw + 6, gy);
    }

    int slotW = pw / RECORD_MONTHS;
    int prevX = -1, prevY = -1;
    for (int i = 0; i < RECORD_MONTHS; i++) {
      int bx = px + i * slotW + slotW / 2;
      if (monthlyRecs[i].valid) {
        // Precip bar
        float nr = constrain(displayRain(monthlyRecs[i].precipSumMm) / maxRainDisp, 0.0f, 1.0f);
        int bh = (int)(nr * (ph - 8));
        int bw = max(10, slotW - 14);
        if (bh > 0) {
          canvas.fillRoundRect(bx - bw / 2, py + ph - bh - 2, bw, bh, 3, COL_GREEN);
        }

        // Max Gust line point
        float ng = constrain(displayWind(monthlyRecs[i].maxGustMs) / maxGustDisp, 0.0f, 1.0f);
        int gy = py + ph - (int)(ng * (ph - 8)) - 4;
        if (prevX >= 0) {
          canvas.drawLine(prevX, prevY, bx, gy, COL_YELLOW);
          canvas.drawLine(prevX, prevY + 1, bx, gy + 1, COL_YELLOW);
        }
        canvas.fillCircle(bx, gy, 3, COL_YELLOW);
        prevX = bx;
        prevY = gy;
      }
      if (monthlyRecs[i].month >= 1 && monthlyRecs[i].month <= 12) {
        char ml[4];
        const char* ms = monthShort(monthlyRecs[i].month);
        ml[0] = ms[0]; ml[1] = '\0';
        setUiFont(UI_FONT_9);
        canvas.setTextDatum(TC_DATUM);
        canvas.setTextColor(i == RECORD_MONTHS - 1 ? COL_YELLOW : COL_MUTED);
        canvas.drawString(ml, bx, py + ph + 6);
      }
    }
  }

  canvas.pushSprite(0, 0);
}

void drawCurrentView() {
  switch (currentPage) {
    case PAGE_TEMP:          drawTempDetailPage();     break;
    case PAGE_WIND:          drawWindDetailPage();     break;
    case PAGE_PRESSURE:      drawPressureDetailPage(); break;
    case PAGE_RAIN:          drawRainDetailPage();     break;
    case PAGE_FORECAST:      drawSevenDayPage();       break;
    case PAGE_STATUS:        drawStatusDetailPage();   break;
    case PAGE_MAP:           drawMapPage();            break;
    case PAGE_CLOCK:         drawClockPage();          break;
    case PAGE_BATTERY:       drawBatteryDetailPage();  break;
    case PAGE_ALERTS:        drawAlertsPage();         break;
    case PAGE_SOLAR:         drawSolarPage();          break;
    case PAGE_LUNAR:         drawLunarPage();          break;
    case PAGE_RECORDS:       drawRecordsPage();        break;
    case PAGE_SETTINGS:      drawSettingsPage();       break;
    case PAGE_WIFI_SETUP:    drawKeyboardPage(true);   break;
    case PAGE_STATION_SETUP: drawKeyboardPage(false);  break;
    case PAGE_WIFI_NEEDED:   drawWifiNeededPage();     break;
    default:                 drawDashboard();          break;
  }
}
