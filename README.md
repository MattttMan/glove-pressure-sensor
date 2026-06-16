# Glove Pressure Sensor — ESP32-S3

Velostat pressure sensor reader for tactile gloves. No external resistors needed — uses the ESP32's internal pull-up.

## Wiring

```
GND  ──── Thread 1 (velostat)
GPIO1 ─── Thread 2 (velostat)
```

## Flash

Requires [arduino-cli](https://arduino.cc/en/software) with the ESP32 board package.

```bash
arduino-cli compile --fqbn esp32:esp32:esp32s3 velostat_pressure/
arduino-cli upload --fqbn esp32:esp32:esp32s3 --port /dev/cu.usbserial-10 velostat_pressure/
```

## Serial Monitor (auto-reconnect)

```bash
python3 monitor.py
```

Unplug and replug the ESP32 anytime — it reconnects automatically.

## Calibration

In the monitor, type:

```
cal       ← guided wizard (recommended)
setmin    ← set current reading as 0% (no press)
setmax    ← set current reading as 100% (full press)
show      ← view saved calibration values
reset     ← reset to defaults
```

Calibration is saved to flash and survives reboots.
