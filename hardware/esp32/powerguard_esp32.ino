/*
 * PowerGuard - two-load ESP32 prototype
 *
 * Libraries:
 *   - Adafruit INA219
 *   - ArduinoJson (v7)
 *
 * Wiring:
 *   INA219 #1 address 0x40: in series with Load 1 positive branch
 *   INA219 #2 address 0x41: in series with Load 2 positive branch
 *   SDA -> GPIO 21, SCL -> GPIO 22 (change for your ESP32 board if needed)
 *   Sensor VCC -> 3V3 only when supported by the breakout; GND -> common GND
 *
 * Copy config.example.h to config.h and fill in local Wi-Fi/API settings.
 * Never connect the 12 V battery to an ESP32 GPIO or 3V3 pin.
 */

#include <WiFi.h>
#include <HTTPClient.h>
#include <Wire.h>
#include <Adafruit_INA219.h>
#include <ArduinoJson.h>
#include "config.h"

constexpr uint8_t SDA_PIN = 21;
constexpr uint8_t SCL_PIN = 22;
constexpr uint32_t SAMPLE_INTERVAL_MS = 1000;
constexpr uint8_t INA219_LOAD1_ADDRESS = 0x40;
constexpr uint8_t INA219_LOAD2_ADDRESS = 0x41;

Adafruit_INA219 load1Sensor(INA219_LOAD1_ADDRESS);
Adafruit_INA219 load2Sensor(INA219_LOAD2_ADDRESS);

struct LoadReading {
  float voltageV;
  float currentA;
  float powerW;
};

LoadReading readLoad(Adafruit_INA219 &sensor) {
  LoadReading reading;
  reading.voltageV = sensor.getBusVoltage_V();
  reading.currentA = sensor.getCurrent_mA() / 1000.0f;
  reading.powerW = reading.voltageV * reading.currentA;
  return reading;
}

void connectWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  Serial.print("Connecting to Wi-Fi");
  const uint32_t started = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - started < 20000) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("Wi-Fi connected. IP: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("Wi-Fi connection timed out; readings will still print to Serial.");
  }
}

bool postTelemetry(const LoadReading &load1, const LoadReading &load2) {
  if (WiFi.status() != WL_CONNECTED) {
    connectWiFi();
  }
  if (WiFi.status() != WL_CONNECTED) return false;

  JsonDocument doc;
  doc["device_id"] = POWERGUARD_DEVICE_ID;
  doc["uptime_ms"] = millis();

  JsonObject l1 = doc["load1"].to<JsonObject>();
  l1["voltage_v"] = load1.voltageV;
  l1["current_a"] = load1.currentA;
  l1["power_w"] = load1.powerW;

  JsonObject l2 = doc["load2"].to<JsonObject>();
  l2["voltage_v"] = load2.voltageV;
  l2["current_a"] = load2.currentA;
  l2["power_w"] = load2.powerW;

  String body;
  serializeJson(doc, body);

  WiFiClient client;
  HTTPClient http;
  if (!http.begin(client, POWERGUARD_API_URL)) return false;
  http.addHeader("Content-Type", "application/json");
  const int status = http.POST(body);
  const String response = http.getString();
  http.end();

  Serial.printf("Telemetry HTTP status: %d %s\n", status, response.c_str());
  return status >= 200 && status < 300;
}

void setup() {
  Serial.begin(115200);
  delay(300);

  Wire.begin(SDA_PIN, SCL_PIN);

  if (!load1Sensor.begin()) {
    Serial.println("ERROR: INA219 #1 not found at 0x40. Check wiring/address.");
    while (true) delay(1000);
  }
  if (!load2Sensor.begin()) {
    Serial.println("ERROR: INA219 #2 not found at 0x41. Check address jumpers/wiring.");
    while (true) delay(1000);
  }

  // Default calibration is appropriate only within the selected breakout's
  // documented shunt/current range. Reconfigure for the actual hardware.
  connectWiFi();
}

void loop() {
  static uint32_t lastSample = 0;
  if (millis() - lastSample < SAMPLE_INTERVAL_MS) return;
  lastSample = millis();

  const LoadReading load1 = readLoad(load1Sensor);
  const LoadReading load2 = readLoad(load2Sensor);

  Serial.printf(
    "Load 1: %.2f V, %.3f A, %.2f W | Load 2: %.2f V, %.3f A, %.2f W\n",
    load1.voltageV, load1.currentA, load1.powerW,
    load2.voltageV, load2.currentA, load2.powerW
  );

  postTelemetry(load1, load2);
}
