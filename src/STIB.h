/*
   Copyright (C) 2026

   Dashboard Meteo M5Paper - STIB real-time bus data
*/
/**
  * @file STIB.h
  *
  * Class for fetching real-time bus arrival times from STIB Open Data API.
  */
#pragma once
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include "Config.h"

#define MAX_BUS_ARRIVALS 8

struct BusArrival {
   String line;
   String destination;
   int    waitMinutes;
   String arrivalTime;
   bool   isLast;
   bool   isTheoretical;  // true = extrapolated, not real-time
};

class STIBData
{
public:
   BusArrival toMidi[MAX_BUS_ARRIVALS];
   BusArrival toCeria[MAX_BUS_ARRIVALS];
   int        toMidiCount;
   int        toCeriaCount;

   STIBData() { Clear(); }

   void Clear() {
      toMidiCount = 0;
      toCeriaCount = 0;
      for (int i = 0; i < MAX_BUS_ARRIVALS; i++) {
         toMidi[i] = {"", "", -1, "", false, false};
         toCeria[i] = {"", "", -1, "", false, false};
      }
   }

   bool Get() {
      // Small delay to avoid rate limiting when called after other APIs
      delay(500);

      WiFiClientSecure client;
      HTTPClient http;

      client.setInsecure();

      String url = "https://";
      url += STIB_SRV;
      url += "/api/explore/v2.1/catalog/datasets/waiting-time-rt-production/records";
      // Query both HERMES stops (1665=Midi direction, 1666=CERIA direction)
      url += "?where=pointid%3D%22" + String(STIB_STOP_ID_1) + "%22";
      url += "%20OR%20pointid%3D%22" + String(STIB_STOP_ID_2) + "%22";
      url += "&limit=20";
      url += "&apikey=" + String(STIB_API_KEY);

      Serial.printf("STIB: %s\n", url.c_str());

      http.begin(client, url);
      http.addHeader("Accept", "application/json");
      http.setTimeout(10000);

      int httpCode = http.GET();

      if (httpCode != HTTP_CODE_OK) {
         Serial.printf("STIB failed, HTTP code: %d\n", httpCode);
         http.end();
         return false;
      }

      String response = http.getString();
      http.end();

      Serial.printf("STIB response length: %d\n", response.length());
      return Parse(response);
   }

   bool Parse(const String& response) {
      Clear();

      DynamicJsonDocument doc(24 * 1024);
      DeserializationError error = deserializeJson(doc, response);

      if (error) {
         Serial.printf("STIB JSON error: %s\n", error.c_str());
         return false;
      }

      JsonArray results = doc["results"];
      Serial.printf("STIB: %d results\n", results.size());

      for (JsonObject record : results) {
         String lineId = record["lineid"].as<String>();

         // passingtimes may be a JSON string that needs parsing
         DynamicJsonDocument ptDoc(8 * 1024);
         JsonArray passingTimes;

         if (record["passingtimes"].is<JsonArray>()) {
            passingTimes = record["passingtimes"].as<JsonArray>();
         } else if (record["passingtimes"].is<const char*>()) {
            String ptStr = record["passingtimes"].as<String>();
            Serial.printf("  Parsing passingtimes string: %s\n", ptStr.substring(0, 100).c_str());
            DeserializationError ptError = deserializeJson(ptDoc, ptStr);
            if (!ptError) {
               passingTimes = ptDoc.as<JsonArray>();
            }
         }

         Serial.printf("  Line %s: %d passing times\n", lineId.c_str(), passingTimes.size());

         for (JsonObject pt : passingTimes) {
            // Destination is inside each passingtime
            String dest = pt["destination"]["fr"].as<String>();
            String expectedTime = pt["expectedArrivalTime"].as<String>();

            Serial.printf("    -> Dest: %s\n", dest.c_str());

            // Check message for "last bus" indication
            JsonObject msg = pt["message"];
            String msgFr = "";
            if (!msg.isNull()) {
               msgFr = msg["fr"].as<String>();
            }

            // Determine direction
            bool isMidi = (dest.indexOf("MIDI") >= 0 || dest.indexOf("ZUID") >= 0);
            bool isCeria = (dest.indexOf("CERIA") >= 0 || dest.indexOf("COOVI") >= 0);

            Serial.printf("    Line %s -> '%s' (Midi:%d, Ceria:%d)\n",
                          lineId.c_str(), dest.c_str(), isMidi, isCeria);

            // Parse time
            String timeStr = "";
            int waitMin = -1;
            if (expectedTime.length() >= 16) {
               int hour = expectedTime.substring(11, 13).toInt();
               int minute = expectedTime.substring(14, 16).toInt();
               timeStr = String(hour) + ":" + (minute < 10 ? "0" : "") + String(minute);
               waitMin = CalculateWaitMinutes(hour, minute);
            }

            BusArrival arr;
            arr.line = lineId;
            arr.destination = dest;
            arr.arrivalTime = timeStr;
            arr.waitMinutes = waitMin;
            arr.isLast = (msgFr.indexOf("Dernier") >= 0 || msgFr.indexOf("FIN") >= 0);
            arr.isTheoretical = false;

            // Add to appropriate list
            if (isMidi && (lineId == "73" || lineId == "78")) {
               if (toMidiCount < MAX_BUS_ARRIVALS) {
                  toMidi[toMidiCount++] = arr;
               }
            }
            else if (isCeria && lineId == "73") {
               if (toCeriaCount < MAX_BUS_ARRIVALS) {
                  toCeria[toCeriaCount++] = arr;
               }
            }
         }
      }

      SortArrivals(toMidi, toMidiCount);
      SortArrivals(toCeria, toCeriaCount);

      // Extrapolate theoretical times to fill up to 5 buses per direction
      ExtrapolateTheoretical(toMidi, toMidiCount, 5);
      ExtrapolateTheoretical(toCeria, toCeriaCount, 5);

      Serial.printf("STIB parsed: %d to Midi, %d to Ceria\n", toMidiCount, toCeriaCount);
      return true;
   }

private:
   int CalculateWaitMinutes(int arrHour, int arrMinute) {
      rtc_time_t time_struct;
      M5.RTC.getTime(&time_struct);

      int nowMinutes = time_struct.hour * 60 + time_struct.min;
      int arrMinutes = arrHour * 60 + arrMinute;

      int diff = arrMinutes - nowMinutes;
      if (diff < 0) diff += 24 * 60;

      return diff;
   }

   void SortArrivals(BusArrival* arr, int count) {
      for (int i = 0; i < count - 1; i++) {
         for (int j = 0; j < count - i - 1; j++) {
            if (arr[j].waitMinutes > arr[j + 1].waitMinutes) {
               BusArrival temp = arr[j];
               arr[j] = arr[j + 1];
               arr[j + 1] = temp;
            }
         }
      }
   }

   // Extrapolate theoretical bus times based on frequency
   void ExtrapolateTheoretical(BusArrival* arr, int& count, int maxCount) {
      if (count < 1 || count >= maxCount) return;

      // Calculate frequency from existing arrivals
      int frequency = 15;  // Default 15 minutes
      if (count >= 2) {
         int gap = arr[1].waitMinutes - arr[0].waitMinutes;
         if (gap >= 8 && gap <= 25) {
            frequency = gap;
         }
      }

      // Get info from last real bus
      String line = arr[count - 1].line;
      String dest = arr[count - 1].destination;
      int lastWait = arr[count - 1].waitMinutes;
      bool wasLast = arr[count - 1].isLast;

      // Don't extrapolate after last bus of the day
      if (wasLast) return;

      Serial.printf("  Extrapolating with %d min frequency\n", frequency);

      // Add theoretical buses
      while (count < maxCount && count < MAX_BUS_ARRIVALS) {
         lastWait += frequency;

         // Don't add buses more than 2 hours away
         if (lastWait > 120) break;

         // Calculate time string
         rtc_time_t now;
         M5.RTC.getTime(&now);
         int totalMin = now.hour * 60 + now.min + lastWait;
         int hour = (totalMin / 60) % 24;
         int minute = totalMin % 60;
         String timeStr = "~" + String(hour) + ":" + (minute < 10 ? "0" : "") + String(minute);

         BusArrival theoretical;
         theoretical.line = line;
         theoretical.destination = dest;
         theoretical.arrivalTime = timeStr;
         theoretical.waitMinutes = lastWait;
         theoretical.isLast = false;
         theoretical.isTheoretical = true;

         arr[count++] = theoretical;
      }
   }

public:
   void Dump() {
      Serial.println("STIB Bus Times:");
      Serial.printf("  To Gare du Midi (%d):\n", toMidiCount);
      for (int i = 0; i < toMidiCount; i++) {
         Serial.printf("    %s %s (%d min)%s%s\n",
                       toMidi[i].line.c_str(),
                       toMidi[i].arrivalTime.c_str(),
                       toMidi[i].waitMinutes,
                       toMidi[i].isLast ? " [FIN]" : "",
                       toMidi[i].isTheoretical ? " [THEO]" : "");
      }
      Serial.printf("  To CERIA (%d):\n", toCeriaCount);
      for (int i = 0; i < toCeriaCount; i++) {
         Serial.printf("    %s %s (%d min)%s%s\n",
                       toCeria[i].line.c_str(),
                       toCeria[i].arrivalTime.c_str(),
                       toCeria[i].waitMinutes,
                       toCeria[i].isLast ? " [FIN]" : "",
                       toCeria[i].isTheoretical ? " [THEO]" : "");
      }
   }
};
