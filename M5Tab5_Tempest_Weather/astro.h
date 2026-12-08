#pragma once
#ifndef M5TAB5_ASTRO_H_GUARD
#define M5TAB5_ASTRO_H_GUARD

#include "app_state.h"

double      astroToDays(double utcSec);
double      astroRA(double l, double b);
double      astroDec(double l, double b);
double      astroSidereal(double d, double lw);
double      astroAzimuthDeg(double H, double phi, double dec);
double      astroAltRad(double H, double phi, double dec);
double      astroRefractionRad(double hRad);
void        astroSunCoords(double d, double& ra, double& dec, double& distAU, double& eotMin);
void        astroSunPos(double utcSec, double lat, double lon,
                        double& geomAltDeg, double& appAltDeg, double& azDeg,
                        double& decDeg, double& distAU, double& eotMin);
void        astroMoonCoords(double d, double& ra, double& dec, double& distKm);
void        astroMoonPos(double utcSec, double lat, double lon,
                         double& appAltDeg, double& azDeg, double& distKm);
void        astroMoonIllum(double utcSec, double& frac, double& phase, double& angleDeg);
const char* getMoonPhaseName(float phase);
const char* getFullMoonTraditionalName(int month0to11);
void        formatSecOfDayHHMM(int secOfDay, char* buf, size_t sz);
void        formatDurationHM(int totalSec, char* buf, size_t sz);
void        findNextMoonPhase(double utcNow, double targetPhase, time_t& outUtc, float& outDays);
void        updateAstroData();

#endif // M5TAB5_ASTRO_H_GUARD
