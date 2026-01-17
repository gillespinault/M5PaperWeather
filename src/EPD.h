/*
   Copyright (C) 2021 SFini

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/
/**
  * @file EPD.h
  * 
  * Helper functions for initialisizing and shutdown of the M5Paper.
  */
#pragma once

/* Initialize the M5Paper */
void InitEPD(bool clearDisplay = true)
{
   // M5.begin(touchEnable, SDEnable, SerialEnable, BatteryADCEnable, I2CEnable)
   M5.begin(false, false, true, true, true);  // Touch disabled (not needed)
   M5.RTC.begin();

   M5.EPD.SetRotation(0);
   if (clearDisplay) {
      M5.EPD.Clear(true);
   }
}

/*
 *  Shutdown the M5Paper
 *  Uses esp_deep_sleep which works both on battery and USB power.
 *  M5.shutdown() only works on battery power.
 *  Supports wake-up by timer OR physical button.
*/

// Physical button pins on M5Paper
#define BTN_UP_PIN    37  // Top button
#define BTN_MID_PIN   38  // Middle button
#define BTN_DOWN_PIN  39  // Bottom button

// External M5 Mini Button Unit (optional)
#define EXT_BTN_OUT_PIN  25  // G25 - power output for button
#define EXT_BTN_IN_PIN   32  // G32 - button signal input

// Initialize external button (call once in setup)
void InitExternalButton()
{
   // Disable hold first (needed after wake from deep sleep)
   gpio_hold_dis((gpio_num_t)EXT_BTN_OUT_PIN);

   // Configure G25 as output HIGH to power the external button
   pinMode(EXT_BTN_OUT_PIN, OUTPUT);
   digitalWrite(EXT_BTN_OUT_PIN, HIGH);

   // Configure G32 as input with pull-up
   // When button not connected: reads HIGH (pull-up)
   // When button connected and not pressed: reads HIGH
   // When button connected and pressed: reads LOW
   pinMode(EXT_BTN_IN_PIN, INPUT_PULLUP);

   // Debug: show external button state
   int btnState = digitalRead(EXT_BTN_IN_PIN);
   Serial.printf("External button G32 state: %d (1=not pressed/not connected, 0=pressed)\n", btnState);

   // Enable GPIO hold to maintain state during deep sleep
   gpio_hold_en((gpio_num_t)EXT_BTN_OUT_PIN);
   gpio_deep_sleep_hold_en();
}

void ShutdownEPD(int sec)
{
   Serial.printf("Deep sleep for %d seconds (press button to wake)...\n", sec);

   // Ensure external button power stays HIGH during sleep
   gpio_hold_en((gpio_num_t)EXT_BTN_OUT_PIN);
   gpio_deep_sleep_hold_en();

   // Disable all peripherals to save power
   M5.disableEPDPower();
   M5.disableEXTPower();
   M5.disableMainPower();

   // Configure wake up sources
   // 1. Timer wake-up
   esp_sleep_enable_timer_wakeup((uint64_t)sec * 1000000ULL);

   // 2. Internal button wake-up (GPIO38 middle button, active LOW when pressed)
   esp_sleep_enable_ext0_wakeup((gpio_num_t)BTN_MID_PIN, 0);

   // 3. External button wake-up (GPIO32, active LOW when pressed)
   // Using ext1 with single pin - wakes when this pin goes LOW
   esp_sleep_enable_ext1_wakeup(1ULL << EXT_BTN_IN_PIN, ESP_EXT1_WAKEUP_ALL_LOW);

   esp_deep_sleep_start();
}

// Check if we woke up from button press (internal or external)
bool WokeFromButton()
{
   esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();
   // EXT0 = internal M5Paper button (GPIO38)
   // EXT1 = external Mini Button Unit (GPIO32)
   if (cause == ESP_SLEEP_WAKEUP_EXT0) {
      Serial.println("Wake cause: EXT0 (internal button)");
      return true;
   }
   if (cause == ESP_SLEEP_WAKEUP_EXT1) {
      Serial.println("Wake cause: EXT1 (external button)");
      return true;
   }
   Serial.printf("Wake cause: %d\n", cause);
   return false;
}
