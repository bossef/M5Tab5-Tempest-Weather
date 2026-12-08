#include "astro.h"

static constexpr double ASTRO_RAD   = M_PI / 180.0;
static constexpr double ASTRO_DEG   = 180.0 / M_PI;
static constexpr double ASTRO_OBLIQ = 23.4397 * (M_PI / 180.0);

double astroToDays(double utcSec) {
  return (utcSec / 86400.0 - 0.5 + 2440588.0) - 2451545.0;
}

double astroRA(double l, double b) {
  return atan2(sin(l) * cos(ASTRO_OBLIQ) - tan(b) * sin(ASTRO_OBLIQ), cos(l));
}

double astroDec(double l, double b) {
  return asin(sin(b) * cos(ASTRO_OBLIQ) + cos(b) * sin(ASTRO_OBLIQ) * sin(l));
}

double astroSidereal(double d, double lw) {
  return ASTRO_RAD * (280.16 + 360.9856235 * d) - lw;
}

double astroAzimuthDeg(double H, double phi, double dec) {
  double az = atan2(sin(H), cos(H) * sin(phi) - tan(dec) * cos(phi));
  double deg = fmod(az * ASTRO_DEG + 180.0, 360.0);
  if (deg < 0.0) deg += 360.0;
  return deg;
}

double astroAltRad(double H, double phi, double dec) {
  double s = sin(phi) * sin(dec) + cos(phi) * cos(dec) * cos(H);
  if (s > 1.0) s = 1.0;
  if (s < -1.0) s = -1.0;
  return asin(s);
}

double astroRefractionRad(double hRad) {
  if (hRad < -0.02) return 0.0;
  double h = (hRad < 0.0) ? 0.0 : hRad;
  return 0.0002967 / tan(h + 0.00312536 / (h + 0.08901179));
}

void astroSunCoords(double d, double& ra, double& dec, double& distAU, double& eotMin) {
  double M = ASTRO_RAD * (357.5291 + 0.98560028 * d);
  double C = ASTRO_RAD * (1.9148 * sin(M) + 0.02 * sin(2.0 * M) + 0.0003 * sin(3.0 * M));
  double P = ASTRO_RAD * 102.9372;
  double L = M + C + P + M_PI;

  ra     = astroRA(L, 0.0);
  dec    = astroDec(L, 0.0);
  distAU = 1.00014 - 0.01671 * cos(M) - 0.00014 * cos(2.0 * M);

  double L0 = fmod(280.460 + 0.9856474 * d, 360.0);
  if (L0 < 0.0) L0 += 360.0;
  double raDeg = fmod(ra * ASTRO_DEG, 360.0);
  if (raDeg < 0.0) raDeg += 360.0;
  double diff = fmod(L0 - raDeg + 540.0, 360.0) - 180.0;
  eotMin = 4.0 * diff;
}

void astroSunPos(double utcSec, double lat, double lon,
                 double& geomAltDeg, double& appAltDeg, double& azDeg,
                 double& decDeg, double& distAU, double& eotMin) {
  double lw  = -lon * ASTRO_RAD;
  double phi = lat * ASTRO_RAD;
  double d   = astroToDays(utcSec);
  double ra, dec;
  astroSunCoords(d, ra, dec, distAU, eotMin);
  double H = astroSidereal(d, lw) - ra;
  double hRad = astroAltRad(H, phi, dec);
  geomAltDeg = hRad * ASTRO_DEG;
  appAltDeg  = (hRad + astroRefractionRad(hRad)) * ASTRO_DEG;
  azDeg      = astroAzimuthDeg(H, phi, dec);
  decDeg     = dec * ASTRO_DEG;
}

void astroMoonCoords(double d, double& ra, double& dec, double& distKm) {
  double L = ASTRO_RAD * (218.316 + 13.176396 * d);
  double M = ASTRO_RAD * (134.963 + 13.064993 * d);
  double F = ASTRO_RAD * (93.272  + 13.229350 * d);
  double l = L + ASTRO_RAD * 6.289 * sin(M);
  double b = ASTRO_RAD * 5.128 * sin(F);
  distKm   = 385001.0 - 20905.0 * cos(M);
  ra       = astroRA(l, b);
  dec      = astroDec(l, b);
}

void astroMoonPos(double utcSec, double lat, double lon,
                  double& appAltDeg, double& azDeg, double& distKm) {
  double lw  = -lon * ASTRO_RAD;
  double phi = lat * ASTRO_RAD;
  double d   = astroToDays(utcSec);
  double ra, dec;
  astroMoonCoords(d, ra, dec, distKm);
  double H = astroSidereal(d, lw) - ra;
  double hRad = astroAltRad(H, phi, dec);
  appAltDeg = (hRad + astroRefractionRad(hRad)) * ASTRO_DEG;
  azDeg     = astroAzimuthDeg(H, phi, dec);
}

void astroMoonIllum(double utcSec, double& frac, double& phase, double& angleDeg) {
  double d = astroToDays(utcSec);
  double sRa, sDec, sDistAU, eot;
  astroSunCoords(d, sRa, sDec, sDistAU, eot);
  double mRa, mDec, mDist;
  astroMoonCoords(d, mRa, mDec, mDist);

  double sdist = 149598000.0;
  double cosPhi = sin(sDec) * sin(mDec) + cos(sDec) * cos(mDec) * cos(sRa - mRa);
  if (cosPhi > 1.0) cosPhi = 1.0;
  if (cosPhi < -1.0) cosPhi = -1.0;
  double phi = acos(cosPhi);
  double inc = atan2(sdist * sin(phi), mDist - sdist * cos(phi));
  double ang = atan2(cos(sDec) * sin(sRa - mRa),
                     sin(sDec) * cos(mDec) - cos(sDec) * sin(mDec) * cos(sRa - mRa));

  frac     = (1.0 + cos(inc)) / 2.0;
  phase    = 0.5 + 0.5 * inc * ((ang < 0.0) ? -1.0 : 1.0) / M_PI;
  angleDeg = ang * ASTRO_DEG;
}

const char* getMoonPhaseName(float phase) {
  if (phase < 0.03f || phase >= 0.97f) return tr("New Moon",        "Nouvelle Lune");
  if (phase < 0.22f)                   return tr("Waxing Crescent", "Premier Croissant");
  if (phase < 0.28f)                   return tr("First Quarter",   "Premier Quartier");
  if (phase < 0.47f)                   return tr("Waxing Gibbous",  "Gibbeuse Croiss.");
  if (phase < 0.53f)                   return tr("Full Moon",       "Pleine Lune");
  if (phase < 0.72f)                   return tr("Waning Gibbous",  "Gibbeuse Decroiss.");
  if (phase < 0.78f)                   return tr("Last Quarter",    "Dernier Quartier");
  return tr("Waning Crescent", "Dernier Croissant");
}

const char* getFullMoonTraditionalName(int month0to11) {
  static const char* namesEn[12] = {
    "Wolf Moon", "Snow Moon", "Worm Moon", "Pink Moon",
    "Flower Moon", "Strawberry Moon", "Buck Moon", "Sturgeon Moon",
    "Harvest Moon", "Hunter's Moon", "Beaver Moon", "Cold Moon"
  };
  static const char* namesFr[12] = {
    "Lune du Loup", "Lune des Neiges", "Lune des Vers", "Lune Rose",
    "Lune des Fleurs", "Lune des Fraises", "Lune du Cerf", "Lune Esturgeon",
    "Lune Moissons", "Lune Chasseur", "Lune du Castor", "Lune Froide"
  };
  int idx = constrain(month0to11, 0, 11);
  return useFrench ? namesFr[idx] : namesEn[idx];
}

void formatSecOfDayHHMM(int secOfDay, char* buf, size_t sz) {
  if (secOfDay < 0 || secOfDay >= 86400) {
    snprintf(buf, sz, "--:--");
    return;
  }
  int hh = secOfDay / 3600;
  int mm = (secOfDay % 3600) / 60;
  snprintf(buf, sz, "%02d:%02d", hh, mm);
}

void formatDurationHM(int totalSec, char* buf, size_t sz) {
  if (totalSec < 0) totalSec = 0;
  int hh = totalSec / 3600;
  int mm = (totalSec % 3600) / 60;
  snprintf(buf, sz, "%dh %02dm", hh, mm);
}

// Find next UTC timestamp when moon phase crosses targetPhase (0.0, 0.25, 0.5, 0.75)
void findNextMoonPhase(double utcNow, double targetPhase, time_t& outUtc, float& outDays) {
  double f, pNow, a;
  astroMoonIllum(utcNow, f, pNow, a);
  double diff = targetPhase - pNow;
  if (diff <= 0.005) diff += 1.0;

  double estUtc = utcNow + diff * 29.530588853 * 86400.0;
  // Refine with 6 Newton/secant-like iterations (accurate to a few minutes)
  for (int it = 0; it < 6; it++) {
    double pf, ph, pa;
    astroMoonIllum(estUtc, pf, ph, pa);
    double err = targetPhase - ph;
    if (err > 0.5)  err -= 1.0;
    if (err < -0.5) err += 1.0;
    estUtc += err * 29.530588853 * 86400.0;
  }
  outUtc  = (time_t)llround(estUtc);
  outDays = (float)((estUtc - utcNow) / 86400.0);
  if (outDays < 0.0f) outDays = 0.0f;
}

void updateAstroData() {
  time_t nowUtc = time(nullptr);
  if (nowUtc < 1700000000L || !wx.hasCoords) return;

  long curMin = (long)(nowUtc / 60L);
  if (curMin == lastAstroCalcMin &&
      fabs(wx.latitude - lastAstroLat) < 0.0005 &&
      fabs(wx.longitude - lastAstroLon) < 0.0005 &&
      solarInfo.valid && lunarInfo.valid) {
    return;
  }
  lastAstroCalcMin = curMin;
  lastAstroLat     = wx.latitude;
  lastAstroLon     = wx.longitude;

  double lat = wx.latitude;
  double lon = wx.longitude;
  double utc = (double)nowUtc;

  // --- 1. Live Solar & Lunar Positions ---
  double sGeom, sApp, sAz, sDec, sDistAU, sEot;
  astroSunPos(utc, lat, lon, sGeom, sApp, sAz, sDec, sDistAU, sEot);
  solarInfo.altDeg  = (float)sApp;
  solarInfo.azDeg   = (float)sAz;
  solarInfo.declDeg = (float)sDec;
  solarInfo.distAU  = (float)sDistAU;
  solarInfo.eotMin  = (float)sEot;

  double mApp, mAz, mDistKm;
  astroMoonPos(utc, lat, lon, mApp, mAz, mDistKm);
  lunarInfo.altDeg = (float)mApp;
  lunarInfo.azDeg  = (float)mAz;
  lunarInfo.distKm = (float)mDistKm;

  double mFrac, mPhase, mAng;
  astroMoonIllum(utc, mFrac, mPhase, mAng);
  lunarInfo.illumPct      = (float)(mFrac * 100.0);
  lunarInfo.phase         = (float)mPhase;
  lunarInfo.ageDays       = (float)(mPhase * 29.530588853);
  lunarInfo.phaseAngleDeg = (float)(mPhase * 360.0);
  lunarInfo.waxing        = (mPhase < 0.5);

  // --- 2. Local Calendar Day Scan (96 x 15-min intervals + bisection refinement) ---
  double localDayStartUtc = floor((utc + (double)tzOffsetSec) / 86400.0) * 86400.0 - (double)tzOffsetSec;

  auto sunGeomAltAt = [&](double tUtc) -> double {
    double g, a, az, dc, au, eo;
    astroSunPos(tUtc, lat, lon, g, a, az, dc, au, eo);
    return g;
  };
  auto moonAppAltAt = [&](double tUtc) -> double {
    double a, az, dk;
    astroMoonPos(tUtc, lat, lon, a, az, dk);
    return a;
  };

  auto findDayCrossings = [&](auto altFn, double baseUtc, double targetDeg, int& riseSec, int& setSec) {
    riseSec = -1;
    setSec  = -1;
    const double step = 900.0; // 15 min
    double prevT = baseUtc;
    double prevV = altFn(prevT) - targetDeg;
    for (int i = 1; i <= 96; i++) {
      double curT = baseUtc + i * step;
      double curV = altFn(curT) - targetDeg;
      if (prevV < 0.0 && curV >= 0.0 && riseSec < 0) {
        double lo = prevT, hi = curT;
        for (int b = 0; b < 9; b++) {
          double mid = 0.5 * (lo + hi);
          if (altFn(mid) - targetDeg < 0.0) lo = mid; else hi = mid;
        }
        riseSec = constrain((int)llround(0.5 * (lo + hi) - baseUtc), 0, 86399);
      } else if (prevV >= 0.0 && curV < 0.0 && setSec < 0) {
        double lo = prevT, hi = curT;
        for (int b = 0; b < 9; b++) {
          double mid = 0.5 * (lo + hi);
          if (altFn(mid) - targetDeg >= 0.0) lo = mid; else hi = mid;
        }
        setSec = constrain((int)llround(0.5 * (lo + hi) - baseUtc), 0, 86399);
      }
      prevT = curT;
      prevV = curV;
    }
  };

  // Sample 97-point elevation curves (every 15 min) & find peaks/nadirs
  double sMaxAlt = -999.0, sMinAlt = 999.0;
  int    sMaxIdx = 48,     sMinIdx = 0;
  double mMaxAlt = -999.0, mMinAlt = 999.0;
  int    mMaxIdx = 48;

  for (int i = 0; i <= 96; i++) {
    double tUtc = localDayStartUtc + i * 900.0;
    double g, a, az, dc, au, eo;
    astroSunPos(tUtc, lat, lon, g, a, az, dc, au, eo);
    solarInfo.altCurve[i] = (float)a;
    if (g > sMaxAlt) { sMaxAlt = g; sMaxIdx = i; }
    if (g < sMinAlt) { sMinAlt = g; sMinIdx = i; }

    double ma, maz, mdk;
    astroMoonPos(tUtc, lat, lon, ma, maz, mdk);
    lunarInfo.altCurve[i] = (float)ma;
    if (ma > mMaxAlt) { mMaxAlt = ma; mMaxIdx = i; }
    if (ma < mMinAlt) { mMinAlt = ma; }
  }

  // Refine Solar Noon & Nadir via ternary search around peak/trough
  auto refineExtremum = [&](auto altFn, double centerUtc, bool findMax, double& bestAlt) -> int {
    double lo = centerUtc - 900.0;
    double hi = centerUtc + 900.0;
    for (int it = 0; it < 10; it++) {
      double m1 = lo + (hi - lo) / 3.0;
      double m2 = hi - (hi - lo) / 3.0;
      double v1 = altFn(m1);
      double v2 = altFn(m2);
      if (findMax ? (v1 < v2) : (v1 > v2)) lo = m1; else hi = m2;
    }
    double mid = 0.5 * (lo + hi);
    bestAlt = altFn(mid);
    int sec = (int)llround(mid - localDayStartUtc);
    return (sec >= 0 && sec < 86400) ? sec : -1;
  };

  double noonAlt = 0.0, nadirAlt = 0.0, mPeakAlt = 0.0;
  solarInfo.solarNoonSec = refineExtremum(sunGeomAltAt, localDayStartUtc + sMaxIdx * 900.0, true,  noonAlt);
  solarInfo.nadirSec     = refineExtremum(sunGeomAltAt, localDayStartUtc + sMinIdx * 900.0, false, nadirAlt);
  solarInfo.noonAltDeg   = (float)noonAlt;

  // Solar horizon & twilight crossings (geometric altitude thresholds)
  findDayCrossings(sunGeomAltAt, localDayStartUtc, -0.833, solarInfo.sunriseSec,     solarInfo.sunsetSec);
  findDayCrossings(sunGeomAltAt, localDayStartUtc, -6.0,   solarInfo.civilDawnSec,   solarInfo.civilDuskSec);
  findDayCrossings(sunGeomAltAt, localDayStartUtc, -12.0,  solarInfo.nautDawnSec,    solarInfo.nautDuskSec);
  findDayCrossings(sunGeomAltAt, localDayStartUtc, -18.0,  solarInfo.astroDawnSec,   solarInfo.astroDuskSec);
  findDayCrossings(sunGeomAltAt, localDayStartUtc,  6.0,   solarInfo.goldenEndSec,   solarInfo.goldenStartSec);

  if (solarInfo.sunriseSec >= 0 && solarInfo.sunsetSec >= 0 && solarInfo.sunsetSec > solarInfo.sunriseSec) {
    solarInfo.dayLenSec = solarInfo.sunsetSec - solarInfo.sunriseSec;
    int ySr = -1, ySs = -1;
    findDayCrossings(sunGeomAltAt, localDayStartUtc - 86400.0, -0.833, ySr, ySs);
    if (ySr >= 0 && ySs >= 0 && ySs > ySr) {
      solarInfo.dayDeltaSec = solarInfo.dayLenSec - (ySs - ySr);
    } else {
      solarInfo.dayDeltaSec = 0;
    }
  } else {
    solarInfo.dayLenSec   = (sMaxAlt > -0.833) ? 86400 : 0;
    solarInfo.dayDeltaSec = 0;
  }

  // Lunar rise, set & transit
  findDayCrossings(moonAppAltAt, localDayStartUtc, 0.0, lunarInfo.moonriseSec, lunarInfo.moonsetSec);
  lunarInfo.transitSec    = refineExtremum(moonAppAltAt, localDayStartUtc + mMaxIdx * 900.0, true, mPeakAlt);
  lunarInfo.transitAltDeg = (float)mPeakAlt;
  lunarInfo.alwaysUp      = (mMinAlt > 0.0);
  lunarInfo.alwaysDown    = (mMaxAlt < 0.0);

  // Upcoming 4 major lunar phases
  findNextMoonPhase(utc, 0.0,  lunarInfo.nextNew.utcSec,    lunarInfo.nextNew.daysAway);
  findNextMoonPhase(utc, 0.25, lunarInfo.nextFirstQ.utcSec, lunarInfo.nextFirstQ.daysAway);
  findNextMoonPhase(utc, 0.50, lunarInfo.nextFull.utcSec,   lunarInfo.nextFull.daysAway);
  findNextMoonPhase(utc, 0.75, lunarInfo.nextLastQ.utcSec,  lunarInfo.nextLastQ.daysAway);

  solarInfo.valid = true;
  lunarInfo.valid = true;
}
