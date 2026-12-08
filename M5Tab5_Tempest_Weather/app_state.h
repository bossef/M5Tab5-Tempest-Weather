#pragma once
#ifndef M5TAB5_APP_STATE_H_GUARD
#define M5TAB5_APP_STATE_H_GUARD

#include <Arduino.h>
#include <M5Unified.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include <Preferences.h>
#include <time.h>
#include <math.h>

// ================= DEFAULT CONSTANTS =================
static constexpr uint16_t      UDP_PORT                = 50222;
static constexpr unsigned long WIFI_CONNECT_TIMEOUT_MS = 30000UL;  // 30-second timeout

// M5Tab5 Official microSD SPI Pins
#define SD_SPI_CS_PIN   42
#define SD_SPI_SCK_PIN  43
#define SD_SPI_MOSI_PIN 44
#define SD_SPI_MISO_PIN 39

static const char* const SD_HIST_PATH = "/tempest_history.csv";
static const char* const SD_BAT_PATH  = "/tab5_battery.csv";
static const char* const SD_REC_PATH  = "/tempest_monthly.csv";

static constexpr uint8_t NIGHT_DIM_BRIGHTNESS = 25;   // ~10% backlight at night
static constexpr int     NIGHT_START_HOUR     = 22;   // 22:00
static constexpr int     NIGHT_END_HOUR       = 7;    // 07:00

static constexpr int RADAR_FRAMES  = 5;
static constexpr int MAP_W         = 1024;
static constexpr int MAP_H         = 512;
static constexpr int MAX_METARS    = 12;
static constexpr int HIST_LEN      = 1440;
static constexpr int MAX_ALERTS    = 3;
static constexpr int RECORD_MONTHS = 12;

// ================= ENUMS & STRUCTS =================
enum Page {
  PAGE_MAIN = 0,
  PAGE_TEMP,
  PAGE_WIND,
  PAGE_PRESSURE,
  PAGE_RAIN,
  PAGE_FORECAST,
  PAGE_STATUS,
  PAGE_MAP,
  PAGE_CLOCK,
  PAGE_BATTERY,
  PAGE_ALERTS,
  PAGE_SOLAR,
  PAGE_LUNAR,
  PAGE_RECORDS,
  PAGE_SETTINGS,
  PAGE_WIFI_SETUP,
  PAGE_STATION_SETUP,
  PAGE_WIFI_NEEDED
};

enum UiFontSlot {
  UI_FONT_9 = 0,
  UI_FONT_BOLD_9,
  UI_FONT_12,
  UI_FONT_BOLD_12,
  UI_FONT_18,
  UI_FONT_BOLD_18,
  UI_FONT_BOLD_24,
  UI_FONT_BOLD_48,
  UI_FONT_COUNT
};

struct MetarStation {
  char   icao[8]  = "";
  char   name[20] = "";
  double lat      = 0.0;
  double lon      = 0.0;
  int    relX     = -1;
  int    relY     = -1;
  float  tempC    = 0.0f;
  bool   hasTemp  = false;
  float  windMs   = 0.0f;
  bool   hasWind  = false;
};

struct HistoryBuffer {
  float   tempC[HIST_LEN];
  float   humidity[HIST_LEN];
  float   windAvg[HIST_LEN];
  float   windGust[HIST_LEN];
  int16_t windDir[HIST_LEN];
  float   pressure[HIST_LEN];
  float   solarRad[HIST_LEN];
  float   rain1Min[HIST_LEN];
  float   batteryV[HIST_LEN];
  int     head  = 0;
  int     count = 0;

  void push(float t, float h, float wa, float wg, float p, float s, float r, float b, int wd = -1) {
    tempC[head]    = t;
    humidity[head] = h;
    windAvg[head]  = wa;
    windGust[head] = wg;
    windDir[head]  = (int16_t)wd;
    pressure[head] = p;
    solarRad[head] = s;
    rain1Min[head] = r;
    batteryV[head] = b;
    head = (head + 1) % HIST_LEN;
    if (count < HIST_LEN) count++;
  }

  int idx(int i) const {
    return (head - count + i + HIST_LEN) % HIST_LEN;
  }

  float rain24h() const {
    float sum = 0.0f;
    for (int i = 0; i < count; i++) {
      sum += rain1Min[idx(i)];
    }
    return sum;
  }
};

struct Tab5BatteryHistory {
  float   pct[HIST_LEN];
  float   voltage[HIST_LEN];
  uint8_t charging[HIST_LEN];
  float   rssi[HIST_LEN];
  float   udpPkts[HIST_LEN];
  float   tcpPkts[HIST_LEN];
  int     head  = 0;
  int     count = 0;

  void push(float p, float v, bool chg, float rssiDbm = -100.0f, float uPkts = 0.0f, float tPkts = 0.0f) {
    pct[head]      = p;
    voltage[head]  = v;
    charging[head] = chg ? 1 : 0;
    rssi[head]     = rssiDbm;
    udpPkts[head]  = uPkts;
    tcpPkts[head]  = tPkts;
    head = (head + 1) % HIST_LEN;
    if (count < HIST_LEN) count++;
  }

  int idx(int i) const {
    return (head - count + i + HIST_LEN) % HIST_LEN;
  }
};

struct DailyForecast {
  char  dayName[8]     = "--";
  char  icon[32]       = "cloudy";
  char  conditions[28] = "";
  float highC          = 0.0f;
  float lowC           = 0.0f;
  int   precipPct      = 0;
  bool  valid          = false;
};

struct HourlyForecast {
  long  epoch     = 0;
  char  icon[32]  = "cloudy";
  float tempC     = 0.0f;
  int   precipPct = 0;
  bool  valid     = false;
};

struct TempestData {
  // Rapid Wind (every ~3s)
  float rapidWindSpeed = 0.0f;
  int   rapidWindDir   = 0;
  unsigned long lastRapidMs = 0;

  // Main Observation obs_st (every 1m)
  float windLull       = 0.0f;
  float windAvg        = 0.0f;
  float windGust       = 0.0f;
  int   windDir        = 0;
  float stationPress   = 0.0f;
  float pressure       = 0.0f;
  float prevPressure   = 0.0f;
  float tempC          = 0.0f;
  float humidity       = 0.0f;
  int   illuminance    = 0;
  float uvIndex        = 0.0f;
  int   solarRad       = 0;
  float rain1Min       = 0.0f;
  float rainSession    = 0.0f;
  int   precipType     = 0;
  float batteryV       = 0.0f;
  unsigned long lastObsMs = 0;

  // Events
  unsigned long lastRainEvtMs    = 0;
  unsigned long lastStrikeMs     = 0;
  int           lastStrikeDistKm = 0;
  int           lastStrikeEnergy = 0;
  int           lightningCount   = 0;

  // Metadata & Station Location
  String serialNumber = "--";
  String hubSerial    = "--";
  String locationName = "";
  String townName     = "";
  double latitude     = 0.0;
  double longitude    = 0.0;
  bool   hasCoords    = false;
  float  elevationM   = 0.0f;
  bool   hasElevation = false;
  bool   hasObs       = false;
  bool   hasRapid     = false;

  // 7-Day & 12-Hour Forecast
  DailyForecast  forecast[7];
  int            forecastCount  = 0;
  HourlyForecast hourly[12];
  int            hourlyCount    = 0;
  bool           hasForecast    = false;
  String         forecastStatus = "Loading forecast...";
  unsigned long  lastForecastMs = 0;
};

struct OfficialAlert {
  char    id[48]    = "";
  char    title[64] = "";
  char    type[24]  = "";
  char    area[64]  = "";
  char    desc[320] = "";
  uint8_t severity  = 1;  // 1=yellow/advisory, 2=orange/watch, 3=red/warning
};

struct SolarInfo {
  bool   valid          = false;
  float  altDeg         = 0.0f;
  float  azDeg          = 0.0f;
  float  declDeg        = 0.0f;
  float  distAU         = 1.0f;
  float  eotMin         = 0.0f;
  float  noonAltDeg     = 0.0f;
  int    dayLenSec      = 0;
  int    dayDeltaSec    = 0;

  int    astroDawnSec   = -1;
  int    nautDawnSec    = -1;
  int    civilDawnSec   = -1;
  int    sunriseSec     = -1;
  int    goldenEndSec   = -1;
  int    solarNoonSec   = -1;
  int    goldenStartSec = -1;
  int    sunsetSec      = -1;
  int    civilDuskSec   = -1;
  int    nautDuskSec    = -1;
  int    astroDuskSec   = -1;
  int    nadirSec       = -1;

  float  altCurve[97];
};

struct LunarPhaseEvent {
  time_t utcSec   = 0;
  float  daysAway = 0.0f;
};

struct LunarInfo {
  bool   valid         = false;
  float  altDeg        = 0.0f;
  float  azDeg         = 0.0f;
  float  distKm        = 384400.0f;
  float  illumPct      = 0.0f;
  float  phase         = 0.0f;
  float  ageDays       = 0.0f;
  float  phaseAngleDeg = 0.0f;
  bool   waxing        = true;
  float  transitAltDeg = 0.0f;
  int    moonriseSec   = -1;
  int    moonsetSec    = -1;
  int    transitSec    = -1;
  bool   alwaysUp      = false;
  bool   alwaysDown    = false;

  LunarPhaseEvent nextNew;
  LunarPhaseEvent nextFirstQ;
  LunarPhaseEvent nextFull;
  LunarPhaseEvent nextLastQ;

  float  altCurve[97];
};

struct MonthlyRecord {
  int   year         = 0;
  int   month        = 0;      // 1..12
  bool  valid        = false;
  float maxTempC     = -999.0f;
  float minTempC     =  999.0f;
  float maxGustMs    =  0.0f;
  float precipSumMm  =  0.0f;
  float maxDayRainMm =  0.0f;
};

// ================= GLOBAL OBJECTS & STATE =================
extern Preferences prefs;
extern WiFiUDP     udp;
extern M5Canvas    canvas;
extern M5Canvas    baseMapCanvas;
extern M5Canvas    tileSprite;
extern M5Canvas    radarFrames[RADAR_FRAMES];

// Persistent User Settings
extern String  wifiSsid;
extern String  wifiPass;
extern String  stationId;
extern String  stationToken;
extern bool    useMetric;
extern bool    useDarkTheme;
extern bool    useFrench;
extern bool    radarEnabled;
extern bool    metarEnabled;
extern bool    autoNightDim;
extern uint8_t alertCountry;
extern bool    alertOfficialOn;
extern bool    alertLightningOn;
extern bool    alertChimeOn;
extern uint8_t brightness;
extern long    tzOffsetSec;

inline const char* tr(const char* en, const char* fr) {
  return useFrench ? fr : en;
}

// microSD & Clock / Night-Dim Runtime State
extern bool     sdReady;
extern int      sdLoadedCount;
extern uint64_t sdTotalBytes;
extern uint64_t sdUsedBytes;
extern uint32_t sdHistFileBytes;
extern uint32_t sdBatFileBytes;
extern bool     ntpStarted;
extern int      lastClockMinute;
extern int      lastClockSecond;
extern bool     isNightDimmed;

// Dynamic Theme Palette
extern uint32_t COL_BG;
extern uint32_t COL_TOPBAR;
extern uint32_t COL_CARD;
extern uint32_t COL_TILE;
extern uint32_t COL_BORDER;
extern uint32_t COL_TEXT;
extern uint32_t COL_MUTED;
extern uint32_t COL_GREEN;
extern uint32_t COL_YELLOW;
extern uint32_t COL_ORANGE;
extern uint32_t COL_RED;
extern uint32_t COL_PURPLE;

// Navigation & Shared Keyboard State
extern Page   currentPage;
extern String editField0;
extern String editField1;
extern int    activeField;
extern int    kbMode;
extern bool   showSecret;
extern const char* KB_ROW0[3];
extern const char* KB_ROW1[3];
extern const char* KB_ROW2[3];
extern const char* KB_ROW3[3];

// Map, Radar & METAR State
extern MetarStation  metars[MAX_METARS];
extern int           metarCount;
extern int           mapZoom;
extern int           mapLoadedZoom;
extern double        mapViewLeftPx;
extern double        mapViewTopPx;
extern volatile bool mapFetching;
extern bool          mapReady;
extern bool          radarReady;
extern bool          radarFrameValid[RADAR_FRAMES];
extern long          radarFrameTime[RADAR_FRAMES];
extern int           radarFrameCount;
extern int           radarAnimIdx;
extern bool          radarPlaying;
extern unsigned long lastRadarStepMs;
extern String        mapStatus;
extern String        metarStatus;
extern String        radarStatus;

// Telemetry Buffers & Network Counters
extern HistoryBuffer      hist;
extern Tab5BatteryHistory batHist;
extern unsigned long      lastBatSampleMs;
extern uint32_t           udpPktsThisMin;
extern uint32_t           udpPktsTotal;
extern uint32_t           udpPktsLastMin;
extern portMUX_TYPE       netMux;
extern uint32_t           tcpPktsThisMin;
extern uint32_t           tcpPktsTotal;
extern uint32_t           tcpPktsLastMin;

// Live Weather, Alerts & Chime State
extern TempestData   wx;
extern OfficialAlert activeAlerts[MAX_ALERTS];
extern int           activeAlertCount;
extern String        alertStatusMsg;
extern String        lastNotifiedAlertId;
extern unsigned long lastAlertsFetchMs;
extern volatile bool alertsFetching;
extern volatile bool forceAlertsRefresh;

extern int           pendingChimeType;
extern unsigned long lastStrikeChimeMs;
extern uint16_t      chimeFreqs[3];
extern uint16_t      chimeDurs[3];
extern uint16_t      chimeGaps[3];
extern int           chimeStepCount;
extern int           chimeStepIdx;
extern unsigned long chimeNextMs;

// Synchronization & Redraw Flags
extern SemaphoreHandle_t wxMutex;
extern volatile bool     forecastFetching;
extern volatile bool     forceForecastRefresh;
extern unsigned long     lastDrawMs;
extern volatile bool     needsRedraw;
extern volatile bool     needsWindRedraw;
extern volatile bool     needsClockSecRedraw;
extern volatile bool     needsRadarRedraw;

// Astro & 12-Month Records State
extern SolarInfo     solarInfo;
extern LunarInfo     lunarInfo;
extern long          lastAstroCalcMin;
extern double        lastAstroLat;
extern double        lastAstroLon;

extern MonthlyRecord monthlyRecs[RECORD_MONTHS];
extern bool          recordsReady;
extern volatile bool recordsFetching;
extern volatile bool forceRecordsRefresh;
extern bool          monthlyRecordsDirty;
extern unsigned long lastRecordsFetchMs;
extern unsigned long lastRecordsSaveMs;
extern String        recordsStatus;
extern String        screenshotStatus;
extern uint8_t*      vlwFontBuf[UI_FONT_COUNT];
extern int           smoothFontsLoaded;

// ================= SHARED HELPER FUNCTIONS =================
void        recordTcpPackets(int payloadBytes, bool newConn = true);
bool        isWifiReady();
bool        isStationConfigured();
const char* wifiStatusText(wl_status_t st);
const char* degreesToCardinal(int deg);
float       calcDewPointC(float tempC, float rh);
float       calcFeelsLikeC(float tempC, float rh, float windMs);
float       calcSeaLevelPressure(float stationMb, float tempC, float elevM);
float       displayTemp(float c);
float       displayWind(float ms);
float       displayRain(float mm);
float       displayPress(float mb);
uint32_t    uvColor(float uv);
const char* uvLabel(float uv);
void        formatTimeAgo(char* buf, size_t sz, int mins);
void        latLonToWorldPx(double lat, double lon, int z, double& pxX, double& pxY);

#endif // M5TAB5_APP_STATE_H_GUARD
