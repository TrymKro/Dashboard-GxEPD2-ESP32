#include <WiFi.h>
#include <time.h>
#include "secrets.h"
#include <GxEPD2_BW.h>
#include "GxEPD2_display_selection.h"
#include "Serif24pt.h"

// NTP Server settings
const char* ntpServer = "pool.ntp.org";
const long  gmtOffset_sec = 3600; // Adjust for your timezone
const int   daylightOffset_sec = 3600;

void setup() {
  Serial.begin(115200);
  
  // WiFi Connection
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  // Get time from NTP
  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);

  // Initialize display
  display.init(115200, true, 2, false);
  display.setRotation(0);
  display.setFont(&Font);
  display.setTextColor(GxEPD_BLACK);
  
  // Initial Full Refresh
  updateClock(true);
}

void updateClock(bool fullRefresh) {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) return;

  char timeStr[6];
  strftime(timeStr, sizeof(timeStr), "%H:%M", &timeinfo);

  if (fullRefresh) {
    display.setFullWindow();
    display.firstPage();
    do {
      display.fillScreen(GxEPD_WHITE);
      display.setCursor(50, 100);
      display.print(timeStr);
    } while (display.nextPage());
  } else {
    // Partial Update: Only refresh the area where time is printed
    display.setPartialWindow(50, 50, 150, 100); 
    display.firstPage();
    do {
      display.fillScreen(GxEPD_WHITE);
      display.setCursor(50, 100);
      display.print(timeStr);
    } while (display.nextPage());
  }
}

void loop() {
  static int lastMinute = -1;
  struct tm timeinfo;
  
  if (getLocalTime(&timeinfo)) {
    if (timeinfo.tm_min != lastMinute) {
      updateClock(false); // Perform partial update
      lastMinute = timeinfo.tm_min;
    }
  }
  delay(10000); // Check every 10 seconds
}