# Smart Litter Box

An ESP32-C6 based smart litter box monitor that tracks cat visits, measures waste weight, and monitors air quality. Integrates with Home Assistant via MQTT autodiscovery.

## Hardware

| Component | Model | Role |
|-----------|-------|------|
| Microcontroller | ESP32-C6 | Main MCU |
| Gas sensor | MICS-5524 | Air quality / odor detection (A1) |
| PIR motion sensor | HW740 | Presence detection (GPIO 2) |
| Load cell amplifier | HX711 | Weight measurement (DOUT=20, SCK=19) |

## Features

- **Cat visit detection** — PIR motion sensor triggers weight analysis
- **Cat weight estimation** — calculates cat weight as the difference between peak stable weight and post-visit weight
- **Air quality monitoring** — low-pass filtered MICS-5524 readings with a configurable baseline delta
- **Cleaning mode** — detected automatically when weight drops sharply below a threshold
- **Home Assistant integration** — full MQTT autodiscovery with 20+ entities
- **Runtime configuration** — all key parameters adjustable via MQTT at runtime
- **OTA updates** — firmware updates over WiFi via ArduinoOTA

## Configuration

Open `smart-litterbox.ino` and fill in the credentials at the top of the file:

```cpp
const char* ssid = "";              // WiFi SSID
const char* password = "";          // WiFi password
const char* mqtt_broker = "";       // MQTT broker address
const char* mqtt_user = "";         // MQTT username (optional)
const char* mqtt_password = "";     // MQTT password (optional)
const char* ota_password = "";      // OTA password (optional)
```

Adjust the timezone if needed:

```cpp
const long gmt_offset_sec = 3600;       // UTC+1
const int daylight_offset_sec = 3600;   // DST offset
```

Calibrate the load cell by setting the calibration factor:

```cpp
const float HX711_CALIBRATION = 27.96;
```

## MQTT Topics

All topics are prefixed with `esp/smart-litterbox/`.

### Published by device

| Topic | Payload |
|-------|---------|
| `weight` | `{"weight": x.xx}` — live weight (g) during a visit |
| `cat_analysis` | `{"cat_weight": x, "waste_weight": x, "highest_stable_weight": x}` |
| `presence` | `{"detected": true/false}` |
| `airquality/mics5524` | `{"raw": x, "baseline": x, "delta": x}` |
| `last_use` | ISO 8601 timestamp of last cat visit |
| `last_cleaned` | ISO 8601 timestamp of last cleaning |
| `cleaning_mode/state` | `ON` / `OFF` |

### Commands (subscribed)

| Topic | Payload | Effect |
|-------|---------|--------|
| `calibrate` | `CALIBRATE` | Re-baseline air quality sensor |
| `tare` | `TARE` | Tare the scale |
| `filter_alpha` | `0.01–1.0` | Set low-pass filter alpha |
| `analyzer/stability_threshold` | `5–100` (g) | Set weight stability threshold |
| `analyzer/stability_samples` | `3–20` | Set stability sample window |
| `analyzer/sampling_rate` | `1–10` (Hz) | Set weight sampling rate |
| `analyzer/min_weight_threshold` | `500–5000` (g) | Set minimum cat weight |
| `motion_timeout` | `10–300` (s) | Set motion clear timeout |
| `cleaning_threshold` | `-5000–0` (g) | Set cleaning trigger threshold |

## Dependencies

- [PubSubClient](https://github.com/knolleary/pubsubclient) — MQTT client
- [HX711](https://github.com/bogde/HX711) — load cell library
- ArduinoOTA (included with ESP32 Arduino core)

## Author

Lars van der Lee
