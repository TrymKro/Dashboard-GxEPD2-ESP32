/*
 * Dashboard.ino  –  E-paper weather dashboard for ESP32 + GxEPD2
 * @author TrymKro
 *
 * Displays:
 *   - 64pt clock + 24pt date (top-left)
 *   - Current weather from MET Norway nowcast (top-right)
 *   - 4-column forecast at 06:00 / 12:00 / 16:00 / 20:00 local (bottom)
 *
 * Schedule:
 *   Clock  – every minute (partial update, ~200 ms precision)
 *   Weather – at HH:00 / :15 / :30 / :45 (full redraw)
 *   Forecast – at 06:00 / 12:00 / 16:00 / 20:00 (full redraw)
 *
 * ── Before uploading ──
 *  1. Create or edit secrets.h:  #define ssid "your_wifi" / #define password "your_pass"
 *  2. Set your location in config.h:  CITY_NAME, LAT, LON, gmtOffset_sec
 */

#include "config/config.h"
#include "display/display.h"
#include "network/network.h"
#include "secrets.h"

/* ─────────────────────────────────────────────
 *   setup()  –  runs once on boot
 * ───────────────────────────────────────────── */

void setup() {
  Serial.begin(115200);

  // --- WiFi ---
  WiFi.begin(ssid, password);
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 40) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  Serial.println();

  // --- NTP ---
  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
  struct tm timeinfo;
  attempts = 0;
  while (!getLocalTime(&timeinfo) && attempts < 20) {
    delay(500);
    Serial.print("t");
    attempts++;
  }
  Serial.println();

  // --- Display ---
  display.init(115200, true, 2, false);
  display.setRotation(0);
  display.setFont(&MainFont);
  display.setTextColor(GxEPD_BLACK);

  // --- Initial data ---
  fetchWeather();
  fetchForecast();
  drawFullScreen();
}

/* ─────────────────────────────────────────────
 *   loop()  –  runs continuously
 *
 *   Clock aligned to real-time minute changes.
 *   Weather and forecast synchronised to clock
 *   boundaries so updates are predictable.
 * ───────────────────────────────────────────── */

void loop() {
  struct tm timeinfo;
  static int lastDisplayedMinute = -1;
  static int lastWeatherMinute   = -1;
  static int lastForecastHour    = -1;
  static int lastMidnightDay     = -1;

  if (!getLocalTime(&timeinfo)) { delay(200); return; }

  int minute = timeinfo.tm_min;
  int hour   = timeinfo.tm_hour;

  // ── Clock: update every minute ──
  if (minute != lastDisplayedMinute) {
    lastDisplayedMinute = minute;
    updateClockArea(timeinfo);
  }

  // ── Full-screen refresh at midnight (clear ghosting) ──
  if (hour == 0 && minute == 0 && timeinfo.tm_mday != lastMidnightDay) {
    lastMidnightDay = timeinfo.tm_mday;
    drawFullScreen();
  }

  // ── Weather: synchronised to HH:[00,15,30,45] ──
  if (minute % 15 == 0 && minute != lastWeatherMinute) {
    lastWeatherMinute = minute;
    if (fetchWeather()) {
      drawFullScreen();
    }
  }

  // ── Forecast: synchronised to [06:00, 12:00, 16:00, 20:00] ──
  if (minute == 0 &&
      (hour == 6 || hour == 12 || hour == 16 || hour == 20) &&
      hour != lastForecastHour) {
    lastForecastHour = hour;
    if (fetchForecast()) {
      drawFullScreen();
    }
  }

  delay(200);
}
