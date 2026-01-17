/*
   Copyright (C) 2026

   Dashboard Meteo M5Paper v3.0
   Weather + Rain Radar + STIB Bus Times

   Features:
   - OpenWeatherMap current + hourly + daily forecast
   - Buienradar rain forecast (2 hours)
   - STIB real-time bus times (HERMES stop)
   - Multi-tier refresh:
     - Bus + Rain: every 5 minutes (partial refresh)
     - Weather: every 1 hour (full refresh)
   - Departure mode: button = 1 min refresh for 15 min
*/

#include <M5EPD.h>
#include "Config.h"
#include "Data.h"
#include "Display.h"
#include "Battery.h"
#include "EPD.h"
#include "EPDWifi.h"
#include "Moon.h"
#include "SHT30.h"
#include "RTCTime.h"
#include "Utils.h"
#include "Weather.h"

// RTC memory - persists across deep sleep
RTC_DATA_ATTR uint32_t lastWeatherRefresh = 0;     // Epoch time of last weather API call
RTC_DATA_ATTR uint32_t lastFullScreenRefresh = 0;  // Epoch time of last full screen refresh
RTC_DATA_ATTR bool     departureMode = false;      // True = refresh every minute
RTC_DATA_ATTR uint32_t departureModeStart = 0;     // When departure mode started
RTC_DATA_ATTR uint32_t bootCount = 0;              // Boot counter for debugging

// Refresh intervals (seconds)
#define INTERVAL_BUS_RAIN      300   // 5 minutes - bus + rain
#define INTERVAL_WEATHER      3600   // 1 hour - weather API
#define INTERVAL_DEPARTURE      60   // 1 minute - departure mode
#define DEPARTURE_MODE_DURATION 900  // 15 minutes

MyData         myData;
WeatherDisplay myDisplay(myData);

// Forward declarations
void FetchBusRainData();
void FetchAllData();
uint32_t GetCurrentEpoch();

void setup()
{
   Serial.begin(115200);
   bootCount++;
   Serial.printf("\n\n=== M5Paper Weather Dashboard v3.0 (boot #%d) ===\n", bootCount);

   uint32_t currentTime = 0;
   bool needWeatherRefresh = false;
   bool needFullScreenRefresh = false;
   bool buttonPressed = WokeFromButton();

   // Check wake-up cause
   if (buttonPressed) {
      Serial.println("Wake: BUTTON pressed");
      // Toggle departure mode on button press
      if (!departureMode) {
         departureMode = true;
         departureModeStart = 0; // Will be set after we get time
         Serial.println("DEPARTURE MODE ACTIVATED - 1 min refresh for 15 min");
      }
   } else {
      Serial.println("Wake: TIMER");
   }

   // Check if departure mode should end (will verify after getting time)

   // Initialize display (don't clear for partial refresh)
   bool firstBoot = (bootCount == 1 || lastWeatherRefresh == 0);
   InitEPD(firstBoot);  // Only clear on first boot

   // Initialize external button (M5 Mini Button Unit on G25/G32)
   // Works gracefully if not connected (INPUT_PULLUP keeps it HIGH)
   InitExternalButton();

   // Get local sensor data first
   GetBatteryValues(myData);
   GetSHT30Values(myData);
   GetMoonValues(myData);

   if (!StartWiFi(myData.wifiRSSI)) {
      Serial.println("WiFi failed - going back to sleep");
      ShutdownEPD(INTERVAL_BUS_RAIN);
      return;
   }

   // Determine what needs refreshing
   currentTime = GetCurrentEpoch();
   Serial.printf("Current epoch: %d\n", currentTime);
   Serial.printf("Last weather refresh: %d (%d sec ago)\n",
                 lastWeatherRefresh, currentTime - lastWeatherRefresh);

   // Set departure mode start time if just activated
   if (departureMode && departureModeStart == 0) {
      departureModeStart = currentTime;
   }

   // Check if departure mode should end
   if (departureMode && (currentTime - departureModeStart > DEPARTURE_MODE_DURATION)) {
      departureMode = false;
      Serial.println("DEPARTURE MODE ENDED");
   }

   // Decide what to refresh
   if (firstBoot || (currentTime - lastWeatherRefresh >= INTERVAL_WEATHER)) {
      needWeatherRefresh = true;
      needFullScreenRefresh = true;
   }

   // Force full refresh on button - also fetch weather for complete display
   if (buttonPressed) {
      needFullScreenRefresh = true;
      needWeatherRefresh = true;  // Always fetch weather on button press
   }

   // Fetch data
   if (needWeatherRefresh) {
      Serial.println("=== FULL REFRESH (weather + bus + rain) ===");
      FetchAllData();
      lastWeatherRefresh = currentTime;
   } else {
      Serial.println("=== PARTIAL REFRESH (bus + rain only) ===");
      FetchBusRainData();
   }

   StopWiFi();

   // Update display
   if (needFullScreenRefresh || firstBoot) {
      Serial.println("Full screen update");
      myDisplay.Show();
      lastFullScreenRefresh = currentTime;
   } else {
      Serial.println("Partial screen update (bus + rain)");
      myDisplay.ShowPartial();
   }

   // Determine next wake interval
   int sleepInterval;
   if (departureMode) {
      sleepInterval = INTERVAL_DEPARTURE;
      Serial.printf("Departure mode: sleeping %d seconds\n", sleepInterval);
   } else {
      sleepInterval = INTERVAL_BUS_RAIN;
      Serial.printf("Normal mode: sleeping %d seconds\n", sleepInterval);
   }

   ShutdownEPD(sleepInterval);
}

void loop()
{
   // Never reached due to deep sleep
}

// Get current epoch time from RTC
uint32_t GetCurrentEpoch()
{
   rtc_time_t time;
   rtc_date_t date;
   M5.RTC.getTime(&time);
   M5.RTC.getDate(&date);

   struct tm t;
   t.tm_year = date.year - 1900;
   t.tm_mon = date.mon - 1;
   t.tm_mday = date.day;
   t.tm_hour = time.hour;
   t.tm_min = time.min;
   t.tm_sec = time.sec;

   return mktime(&t);
}

// Fetch only bus and rain data (fast, frequent)
void FetchBusRainData()
{
   Serial.println("Fetching Buienradar data...");
   if (myData.rainForecast.Get()) {
      Serial.println("Buienradar OK");
   } else {
      Serial.println("Buienradar FAILED");
   }

   Serial.println("Fetching STIB data...");
   if (myData.busData.Get()) {
      myData.busData.Dump();
   } else {
      Serial.println("STIB FAILED");
   }
}

// Fetch all data from APIs (hourly)
void FetchAllData()
{
   Serial.println("Fetching OpenWeatherMap data...");
   if (myData.weather.Get()) {
      SetRTCDateTime(myData);
      Serial.println("Weather data OK");
   } else {
      Serial.println("Weather data FAILED");
   }

   FetchBusRainData();

   // Dump all data
   myData.Dump();
}
