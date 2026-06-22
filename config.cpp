/*
 * config.cpp
 * @author TrymKro
 *
 * Definition of shared configuration constants.
 * Only included in one translation unit to avoid duplicate symbols.
 */

#include "config.h"

const char* ntpServer       = "pool.ntp.org";
const long  gmtOffset_sec      = 3600;
const int   daylightOffset_sec = 3600;
const float LAT = 0.0;
const float LON = 0.0;
