# Power Guard

**Intelligent Energy Monitoring and Load Management System**

Power Guard combines electricity-consumption analysis, forecasting and anomaly detection with a planned ESP32-based, two-load DC monitoring prototype.

[Open the working website](https://power-guard-energy.vishalravi20k.chatgpt.site) · [Project execution plan](docs/PROJECT_EXECUTION_PLAN.md) · [Two-load hardware guide](docs/TWO_LOAD_HARDWARE_PROTOTYPE.md) · [Live device monitor](mini-project/device-monitor.html) · [Web guide](docs/WEB_GUIDE.md) · [Evaluation](reports/EVALUATION.md)

## Project goals

1. Analyse uploaded electricity-consumption datasets.
2. Forecast short-term energy demand using the existing machine-learning pipeline.
3. Detect unusual consumption patterns and present reviewable alerts.
4. Add a physical 12 V DC prototype with two independently monitored loads.
5. Stream ESP32 sensor readings to a dashboard for live visualisation and future load-management features.

## Existing software foundation

The repository already contains the original household-energy dataset workflow, trained forecasting/anomaly models, CSV analysis, historical replay, dashboard, Python pipeline and tests. The existing dataset is a research/demo source; it is not live sensor telemetry.

The UCI Individual Household Electric Power Consumption dataset contains 2,075,259 minute-level measurements from one household in Sceaux, France (DOI [10.24432/C58K54](https://doi.org/10.24432/C58K54), CC BY 4.0). It is a household proxy dataset, not a live reading from the PowerGuard hardware prototype.

### Existing model evaluation

| Forecast | MAE (kW) | RMSE (kW) | Test hours |
|---|---:|---:|---:|
| LSTM | 0.3463 | 0.4946 | 4,884 |
| Persistence | 0.3903 | 0.5896 | 4,884 |
| Previous day | 0.5158 | 0.7667 | 4,884 |

| Detector | Injected-event precision | Recall | F1 |
|---|---:|---:|---:|
| Autoencoder | 0.292 | 0.235 | 0.260 |
| Isolation Forest | 0.652 | 0.335 | 0.443 |

These results belong to the existing offline dataset evaluation. They are not hardware-prototype results. See [the full evaluation](reports/EVALUATION.md).

## New physical prototype: two independently monitored loads

The initial bench prototype uses:

- One 12 V lead-acid battery as the main source.
- Load 1: a 12 V DC bulb.
- Load 2: a separate variable DC load.
- Two INA219 voltage/current sensor modules (one per load, subject to each board's current rating).
- ESP32 development board.
- Fused load branches and a regulated buck converter for the ESP32 supply.

The 12 V battery is preferred for the first demonstrator because it directly suits the 12 V DC load. A buck converter must provide the regulated controller supply. **Never connect 12 V directly to ESP32 GPIO or 3.3 V.**

The supplied early wiring sketch showed only one current sensor. That arrangement cannot independently measure two loads. The updated design guide specifies two separate positive-side measurement branches and distinct I2C addresses.

Read [docs/TWO_LOAD_HARDWARE_PROTOTYPE.md](docs/TWO_LOAD_HARDWARE_PROTOTYPE.md) before assembling the circuit.

## Team responsibilities

**Jeeva – Hardware**
- Circuit design and assembly.
- Battery, fuses and power regulation.
- Two independent load connections.
- Two sensor installations and ESP32 hardware connections.
- Breadboard validation and PCB preparation.

**Vishal – Software**
- ESP32 firmware and sensor data integration.
- Real-time monitoring dashboard.
- Data storage and visualisation.
- Energy-consumption analytics.
- Forecasting, anomaly detection and alerts.
- Load-management software.

## New hardware integration files

| Path | Purpose |
|---|---|
| `hardware/esp32/powerguard_esp32.ino` | ESP32 firmware for two INA219 sensors and HTTP telemetry |
| `hardware/esp32/config.example.h` | Example Wi-Fi and API configuration |
| `backend/main.py` | FastAPI telemetry ingestion, latest reading and history endpoints |
| `backend/requirements.txt` | Backend dependencies |
| `mini-project/device-monitor.html` | Live two-load dashboard page |
| `mini-project/device-monitor.js` | Dashboard polling and power chart |
| `docs/TWO_LOAD_HARDWARE_PROTOTYPE.md` | Wiring architecture, sensor limits, safety and bring-up checklist |

## Run the telemetry backend

From the repository root:

```bash
python -m pip install -r backend/requirements.txt
uvicorn backend.main:app --host 0.0.0.0 --port 8000
```

Health check: `http://localhost:8000/api/health`

The API provides:
- `POST /api/telemetry` — receive both load measurements.
- `GET /api/latest` — retrieve the latest sample.
- `GET /api/history?limit=60` — retrieve recent samples.

Open `mini-project/device-monitor.html` using a local HTTP server, set the API base URL, and press **Connect**. The ESP32 and backend must be reachable on the same network. Copy `hardware/esp32/config.example.h` to `config.h`, enter local Wi-Fi/API settings, install the Adafruit INA219 and ArduinoJson libraries, then flash the sketch.

The API is an unauthenticated local prototype. Do not expose it directly to the public internet; restrict CORS and add authentication before any public deployment.

## Safety and prototype boundaries

- Use a fuse close to the battery and correctly rated fuses for both load branches.
- Verify the buck converter output with a multimeter before connecting the ESP32.
- Confirm the exact INA219 breakout shunt/current rating; do not assume every module supports the same current.
- Do not route battery/load current through a solderless breadboard.
- Do not connect this prototype to mains wiring, a building distribution board, an EV traction battery or an EV charger.
- Household, industrial and EV-charging use cases are future application contexts, not validated deployments.
- Sensor readings and ML alerts are educational prototype outputs, not certified billing measurements or proof of electrical faults.

## Academic team

AMC Engineering College, Bengaluru · Department of CSE (AI & ML) · Team T2

P Vishal Ravi · Sagar J · Jeevan U Acharya · Varshith M

Guide: **Dr. Nandeeswar S B**
