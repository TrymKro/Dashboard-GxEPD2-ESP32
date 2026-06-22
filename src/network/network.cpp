/*
 * network.cpp
 * @author TrymKro
 *
 * Fetches weather and forecast data from MET Norway APIs.
 *
 * Both endpoints are queried with a JSON filter so only the
 * fields we need are kept in the deserialised document, keeping
 * heap usage low (≈1.3 KB for weather, ≈32 KB for forecast).
 *
 * ── You may want to update ──
 *   - USER_AGENT (replace the GitHub URL with your own)
 *   - targetHours[] in fetchForecast() if you want different
 *     forecast slot times than [06, 12, 16, 20]
 */

#include "network.h"
#include "display/display.h"

const String USER_AGENT = "DashboardESP32/1.0 (ESP32; +https://github.com/TrymKro/Dashboard-GxEPD2-ESP32)";

static bool ensureWiFi() {
  for (int r = 0; r < 5; r++) {
    if (WiFi.status() == WL_CONNECTED) return true;
    WiFi.reconnect();
    delay(500);
  }
  return WiFi.status() == WL_CONNECTED;
}

bool fetchWeather() {
  if (!ensureWiFi()) return false;

  HTTPClient http;
  String url = "https://api.met.no/weatherapi/nowcast/2.0/complete?lat=";
  url += String(LAT, 3);
  url += "&lon=";
  url += String(LON, 3);

  http.begin(url);
  http.setUserAgent(USER_AGENT);
  http.addHeader("Accept", "application/json");

  int code = http.GET();
  if (code != 200) {
    Serial.printf("Weather HTTP error: %d\n", code);
    http.end();
    return false;
  }

  String raw = http.getString();
  http.end();
  if (raw.length() == 0) {
    Serial.println("Weather: empty response");
    return false;
  }

  StaticJsonDocument<512> filter;
  filter["properties"]["timeseries"][0]["data"]["instant"]["details"]["air_temperature"] = true;
  filter["properties"]["timeseries"][0]["data"]["instant"]["details"]["relative_humidity"] = true;
  filter["properties"]["timeseries"][0]["data"]["instant"]["details"]["wind_speed"] = true;
  filter["properties"]["timeseries"][0]["data"]["instant"]["details"]["wind_from_direction"] = true;
  filter["properties"]["timeseries"][0]["data"]["instant"]["details"]["air_pressure_at_sea_level"] = true;
  filter["properties"]["timeseries"][0]["data"]["next_1_hours"]["summary"]["symbol_code"] = true;
  filter["properties"]["timeseries"][0]["data"]["next_1_hours"]["details"]["precipitation_amount"] = true;
  filter["properties"]["meta"]["units"]["air_temperature"] = true;
  filter["properties"]["meta"]["units"]["precipitation_amount"] = true;
  filter["properties"]["meta"]["units"]["wind_speed"] = true;

  DynamicJsonDocument doc(1280);
  DeserializationError err = deserializeJson(doc, raw, DeserializationOption::Filter(filter));

  if (err) {
    Serial.printf("Weather JSON parse error: %s\n", err.c_str());
    return false;
  }

  JsonObject units = doc["properties"]["meta"]["units"];
  if (!units.isNull()) {
    String tu = units["air_temperature"] | "";
    if (tu == "celsius") currentWeather.tempUnit = "°C";
    else if (tu == "fahrenheit") currentWeather.tempUnit = "°F";
    else if (tu != "") currentWeather.tempUnit = tu;
    String wu = units["wind_speed"] | "";
    if (wu != "") currentWeather.windUnit = wu;
    String ru = units["precipitation_amount"] | "";
    if (ru != "") currentWeather.rainUnit = ru;
  }

  JsonObject entry = doc["properties"]["timeseries"][0];
  if (entry.isNull()) {
    Serial.println("No weather data in response");
    return false;
  }

  JsonObject details = entry["data"]["instant"]["details"];

  if (!details["air_temperature"].isNull()) currentWeather.temperature = details["air_temperature"];
  if (!details["relative_humidity"].isNull()) currentWeather.humidity = details["relative_humidity"];
  if (!details["wind_speed"].isNull()) currentWeather.windSpeed = details["wind_speed"];
  if (!details["wind_from_direction"].isNull()) currentWeather.windDirection = details["wind_from_direction"];
  if (!details["air_pressure_at_sea_level"].isNull()) currentWeather.pressure = details["air_pressure_at_sea_level"];

  if (entry["data"]["next_1_hours"]["summary"]["symbol_code"].is<const char*>()) {
    currentWeather.symbolCode = entry["data"]["next_1_hours"]["summary"]["symbol_code"].as<String>();
  }

  if (!entry["data"]["next_1_hours"]["details"]["precipitation_amount"].isNull()) {
    currentWeather.rain = entry["data"]["next_1_hours"]["details"]["precipitation_amount"];
  }

  Serial.println("Weather updated");
  return true;
}

bool fetchForecast() {
  if (!ensureWiFi()) return false;

  HTTPClient http;
  String url = "https://api.met.no/weatherapi/locationforecast/2.0/compact?lat=";
  url += String(LAT, 3);
  url += "&lon=";
  url += String(LON, 3);

  http.begin(url);
  http.setTimeout(30000);
  http.setUserAgent(USER_AGENT);
  http.addHeader("Accept", "application/json");

  int code = http.GET();
  if (code != 200) {
    Serial.printf("Forecast HTTP error: %d\n", code);
    http.end();
    return false;
  }
  Serial.printf("Forecast Content-Length: %d\n", http.getSize());

  String raw = http.getString();
  http.end();
  Serial.printf("Forecast response: %d bytes\n", raw.length());
  if (raw.length() == 0) {
    Serial.println("Forecast: empty response");
    return false;
  }

  StaticJsonDocument<768> filter;
  JsonObject fProps = filter.createNestedObject("properties");
  JsonObject fMeta = fProps.createNestedObject("meta");
  JsonObject fUnits = fMeta.createNestedObject("units");
  fUnits["air_temperature"] = true;
  JsonArray fTimeseries = fProps.createNestedArray("timeseries");
  JsonObject fEntry = fTimeseries.createNestedObject();
  fEntry["time"] = true;
  JsonObject fData = fEntry.createNestedObject("data");
  JsonObject fInstant = fData.createNestedObject("instant");
  JsonObject fDetails = fInstant.createNestedObject("details");
  fDetails["air_temperature"] = true;
  JsonObject fNext1h = fData.createNestedObject("next_1_hours");
  fNext1h["summary"]["symbol_code"] = true;
  fNext1h["details"]["precipitation_amount"] = true;

  DynamicJsonDocument doc(32768);
  DeserializationError err = deserializeJson(doc, raw, DeserializationOption::Filter(filter));

  if (err) {
    Serial.printf("Forecast JSON error: %s\n", err.c_str());
    return false;
  }

  JsonObject units = doc["properties"]["meta"]["units"];
  if (!units.isNull()) {
    String tu = units["air_temperature"] | "";
    if (tu == "celsius") currentWeather.tempUnit = "°C";
    else if (tu == "fahrenheit") currentWeather.tempUnit = "°F";
    else if (tu != "") currentWeather.tempUnit = tu;
  }

  time_t now = time(nullptr);
  struct tm* t = localtime(&now);
  int utcOffset = gmtOffset_sec + (t->tm_isdst > 0 ? daylightOffset_sec : 0);
  int utcOffsetHours = utcOffset / 3600;

  const int targetHours[] = {6, 12, 16, 20};
  int found = 0;

  JsonArray timeseries = doc["properties"]["timeseries"].as<JsonArray>();
  Serial.printf("Forecast timeseries entries: %d\n", timeseries.size());
  for (JsonVariant v : timeseries) {
    if (found >= 4) break;

    JsonObject entry = v.as<JsonObject>();
    const char* timeStr = entry["time"] | "";
    if (strlen(timeStr) < 13) continue;

    int utcH = (timeStr[11] - '0') * 10 + (timeStr[12] - '0');
    int localH = (utcH + utcOffsetHours) % 24;
    if (localH < 0) localH += 24;

    Serial.printf("  UTC %02d:00 -> local %02d:00\n", utcH, localH);

    bool match = false;
    for (int th : targetHours) {
      if (localH == th) { match = true; break; }
    }
    if (!match) continue;

    int ey = (timeStr[0] - '0') * 1000 + (timeStr[1] - '0') * 100 + (timeStr[2] - '0') * 10 + (timeStr[3] - '0');
    int emo = (timeStr[5] - '0') * 10 + (timeStr[6] - '0');
    int ed = (timeStr[8] - '0') * 10 + (timeStr[9] - '0');
    int eh = utcH;
    time_t nowSecs = time(nullptr);
    struct tm* utcNow = gmtime(&nowSecs);
    int cy = utcNow->tm_year + 1900;
    int cmo = utcNow->tm_mon + 1;
    int cd = utcNow->tm_mday;
    int ch = utcNow->tm_hour;
    if (ey < cy) continue;
    if (ey == cy && emo < cmo) continue;
    if (ey == cy && emo == cmo && ed < cd) continue;
    if (ey == cy && emo == cmo && ed == cd && eh <= ch) continue;
    Serial.printf("  [future] %d-%02d-%02dT%02d:00Z\n", ey, emo, ed, eh);

    forecast[found].hour = localH;
    forecast[found].temperature = entry["data"]["instant"]["details"]["air_temperature"] | NAN;
    forecast[found].symbolCode = entry["data"]["next_1_hours"]["summary"]["symbol_code"] | "";
    forecast[found].rain = entry["data"]["next_1_hours"]["details"]["precipitation_amount"] | NAN;
    Serial.printf("  -> slot %d: %02d:00, %.1f C, %s, %.1f mm\n",
                  found, localH, forecast[found].temperature,
                  forecast[found].symbolCode.c_str(), forecast[found].rain);

    found++;
  }

  Serial.printf("Forecast updated (%d slots)\n", found);
  return found > 0;
}
