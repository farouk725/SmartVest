# Smart Vest

An ESP32-powered smart safety vest. It watches temperature/humidity, air quality,
combustible gas, flame and falls/dangerous tilt, drives an escalating buzzer+LED alarm
and an automatic cooling fan, and hosts its own self-contained control dashboard over
Wi-Fi — no router, no app, no internet connection needed.

## Files

| File             | What it does |
|------------------|---------------|
| `SmartVest.ino`  | Main sketch: boots everything, runs the main loop |
| `config.h`       | Pin map, Wi-Fi identity, timing, default thresholds |
| `storage.h`      | Saves/loads settings + employees to flash (LittleFS, as JSON) |
| `sensors.h`      | Reads every sensor, computes tilt/fall from the MPU6050 |
| `alarm.h`        | The alarm state machine, button logic, fan control |
| `web_server.h`   | The HTTP + JSON API server |
| `web_pages.h`    | The entire dashboard (HTML/CSS/JS), embedded in flash |

## Wiring

| Component          | ESP32 Pin   | Notes |
|---------------------|-------------|-------|
| DHT11               | D4          | Temperature + humidity |
| Push button         | D25         | To GND; uses internal pull-up |
| MQ-135               | D34         | Air quality / toxic gas (analog, ADC1 only) |
| Buzzer              | D33         | Alarm sound |
| MQ-2                | D35         | Combustible gas / smoke (analog, ADC1 only) |
| Flame sensor        | D32         | Digital |
| LED                 | D26         | Alarm indicator, paired with the buzzer |
| Relay (fan)         | D23         | Cooling fan |
| MPU6050 SDA / SCL   | D21 / D22   | Hardware I2C |

D34/D35 are input-only ADC1 pins on the ESP32, which is exactly what's needed for the
two analog gas sensors.

### If something behaves backwards

Different breakout boards wire their "active" state differently. If, for example, the
flame sensor reports fire when there *isn't* one, or the relay is on when it should be
off, flip the matching flag at the top of `config.h`:

```cpp
#define FLAME_ACTIVE_LOW    true   // flame module pulls LOW when it sees fire
#define RELAY_ACTIVE_LOW    true   // relay module energizes on a LOW signal
#define BUZZER_ACTIVE_HIGH  true   // buzzer sounds when driven HIGH
#define LED_ACTIVE_HIGH     true   // LED lights when driven HIGH
```

## Required libraries

Install these from the Arduino IDE's **Tools → Manage Libraries…**:

- **ArduinoJson** (by Benoit Blanchon) — v7 or newer
- **DHT sensor library** (by Adafruit)
- **Adafruit Unified Sensor** (pulled in as a dependency)
- **Adafruit MPU6050**

Board: any ESP32 dev board, using the standard **"esp32" by Espressif Systems** boards
package (install it from **Tools → Board → Boards Manager…** if you haven't already).

LittleFS (used to save settings/employees) is built into the ESP32 core — nothing extra
to install, and nothing to upload separately; it formats itself automatically on first boot.

## First boot

1. Wire everything per the table above.
2. Open `SmartVest.ino` in the Arduino IDE, select your ESP32 board + port, and upload.
3. On a phone or laptop, connect to the Wi-Fi network **"Smart Vest"**, password
   **`Astro123`**.
4. Open a browser to **http://192.168.4.1**.
5. Go to the **Settings** tab and press **Calibrate Now** once the vest is being worn in
   its normal position — this sets the "normal" baseline the fall/tilt alarm compares
   against.

## How the alarm works

**Triggers:** a fall/dangerous tilt, high temperature, combustible gas/smoke, poor air
quality, flame, the emergency button, or a "Test Alarm" sent from the Settings/Dashboard
tab.

**Sound pattern** (buzzer + LED together, escalating the longer it's ignored):

- **0–5s** — slow, spaced-out beeps
- **5–10s** — faster beeps
- **10s onward** — fastest, continuous-feeling pattern, until stopped

**Stopping it:**

- Hold the physical emergency button down for **5 full continuous seconds** — this
  always works, no matter what triggered the alarm.
- Or press **Stop Alarm** on the Dashboard tab (the same effect, from the website).
- **Snooze** (from the alarm pop-up) silences it for 1 minute; if the underlying problem
  hasn't actually gone away, it resumes automatically.
- Closing the pop-up with **×** only hides the pop-up — the alarm itself keeps running,
  and a small "Alarm still active" pill stays on screen as a reminder.

A condition that is still true right after a stop won't instantly re-trigger the alarm
again (it's been acknowledged) — but it will come right back the moment that condition
clears and then happens again, or if a *different* problem shows up.

## The website

Four tabs, everything served directly from the ESP32 — no internet required:

- **Dashboard** — live readings (by what they measure, not by sensor part number),
  the alarm banner, and full manual control over the LED, buzzer, fan and alarm.
- **Project Info** — what this project is, the wiring table, what every component does,
  and how the alarm escalation/stop logic works.
- **Employees** — add, edit, remove, and open any employee to see their vest's live
  readings (today there's one physical vest, `VEST-01`, so every employee pointed at it
  shows the same live data — the Vest ID field is there for when more vests exist).
- **Settings** — every alarm threshold, tilt calibration, and the network info.
