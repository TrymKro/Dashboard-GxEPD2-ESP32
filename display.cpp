/*
 * display.cpp
 * @author TrymKro
 *
 * Implementation of all e-paper drawing routines.
 *
 * The `display` object is instantiated here by including
 * GxEPD2_display_selection.h (the only translation unit
 * that should include it to avoid multiple-definition errors).
 *
 * currentWeather and forecast live here; they are declared
 * `extern` in config.h so other translation units (network.cpp)
 * can read/write them via the linker.
 */

#include "display.h"
#include "GxEPD2_display_selection.h"

WeatherData currentWeather;
ForecastEntry forecast[4];

void drawWindArrow(int16_t cx, int16_t cy, int dirDeg, uint16_t color) {
  if (dirDeg < 0) return;
  int toDir = (dirDeg + 180) % 360;
  float rad = radians(toDir);
  int len = 28;
  int16_t tx = cx + sin(rad) * len;
  int16_t ty = cy - cos(rad) * len;
  display.drawLine(cx, cy, tx, ty, color);
  float ha = 0.5;
  int hl = 9;
  int16_t ax1 = tx - sin(rad - ha) * hl;
  int16_t ay1 = ty + cos(rad - ha) * hl;
  int16_t ax2 = tx - sin(rad + ha) * hl;
  int16_t ay2 = ty + cos(rad + ha) * hl;
  display.fillTriangle(tx, ty, ax1, ay1, ax2, ay2, color);
}

void drawIcon(int16_t x, int16_t y, const String& code) {
  if (code == "") return;
  int16_t idx = weather_icon_index(code.c_str());
  if (idx >= 0 && weather_icons[idx].bitmap != nullptr) {
    display.drawBitmap(x, y, weather_icons[idx].bitmap,
                       weather_icons[idx].width, weather_icons[idx].height,
                       GxEPD_BLACK);
  }
}

void drawTopLeft(struct tm& timeinfo) {
  char buf[32];
  int16_t xb, yb;
  uint16_t w, h;
  int cx = 200;

  strftime(buf, sizeof(buf), "%H:%M", &timeinfo);
  display.setFont(&ClockFont);
  display.getTextBounds(buf, 0, 0, &xb, &yb, &w, &h);
  display.setCursor(cx - w / 2, 125);
  display.print(buf);

  strftime(buf, sizeof(buf), "%A %d. %B %Y", &timeinfo);
  display.setFont(&MainFont);
  display.getTextBounds(buf, 0, 0, &xb, &yb, &w, &h);
  display.setCursor(cx - w / 2, 165);
  display.print(buf);
}

void drawTopRight() {
  if (isnan(currentWeather.temperature)) return;
  char buf[64];

  drawIcon(420, 25, currentWeather.symbolCode);

  snprintf(buf, sizeof(buf), "%.1f%s", currentWeather.temperature, currentWeather.tempUnit.c_str());
  display.setCursor(500, 70);
  display.print(buf);

  display.setCursor(620, 70);
  display.print(CITY_NAME);

  drawWindArrow(425, 125, currentWeather.windDirection, GxEPD_BLACK);
  if (!isnan(currentWeather.windSpeed)) {
    display.setCursor(455, 125);
    snprintf(buf, sizeof(buf), "%.1f %s", currentWeather.windSpeed, currentWeather.windUnit.c_str());
    display.print(buf);
  }

  if (currentWeather.humidity >= 0) {
    display.setCursor(420, 165);
    snprintf(buf, sizeof(buf), "Humidity: %d%%", currentWeather.humidity);
    display.print(buf);
  }

  if (!isnan(currentWeather.rain) && currentWeather.rain > 0.01f) {
    display.setCursor(420, 205);
    snprintf(buf, sizeof(buf), "Rain: %.1f %s", currentWeather.rain, currentWeather.rainUnit.c_str());
    display.print(buf);
  }
}

void drawForecast() {
  int colW = 200;
  char buf[32];
  int16_t xb, yb;
  uint16_t w, h;

  if (forecast[0].hour < 0) {
    display.setCursor(30, 280);
    display.print("Loading forecast...");
    return;
  }

  for (int i = 0; i < 4; i++) {
    if (forecast[i].hour < 0) continue;
    int cx = i * colW + colW / 2;

    snprintf(buf, sizeof(buf), "%02d:00", forecast[i].hour);
    display.getTextBounds(buf, 0, 0, &xb, &yb, &w, &h);
    display.setCursor(cx - w / 2, 290);
    display.print(buf);

    drawIcon(cx - 32, 305, forecast[i].symbolCode);

    if (!isnan(forecast[i].temperature)) {
      snprintf(buf, sizeof(buf), "%.1f%s", forecast[i].temperature, currentWeather.tempUnit.c_str());
      display.getTextBounds(buf, 0, 0, &xb, &yb, &w, &h);
      display.setCursor(cx - w / 2, 400);
      display.print(buf);
    }

    if (!isnan(forecast[i].rain) && forecast[i].rain > 0.01f) {
      snprintf(buf, sizeof(buf), "%.1f mm", forecast[i].rain);
      display.getTextBounds(buf, 0, 0, &xb, &yb, &w, &h);
      display.setCursor(cx - w / 2, 440);
      display.print(buf);
    }
  }
}

void drawFullScreen() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) return;

  display.setFullWindow();
  display.firstPage();
  do {
    display.fillScreen(GxEPD_WHITE);
    display.drawFastHLine(0, 243, 800, GxEPD_BLACK);
    drawTopLeft(timeinfo);
    drawTopRight();
    drawForecast();
  } while (display.nextPage());
}

void updateClockArea(struct tm& timeinfo) {
  display.setPartialWindow(20, 15, 270, 160);
  display.firstPage();
  do {
    display.fillScreen(GxEPD_WHITE);
    drawTopLeft(timeinfo);
  } while (display.nextPage());
}
