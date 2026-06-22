/*
 * config.h
 * @author TrymKro
 *
 * All user-configurable settings and shared data structures.
 *
 * ── You need to fill in ──
 *  1. secrets.h — WiFi SSID and password (already separate, don't touch)
 *  2. CITY_NAME — displayed on the dashboard
 *  3. LAT / LON — coordinates for MET Norway weather API
 *  4. gmtOffset_sec / daylightOffset_sec — your timezone offset
 */

#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

#ifndef NAN
#define NAN (0.0f / 0.0f)
#endif

/* ───────────── User settings ───────────── */

/** City name shown in the top-right weather panel. */
#define CITY_NAME "YourCity"

/** NTP server for clock synchronisation. */
extern const char* ntpServer;

/**
 * Timezone configuration.
 *
 * gmtOffset_sec:  standard time offset from UTC in seconds.
 *                 Norway (CET) = 3600 (UTC+1).
 *
 * daylightOffset_sec: additional offset when DST is active.
 *                     Norway (CEST) = 3600 (added automatically
 *                     when tm_isdst > 0).
 */
extern const long  gmtOffset_sec;
extern const int   daylightOffset_sec;

/** Coordinates for the MET Norway weather API (decimal degrees). */
extern const float LAT;
extern const float LON;

/* ───────────── Data structures ───────────── */

/** Current-weather fields from nowcast/2.0/complete. */
struct WeatherData {
  float  temperature   = NAN;
  int    humidity      = -1;
  float  windSpeed     = NAN;
  int    windDirection = -1;
  float  pressure      = NAN;
  float  rain          = NAN;
  String symbolCode    = "";
  String tempUnit      = "°C";
  String windUnit      = "m/s";
  String rainUnit      = "mm";
};

extern WeatherData currentWeather;

/** One forecast slot for the 4-column layout. */
struct ForecastEntry {
  int    hour        = -1;     // local hour (0-23)
  float  temperature = NAN;
  String symbolCode  = "";
  float  rain        = NAN;
};

extern ForecastEntry forecast[4];

#endif
