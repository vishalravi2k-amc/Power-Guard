# PowerGuard two-load hardware prototype

## Objective

Build a low-voltage DC demonstrator in which one 12 V battery supplies two independently monitored loads. An ESP32 reads one voltage/current sensor per load and sends timestamped measurements to the PowerGuard telemetry API.

This is a prototype design, not a certified household, industrial, or EV-charger energy meter.

## Recommended first prototype

- Main source: 12 V lead-acid battery.
- Load 1: 12 V DC bulb.
- Load 2: a separately switched, adjustable 12 V DC load (use a commercially rated DC electronic load module, or a properly rated resistor bank with cooling).
- Controller: ESP32 development board.
- Measurement: two INA219 modules, one per load, provided each load's maximum current is within the exact breakout board's shunt/current rating.
- Logic supply: battery -> fused buck converter adjusted and verified to 5.0 V -> ESP32 5V/VIN input supported by that particular dev board.
- Sensor supply and I2C logic: 3.3 V from the ESP32 if the chosen INA219 breakout supports 3.3 V operation. Confirm the breakout schematic before wiring.

Two 3.7 V lithium-ion cells are not the preferred first prototype. Two cells in series are about 7.4 V nominal and require a suitable 2S protection/BMS and charger; two in parallel remain about 3.7 V nominal and need a boost converter for a 12 V load. Do not connect loose cells directly or mix cell types/charge states.

## Block architecture

```text
                         +--> Fuse 1 --> INA219 #1 --> 12 V bulb (Load 1)
12 V battery + -- main --+
                         +--> Fuse 2 --> INA219 #2 --> variable DC load (Load 2)
                         |
                         +--> Fuse --> 12-to-5 V buck --> ESP32 VIN/5V

Battery negative ---------------- common ground ---------------- loads
                                              |
                                              +-- ESP32 GND
                                              +-- INA219 #1 GND
                                              +-- INA219 #2 GND

ESP32 3V3 --> INA219 #1 VCC and INA219 #2 VCC (only if board supports 3.3 V)
ESP32 GPIO 21 (SDA) --> both sensor SDA pins
ESP32 GPIO 22 (SCL) --> both sensor SCL pins
```

Each INA219 must be in series with the positive wire of its own load:
- Battery positive branch -> correctly rated fuse -> sensor VIN+.
- Sensor VIN- -> that load's positive terminal.
- Load negative -> battery negative.

Do not put both loads behind one sensor if independent readings are required. Do not connect the bulb or variable load to ESP32 GPIO pins.

## Important correction to the supplied wiring sketch

The supplied sketch shows one INA219 and does not show two complete, independent load branches. It therefore cannot independently measure Load 1 and Load 2 as specified. Add a second INA219 and wire each sensor in series with its own load's positive branch. Keep the buck converter output dedicated to the ESP32/controller supply; the loads remain on the fused 12 V battery branches.

## Sensor selection and limits

INA219 is a practical low-cost choice for a small DC demonstration, but common breakout boards have different shunt resistors and thermal limits. Many familiar boards are intended for roughly 3.2 A maximum with their fitted shunt; this is not a universal rating. Read the exact board documentation and calculate the maximum load current before use. If either load can exceed the board's rating, choose a suitably rated sensor/module (for example, an INA226 design with an appropriately rated external shunt) instead.

The two INA219 devices share one I2C bus. Set their address jumpers so they use different addresses, typically 0x40 and 0x41. Verify the actual addresses with an I2C scanner before running the firmware.

## Protection and assembly

1. Use a fuse close to the battery positive terminal, plus a separate correctly sized fuse for each load branch.
2. Select fuse, wire gauge, connectors, switch, sensor shunt and buck converter for the expected current and fault conditions. The fuse protects the wiring; it is not a substitute for correct component ratings.
3. Add reverse-polarity protection and secure insulated terminals. Prevent accidental short circuits across the battery.
4. Adjust the buck converter with a multimeter before connecting the ESP32. Verify a stable 5.0 V output and confirm the board's VIN/5V input requirement.
5. Use a common ground for the ESP32 and sensor logic. Keep high-current load wiring physically separate from low-level I2C signal wiring.
6. Breadboard only the low-voltage logic/sensor connections. Do not route battery/load current through a solderless breadboard.
7. Test one load branch at a time with a current-limited supply if available. Then test both branches and compare readings against a multimeter.
8. Mount the final circuit on a PCB or terminal-board assembly with suitable copper width, spacing, connectors and strain relief. Do not solder high-current battery paths onto a generic low-current prototype board.

## Measurement calculations

For each load:
- Voltage (V): INA219 bus voltage at the load side.
- Current (A): INA219 measured current in mA divided by 1000.
- Power (W): voltage multiplied by current.
- Energy (Wh): accumulate power (W) × elapsed seconds / 3600.

For changing loads, sample at a fixed interval and include a timestamp. Treat these as DC measurements; this prototype does not measure AC mains power, power factor, or certified billing energy.

## Bring-up checklist

- [ ] Confirm battery polarity and open-circuit voltage.
- [ ] Confirm fuse and wire ratings against maximum expected current.
- [ ] Adjust buck converter to 5.0 V before attaching ESP32.
- [ ] Confirm sensor #1 and sensor #2 have unique I2C addresses.
- [ ] Confirm each INA219 is in series with only its assigned load.
- [ ] Test Load 1 alone, then Load 2 alone, then both together.
- [ ] Compare voltage/current readings with a multimeter.
- [ ] Confirm dashboard readings change when each load is varied.
- [ ] Record sensor calibration/offsets and test results.

## Team split

**Jeeva – Hardware**
- Circuit design and assembly.
- Battery, fuses and power regulation.
- Two independent load branches.
- Two sensor installations and ESP32 I2C wiring.
- Breadboard validation, then PCB preparation.

**Vishal – Software**
- ESP32 firmware integration and telemetry format.
- Real-time dashboard and data storage.
- Visualisation and energy calculations.
- Forecasting, anomaly detection and alerts.
- Load-management logic (software recommendation/control interface; physical switching requires separately rated driver hardware and safety review).

## Scope boundary

The first milestone is a safe 12 V DC bench prototype with two independently measured loads. Household, industrial and EV-charging applications are future deployment contexts only. Do not connect this prototype directly to mains wiring, a building distribution board, a vehicle traction battery, or an EVSE.
