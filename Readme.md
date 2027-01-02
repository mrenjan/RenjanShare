# RenjanShare

A collection of free, compiled DIY electronics and ESP8266 firmware releases by **mrenjan**.  
**Download Hub:** https://mrenjan.github.io/RenjanShare/  
**Support / Donate:** https://github.com/sponsors/mrenjan

## Projects

| Project | Hardware | Description | Folder |
| :--- | :--- | :--- | :--- |
| **WifiRangeExtender** | ESP-12F / ESP-07S (4 MB) | Zero-heap Wi-Fi extender with MAC allowlist firewall, TCP/UDP port forwarding (up to 8 devices), and OTA updates. | [`ESP12F_8266/WifiRangeExtender`](ESP12F_8266/WifiRangeExtender) |
| **BirthdayClockWeatherNTP** | ESP-12F / NodeMCU (4 MB) | 16x2 I2C LCD clock with NTP/offline time, weather, birthday/anniversary rotation, alarms & reminders, utility tracker, touch/PTT buzzer stop, Web OTA, and Telegram bot commands (GPL-3.0). | [`ESP12F_8266/BirthdayClockWeatherNTP`](ESP12F_8266/BirthdayClockWeatherNTP) |
| **StudentSubjectTimer** | ESP-12F / NodeMCU (4 MB) | IoT study clock with 16x2 I2C LCD & TM1637 7-segment LED display, auto night LCD scheduler, NTP/offline time, weather, exam countdown & 10 subject timers, 10 alarms/100 reminders, timetable & exam schedules, active buzzer driver, Clock Control web UI, OTA updates, and Telegram bot commands (private & group). | [`ESP12F_8266/StudentSubjectTimer`](ESP12F_8266/StudentSubjectTimer) |

*(Open any project folder above for its `.bin` download, flashing settings, setup guide, license details, and `THIRD_PARTY_NOTICES.md`.)*

## Usage & Licensing
All compiled binaries in this repository are provided free for personal use and redistribution, **"as-is" without warranty**. Licensing varies by project — check each project folder for its specific license (for example, `BirthdayClockWeatherNTP` is released under GNU GPL v3.0, while other projects may remain closed-source). Third-party open-source library credits are included inside each project folder.

## General Limitations of ESP8266
ESP8266 chips are low-cost **2.4 GHz-only** microcontrollers (no 5 GHz support) with a single-core CPU and limited RAM, so they are best suited for sensors, smart-home devices, and light local web traffic rather than high-speed broadband replacement. Realistic NAPT/extender throughput is modest (typically a few Mbps on a single hop and lower if cascaded) and heavy concurrent HTTPS or HD video streams can cause slowdowns or resets. Reliable long-term operation also depends on a clean, stable **3.3 V power supply** capable of handling brief Wi-Fi transmit current spikes, and the SoftAP radio supports at most **8 simultaneous clients**.
