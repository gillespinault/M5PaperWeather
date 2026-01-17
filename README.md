
## M5PaperWeather v3.0
**M5Paper weather dashboard with OpenWeatherMap, STIB bus times, and rain radar**

![M5PaperWeather](images/M5PaperWeather.png "M5Paper")

### Description
Arduino project for the M5Paper e-ink display showing:
- Weather data from [OpenWeatherMap](https://openweathermap.org) (current, hourly, weekly forecast)
- Real-time STIB bus arrivals from [STIB Open Data](https://data.stib-mivb.brussels)
- 2-hour rain forecast from [Buienradar](https://www.buienradar.nl) (Belgium/Netherlands)
- Indoor temperature and humidity (SHT30 sensor)

### Features

**Display Layout:**
- **MAINTENANT**: Current temperature, weather icon, min/max temps
- **PROCHAINES HEURES**: 12-hour forecast with icons
- **PLUIE 2H**: Rain radar graph for next 2 hours
- **SEMAINE**: 7-day forecast with precipitation
- **INTERIEUR**: Indoor temperature and humidity
- **BUS**: Real-time bus times for two directions (with theoretical extrapolation)

**Smart Refresh System:**
- Weather data: every 1 hour (full screen refresh)
- Bus + Rain: every 5 minutes (partial refresh)
- **Departure mode**: 1-minute refresh for 15 minutes when button pressed

**Button Support:**
- Internal M5Paper middle button (GPIO38)
- External M5 Mini Button Unit (optional, G25/G32) - works gracefully if not connected

### Hardware
- M5Paper ESP32 e-ink display
- Optional: [M5 Mini Button Unit](https://shop.m5stack.com/products/mini-button-unit) on Port A (G25=OUT, G32=IN)

### Configuration
Edit `src/Config.h` with your credentials:
```cpp
// Location
#define LATITUDE         50.8333
#define LONGITUDE        4.3070

// OpenWeatherMap API (requires 3.0 subscription)
#define OPENWEATHER_API  "your_api_key"

// STIB API (free registration at data.stib-mivb.brussels)
#define STIB_STOP_ID_1   "1665"  // Stop ID direction 1
#define STIB_STOP_ID_2   "1666"  // Stop ID direction 2
#define STIB_API_KEY     "your_api_key"

// WiFi
#define WIFI_SSID        "your_ssid"
#define WIFI_PW          "your_password"
```

### API Notes
- **OpenWeatherMap 3.0**: Requires account with credit card, but 1000 requests/day are free. Set a daily limit in your account settings.
- **STIB Open Data**: Free API key required. Register at the STIB Open Data portal.
- **Buienradar**: No API key required.

### Building
This is a PlatformIO project. Open in VS Code with PlatformIO extension and build/upload.

### Wall mount
See https://www.thingiverse.com/thing:4767014

![Wall mount](images/WallMount.png "WallMount")

### Disclaimer
I don't take any responsibility nor liability for using this software nor for the
installation or any tips, advice, videos, etc. given by any member of this site or any related site.

### License
This program is licensed under GPL-3.0

### Thanks
* https://www.arduino.cc - Thanks to the Arduino community
* David Bird for moon and wind drawing functions: https://github.com/G6EJD/ESP32-Revised-Weather-Display-42-E-Paper
* SFini for the original M5PaperWeather project
