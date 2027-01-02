# ESP8266 Birthday Clock, Weather & Utility Tracker

Firmware for **NodeMCU / ESP-12F (ESP8266)** with a 16x2 I2C LCD display, NTP/offline clock, weather updates, birthday/anniversary rotation, alarms & reminders, utility expense tracking, active buzzer with capacitive touch/PTT stop switch, Web OTA updates, and Telegram bot integration.

This compiled binary is provided free for personal use and redistribution, **"as-is"** without warranty. Source code remains private. Third-party open-source library notices are listed in [THIRD\_PARTY\_NOTICES.md](https://www.google.com/search?q=THIRD_PARTY_NOTICES.md).

## Hardware Wiring (NodeMCU / ESP-12F)

| Component | Pin (Label) | GPIO | Notes | 
| ----- | ----- | ----- | ----- | 
| 16x2 I2C LCD — SDA | `D2` | `GPIO4` | Default I2C address `0x27` | 
| 16x2 I2C LCD — SCL | `D1` | `GPIO5` | Default I2C Wire clock | 
| Active Magnetic Buzzer (+) | `D7` | `GPIO13` | Active-HIGH by default | 
| Capacitive Touch (TTP223 OUT) / PTT Switch | `D5` | `GPIO14` | Silences active alarm/reminder (50 ms debounce) | 

## Circuit Schematic



| Ref | Part / Value | Purpose | Notes |
| ----- | ----- | ----- | ----- |
| **PSU** | 5 V / 1 A–2 A DC Adapter | Main power input | Use 2 A for extra headroom during Wi-Fi TX peaks + buzzer |
| **U1** | AMS1117-3.3 | 3.3 V LDO regulator | Up to 800 mA; feeds ESP-12F & pull-ups |
| **C1** | 10 µF / 16 V electrolytic | Regulator input smoothing | Close to AMS1117 IN/GND |
| **C2** | 1000 µF / 16 V electrolytic | 3.3 V bulk tank cap | Absorbs ESP8266 250–350 mA Wi-Fi TX spikes |
| **C3** | 100 nF ceramic | High-frequency decoupling | Place right next to ESP-12F VCC/GND |
| **R1** | 10 kΩ (1/4 W) | Chip enable pull-up | `EN (CH_PD)` → +3.3 V |
| **R2** | 10 kΩ (1/4 W) | Boot mode pull-down | `GPIO15` → GND |
| **SW1** | Momentary tactile switch | Manual reset | `RST` → GND when pressed |
| **R3** | 1 kΩ (1/4 W) | Base current limiter | `GPIO13 (D7)` → 2N2222A Base |
| **R4** | 10 kΩ (1/4 W) | Base pull-down | 2N2222A Base → GND (prevents false chirps at boot) |
| **Q1** | 2N2222A (NPN) | Low-side buzzer driver | Protects `GPIO13` from inductive coil current |
| **D1** | 1N4007 (or 1N4148) | Flyback diode | Cathode band → +5 V (or +3.3 V), Anode → Q1 Collector |
| **BUZ1** | Active magnetic buzzer | Alarm / Reminder sound | 5 V buzzer on +5 V rail; for 3.3 V buzzer, connect (+) & D1 band to +3.3 V |

> **Notes:** Keep **C2 (1000 µF)** and **C3 (100 nF)** close to the ESP-12F power pins. With only **R1** and **R2**, the ESP-12F relies on internal pull-ups for **GPIO0** and **GPIO2**; to flash over USB-TTL, hold **GPIO0** to GND while pressing **SW1** (external 10 kΩ pull-ups on RST/GPIO0/GPIO2 are optional in electrically noisy environments). If your 5 V I2C LCD backpack has built-in pull-ups to 5 V, remove them or add a 3.3 V/5 V I2C level shifter on SDA/SCL.

## First-Time Setup (AP Mode)

1. Power on the device. If no Wi-Fi network is saved or reachable, it starts its own hotspot:

   * **Wi-Fi Name (SSID):** `EVENTS-CLOCK`

   * **Password:** `76543218`

2. Connect your phone or laptop to `EVENTS-CLOCK`.

3. Open a browser and go to **`http://192.168.4.1`** (or the IP shown on the LCD).

4. In **Config**, scan and select your home Wi-Fi, enter its password, and click Save. The clock reboots and connects automatically.

## System Configuration Guide

Open the device IP shown on the LCD (or `http://bdayclk-<chipid>.local`) in any browser on your local network.

### 1. Wi-Fi

* Go to **Config → Wi-Fi Settings**.

* Click **Scan**, choose your 2.4 GHz network, enter the password, and save.

* If Wi-Fi drops, the clock stays running offline, displays `WiFi Down: NoWx` in the weather slot, opens the `EVENTS-CLOCK` AP as fallback, and retries your saved Wi-Fi every 5 minutes in the background.

### 2. Time (Wi-Fi & Non-Wi-Fi / Offline Mode)

* **With Wi-Fi:** Time syncs automatically via **NTP** (with an HTTP time fallback if NTP is blocked) and resyncs every 3 hours. Choose 12-hour/24-hour and `DD/MM/YYYY` / `MM/DD/YYYY` format in **Config**.

* **Without Wi-Fi (Offline Mode):** Connect to the `EVENTS-CLOCK` hotspot, open **Config → Open Manual Time Setup** (`/time`), enter the current date and time, and save. The clock continues keeping time internally while powered on (note: without an RTC module, time resets on power loss until set again).

### 3. Weather

* Go to **Config → Weather**.

* Enter your **OpenWeatherMap API Key** (free account at openweathermap.org) and city (e.g., `Hyderabad,IN`).

* Toggle weather **Enabled** and save. When offline, the LCD displays `WiFi Down: NoWx`.

### 4. Telegram Bot (Optional)

* Create a bot via **@BotFather** on Telegram and copy the Bot Token.

* Go to **Config → Telegram Notifications**, paste the **Bot Token**, and save.

* Add the bot to your Telegram group (or message it directly) and send **`/start`** in the group to register the Group Chat ID automatically.

* Use the **Send Events/Reminders to Telegram Group** checkbox to choose where automatic notifications go:

  * **Checked:** Sends daily events and 2-minute reminder alerts to the **registered group**.

  * **Unchecked:** Sends them to the **owner's private chat**.

### 5. Events Database (Binary Compact Format)

* All events are stored in a single compact binary file: **`/events.bin`** (64 bytes per record).

* Go to **DB Config** to:

  * **Upload CSV** (`YYYY-MM-DD,TYPE,NAME`, e.g., `1990-05-14,BD,Alice`) — converts directly into `/events.bin` and removes the temporary CSV from flash.

  * **Download CSV** — generates and downloads a backup CSV on the fly from `/events.bin`.

  * **Upload / Download `.bin`** — direct backup and restore.

  * **Compact** — removes soft-deleted records to reclaim flash space.

  * **Flash File Manager** — dropdown to download (or delete, if enabled in the build) files stored on LittleFS.

* Supported event type codes: `BD` (Birthday), `WA` (Wedding Anniversary), `EN` (Engagement), `OT` (Other).

### 6. OTA Firmware Updates

* In **Config → OTA Updates**, select **Web Flasher** and click **Save & Restart**.

* After the reboot banner clears, click **Web OTA Update** (or open `/update`) and upload the new `.bin` file.

## Telegram Commands

Commands work in your registered **group** or **owner private chat** and reply in the same chat they were sent from. Normal chat messages and unknown commands are silently ignored.

| Command | Description | 
| ----- | ----- | 
| `/help` or `/start` | Show all available commands | 
| `/time` | Show current local date and time (12h AM/PM) | 
| `/events` | List today's birthdays/events | 
| `/reminder` | List all saved reminders | 
| `/utilityname` | List tracked utilities with deposit & balance | 
| `/utilitydetails <name>` | Show last 5 transactions for a utility | 
| `/depositupdate <id|name> <amt>` | Add a deposit and update balance | 
| `/utilityupdate <id> <qty> <cost>` | Log a new utility purchase | 
| `/stop` or `/ptt` | Silence the active alarm or reminder buzzer | 
| `/stats` | Show free heap, uptime, and Wi-Fi RSSI | 
| `/reboot` | *(Owner private chat only)* Restart the ESP8266 | 

## Web Pages

* **`/` (Events):** AJAX table for adding, editing, deleting, searching, and paging events without full page reloads.

* **`/alarms` (Alarm/Reminder):** 10 daily alarms and 15 dated reminders, Silent/Away buzzer toggle, and a red **PTT — Stop Buzzer** button at the top.

* **`/utilities` (Utilities):** Track utility deposits, purchases, monthly summaries, and yearly rollups stored in compact binary files (`/util_dep.bin`, `/util_det.bin`, `/util_sum.bin`, `/util_yr.bin`).

* **`/config` (Config):** Wi-Fi, time/date format, LCD backlight toggle, weather, Telegram, and OTA settings.

* **`/db` (DB Config):** Binary DB import/export, compaction, and Flash File Manager.

* **`/syslog` (Sys Logs):** Optional diagnostic/crash-export page (enabled at compile time via `sysLogSwitch`).

## Capabilities & Limitations

### What the System Can Do

* Runs reliably on a single ESP8266 / ESP-12F with an I2C 16x2 LCD.

* Rotates Date, Weather, and up to **27** same-day events on the LCD; if more than 27 exist, the LCD scrolls `"More Events, Search Using Date in portal"` while **Telegram still sends 100%** of today's events.

* Stores events, alarms/reminders, and utilities in compact fixed-size binary files on LittleFS.

* Sends Telegram reminder alerts 2 minutes ahead of scheduled time (even in Silent/Away mode).

* Silences active buzzers via the physical touch/PTT switch (`GPIO14`/`D5`), the red web PTT button, or Telegram (`/stop` or `/ptt`).

* Supports HTTP Web OTA firmware updates directly from a browser.

### Current Limitations

* **2.4 GHz Wi-Fi only** (ESP8266 hardware does not support 5 GHz).

* **No hardware RTC:** Without Wi-Fi, manually set time resets after a power loss or reboot.

* **No physical battery backup:** Requires continuous 5V USB power.

* **Single-threaded ESP8266 memory limits:** Heavy concurrent browser requests while Telegram TLS handshakes are active can temporarily delay responses or skip a poll cycle (protected by heap guards).

* **No multi-user login/authentication** on the local web UI — intended for trusted home Wi-Fi networks only.

* **Weather requires an internet connection** and a valid OpenWeatherMap API key.

* **Plain HTTP local web portal** (HTTPS is only used outbound to Telegram).

## Flashing the `.bin` File

Use **ESPHome Flasher**, **esptool.py**, or **NodeMCU PyFlasher** at **115200 baud**:

```
esptool.py --port COMx --baud 115200 write_flash 0x0 BirthdayClockWeatherNTP.ino.bin

```

Replace `COMx` with your serial port (e.g., `COM5` on Windows or `/dev/ttyUSB0` on Linux).

## License & Third-Party Libraries

This compiled firmware binary is provided **free of charge** for personal use and redistribution, **"as-is"** without warranty. The application source code (`.ino`) remains **private** and is not part of this release.

Open-source components compiled into this binary remain under their respective licenses. See **[THIRD\_PARTY\_NOTICES.md](https://www.google.com/search?q=THIRD_PARTY_NOTICES.md)** for full attributions and license notices:

| Library | License | Purpose |
| ----- | ----- | ----- |
| **ESP8266 Arduino Core 3.1.2** (`ESP8266WiFi`, `ESP8266WebServer`, `ESP8266HTTPClient`, `ESP8266mDNS`, `ESP8266HTTPUpdateServer`, `Wire`, `WiFiUdp`) | **LGPL-2.1** | Core networking, web server, OTA, and hardware drivers |
| **LittleFS** | **BSD-3-Clause** | On-chip flash filesystem |
| **BearSSL** (via `WiFiClientSecure`) | **MIT** | Outbound HTTPS/TLS for Telegram API |
| **ArduinoJson** | **MIT** | JSON filtering and parsing |
| **LiquidCrystal_I2C** | **MIT** *(Copyright (c) 2025 Martin Kubovčík)* | 16x2 I2C LCD driver |

### Files in This Folder

* `README.md` — Setup, configuration, wiring, and usage guide

* `BirthdayClock_Schematic.svg` — Circuit schematic embedded above

* `BirthdayClockWeatherNTP.ino.bin` — Prebuilt firmware binary

* `THIRD_PARTY_NOTICES.md` — Third-party open-source library credits and license notices

## Disclaimer

This firmware is provided **"as is"**, without warranty of any kind, express or implied. In no event shall the author be liable for any claim, damages, data loss, or other liability arising from the use of this firmware.

**Backup Notice:** Always keep regular backups of your data (via **DB Config → Download CSV / Download `.bin`** and utility exports) before updating firmware, compacting the database, deleting files, or making hardware changes. The author is not responsible for any loss or corruption of data due to power failure, flash wear, OTA updates, misconfiguration, hardware faults, or any other reason. Do not expose the device directly to the public internet without a firewall or VPN.