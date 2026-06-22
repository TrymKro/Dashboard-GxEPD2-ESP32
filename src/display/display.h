/*
 * display.h
 * @author TrymKro
 *
 * E-paper drawing functions for the dashboard layout.
 *
 * Layout:
 *   Top-left quadrant   – clock (64pt) + date (24pt), centred at x=200
 *   Top-right quadrant  – weather icon, temperature, city, wind, humidity, rain
 *   Bottom half          – 4-column forecast (06:00, 12:00, 16:00, 20:00 local)
 *
 * The `display` object is defined in GxEPD2_display_selection.h
 * (instantiated in display.cpp).
 */

#ifndef DISPLAY_H
#define DISPLAY_H

#include <Arduino.h>
#include <time.h>
#include <GxEPD2_BW.h>
#include "config/config.h"
#include "Serif24pt.h"
#include "Serif64pt.h"
#include "weathericons.h"

extern GxEPD2_BW<GxEPD2_750_GDEY075T7, GxEPD2_750_GDEY075T7::HEIGHT> display;

/** Draw a wind-direction arrow from (cx,cy) pointing in `dirDeg` (meteorological degrees). */
void drawWindArrow(int16_t cx, int16_t cy, int dirDeg, uint16_t color);

/** Draw a 64×64 Yr weather icon at (x,y) looked up by symbol code. */
void drawIcon(int16_t x, int16_t y, const String& code);

/** Draw the 64pt clock and 24pt date centred in the top-left quadrant. */
void drawTopLeft(struct tm& timeinfo);

/** Draw the current-weather panel (icon, temp, city, wind, humidity, rain). */
void drawTopRight();

/** Draw the 4-column forecast (time, icon, temp, rain). */
void drawForecast();

/** Full-screen redraw: white background, separator line, all panels. */
void drawFullScreen();

/** Partial update of the clock/date area (white fill → content). */
void updateClockArea(struct tm& timeinfo);

#endif
