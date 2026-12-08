#include "app_state.h"

// ================= GLOBAL OBJECT DEFINITIONS =================
Preferences prefs;
WiFiUDP     udp;
M5Canvas    canvas(&M5.Display);
M5Canvas    baseMapCanvas(&M5.Display);
M5Canvas    tileSprite(&M5.Display);
M5Canvas    radarFrames[RADAR_FRAMES];

// Persistent User Settings
String  wifiSsid         = "";
String  wifiPass         = "";
String  stationId        = "";
String  stationToken     = "";
bool    useMetric        = true;
bool    useDarkTheme     = true;
bool    useFrench        = false;
bool    radarEnabled     = true;
bool    metarEnabled     = true;
bool    autoNightDim     = true;
uint8_t alertCountry     = 0;
bool    alertOfficialOn  = true;
bool    alertLightningOn = true;
bool    alertChimeOn     = true;
uint8_t brightness       = 200;
long    tzOffsetSec      = 0;

// microSD & Clock / Night-Dim Runtime State
bool     sdReady         = false;
int      sdLoadedCount   = 0;
uint64_t sdTotalBytes    = 0;
uint64_t sdUsedBytes     = 0;
uint32_t sdHistFileBytes = 0;
uint32_t sdBatFileBytes  = 0;
bool     ntpStarted      = false;
int      lastClockMinute = -1;
int      lastClockSecond = -1;
bool     isNightDimmed   = false;

// Dynamic Theme Palette
uint32_t COL_BG     = 0x12161F;
uint32_t COL_TOPBAR = 0x263145;
uint32_t COL_CARD   = 0x1B2230;
uint32_t COL_TILE   = 0x222B3C;
uint32_t COL_BORDER = 0x2C3649;
uint32_t COL_TEXT   = 0xF1F5F9;
uint32_t COL_MUTED  = 0x94A3B8;
uint32_t COL_GREEN  = 0x22C55E;
uint32_t COL_YELLOW = 0xEAB308;
uint32_t COL_ORANGE = 0xFB923C;
uint32_t COL_RED    = 0xEF4444;
uint32_t COL_PURPLE = 0xA855F7;

// Navigation & Shared Keyboard State
Page   currentPage = PAGE_MAIN;
String editField0  = "";
String editField1  = "";
int    activeField = 0;
int    kbMode      = 0;
bool   showSecret  = true;

const char* KB_ROW0[3] = { "1234567890-=", "1234567890_+", "!@#$%^&*()-+" };
const char* KB_ROW1[3] = { "qwertyuiop",   "QWERTYUIOP",   "[]{}|\\;:'\"" };
const char* KB_ROW2[3] = { "asdfghjkl",    "ASDFGHJKL",    ",.<>/?~`!"    };
const char* KB_ROW3[3] = { "zxcvbnm",      "ZXCVBNM",      "@#$%&*="      };

// Map, Radar & METAR State
MetarStation  metars[MAX_METARS];
int           metarCount      = 0;
int           mapZoom         = 9;
int           mapLoadedZoom   = -1;
double        mapViewLeftPx   = 0.0;
double        mapViewTopPx    = 0.0;
volatile bool mapFetching     = false;
bool          mapReady        = false;
bool          radarReady      = false;
bool          radarFrameValid[RADAR_FRAMES] = { false, false, false, false, false };
long          radarFrameTime[RADAR_FRAMES]  = { 0, 0, 0, 0, 0 };
int           radarFrameCount = 0;
int           radarAnimIdx    = 0;
bool          radarPlaying    = true;
unsigned long lastRadarStepMs = 0;
String        mapStatus       = "Tap location to load map";
String        metarStatus     = "";
String        radarStatus     = "";

// Telemetry Buffers & Network Counters
HistoryBuffer      hist;
Tab5BatteryHistory batHist;
unsigned long      lastBatSampleMs = 0;
uint32_t           udpPktsThisMin  = 0;
uint32_t           udpPktsTotal    = 0;
uint32_t           udpPktsLastMin  = 0;
portMUX_TYPE       netMux          = portMUX_INITIALIZER_UNLOCKED;
uint32_t           tcpPktsThisMin  = 0;
uint32_t           tcpPktsTotal    = 0;
uint32_t           tcpPktsLastMin  = 0;

// Live Weather, Alerts & Chime State
TempestData   wx;
OfficialAlert activeAlerts[MAX_ALERTS];
int           activeAlertCount    = 0;
String        alertStatusMsg      = "Waiting for coordinates...";
String        lastNotifiedAlertId = "";
unsigned long lastAlertsFetchMs   = 0;
volatile bool alertsFetching      = false;
volatile bool forceAlertsRefresh  = false;

int           pendingChimeType  = 0;
unsigned long lastStrikeChimeMs = 0;
uint16_t      chimeFreqs[3]     = { 0, 0, 0 };
uint16_t      chimeDurs[3]      = { 0, 0, 0 };
uint16_t      chimeGaps[3]      = { 0, 0, 0 };
int           chimeStepCount    = 0;
int           chimeStepIdx      = 0;
unsigned long chimeNextMs       = 0;

// Synchronization & Redraw Flags
SemaphoreHandle_t wxMutex              = nullptr;
volatile bool     forecastFetching     = false;
volatile bool     forceForecastRefresh = false;
unsigned long     lastDrawMs           = 0;
volatile bool     needsRedraw          = true;
volatile bool     needsWindRedraw      = false;
volatile bool     needsClockSecRedraw  = false;
volatile bool     needsRadarRedraw     = false;

// Astro & 12-Month Records State
SolarInfo     solarInfo;
LunarInfo     lunarInfo;
long          lastAstroCalcMin = -1;
double        lastAstroLat     = 0.0;
double        lastAstroLon     = 0.0;

MonthlyRecord monthlyRecs[RECORD_MONTHS];
bool          recordsReady        = false;
volatile bool recordsFetching     = false;
volatile bool forceRecordsRefresh = false;
bool          monthlyRecordsDirty = false;
unsigned long lastRecordsFetchMs  = 0;
unsigned long lastRecordsSaveMs   = 0;
String        recordsStatus       = "";
String        screenshotStatus    = "";
uint8_t*      vlwFontBuf[UI_FONT_COUNT] = { nullptr };
int           smoothFontsLoaded   = 0;

void recordTcpPackets(int payloadBytes, bool newConn) {
  uint32_t segs = (payloadBytes > 0) ? (uint32_t)((payloadBytes + 1459) / 1460) : 0U;
  uint32_t pkts = (newConn ? 6U : 2U) + segs;
  portENTER_CRITICAL(&netMux);
  tcpPktsThisMin += pkts;
  tcpPktsTotal   += pkts;
  portEXIT_CRITICAL(&netMux);
}

bool isWifiReady() {
  return (wifiSsid.length() > 0) && (WiFi.status() == WL_CONNECTED);
}

bool isStationConfigured() {
  return (stationId.length() > 0) && (stationToken.length() > 0);
}

// ---------------- Helper Math Functions ----------------

const char* wifiStatusText(wl_status_t st) {
  switch (st) {
    case WL_NO_SSID_AVAIL:   return tr("Network not found",            "Reseau introuvable");
    case WL_CONNECT_FAILED:  return tr("Wrong password / Auth failed", "Mot de passe invalide");
    case WL_CONNECTION_LOST: return tr("Connection lost",              "Connexion perdue");
    case WL_DISCONNECTED:    return tr("Disconnected",                 "Deconnecte");
    default:                 return tr("Connecting",                   "Connexion...");
  }
}

const char* degreesToCardinal(int deg) {
  static const char* dirsEn[] = {
    "N", "NNE", "NE", "ENE", "E", "ESE", "SE", "SSE",
    "S", "SSW", "SW", "WSW", "W", "WNW", "NW", "NNW"
  };
  static const char* dirsFr[] = {
    "N", "NNE", "NE", "ENE", "E", "ESE", "SE", "SSE",
    "S", "SSO", "SO", "OSO", "O", "ONO", "NO", "NNO"
  };
  int idx = (int)roundf(((deg % 360) / 22.5f)) % 16;
  if (idx < 0) idx += 16;
  return useFrench ? dirsFr[idx] : dirsEn[idx];
}

float calcDewPointC(float tempC, float rh) {
  if (rh <= 0.0f) return tempC;
  const float a = 17.625f;
  const float b = 243.04f;
  float alpha = logf(rh / 100.0f) + ((a * tempC) / (b + tempC));
  return (b * alpha) / (a - alpha);
}

float calcFeelsLikeC(float tempC, float rh, float windMs) {
  float windKmh = windMs * 3.6f;
  if (tempC <= 10.0f && windKmh > 4.8f) {
    return 13.12f + 0.6215f * tempC - 11.37f * powf(windKmh, 0.16f)
           + 0.3965f * tempC * powf(windKmh, 0.16f);
  }
  if (tempC >= 27.0f && rh >= 40.0f) {
    float tf = tempC * 1.8f + 32.0f;
    float hi = -42.379f + 2.04901523f * tf + 10.14333127f * rh
               - 0.22475541f * tf * rh - 0.00683783f * tf * tf
               - 0.05481717f * rh * rh + 0.00122874f * tf * tf * rh
               + 0.00085282f * tf * rh * rh - 0.00000199f * tf * tf * rh * rh;
    return (hi - 32.0f) / 1.8f;
  }
  return tempC;
}

float calcSeaLevelPressure(float stationMb, float tempC, float elevM) {
  if (stationMb <= 0.0f || elevM == 0.0f) return stationMb;
  float denom = tempC + 0.0065f * elevM + 273.15f;
  if (denom <= 0.0f) return stationMb;
  return stationMb * powf(1.0f - (0.0065f * elevM) / denom, -5.257f);
}

float displayTemp(float c)   { return useMetric ? c : (c * 1.8f + 32.0f); }
float displayWind(float ms)  { return useMetric ? (ms * 3.6f) : (ms * 2.23694f); }
float displayRain(float mm)  { return useMetric ? mm : (mm * 0.0393701f); }
float displayPress(float mb) { return useMetric ? mb : (mb * 0.02953f); }

uint32_t uvColor(float uv) {
  if (uv < 3.0f) return COL_GREEN;
  if (uv < 6.0f) return COL_YELLOW;
  if (uv < 8.0f) return COL_ORANGE;
  if (uv < 11.0f) return COL_RED;
  return COL_PURPLE;
}

const char* uvLabel(float uv) {
  if (uv < 3.0f)  return tr("LOW",       "FAIBLE");
  if (uv < 6.0f)  return tr("MODERATE",  "MODERE");
  if (uv < 8.0f)  return tr("HIGH",      "ELEVE");
  if (uv < 11.0f) return tr("VERY HIGH", "TRES ELEVE");
  return tr("EXTREME", "EXTREME");
}

void formatTimeAgo(char* buf, size_t sz, int mins) {
  if (mins < 0) mins = 0;
  time_t nowUtc = time(nullptr);
  if (nowUtc >= 1700000000L) {
    time_t localT = nowUtc + tzOffsetSec - (time_t)mins * 60L;
    struct tm tmVal;
    gmtime_r(&localT, &tmVal);
    snprintf(buf, sz, "%02d:%02d", tmVal.tm_hour, tmVal.tm_min);
  } else if (mins == 0) {
    snprintf(buf, sz, "%s", tr("Now", "Maint."));
  } else if (mins < 60) {
    snprintf(buf, sz, "-%dm", mins);
  } else {
    snprintf(buf, sz, "-%.1fh", mins / 60.0f);
  }
}

void latLonToWorldPx(double lat, double lon, int z, double& pxX, double& pxY) {
  double n = pow(2.0, z);
  double latRad = lat * M_PI / 180.0;
  pxX = ((lon + 180.0) / 360.0 * n) * 256.0;
  pxY = ((1.0 - log(tan(latRad) + 1.0 / cos(latRad)) / M_PI) / 2.0 * n) * 256.0;
}
