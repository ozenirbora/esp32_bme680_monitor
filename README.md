# ESP32 BME680 Remote Monitor (BSEC + Blynk) v1.1.0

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
3.  Create a `secrets.h` file in the `BME680_Blynk` directory (see `secrets.h` Template below for required Blynk settings).
4.  Upload to ESP32.
5.  **Interactive Wi-Fi Setup**:
    *   After uploading, open the **Serial Monitor** in the Arduino IDE (set to 9600 baud).
    *   The ESP32 will scan for available Wi-Fi networks and list them.
    *   Enter the number corresponding to your desired network and press Enter.
    *   If prompted, enter the Wi-Fi password and press Enter.
    *   If connection fails, the device will prompt you to re-enter details.
    *   You can type `00` (zero-zero) at any point when asked to select a network to rescan for available networks.

### `secrets.h` Template
Create a file named `secrets.h` with the following content:

```cpp
#ifndef SECRETS_H
#define SECRETS_H

// Blynk Settings
#define BLYNK_TEMPLATE_ID   "Your_Template_ID"
#define BLYNK_TEMPLATE_NAME "Your_Template_Name"
#define BLYNK_AUTH_TOKEN    "Your_Auth_Token"

#endif
```

## Features
*   **BSEC Integration**: Uses Bosch's proprietary algorithms for accurate IAQ (Indoor Air Quality) scoring.
*   **Interactive Wi-Fi Setup**: Allows dynamic selection and connection to Wi-Fi networks via Serial Monitor, removing the need for hardcoded credentials. Includes rescan option and robust error handling.
*   **Safety Startup**: 3-second delay on boot to prevent Serial Monitor crashes.
