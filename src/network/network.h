/*
 * network.h
 * @author TrymKro
 *
 * MET Norway weather API fetch functions.
 *
 * Endpoints used:
 *   - nowcast/2.0/complete   → current conditions (instant + next_1_hours)
 *   - locationforecast/2.0/compact → 10-day forecast data
 *
 * Both apply a JSON filter at parse time to keep memory usage low.
 *
 * ── You may want to update ──
 *   - USER_AGENT string in network.cpp (your GitHub URL)
 */

#ifndef NETWORK_H
#define NETWORK_H

#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include "config/config.h"

/** Fetch current weather from nowcast/2.0/complete. Returns true on success. */
bool fetchWeather();

/** Fetch forecast from locationforecast/2.0/compact. Returns true on success. */
bool fetchForecast();

#endif
