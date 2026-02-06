/*
 * ESP32 BME680 Remote Monitor (BSEC + Blynk)
 * 
 * Hardware:
 * - ESP32 Board (e.g., Wemos D1 R32)
 * - BME680 Sensor via I2C
 * 
 * Libraries Required (Install via Arduino Library Manager):
 * 1. "BSEC Software Library" by Bosch Sensortec
 * 2. "Blynk" by Volodymyr Shymanskyy
 */

// Pinout (I2C):
// - SDA (Data): GPIO 21
// - SCL (Clock): GPIO 22
// Adjust these if you are using different pins!
#define BME_SDA 21
#define BME_SCL 22

#include "secrets.h"

// Blynk Configuration
#define BLYNK_PRINT Serial

// Include Libraries
#include <WiFi.h>
#include <WiFiClient.h>
#include <BlynkSimpleEsp32.h>
#include <Wire.h>
#include "bsec.h"
#include <String.h> // Include for String object

// Helper definitions
#define LED_PIN 2 // Built-in LED on many ESP32 boards

// Create BSEC Sensor Object
Bsec iaqSensor;

// Data Output String
String output;

// =========================================================================
//  Interactive Wi-Fi Connection Function (will be defined later)
// =========================================================================
void connectWiFiInteractive();

// =========================================================================
//  Helper: Check BSEC Status
// =========================================================================
void checkIaqSensorStatus(void)
{
  if (iaqSensor.bsecStatus != BSEC_OK) {
    if (iaqSensor.bsecStatus < BSEC_OK) {
      output = "BSEC error code : " + String(iaqSensor.bsecStatus);
      Serial.println(output);
      // Optional: Blink LED to indicate error
      for (;;) {
        digitalWrite(LED_PIN, !digitalRead(LED_PIN));
        delay(100);
      }
    } else {
      output = "BSEC warning code : " + String(iaqSensor.bsecStatus);
      Serial.println(output);
    }
  }

  if (iaqSensor.bme68xStatus != BME68X_OK) {
    if (iaqSensor.bme68xStatus < BME68X_OK) {
      output = "BME680 error code : " + String(iaqSensor.bme68xStatus);
      Serial.println(output);
      for (;;) {
        digitalWrite(LED_PIN, !digitalRead(LED_PIN));
        delay(100);
      }
    } else {
      output = "BME680 warning code : " + String(iaqSensor.bme68xStatus);
      Serial.println(output);
    }
  }
}

// =========================================================================
//  Setup
// =========================================================================
void setup()
{
  // SAFE STARTUP: Delay 3 seconds to allow Serial Monitor to open without crashing
  // This gives you time to open the window before data floods
  delay(3000);

  Serial.begin(9600);
  
  // IMMEDIATE DEBUG: Print something to prove life
  // MAKE SURE YOUR SERIAL MONITOR IS SET TO 9600 BAUD!
  Serial.println("\n\n!!! BOOTING ESP32 (9600 baud) !!!");

  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, HIGH); delay(100); digitalWrite(LED_PIN, LOW); // Flash once
  
  Serial.println("Initializing I2C...");
  // Initialize I2C with explicit pins
  Wire.begin(BME_SDA, BME_SCL); 
  Serial.println("I2C Initialized.");
  
  // 1. Interactive Wi-Fi Connection
  // -----------------------------------------------------------------------
  connectWiFiInteractive();
  
  // Now configure Blynk
  Blynk.config(BLYNK_AUTH_TOKEN);
  Serial.print("Connecting to Blynk Server...");
  bool result = Blynk.connect(); // This might take a few seconds
  
  if (result) {
      Serial.println(" Success!");
  } else {
      Serial.println(" FAILED. Check Auth Token or Internet.");
  }
  
  // 2. Initialize BSEC Sensor
  // -----------------------------------------------------------------------
  // Error -2 Means "Communication Failed".
  // This usually means we picked the wrong address (0x76 vs 0x77).
  // Switching to PRIMARY (0x77) now.
  iaqSensor.begin(BME68X_I2C_ADDR_HIGH, Wire);
  
  output = "\nBSEC library version " + String(iaqSensor.version.major) + "." + String(iaqSensor.version.minor) + "." + String(iaqSensor.version.major_bugfix) + "." + String(iaqSensor.version.minor_bugfix);
  Serial.println(output);

  checkIaqSensorStatus();

  // 3. Configure BSEC Subscription
  // -----------------------------------------------------------------------
  bsec_virtual_sensor_t sensorList[10] = {
    BSEC_OUTPUT_RAW_TEMPERATURE,
    BSEC_OUTPUT_RAW_PRESSURE,
    BSEC_OUTPUT_RAW_HUMIDITY,
    BSEC_OUTPUT_RAW_GAS,
    BSEC_OUTPUT_IAQ,
    BSEC_OUTPUT_STATIC_IAQ,
    BSEC_OUTPUT_CO2_EQUIVALENT,
    BSEC_OUTPUT_BREATH_VOC_EQUIVALENT,
    BSEC_OUTPUT_SENSOR_HEAT_COMPENSATED_TEMPERATURE,
    BSEC_OUTPUT_SENSOR_HEAT_COMPENSATED_HUMIDITY,
  };

  iaqSensor.updateSubscription(sensorList, 10, BSEC_SAMPLE_RATE_LP);
  checkIaqSensorStatus();

  Serial.println("System Initialized. Waiting for data...");
}

// =========================================================================
//  Loop
// =========================================================================
void loop()
{
  // Keep Blynk connection alive
  Blynk.run();

  // Run BSEC algorithm
  // Returns true if new data is newly available
  if (iaqSensor.run()) { 
    
    // --- Console Output for Debug ---
    String output = "New Data @ " + String(millis());
    output += ", IAQ: " + String(iaqSensor.iaq);
    output += ", Acc: " + String(iaqSensor.iaqAccuracy);
    output += ", Temp: " + String(iaqSensor.temperature);
    output += ", Hum: " + String(iaqSensor.humidity);
    Serial.println(output);

    // --- Push to Blynk ---
    // Mapping to Virtual Pins:
    // V0: Temperature (C)
    // V1: Humidity (%)
    // V2: Pressure (hPa)
    // V3: IAQ Score (0-500)
    // V4: IAQ Accuracy (0-3, 3 is best)
    // V5: CO2 Equivalent (ppm)
    // V6: Breath VOC (ppm)
    
    Blynk.virtualWrite(V0, iaqSensor.temperature);
    Blynk.virtualWrite(V1, iaqSensor.humidity);
    Blynk.virtualWrite(V2, iaqSensor.pressure / 100.0f); // Convert Pa to hPa
    Blynk.virtualWrite(V3, iaqSensor.iaq);
    Blynk.virtualWrite(V4, iaqSensor.iaqAccuracy);
    Blynk.virtualWrite(V5, iaqSensor.co2Equivalent);
    Blynk.virtualWrite(V6, iaqSensor.breathVocEquivalent);

    // Optional: Send Status String to V10 (Terminal/Label)
    String statusStr = "OK | Acc: " + String(iaqSensor.iaqAccuracy) + "/3";
    Blynk.virtualWrite(V10, statusStr);
    
    // Flip LED to show heartbeat
    digitalWrite(LED_PIN, !digitalRead(LED_PIN));

  } else {
    checkIaqSensorStatus();
    // Prevent serial spamming if there are warnings!
    delay(1000); 
  }
}

// =========================================================================
//  Interactive Wi-Fi Connection Function
// =========================================================================
void connectWiFiInteractive() {
  String input_ssid = "";
  String input_pass = "";
  int networkNum;
  bool rescan_requested = true; // Flag to force initial scan

  // Set WiFi to station mode
  WiFi.mode(WIFI_STA);
  WiFi.disconnect(); // Disconnect from any previous connection
  delay(100);

  while (WiFi.status() != WL_CONNECTED) {
    if (rescan_requested) {
      Serial.println("\nScanning for networks...");
      int n = WiFi.scanNetworks();
      
      if (n == 0) {
        Serial.println("No networks found. Retrying in 5 seconds...");
        delay(5000);
        rescan_requested = true; // Still need to rescan later
        continue;
      } else {
        Serial.print(n);
        Serial.println(" networks found:");
        for (int i = 0; i < n; ++i) {
          Serial.print("  [");
          Serial.print(i + 1);
          Serial.print("] ");
          Serial.print(WiFi.SSID(i));
          Serial.print(" (RSSI: ");
          Serial.print(WiFi.RSSI(i));
          Serial.print(")");
          if (WiFi.encryptionType(i) == WIFI_AUTH_OPEN) Serial.println(" (Open)");
          else Serial.println(" (Secured)");
          delay(10);
        }
        rescan_requested = false; // Networks listed, no need to rescan immediately
      }
    }

    Serial.println("\nEnter the number of the network to connect to (e.g., 1). Enter 00 to rescan:");
    while (Serial.available() == 0) {
      delay(100);
    }
    String read_line = Serial.readStringUntil('\n');
    read_line.trim();
    networkNum = read_line.toInt();
    
    // Clear input buffer, just in case
    while (Serial.available() > 0) { 
      Serial.read();
    }

    if (networkNum == 0) { // User requested rescan
      Serial.println("Rescan requested...");
      rescan_requested = true;
      continue; // Go back to the beginning of the while loop to rescan
    }
    
    int n_networks_available = WiFi.scanNetworks(); // Re-scan to get current count if needed for validation

    if (networkNum > 0 && networkNum <= n_networks_available) { // Check against current scan result
      input_ssid = WiFi.SSID(networkNum - 1);
      Serial.print("Selected: ");
      Serial.println(input_ssid);

      if (WiFi.encryptionType(networkNum - 1) != WIFI_AUTH_OPEN) {
        Serial.print("Enter password for ");
        Serial.print(input_ssid);
        Serial.println(":");
        while (Serial.available() == 0) {
          delay(100);
        }
        input_pass = Serial.readStringUntil('\n');
        input_pass.trim(); // Remove any whitespace
      } else {
        input_pass = ""; // Open network, no password needed
        Serial.println("Connecting to open network...");
      }

      Serial.print("Attempting to connect to ");
      Serial.print(input_ssid);
      Serial.println("...");

      WiFi.begin(input_ssid.c_str(), input_pass.c_str());
      
      int connect_timeout = 0;
      // Adjusted timeout to be a bit more patient
      while (WiFi.status() != WL_CONNECTED && connect_timeout < 120) { // Wait up to 60 seconds (120 * 500ms)
        delay(500);
        Serial.print(".");
        digitalWrite(LED_PIN, !digitalRead(LED_PIN)); // Blink LED during connection attempt
        connect_timeout++;
      }

      if (WiFi.status() == WL_CONNECTED) {
        Serial.println("\n--- WiFi Connected! ---");
        Serial.print("IP Address: ");
        Serial.println(WiFi.localIP());
        digitalWrite(LED_PIN, LOW); // LED off when connected
        break; // Exit loop, WiFi connected
      } else {
        Serial.println("\n!! WiFi Connection FAILED !!");
        Serial.println("Suggestions:");
        Serial.println("1. Double check password (Case Sensitive!)");
        Serial.println("2. Ensure network is within range.");
        digitalWrite(LED_PIN, HIGH); // LED on to indicate error
        delay(2000); // Wait a bit before rescanning
        rescan_requested = true; // Connection failed, force rescan and relist
      }
    } else {
      Serial.println("Invalid selection. Please enter a valid network number or 00 to rescan.");
      rescan_requested = false; // Don't rescan, just re-prompt with the current list
    }
  }
}
