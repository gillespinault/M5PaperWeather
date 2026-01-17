/*
   Copyright (C) 2026

   Dashboard Meteo M5Paper v2.0
   New layout with rain radar and bus times
*/
/**
  * @file Display.h
  *
  * Main class for drawing the content to the e-paper display.
  * Layout (960x540):
  * - Header: city, date/time, battery, wifi
  * - Row 1: Current weather | Hourly forecast (12h)
  * - Row 2: Rain radar (2h) | Weekly forecast (7 days)
  * - Row 3: Bus times STIB (HERMES)
  */
#pragma once
#include "Data.h"
#include "Icons.h"

// External variables from weather.ino for departure mode display
extern bool     departureMode;
extern uint32_t departureModeStart;
extern uint32_t GetCurrentEpoch();

#define DEPARTURE_MODE_DURATION 900  // 15 minutes

M5EPD_Canvas canvas(&M5.EPD);

// Design constants
#define GRAY_LIGHT M5EPD_Canvas::G2  // Single light gray for all backgrounds
#define GRAY_ACCENT M5EPD_Canvas::G5 // Slightly darker for emphasis only

class WeatherDisplay
{
protected:
   MyData &myData;
   int maxX;
   int maxY;

protected:
   void DrawCircle(int32_t x, int32_t y, int32_t r, uint32_t color, int32_t degFrom = 0, int32_t degTo = 360);
   void DrawIcon(int x, int y, const uint16_t *icon, int dx = 64, int dy = 64, bool highContrast = false);
   void DrawWeatherIcon(int x, int y, const String& iconCode, int size = 64);

   void DrawHeader();
   void DrawRSSI(int x, int y);
   void DrawBattery(int x, int y);

   void DrawCurrentWeather(int x, int y, int dx, int dy);
   void DrawHourlyForecast(int x, int y, int dx, int dy);
   void DrawRainRadar(int x, int y, int dx, int dy);
   void DrawWeeklyForecast(int x, int y, int dx, int dy);
   void DrawBusSection(int x, int y, int dx, int dy);

   String GetWindDirection(float degrees);

public:
   WeatherDisplay(MyData &md, int x = 960, int y = 540)
      : myData(md), maxX(x), maxY(y) {}

   void Show();
   void ShowPartial();  // Partial refresh for bus + rain only
};

// Draw circle arc
void WeatherDisplay::DrawCircle(int32_t x, int32_t y, int32_t r, uint32_t color, int32_t degFrom, int32_t degTo)
{
   for (int i = degFrom; i < degTo; i++) {
      double radians = i * PI / 180;
      double px = x + r * cos(radians);
      double py = y + r * sin(radians);
      canvas.drawPixel(px, py, color);
   }
}

// Draw RSSI indicator
void WeatherDisplay::DrawRSSI(int x, int y)
{
   int iQuality = WifiGetRssiAsQualityInt(myData.wifiRSSI);
   if (iQuality >= 80) DrawCircle(x + 12, y, 16, M5EPD_Canvas::G15, 225, 315);
   if (iQuality >= 40) DrawCircle(x + 12, y, 12, M5EPD_Canvas::G15, 225, 315);
   if (iQuality >= 20) DrawCircle(x + 12, y,  8, M5EPD_Canvas::G15, 225, 315);
   if (iQuality >= 10) DrawCircle(x + 12, y,  4, M5EPD_Canvas::G15, 225, 315);
   DrawCircle(x + 12, y, 2, M5EPD_Canvas::G15, 225, 315);
}

// Draw battery indicator
void WeatherDisplay::DrawBattery(int x, int y)
{
   canvas.drawRect(x, y, 40, 16, M5EPD_Canvas::G15);
   canvas.drawRect(x + 40, y + 3, 4, 10, M5EPD_Canvas::G15);
   for (int i = x; i < x + 40; i++) {
      canvas.drawLine(i, y, i, y + 15, M5EPD_Canvas::G15);
      if ((i - x) * 100.0 / 40.0 > myData.batteryCapacity) break;
   }
}

// Draw icon from binary data
void WeatherDisplay::DrawIcon(int x, int y, const uint16_t *icon, int dx, int dy, bool highContrast)
{
   for (int yi = 0; yi < dy; yi++) {
      for (int xi = 0; xi < dx; xi++) {
         uint16_t pixel = icon[yi * dx + xi];
         if (highContrast) {
            if (15 - (pixel / 4096) > 0) canvas.drawPixel(x + xi, y + yi, M5EPD_Canvas::G15);
         } else {
            canvas.drawPixel(x + xi, y + yi, 15 - (pixel / 4096));
         }
      }
   }
}

// Draw weather icon based on OpenWeatherMap icon code
void WeatherDisplay::DrawWeatherIcon(int x, int y, const String& icon, int size)
{
   int halfSize = size / 2;
   bool highContrast = true;

   // Debug: print icon code
   Serial.printf("DrawWeatherIcon: '%s'\n", icon.c_str());

        if (icon == "01d") DrawIcon(x, y, (uint16_t*)image_data_01d, 64, 64, highContrast);
   else if (icon == "01n") DrawIcon(x, y, (uint16_t*)image_data_01n, 64, 64, highContrast);
   else if (icon == "02d") DrawIcon(x, y, (uint16_t*)image_data_02d, 64, 64, highContrast);
   else if (icon == "02n") DrawIcon(x, y, (uint16_t*)image_data_02n, 64, 64, highContrast);
   else if (icon == "03d") DrawIcon(x, y, (uint16_t*)image_data_03d, 64, 64, highContrast);
   else if (icon == "03n") DrawIcon(x, y, (uint16_t*)image_data_03n, 64, 64, highContrast);
   else if (icon == "04d") DrawIcon(x, y, (uint16_t*)image_data_04d, 64, 64, highContrast);
   else if (icon == "04n") DrawIcon(x, y, (uint16_t*)image_data_04n, 64, 64, highContrast);
   else if (icon == "09d") DrawIcon(x, y, (uint16_t*)image_data_09d, 64, 64, highContrast);
   else if (icon == "09n") DrawIcon(x, y, (uint16_t*)image_data_09n, 64, 64, highContrast);
   else if (icon == "10d") DrawIcon(x, y, (uint16_t*)image_data_10d, 64, 64, highContrast);
   else if (icon == "10n") DrawIcon(x, y, (uint16_t*)image_data_10n, 64, 64, highContrast);
   else if (icon == "11d") DrawIcon(x, y, (uint16_t*)image_data_11d, 64, 64, highContrast);
   else if (icon == "11n") DrawIcon(x, y, (uint16_t*)image_data_11n, 64, 64, highContrast);
   else if (icon == "13d") DrawIcon(x, y, (uint16_t*)image_data_13d, 64, 64, highContrast);
   else if (icon == "13n") DrawIcon(x, y, (uint16_t*)image_data_13n, 64, 64, highContrast);
   else if (icon == "50d") DrawIcon(x, y, (uint16_t*)image_data_50d, 64, 64, highContrast);
   else if (icon == "50n") DrawIcon(x, y, (uint16_t*)image_data_50n, 64, 64, highContrast);
   else {
      Serial.printf("Unknown icon code: '%s'\n", icon.c_str());
      DrawIcon(x, y, (uint16_t*)image_data_unknown, 64, 64, highContrast);
   }
}

// Get wind direction as text
String WeatherDisplay::GetWindDirection(float degrees)
{
   const char* directions[] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
   int index = (int)((degrees + 22.5) / 45.0) % 8;
   return String(directions[index]);
}

// Draw header with city, date/time, battery, wifi - POLISHED DESIGN
void WeatherDisplay::DrawHeader()
{
   // Header background
   canvas.fillRect(0, 0, maxX, 30, GRAY_LIGHT);

   canvas.setTextSize(2);

   // City name left
   canvas.drawString(CITY_NAME, 15, 7);

   // Date and time center (or departure mode indicator)
   if (departureMode) {
      uint32_t elapsed = GetCurrentEpoch() - departureModeStart;
      int remaining = (DEPARTURE_MODE_DURATION - elapsed) / 60;
      if (remaining < 0) remaining = 0;
      // Departure mode with emphasis
      canvas.fillRect(maxX/2 - 80, 3, 160, 24, GRAY_ACCENT);
      String modeStr = "DEPART " + String(remaining) + " min";
      canvas.drawCentreString(modeStr, maxX / 2, 7, 1);
   } else {
      canvas.drawCentreString(getRTCDateTimeString(), maxX / 2, 7, 1);
   }

   // Battery percentage and icon right
   canvas.drawString(String(myData.batteryCapacity) + "%", maxX - 115, 7);
   DrawBattery(maxX - 65, 7);

   // WiFi indicator
   DrawRSSI(maxX - 155, 22);
}

// Draw current weather (left panel) - POLISHED DESIGN
void WeatherDisplay::DrawCurrentWeather(int x, int y, int dx, int dy)
{
   // Border
   canvas.drawRect(x, y, dx, dy, M5EPD_Canvas::G15);

   // Title bar with background
   canvas.fillRect(x + 1, y + 1, dx - 2, 26, GRAY_LIGHT);
   canvas.setTextSize(2);
   canvas.drawCentreString("MAINTENANT", x + dx/2, y + 6, 1);

   // Content area: y+28 to y+dy (152px available)
   int contentY = y + 32;
   int centerX = x + dx/2;

   // Large temperature display - the hero element
   canvas.setTextSize(5);
   int temp = (int)myData.weather.hourlyMaxTemp[0];
   canvas.drawCentreString(String(temp), centerX - 20, contentY, 1);
   canvas.setTextSize(3);
   canvas.drawString("C", centerX + 25, contentY + 5);

   // Weather icon to the right of temp
   String icon = myData.weather.hourlyIcon[0];
   DrawWeatherIcon(x + dx - 70, contentY + 5, icon, 64);

   // Horizontal separator
   canvas.drawLine(x + 10, contentY + 60, x + dx - 10, contentY + 60, M5EPD_Canvas::G8);

   // Bottom section: wind and sun times
   int bottomY = contentY + 70;

   // Wind info
   canvas.setTextSize(2);
   float windSpeed = myData.weather.windspeed;
   String windDir = GetWindDirection(myData.weather.winddir);
   String windStr = windDir + " " + String((int)windSpeed) + "km/h";
   canvas.drawCentreString(windStr, centerX, bottomY, 1);

   // Sunrise/sunset with symbols
   String sunUp = getHourMinString(myData.weather.sunrise);
   String sunDown = getHourMinString(myData.weather.sunset);
   canvas.drawString(sunUp, x + 15, bottomY + 28);
   canvas.drawRightString(sunDown, x + dx - 15, bottomY + 28, 1);

   // Small sun symbols (simple circles)
   canvas.fillCircle(x + 8, bottomY + 35, 4, M5EPD_Canvas::G15);  // sunrise
   canvas.fillCircle(x + dx - 8, bottomY + 35, 4, M5EPD_Canvas::G8);  // sunset (dimmer)
}

// Draw hourly forecast (top right) - POLISHED DESIGN
void WeatherDisplay::DrawHourlyForecast(int x, int y, int dx, int dy)
{
   // Border
   canvas.drawRect(x, y, dx, dy, M5EPD_Canvas::G15);

   // Title bar with background
   canvas.fillRect(x + 1, y + 1, dx - 2, 26, GRAY_LIGHT);
   canvas.setTextSize(2);
   canvas.drawString("PROCHAINES HEURES", x + 10, y + 6);

   // Get current hour
   rtc_time_t now;
   M5.RTC.getTime(&now);
   int currentHour = now.hour;

   // Content area starts at y+28
   int contentY = y + 32;
   int contentH = dy - 36;

   // Draw 10 hourly forecasts
   int numHours = 10;
   int colWidth = dx / numHours;
   int displayed = 0;
   int lastDisplayedHour = -1;

   for (int dataIdx = 0; dataIdx < MAX_HOURLY && displayed < numHours; dataIdx++) {
      int forecastHour = getHourString(myData.weather.hourlyTime[dataIdx]).toInt();

      // Skip past hours (but allow early morning hours = next day)
      if (forecastHour < currentHour && forecastHour >= 6) continue;

      // Skip duplicate hours
      if (forecastHour == lastDisplayedHour) continue;

      lastDisplayedHour = forecastHour;
      int cx = x + displayed * colWidth + colWidth / 2;

      // Alternate column background for readability
      if (displayed % 2 == 0) {
         canvas.fillRect(x + displayed * colWidth + 1, contentY, colWidth - 1, contentH, GRAY_LIGHT);
      }

      // Hour label
      canvas.setTextSize(2);
      String hourStr = String(forecastHour) + "h";
      canvas.drawCentreString(hourStr, cx, contentY + 2, 1);

      // Weather icon (centered)
      DrawWeatherIcon(cx - 20, contentY + 25, myData.weather.hourlyIcon[dataIdx], 40);

      // Temperature
      canvas.setTextSize(2);
      int temp = (int)myData.weather.hourlyMaxTemp[dataIdx];
      canvas.drawCentreString(String(temp) + "C", cx, contentY + 90, 1);

      // Rain probability (only if significant)
      int pop = (int)myData.weather.hourlyPop[dataIdx];
      if (pop > 10) {
         canvas.setTextSize(2);
         canvas.drawCentreString(String(pop) + "%", cx, contentY + 115, 1);
      }

      displayed++;
   }
}

// Draw rain radar from Buienradar (bottom left) - POLISHED DESIGN
void WeatherDisplay::DrawRainRadar(int x, int y, int dx, int dy)
{
   // Border
   canvas.drawRect(x, y, dx, dy, M5EPD_Canvas::G15);

   // Title bar with background
   canvas.fillRect(x + 1, y + 1, dx - 2, 26, GRAY_LIGHT);
   canvas.setTextSize(2);
   canvas.drawCentreString("PLUIE 2H", x + dx/2, y + 6, 1);

   Buienradar &rain = myData.rainForecast;

   if (rain.rainCount == 0) {
      canvas.setTextSize(2);
      canvas.drawCentreString("Pas de donnees", x + dx/2, y + dy/2, 1);
      return;
   }

   // Graph area (extended to use more vertical space)
   int graphX = x + 25;
   int graphY = y + 35;
   int graphW = dx - 35;
   int graphH = dy - 60;  // More height since status is inside

   // Draw axes
   canvas.drawLine(graphX, graphY + graphH, graphX + graphW, graphY + graphH, M5EPD_Canvas::G15);
   canvas.drawLine(graphX, graphY, graphX, graphY + graphH, M5EPD_Canvas::G15);

   // Find max value for scaling
   int maxVal = rain.maxRainValue;
   if (maxVal < 50) maxVal = 50;

   // Draw bars
   int barWidth = graphW / rain.rainCount;
   for (int i = 0; i < rain.rainCount; i++) {
      int barHeight = (rain.rainValues[i] * graphH) / maxVal;
      if (barHeight < 1 && rain.rainValues[i] > 0) barHeight = 2;

      int bx = graphX + i * barWidth;
      int by = graphY + graphH - barHeight;

      // Fill bar - darker for more rain
      int grayLevel = map(rain.rainValues[i], 0, 255, 6, 15);
      canvas.fillRect(bx, by, barWidth - 1, barHeight, grayLevel);
   }

   // Time labels
   canvas.setTextSize(2);
   rtc_time_t now;
   M5.RTC.getTime(&now);
   canvas.drawString(String(now.hour) + "h", graphX - 5, graphY + graphH + 5);
   canvas.drawRightString("+2h", x + dx - 10, graphY + graphH + 5, 1);

   // Status message INSIDE the graph area
   canvas.setTextSize(2);
   if (rain.RainExpected(30)) {
      // Urgent: rain within 30 min - with emphasis
      canvas.fillRect(graphX + 10, graphY + graphH/2 - 15, graphW - 20, 30, GRAY_ACCENT);
      canvas.drawCentreString("PLUIE", x + dx/2, graphY + graphH/2 - 12, 1);
      canvas.drawCentreString("< 30min", x + dx/2, graphY + graphH/2 + 5, 1);
   } else if (rain.RainExpected(120)) {
      canvas.drawCentreString("Pluie", x + dx/2, graphY + graphH/2 - 10, 1);
      canvas.drawCentreString("prevue", x + dx/2, graphY + graphH/2 + 10, 1);
   } else {
      canvas.drawCentreString("Pas de", x + dx/2, graphY + graphH/2 - 10, 1);
      canvas.drawCentreString("pluie", x + dx/2, graphY + graphH/2 + 10, 1);
   }
}

// Draw weekly forecast (bottom middle) - POLISHED DESIGN
void WeatherDisplay::DrawWeeklyForecast(int x, int y, int dx, int dy)
{
   // Border
   canvas.drawRect(x, y, dx, dy, M5EPD_Canvas::G15);

   // Title bar with background
   canvas.fillRect(x + 1, y + 1, dx - 2, 26, GRAY_LIGHT);
   canvas.setTextSize(2);
   canvas.drawString("SEMAINE", x + 10, y + 6);

   // Content area
   int contentY = y + 32;
   int contentH = dy - 36;

   // 7 days
   int numDays = 7;
   int colWidth = dx / numDays;

   for (int i = 0; i < numDays && i < MAX_FORECAST; i++) {
      int cx = x + i * colWidth + colWidth / 2;
      int colX = x + i * colWidth;

      // Alternate column backgrounds
      if (i % 2 == 0) {
         canvas.fillRect(colX + 1, contentY, colWidth - 1, contentH, GRAY_LIGHT);
      }

      // Today highlight (subtle border)
      if (i == 0) {
         canvas.drawRect(colX + 2, contentY + 1, colWidth - 4, contentH - 2, M5EPD_Canvas::G10);
      }

      // Day name
      canvas.setTextSize(2);
      String dayStr = getDayInitialFromOffset(i);
      canvas.drawCentreString(dayStr, cx, contentY + 2, 1);

      // Daily weather icon
      if (myData.weather.forecastIcon[i].length() > 0) {
         DrawWeatherIcon(cx - 25, contentY + 22, myData.weather.forecastIcon[i], 50);
      }

      // Temperature
      canvas.setTextSize(2);
      int maxT = (int)myData.weather.forecastMaxTemp[i];
      int minT = (int)myData.weather.forecastMinTemp[i];
      canvas.drawCentreString(String(maxT) + "/" + String(minT), cx, contentY + 85, 1);

      // Rain mm if any
      float rain = myData.weather.forecastRain[i];
      if (rain > 0.1) {
         canvas.setTextSize(2);
         String rainStr = (rain < 1.0) ? "<1" : String((int)rain);
         canvas.drawCentreString(rainStr + "mm", cx, contentY + 108, 1);
      }
   }
}

// Draw bus section (bottom) - OPTIMIZED 3-COLUMN DESIGN
void WeatherDisplay::DrawBusSection(int x, int y, int dx, int dy)
{
   // Border
   canvas.drawRect(x, y, dx, dy, M5EPD_Canvas::G15);

   // Layout: Indoor (220px) | Bus MIDI (370px) | Bus CERIA (370px) - aligned with rows above
   int col1W = 220;
   int col2X = x + col1W;
   int col2W = (dx - col1W) / 2;
   int col3X = col2X + col2W;

   // Vertical separators
   canvas.drawLine(col2X, y, col2X, y + dy, M5EPD_Canvas::G15);
   canvas.drawLine(col3X, y, col3X, y + dy, M5EPD_Canvas::G15);

   // === Column 1: Indoor conditions ===
   canvas.fillRect(x + 1, y + 1, col1W - 2, 26, GRAY_LIGHT);
   canvas.setTextSize(2);
   canvas.drawCentreString("INTERIEUR", x + col1W/2, y + 6, 1);

   // Indoor temperature (large)
   canvas.setTextSize(4);
   int indoorTemp = (int)myData.sht30Temperatur;
   canvas.drawCentreString(String(indoorTemp) + "C", x + col1W/2, y + 50, 1);

   // Indoor humidity
   canvas.setTextSize(3);
   int indoorHum = (int)myData.sht30Humidity;
   canvas.drawCentreString(String(indoorHum) + "%", x + col1W/2, y + 110, 1);

   // === Column 2: Bus to MIDI ===
   canvas.fillRect(col2X + 1, y + 1, col2W - 2, 26, GRAY_LIGHT);
   canvas.setTextSize(2);
   canvas.drawCentreString("HERMES > MIDI", col2X + col2W/2, y + 6, 1);

   STIBData &bus = myData.busData;
   int lineY = y + 32;
   int lineSpacing = 26;
   int maxLines = 5;

   for (int i = 0; i < bus.toMidiCount && i < maxLines; i++) {
      int rowY = lineY + i * lineSpacing;

      if (i == 0 && !bus.toMidi[i].isTheoretical) {
         canvas.fillRect(col2X + 3, rowY - 2, col2W - 6, 24, GRAY_LIGHT);
      }

      canvas.setTextSize(2);
      canvas.drawString(bus.toMidi[i].line, col2X + 8, rowY);
      canvas.drawString(bus.toMidi[i].arrivalTime, col2X + 40, rowY);

      String minStr = String(bus.toMidi[i].waitMinutes) + "'";
      if (bus.toMidi[i].isTheoretical) minStr = "~" + minStr;
      canvas.drawRightString(minStr, col3X - 8, rowY, 1);

      if (bus.toMidi[i].isLast) {
         canvas.drawString("FIN", col2X + 110, rowY);
      }
   }

   if (bus.toMidiCount == 0) {
      canvas.drawCentreString("Pas de bus", col2X + col2W/2, y + dy/2, 1);
   }

   // === Column 3: Bus to CERIA ===
   canvas.fillRect(col3X + 1, y + 1, col2W - 2, 26, GRAY_LIGHT);
   canvas.setTextSize(2);
   canvas.drawCentreString("HERMES > CERIA", col3X + col2W/2, y + 6, 1);

   for (int i = 0; i < bus.toCeriaCount && i < maxLines; i++) {
      int rowY = lineY + i * lineSpacing;

      if (i == 0 && !bus.toCeria[i].isTheoretical) {
         canvas.fillRect(col3X + 3, rowY - 2, col2W - 6, 24, GRAY_LIGHT);
      }

      canvas.setTextSize(2);
      canvas.drawString(bus.toCeria[i].line, col3X + 8, rowY);
      canvas.drawString(bus.toCeria[i].arrivalTime, col3X + 40, rowY);

      String minStr = String(bus.toCeria[i].waitMinutes) + "'";
      if (bus.toCeria[i].isTheoretical) minStr = "~" + minStr;
      canvas.drawRightString(minStr, x + dx - 8, rowY, 1);

      if (bus.toCeria[i].isLast) {
         canvas.drawString("FIN", col3X + 110, rowY);
      }
   }

   if (bus.toCeriaCount == 0) {
      canvas.drawCentreString("Pas de bus", col3X + col2W/2, y + dy/2, 1);
   }
}

// Main display function
void WeatherDisplay::Show()
{
   Serial.println("WeatherDisplay::Show v3.0");

   canvas.createCanvas(960, 540);
   canvas.setTextColor(M5EPD_Canvas::G15);  // Black text, transparent background
   canvas.setTextDatum(TL_DATUM);

   // Header (y: 0-30)
   DrawHeader();
   canvas.drawLine(0, 30, maxX, 30, M5EPD_Canvas::G15);

   // Layout (aligned first column at 220px):
   // Row 1 (y: 30-195, h: 165): Current Weather (w:220) | Hourly Forecast (w:740)
   // Row 2 (y: 195-355, h: 160): Rain Radar (w:220) | Weekly Forecast (w:740)
   // Row 3 (y: 355-540, h: 185): Indoor (w:220) | Bus MIDI | Bus CERIA

   // Row 1
   DrawCurrentWeather(0, 30, 220, 165);
   DrawHourlyForecast(220, 30, 740, 165);

   // Row 2
   DrawRainRadar(0, 195, 220, 160);
   DrawWeeklyForecast(220, 195, 740, 160);

   // Row 3
   DrawBusSection(0, 355, 960, 185);

   canvas.pushCanvas(0, 0, UPDATE_MODE_GC16);
   delay(500);
}

// Partial refresh - only updates bus and rain sections
// Uses UPDATE_MODE_DU for faster, less flashy update
void WeatherDisplay::ShowPartial()
{
   Serial.println("WeatherDisplay::ShowPartial v4.0");

   // Update Rain Radar section (x:0, y:195, w:220, h:160)
   M5EPD_Canvas rainCanvas(&M5.EPD);
   rainCanvas.createCanvas(220, 160);
   rainCanvas.setTextColor(M5EPD_Canvas::G15);  // Black text, transparent background
   rainCanvas.setTextDatum(TL_DATUM);
   rainCanvas.fillCanvas(0);

   // Border and title bar
   rainCanvas.drawRect(0, 0, 220, 160, M5EPD_Canvas::G15);
   rainCanvas.fillRect(1, 1, 218, 26, GRAY_LIGHT);
   rainCanvas.setTextSize(2);
   rainCanvas.drawCentreString("PLUIE 2H", 110, 6, 1);

   Buienradar &rain = myData.rainForecast;

   if (rain.rainCount == 0) {
      rainCanvas.setTextSize(2);
      rainCanvas.drawCentreString("Pas de donnees", 110, 80, 1);
   } else {
      int graphX = 25;
      int graphY = 35;
      int graphW = 185;
      int graphH = 100;  // More height since status is inside

      rainCanvas.drawLine(graphX, graphY + graphH, graphX + graphW, graphY + graphH, M5EPD_Canvas::G15);
      rainCanvas.drawLine(graphX, graphY, graphX, graphY + graphH, M5EPD_Canvas::G15);

      int maxVal = rain.maxRainValue;
      if (maxVal < 50) maxVal = 50;

      int barWidth = graphW / rain.rainCount;
      for (int i = 0; i < rain.rainCount; i++) {
         int barHeight = (rain.rainValues[i] * graphH) / maxVal;
         if (barHeight < 1 && rain.rainValues[i] > 0) barHeight = 2;
         int bx = graphX + i * barWidth;
         int by = graphY + graphH - barHeight;
         int grayLevel = map(rain.rainValues[i], 0, 255, 6, 15);
         rainCanvas.fillRect(bx, by, barWidth - 1, barHeight, grayLevel);
      }

      rainCanvas.setTextSize(2);
      rtc_time_t now;
      M5.RTC.getTime(&now);
      rainCanvas.drawString(String(now.hour) + "h", graphX - 5, graphY + graphH + 5);
      rainCanvas.drawRightString("+2h", 210, graphY + graphH + 5, 1);

      // Status message INSIDE the graph
      rainCanvas.setTextSize(2);
      if (rain.RainExpected(30)) {
         rainCanvas.fillRect(graphX + 10, graphY + graphH/2 - 15, graphW - 20, 30, GRAY_ACCENT);
         rainCanvas.drawCentreString("PLUIE", 110, graphY + graphH/2 - 12, 1);
         rainCanvas.drawCentreString("< 30min", 110, graphY + graphH/2 + 5, 1);
      } else if (rain.RainExpected(120)) {
         rainCanvas.drawCentreString("Pluie", 110, graphY + graphH/2 - 10, 1);
         rainCanvas.drawCentreString("prevue", 110, graphY + graphH/2 + 10, 1);
      } else {
         rainCanvas.drawCentreString("Pas de", 110, graphY + graphH/2 - 10, 1);
         rainCanvas.drawCentreString("pluie", 110, graphY + graphH/2 + 10, 1);
      }
   }

   rainCanvas.pushCanvas(0, 195, UPDATE_MODE_DU);

   // Update Bus section (x:0, y:355, w:960, h:185) - 3-COLUMN DESIGN
   M5EPD_Canvas busCanvas(&M5.EPD);
   busCanvas.createCanvas(960, 185);
   busCanvas.setTextColor(M5EPD_Canvas::G15);
   busCanvas.setTextDatum(TL_DATUM);
   busCanvas.fillCanvas(0);

   // Border
   busCanvas.drawRect(0, 0, 960, 185, M5EPD_Canvas::G15);

   // Layout: Indoor (220px) | Bus MIDI (370px) | Bus CERIA (370px) - aligned with rows above
   int col1W = 220;
   int col2X = col1W;
   int col2W = (960 - col1W) / 2;
   int col3X = col2X + col2W;

   // Vertical separators
   busCanvas.drawLine(col2X, 0, col2X, 185, M5EPD_Canvas::G15);
   busCanvas.drawLine(col3X, 0, col3X, 185, M5EPD_Canvas::G15);

   // === Column 1: Indoor conditions ===
   busCanvas.fillRect(1, 1, col1W - 2, 26, GRAY_LIGHT);
   busCanvas.setTextSize(2);
   busCanvas.drawCentreString("INTERIEUR", col1W/2, 6, 1);

   busCanvas.setTextSize(4);
   int indoorTemp = (int)myData.sht30Temperatur;
   busCanvas.drawCentreString(String(indoorTemp) + "C", col1W/2, 50, 1);

   busCanvas.setTextSize(3);
   int indoorHum = (int)myData.sht30Humidity;
   busCanvas.drawCentreString(String(indoorHum) + "%", col1W/2, 110, 1);

   // === Column 2: Bus to MIDI ===
   busCanvas.fillRect(col2X + 1, 1, col2W - 2, 26, GRAY_LIGHT);
   busCanvas.setTextSize(2);
   busCanvas.drawCentreString("HERMES > MIDI", col2X + col2W/2, 6, 1);

   STIBData &bus = myData.busData;
   int lineY = 32;
   int lineSpacing = 26;
   int maxLines = 5;

   for (int i = 0; i < bus.toMidiCount && i < maxLines; i++) {
      int rowY = lineY + i * lineSpacing;

      if (i == 0 && !bus.toMidi[i].isTheoretical) {
         busCanvas.fillRect(col2X + 3, rowY - 2, col2W - 6, 24, GRAY_LIGHT);
      }

      busCanvas.setTextSize(2);
      busCanvas.drawString(bus.toMidi[i].line, col2X + 8, rowY);
      busCanvas.drawString(bus.toMidi[i].arrivalTime, col2X + 40, rowY);

      String minStr = String(bus.toMidi[i].waitMinutes) + "'";
      if (bus.toMidi[i].isTheoretical) minStr = "~" + minStr;
      busCanvas.drawRightString(minStr, col3X - 8, rowY, 1);

      if (bus.toMidi[i].isLast) {
         busCanvas.drawString("FIN", col2X + 110, rowY);
      }
   }
   if (bus.toMidiCount == 0) {
      busCanvas.drawCentreString("Pas de bus", col2X + col2W/2, 92, 1);
   }

   // === Column 3: Bus to CERIA ===
   busCanvas.fillRect(col3X + 1, 1, col2W - 2, 26, GRAY_LIGHT);
   busCanvas.setTextSize(2);
   busCanvas.drawCentreString("HERMES > CERIA", col3X + col2W/2, 6, 1);

   for (int i = 0; i < bus.toCeriaCount && i < maxLines; i++) {
      int rowY = lineY + i * lineSpacing;

      if (i == 0 && !bus.toCeria[i].isTheoretical) {
         busCanvas.fillRect(col3X + 3, rowY - 2, col2W - 6, 24, GRAY_LIGHT);
      }

      busCanvas.setTextSize(2);
      busCanvas.drawString(bus.toCeria[i].line, col3X + 8, rowY);
      busCanvas.drawString(bus.toCeria[i].arrivalTime, col3X + 40, rowY);

      String minStr = String(bus.toCeria[i].waitMinutes) + "'";
      if (bus.toCeria[i].isTheoretical) minStr = "~" + minStr;
      busCanvas.drawRightString(minStr, 952, rowY, 1);

      if (bus.toCeria[i].isLast) {
         busCanvas.drawString("FIN", col3X + 110, rowY);
      }
   }
   if (bus.toCeriaCount == 0) {
      busCanvas.drawCentreString("Pas de bus", col3X + col2W/2, 92, 1);
   }

   busCanvas.pushCanvas(0, 355, UPDATE_MODE_DU);

   delay(200);
}
