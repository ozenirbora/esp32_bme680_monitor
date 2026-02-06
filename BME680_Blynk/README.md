# ESP32 BME680 Remote Monitor (BSEC + Blynk) v1.0

This project monitors environmental data (Temperature, Humidity, Pressure, Gas Resistance, IAQ) using a BME680 sensor and the Bosch BSEC library. Data is transmitted to the Blynk IoT platform for remote monitoring via a mobile app.

## Hardware
*   **MCU**: ESP32 (e.g., Wemos D1 R32)
*   **Sensor**: BME680 (I2C)
    *   SDA: GPIO 21
    *   SCL: GPIO 22

## Libraries Required
*   **BSEC Software Library** (Bosch Sensortec)
*   **Blynk** (Volodymyr Shymanskyy)

## Setup
1.  Install the required libraries in Arduino IDE.
2.  Open `BME680_Blynk/BME680_Blynk.ino`.
3.  Create a `secrets.h` file in the `BME680_Blynk` directory (see `secrets_example.h` below).
4.  Upload to ESP32.

### `secrets.h` Template
Create a file named `secrets.h` with the following content:

```cpp
#ifndef SECRETS_H
#define SECRETS_H

// Blynk Settings
#define BLYNK_TEMPLATE_ID   "Your_Template_ID"
#define BLYNK_TEMPLATE_NAME "Your_Template_Name"
#define BLYNK_AUTH_TOKEN    "Your_Auth_Token"

// Wi-Fi Settings
#define WIFI_SSID     "Your_WiFi_SSID" // Must be 2.4GHz
#define WIFI_PASS     "Your_WiFi_Password"

#endif
```

## Features
*   **BSEC Integration**: Uses Bosch's proprietary algorithms for accurate IAQ (Indoor Air Quality) scoring.
*   **Wi-Fi Reconnect**: Robust connection logic with debug output.
*   **Safety Startup**: 3-second delay on boot to prevent Serial Monitor crashes.
