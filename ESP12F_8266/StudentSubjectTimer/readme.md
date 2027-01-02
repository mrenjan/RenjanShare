# StudentSubjectTimer — ESP8266 IoT Study Clock

**StudentSubjectTimer is an IoT (Internet of Things) smart study clock, alarm/reminder hub, and exam/subject timer** powered by the **ESP8266 (NodeMCU 1.0 / ESP-12E / ESP-12F)**. It combines a **16×2 I2C LCD** with a **4-digit TM1637 7-segment LED clock**, connects to Wi-Fi for **NTP time sync, live OpenWeatherMap weather, and Telegram Bot alerts/queries**, and remains fully usable offline with local Access Point (AP) fallback and manual time entry.

This repository distributes **compiled firmware (`.bin`) and documentation only**. Source code (`.ino`) is not included.

---

## Disclaimer

This firmware and documentation are provided **"as is"**, without warranty of any kind, express or implied. **The author/maintainer assumes no responsibility or liability for any loss of data** (including alarms, reminders, timetables, exam schedules, subject timers, or device settings), missed alarms/exams, hardware damage, network disruption, or any other direct or indirect damages arising from flashing or using this firmware. Use at your own risk and keep backups of important schedules.

---

## Default Credentials (Fixed / Non-Changeable)

> **Important:** All passwords below are **hard-coded into the compiled firmware and cannot be changed** through the web interface or AP portal.

| Interface | Username / SSID | Password |
| :--- | :--- | :--- |
| **Web Portal** (`http://<device-ip>/` or `http://stclk-<chipid>.local/`) | `admin` | **`76543218`** |
| **Setup Access Point (AP)** (`192.168.4.1`) | `StudentClock-AP` | **`76543218`** |

---

## Repository Structure

```text
ESP12F_8266/
└── StudentSubjectTimer/
    ├── StudentSubjectTimer.bin   # Pre-compiled ESP8266 firmware binary
    ├── circuit_diagram.svg       # Plain high-contrast wiring & schematic diagram
    ├── README.md                 # This documentation
    └── THIRD_PARTY_NOTICES.md    # Open-source library & third-party service notices
```

---

## Key Features

### Dual Display System
- **16×2 I2C LCD (`0x27`):** Displays live time, day/date, and weather carousel (`Wx: ...` / `Wx: WiFi down` when offline), active alarms, scrolling reminder text, subject timers, exam countdowns, and setup prompts.
- **4-Digit TM1637 7-Segment LED Clock:** Shows crisp 12-hour time with a 1 Hz blinking colon and configurable brightness (`0–7`). *(Displays a rotating spinner while waiting for initial time sync.)*
- **Built-in Night Scheduler (Auto LCD Off):** Automatically turns **off** both the LCD display and backlight during configured night hours (supports overnight ranges, e.g., `22:00` → `06:00`) and turns them back **on** in the morning.

### Study, Timer & Schedule Tools
- **Exam Countdown Timer:** Configurable default hours/minutes with optional **30-minute** and **10-minute** pre-end alerts.
- **Subject Timers (Stopwatch):** Up to **10 custom subjects** with accumulated study time saved persistently.
- **Scheduled Alarms:** Up to **10 named daily alarms** with a standard beep-beep buzzer cadence and a **2-second touch/button lockout** after silencing so stray touches don't switch modes.
- **Reminders Database:** Up to **100 dated reminders** (400-character message support) stored in LittleFS with automatic monthly cleanup of past reminders and optional **60-minute advance Telegram notification**.
- **Timetable & Exam Schedules:** Up to **96 timetable rows**, **96 exam rows**, **32 schedule sets**, and **32 subjects** with paginated web UI (`10 rows/page`). Completed exam sets are automatically removed **10 days after their latest exam date** to keep flash tidy.

### Clock Control Page (All Button Actions via Web UI)
- The **Clock Control** page (`/dashboard`) mirrors **every physical button action** directly from your phone or PC—ideal if buttons aren't installed or you want remote control:
  - **Start Timer** — starts the active Exam Timer or Subject Timer.
  - **Stop Timer / Alarm** — pauses the running timer or silences an active alarm.
  - **Reset Active (5s)** — performs the equivalent of the 5-second long-press reset on the active timer/subject.
  - **Next Mode** — cycles through the clock modes (`MODE 0: Default Clock/Weather`, `MODE 1: Exam Timer`, `MODE 2: Subject Timer`, `MODE 3: Reminder`).
- It also displays live **Current Mode**, **Active Timer / Subject**, **Timer State**, **Alarm Status**, and a real-time **Exam Timer & Subjects** overview table.

### IoT Connectivity & Resilience
- **Resilient Wi-Fi + Offline Mode:** Keeps clock, alarms, reminders, and timers running offline if internet or Wi-Fi drops.
  - Falls back to `StudentClock-AP` (`192.168.4.1`) when offline so you always have local access.
  - Automatically shuts off the AP and returns to pure STA mode once Wi-Fi reconnects.
  - Retries Wi-Fi in the background (**every 30 s** before first boot connection; **every 5 min** after later drops).
- **NTP Time Sync + Manual Time Entry:** Syncs via `pool.ntp.org` / `time.nist.gov` with configurable timezone offset. If booted without Wi-Fi, you can set date/time manually from `/config`.
- **OpenWeatherMap Integration:** Fetches current temperature and weather condition for your chosen city every `10–200` minutes.
- **Telegram Bot Integration:** Supports both **Private (Bot ID) chat** and **Group chat** modes for remote queries and alerts (see configuration section below).
- **mDNS Discovery:** Reachable on the local network at `http://stclk-<chipid>.local/` (in addition to its IP address).
- **Diagnostics & Web OTA:** Optional **System Diagnostics** (`/sysLogs`: heap, uptime, Wi-Fi RSSI, live/historical network error tracking, LittleFS file manager) and **Firmware Update** (`/update`) when included in the binary build.

---

## Hardware Requirements & Pinout

See `circuit_diagram.svg` for the unified wiring diagram (including manual programming pins directly on the controller block).

| Component | Module Pin | NodeMCU Pin | ESP8266 GPIO | Notes |
| :--- | :--- | :--- | :--- | :--- |
| **16×2 I2C LCD** (`0x27`) | `VCC` / `GND` | `VIN` (5V) / `GND` | — | Powered from `+5V` rail |
| **16×2 I2C LCD** (`0x27`) | `SDA` / `SCL` | `D2` / `D1` | `GPIO4` / `GPIO5` | Default I2C bus |
| **TM1637 4-Digit LED** | `VCC` / `GND` | `VIN` (5V) / `GND` | — | Optional in LCD-only builds |
| **TM1637 4-Digit LED** | `CLK` / `DIO` | `D5` / `D6` | `GPIO14` / `GPIO12` | Shared clock/data pins |
| **Button 1 (BTN1)** | `SIG` | `D7` | `GPIO13` | Active-HIGH; Action / Alarm Stop / Long-Press Reset |
| **Button 2 (BTN2)** | `SIG` | `D0` | `GPIO16` | Active-HIGH (no internal pull-up); Mode / Home |
| **Active Buzzer** (`+ 2N2222A + diode`) | `(+)` → `+5V`, `(−)` → `2N2222A` `C` | `D8` (via `1 kΩ`) | `GPIO15` | `2N2222A` `E`→`GND`; `10 kΩ` B→GND; freewheel diode cathode to `+5V` |

**Active Buzzer Driver Wiring (`2N2222A` + Freewheel Diode):**
- `D8 (GPIO15)` → **`1 kΩ` resistor** → **`2N2222A` Base (`B`)**
- **`10 kΩ` stability pull-down resistor** from **`2N2222A` Base (`B`) → `GND`**
- **`10 kΩ` boot pull-down resistor** from **`D8 (GPIO15)` → `GND`** *(keeps `GPIO15` LOW at boot for normal startup and flashing)*
- **`2N2222A` Emitter (`E`)** → **`GND`**
- **`2N2222A` Collector (`C`)** → **Active Buzzer `(−)`**
- **Active Buzzer `(+)`** → **`+5V`**
- **Freewheel (Flyback) Diode (`1N4148` or `1N4007`)** across the buzzer terminals with the **cathode stripe facing `+5V`**.

**Manual Programming Connections (bare ESP-12F builds):**
- **`EN / CH_PD`** → **`10 kΩ` pull-up resistor** → **`+3.3V`**
- **`GPIO0`** → **`PROG BTN` (momentary switch)** → **`GND`** *(hold LOW at power-up/reset to enter UART flash mode)*
- **`GPIO15 (D8)`** → **`10 kΩ` pull-down resistor** → **`GND`**

**Power Supply & Regulation:**
- Feed from a quality **5V / 2A DC power adapter** with a short, thick cable.
- Regulate `5V` down to **`3.3V`** (e.g., `AMS1117-3.3`) with a **`1000 µF / 10V` electrolytic capacitor in parallel with a `0.1 µF` ceramic capacitor** on the **`3.3V` output side**.

---

## Flashing the Firmware (`.bin`)

Use **esptool** (or ESP Flash Download Tool) on a **4MB ESP8266 (NodeMCU 1.0 / ESP-12E / ESP-12F)**:

```bash
esptool.py --port COMx --baud 115200 write_flash 0x00000 StudentSubjectTimer.bin
```

*(Replace `COMx` with your serial port, e.g., `COM3` on Windows or `/dev/ttyUSB0` on Linux. On a fresh board, you can run `esptool.py --port COMx erase_flash` once first.)*

---

## First-Time Setup & Configuration Guide

1. **Power on the clock.** On first boot (no Wi-Fi saved), it starts its setup hotspot:
   - **SSID:** `StudentClock-AP`
   - **Password:** `76543218`
2. **Open the Configuration Portal:** Connect your phone/PC to `StudentClock-AP` and open **`http://192.168.4.1/config`**.
   - Login with username **`admin`** and password **`76543218`**.
3. **Configure Wi-Fi:**
   - Click **Scan Networks**, select your 2.4 GHz Wi-Fi network (or type the SSID manually).
   - Enter your Wi-Fi password and click **Save WiFi & Restart**.
   - Once connected, the clock switches off AP mode and is reachable via its assigned IP or **`http://stclk-<chipid>.local/`**.
   - *(Note: For security, the saved Wi-Fi password is never displayed back in the password field after saving.)*
4. **Configure Timezone & Manual Time:**
   - Set your **Timezone Offset** (in minutes from UTC, e.g., `330` for IST `+05:30`).
   - If you have no internet access, enter the current Date/Time manually from `/config` so alarms and reminders work offline.
5. **Configure Weather (OpenWeatherMap):**
   - Create a free API key at [openweathermap.org](https://www.google.com/search?q=https%3A%2F%2Fopenweathermap.org%2F).
   - In `/config`, enter your **API Key**, **City / Location** (e.g., `Hyderabad,IN`), and **Fetch Interval** (`10–200` minutes).
   - Leave the API key blank to disable weather lookups.
6. **Configure Display & Night Scheduler:**
   - Set **TM1637 LED Brightness** (`0–7`).
   - Enable the **Backlight Schedule** and set **On Time** (e.g., `06:00`) and **Off Time** (e.g., `22:00`). The LCD automatically turns off during night hours and wakes up on schedule.
7. **Configure Exam Timer Defaults:**
   - Set default **Hours** and **Minutes**, and toggle the **30-minute** and **10-minute** alerts as needed.

---

## Telegram Bot Configuration (Private & Group Modes)

First, create a bot via **@BotFather** on Telegram:
1. Send `/newbot` to `@BotFather` and follow the prompts.
2. Copy the complete **Bot Token** (format: `123456789:ABCdef...`).
3. Open **`http://<device-ip>/config`** on the clock, paste the token into the **Telegram** section, and save.

Choose **one** active destination mode (the clock keeps both linked IDs saved if you switch between them):

### Option A: Bot ID / Private Chat Communication
1. In the Telegram section of `/config`, select **Private** mode and save.
2. Open your new bot directly in Telegram (search its `@username`).
3. Send **`/start`** to the bot in the private chat.
4. The clock polls Telegram, links your private Chat ID automatically, and confirms the link on `/config`.

### Option B: Group ID Communication
1. Add your new bot to your target **Telegram Group**.
2. In the Telegram section of `/config`, select **Group** mode and save.
3. Send **`/start`** inside the Telegram Group (if group privacy mode blocks commands, either disable privacy via `@BotFather` → `/setprivacy` → `Disable`, or promote the bot to group admin / mention `/start@YourBotUsername`).
4. The clock automatically detects and links the Group Chat ID and shows it as linked on `/config`.

Once linked, the bot delivers daily exam notifications and 60-minute upcoming reminder alerts, and responds to interactive schedule/reminder commands. *(Telegram uses persistent HTTPS/TLS polling every 20 seconds and automatically pauses during active alarm windows and for 30 seconds after web UI clicks to keep browsing responsive.)*

---

## Web Interface Pages

| Route | Page Title | Purpose |
| :--- | :--- | :--- |
| `/` | **Timer Settings** | Add/edit/delete up to 10 subjects & exam timer settings |
| `/alarms` | **Alarms** | Daily alarms manager (up to 10 alarms) |
| `/reminders` | **Reminders** | Dated reminders manager (up to 100 reminders) |
| `/timetable` | **Timetable & Exams** | Weekly timetable & exam schedule manager |
| `/dashboard` | **Clock Control** | **All button actions** (`Start Timer`, `Stop Timer / Alarm`, `Reset Active (5s)`, `Next Mode`) + live status & overview table |
| `/config` | **Configuration** | Wi-Fi, Weather, Timezone, Manual Time, Night Scheduler, Exam Defaults, Telegram |
| `/sysLogs` | **System Diagnostics** | Heap, uptime, Wi-Fi RSSI, error tracking & LittleFS file manager *(when enabled in build)* |
| `/update` | **Firmware Update** | Web OTA firmware uploader *(when enabled in build)* |

---

## Storage (LittleFS)

The firmware manages its own internal files inside LittleFS (2 MB partition):
- `/subjects.json`, `/alarms.json`
- `/timetable.bin`, `/exams.bin`, `/schedule_subjects.bin`, `/reminders.bin`, `/telegram.bin`
- Wi-Fi, timezone, weather, display/night-scheduler, and exam timer settings are stored in EEPROM emulation.

---

## Troubleshooting

- **Cannot reach `http://stclk-<chipid>.local/`:** Use the numeric IP address shown on the LCD or your router's DHCP client list (some Android/guest networks block mDNS).
- **LCD backlight flickers faintly:** Use a shorter, thicker USB cable with a 5V/2A adapter, and ensure the `1000 µF / 10V || 0.1 µF` output capacitors are fitted on the `3.3V` regulator.
- **Telegram shows `TG poll -11`:** This is a brief HTTP read timeout (`1.5 s`). If it only appears occasionally in historical counts (`Last error`), normal polling is fine.
- **Wi-Fi password box looks blank in `/config`:** Intentional for security—re-enter the password only when changing Wi-Fi networks.
