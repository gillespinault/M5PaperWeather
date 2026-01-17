/*
   Copyright (C) 2026

   Dashboard Meteo M5Paper - Buienradar rain forecast
*/
/**
  * @file Buienradar.h
  *
  * Class for fetching rain forecast data from Buienradar API.
  * Returns precipitation forecast for the next 2 hours in 5-minute intervals.
  */
#pragma once
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include "Config.h"

#define RAIN_FORECAST_POINTS 24  // 2 hours at 5-minute intervals

/**
  * Class for reading rain forecast from Buienradar.
  * Data format: "value|HH:MM" where value is 0-255 (rain intensity)
  */
class Buienradar
{
public:
   int  rainValues[RAIN_FORECAST_POINTS];   // Rain intensity (0-255, 0=no rain)
   int  rainTimes[RAIN_FORECAST_POINTS];    // Minutes from now
   int  rainCount;                          // Number of valid data points
   int  maxRainValue;                       // Maximum rain value in forecast
   int  peakRainMinutes;                    // Minutes until peak rain

   Buienradar() {
      Clear();
   }

   void Clear() {
      memset(rainValues, 0, sizeof(rainValues));
      memset(rainTimes, 0, sizeof(rainTimes));
      rainCount = 0;
      maxRainValue = 0;
      peakRainMinutes = -1;
   }

   // Convert Buienradar value (0-255) to mm/h
   // Formula: mm/h = 10^((value-109)/32)
   float ValueToMmPerHour(int value) {
      if (value == 0) return 0.0;
      return pow(10.0, (value - 109.0) / 32.0);
   }

   // Fetch rain forecast from Buienradar API
   bool Get() {
      WiFiClientSecure client;
      HTTPClient http;

      client.setInsecure();  // Skip certificate verification

      String url = "https://";
      url += BUIENRADAR_SRV;
      url += "/getrr.php?lat=" + String(LATITUDE, 2);
      url += "&lon=" + String(LONGITUDE, 2);

      Serial.printf("Buienradar: %s\n", url.c_str());

      http.begin(client, url);
      http.setTimeout(10000);
      http.setFollowRedirects(HTTPC_FORCE_FOLLOW_REDIRECTS);
      int httpCode = http.GET();

      Serial.printf("Buienradar HTTP code: %d\n", httpCode);

      if (httpCode != HTTP_CODE_OK) {
         Serial.printf("Buienradar failed, code: %d, error: %s\n", httpCode, http.errorToString(httpCode).c_str());
         // Print response anyway to debug
         if (httpCode > 0) {
            String resp = http.getString();
            Serial.printf("Response: %s\n", resp.substring(0, 200).c_str());
         }
         http.end();
         return false;
      }

      String response = http.getString();
      http.end();

      Serial.printf("Buienradar response: %s\n", response.substring(0, 100).c_str());
      return Parse(response);
   }

   // Parse the response text
   // Format: "value|HH:MM\r\n" for each 5-minute interval
   bool Parse(const String& response) {
      Clear();

      int startIdx = 0;
      int lineNum = 0;

      while (startIdx < response.length() && lineNum < RAIN_FORECAST_POINTS) {
         int endIdx = response.indexOf('\n', startIdx);
         if (endIdx == -1) endIdx = response.length();

         String line = response.substring(startIdx, endIdx);
         line.trim();

         if (line.length() > 0) {
            int pipeIdx = line.indexOf('|');
            if (pipeIdx > 0) {
               int value = line.substring(0, pipeIdx).toInt();
               rainValues[lineNum] = value;
               rainTimes[lineNum] = lineNum * 5;  // 5-minute intervals

               if (value > maxRainValue) {
                  maxRainValue = value;
                  peakRainMinutes = lineNum * 5;
               }

               lineNum++;
            }
         }

         startIdx = endIdx + 1;
      }

      rainCount = lineNum;
      Serial.printf("Buienradar: parsed %d points, max=%d at +%d min\n",
                    rainCount, maxRainValue, peakRainMinutes);

      return rainCount > 0;
   }

   // Check if rain is expected in the next N minutes
   bool RainExpected(int withinMinutes = 60) {
      int points = withinMinutes / 5;
      if (points > rainCount) points = rainCount;

      for (int i = 0; i < points; i++) {
         if (rainValues[i] > 0) return true;
      }
      return false;
   }

   void Dump() {
      Serial.println("Buienradar forecast:");
      for (int i = 0; i < rainCount; i++) {
         Serial.printf("  +%3d min: %3d (%.2f mm/h)\n",
                       rainTimes[i], rainValues[i], ValueToMmPerHour(rainValues[i]));
      }
   }
};
