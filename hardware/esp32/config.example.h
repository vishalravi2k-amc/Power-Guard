#pragma once

// Copy this file to config.h and enter your own local Wi-Fi/API settings.
// Do not commit real passwords, tokens, or private endpoints.

#define WIFI_SSID "YOUR_WIFI_NAME"
#define WIFI_PASSWORD "YOUR_WIFI_PASSWORD"

// Example when the FastAPI service is reachable on the same LAN.
// Replace the address and port with the host running backend/main.py.
#define POWERGUARD_API_URL "http://192.168.1.10:8000/api/telemetry"
#define POWERGUARD_DEVICE_ID "powerguard-prototype-01"
