# PowerGuard project execution plan

## Project identity

**PowerGuard – Intelligent Energy Monitoring and Load Management System**

The first demonstrator is a low-voltage, 12 V DC bench prototype. It is intended to prove independent measurement of two loads, ESP32 telemetry, dashboard visualisation and software analysis. Household, industrial and EV-charging use cases are future application contexts, not validated deployments.

## 1. Prototype architecture

```text
                         +--> Fuse 1 --> INA219 #1 --> 12 V DC bulb
12 V lead-acid battery --+
                         +--> Fuse 2 --> INA219 #2 --> variable DC load
                         |
                         +--> Fuse --> 12 V-to-5 V buck --> ESP32 VIN/5V

Battery negative / common DC return
   +--> Load 1 negative
   +--> Load 2 negative
   +--> ESP32 GND
   +--> INA219 #1 GND
   +--> INA219 #2 GND

ESP32 3V3 --> sensor VCC (only if the exact breakout supports 3.3 V)
ESP32 GPIO 21 (SDA) --> both INA219 SDA pins
ESP32 GPIO 22 (SCL) --> both INA219 SCL pins
```

Each sensor is installed in series with the positive wire of its own load. For each branch: fused battery positive -> sensor VIN+ -> sensor VIN- -> load positive. Load negative returns to battery negative.

The two INA219 devices share the ESP32 I2C bus and must have different addresses, typically 0x40 and 0x41. Verify the actual addresses with an I2C scanner. The supplied reference sketch with one sensor is not sufficient for two independent measurements; use the two-sensor arrangement above.

## 2. Power-source decision

Use the **12 V lead-acid battery for the first prototype** because Load 1 is a 12 V bulb and the variable load can also be selected for a 12 V DC branch. Use a suitably rated, fused buck converter to provide a regulated 5.0 V supply to the ESP32 board's supported VIN/5V input. Verify the output with a multimeter before connecting the board. Never connect 12 V to an ESP32 GPIO or 3.3 V pin.

Two 3.7 V lithium-ion cells are not the preferred first build. Two cells in series form a nominal 7.4 V pack and require a correctly rated 2S battery-management/protection circuit and matching charger. Two cells in parallel remain nominally 3.7 V and require a boost converter for a 12 V load. Do not connect loose cells directly, mix cells, or assemble an unprotected pack.

## 3. Hardware responsibilities — Jeeva

1. Confirm the exact battery, bulb rating and variable-load current range.
2. Select fuses, wire gauge, connectors, switch, buck converter and sensors for the measured maximum current and fault conditions.
3. Build two independent fused load branches.
4. Install one suitably rated voltage/current sensor in each branch.
5. Set and verify unique I2C addresses for both INA219 modules.
6. Connect the ESP32 I2C and regulated power supply.
7. Validate first on a safe bench setup, one load at a time, then both loads together.
8. Compare readings against a multimeter and record sensor calibration/offsets.
9. Move to a PCB or suitable terminal-board assembly only after the breadboard logic tests pass. Do not route high-current battery/load current through a solderless breadboard.

## 4. Software responsibilities — Vishal

1. Maintain ESP32 firmware that reads both sensors at a fixed sampling interval.
2. Send timestamped readings and a stable device ID to the telemetry API.
3. Receive and store readings in the backend database.
4. Display each load's voltage, current and power independently.
5. Plot recent power readings and calculate energy in Wh.
6. Add consumption summaries and analytics.
7. Add anomaly detection and reviewable alerts after real sensor data is being collected.
8. Add load-management recommendations. Physical switching requires separately rated driver hardware and a safety review; software alone must not be treated as a load disconnect.

## 5. Software integration contract

The ESP32 posts JSON to `POST /api/telemetry`:

```json
{
  "device_id": "powerguard-prototype-01",
  "uptime_ms": 123456,
  "load1": {
    "voltage_v": 12.1,
    "current_a": 0.45,
    "power_w": 5.445
  },
  "load2": {
    "voltage_v": 11.9,
    "current_a": 0.80,
    "power_w": 9.52
  }
}
```

The values above are illustrative only, not measured prototype results.

- `GET /api/health`: backend health check.
- `GET /api/latest`: latest reading for a device.
- `GET /api/history?limit=60`: recent samples.
- Dashboard page: `mini-project/device-monitor.html`.

Power is calculated independently for each load: **P (W) = V (V) × I (A)**. Energy is accumulated as **Wh += P (W) × elapsed seconds / 3600**. The backend receipt time is used for the current prototype; a later firmware revision can send a device-side timestamp as well.

## 6. Build and demonstration milestones

### Milestone A — hardware safety and power
- [ ] Confirm component ratings and maximum load currents.
- [ ] Fit the main battery fuse close to battery positive and separate branch fuses.
- [ ] Verify the buck converter output is stable at 5.0 V before ESP32 connection.
- [ ] Confirm common reference/ground and secure insulated connections.

### Milestone B — independent sensing
- [ ] Confirm INA219 #1 and #2 appear at unique I2C addresses.
- [ ] Test Load 1 alone.
- [ ] Test Load 2 alone.
- [ ] Test both loads simultaneously.
- [ ] Vary Load 2 and verify only its branch reading responds as expected.
- [ ] Compare both sensors with a multimeter.

### Milestone C — firmware and dashboard
- [ ] Flash ESP32 firmware with local Wi-Fi/API configuration.
- [ ] Confirm serial output for both loads.
- [ ] Confirm successful API posts.
- [ ] Confirm latest readings appear on the dashboard.
- [ ] Confirm history and power chart update over time.
- [ ] Test behaviour when Wi-Fi or the API is unavailable.

### Milestone D — analytics and final demonstration
- [ ] Record a labelled dataset from both loads at multiple load settings.
- [ ] Validate energy calculations against the recorded samples.
- [ ] Add anomaly rules/model evaluation using collected prototype data.
- [ ] Demonstrate separate load readings, changing power and dashboard updates.
- [ ] Document limitations and measured results honestly.

## 7. Safety and scope

- Use only low-voltage DC loads in this prototype.
- Confirm the exact INA219 breakout shunt rating and thermal limit; common boards are not all rated alike. Select another sensor and appropriately rated shunt if the expected current exceeds the module rating.
- Use a current-limited bench supply for initial tests when available.
- Keep high-current wiring away from I2C signal wiring.
- Never connect 12 V to ESP32 GPIO or 3.3 V.
- Do not route load current through a solderless breadboard.
- Do not connect this prototype to mains wiring, a building distribution board, an EV traction battery or an EV charger.
- The prototype API is unauthenticated and intended for a trusted local network only. Restrict CORS and add authentication before public deployment.
- Do not claim certified billing accuracy, validated industrial performance or real-world EV compatibility from this demonstrator.

## 8. Definition of a successful demonstration

The project is ready for its first demonstration when the 12 V battery supplies two separate loads; each load has its own verified voltage/current measurement; changing either load produces the expected independent power change; the ESP32 sends both readings to the backend; and the dashboard displays the two loads separately with recent history.

**Team split:** Jeeva owns circuit design, assembly, protection and PCB preparation. Vishal owns firmware/software integration, backend, dashboard, storage, analytics, anomaly detection and alerts. Hardware/software integration is a joint test activity.
