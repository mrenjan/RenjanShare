# Student Subject Timer and Clock — User Guide

**Document scope:** This guide describes the features and limits implemented in the accompanying `StudentSubjectTimer.ino` workspace copy, inspected on 23 November 2026. A device only has these features after this sketch has been compiled and flashed to it. If the firmware on the physical clock differs, its screens and limits may differ too.

## 1. What this device is

The Student Subject Timer is an ESP8266-based desk clock and study aid. It combines a local clock, study timers, daily alarms, dated reminders, timetable and exam records, a small web interface, and optional internet services such as weather and Telegram.

It is an **IoT device** because it can connect to Wi-Fi, provide a local web interface, and exchange data with internet services. It is **not an AI device**: it does not learn, predict, or make decisions using a machine-learning model. Its timers, schedules, alarms, and notification rules are programmed rules.

It is intended for students and families, and can also be useful to a teacher managing a small personal timetable. It is a convenience clock and study timer, not a safety-critical alarm or a guaranteed real-time system.

## 2. Hardware and displays

The sketch is designed for an ESP-12F / ESP8266 board connected to:

| Part | Purpose |
|---|---|
| 16×2 I²C character LCD, address `0x27` | Clock/date, timer details, weather, scrolling alarm/reminder text, and status messages |
| TM1637 four-digit display | 12-hour clock as hours and minutes, with a blinking colon |
| Two physical buttons | Start/stop, reset, mode navigation, home, and alarm stop actions |
| Passive magnetic buzzer on a PWM-capable output | Alarm and exam-alert sounds |
| Wi-Fi | Local web access, NTP time, weather, and Telegram, when configured |

The four-digit display has no AM/PM indicator and does not show seconds. The LCD is the display that shows seconds. LCD and buzzer refreshes are software-controlled by the ESP8266 loop.

The sketch's pin assignments are GPIO 14 (TM1637 CLK), GPIO 12 (TM1637 DIO), GPIO 13 (Button 1), GPIO 16 (Button 2), and GPIO 15 (buzzer). Check the board wiring and electrical levels before using a different ESP8266 board or changing connections.

## 3. Operating modes and physical controls

### Clock and weather

The default mode shows local time and date. When weather is configured and available, the LCD alternates between the date and weather view about every five seconds. On a four-digit display, the clock is shown in 12-hour form as `HH:MM`; AM/PM appears on the LCD.

Until the device has valid time, it shows a Wi-Fi/time-wait screen. If it is in setup access-point mode, it shows the AP address instead. After Wi-Fi connects, the device briefly shows its address on the LCD.

### Exam timer

The exam timer is a countdown. Its configured duration can be up to 12 hours plus 59 minutes. Optional alerts can beep at half-hour marks and at ten minutes remaining. The end of the timer produces a short beep pattern. Exam duration and alert preferences are saved; the elapsed state of a timer currently in progress is held in RAM and is lost after a restart.

### Subject timer

The subject timer is a stopwatch associated with a subject name. Elapsed time accumulates for that subject. Stopping or switching away saves the accumulated time to `subjects.json`; a restart while the stopwatch is running can lose the interval since its last save.

The device supports up to 10 saved subjects. The name field holds up to 31 bytes plus its terminating byte; long non-ASCII names can use more than one byte per visible character.

### Daily alarms and dated reminders

Daily alarms repeat every day. Reminders are one-time date-and-time events. Both can sound the buzzer and scroll their label or event text on the LCD. More details and limits are in [Alarms and reminders](#7-alarms-and-reminders).

### Button actions

The buttons are ignored during the first four seconds after boot.

| Action | Button 1 | Button 2 |
|---|---|---|
| Short press (under 2 seconds) | Stops an active alarm; otherwise stops exam-alert beeps, starts/pauses the exam timer, or starts/pauses the subject stopwatch, depending on mode | Stops/finalizes a running exam or subject timer, then advances from Clock → Exam → Subject(s) → Clock |
| Hold for 5 seconds | Resets the current subject's accumulated time or resets the exam timer | Stops/finalizes a running timer and returns to Clock mode |

During an active alarm, Button 1 should be tapped briefly to stop it. Mode navigation is ignored while an alarm is active. The 2-to-5-second range has no separate button action. Long-press confirmation messages briefly pause normal loop work while displayed.

## 4. Accessing the web pages

The clock serves its pages over local **HTTP**, normally on port 80. Once connected to a home Wi-Fi network, use the address shown on the LCD or Configuration page. The hostname is generated per device in the form `stclk-XXXXXX.local`; `.local` name resolution depends on the phone/computer and network, so use the IP address if the name does not resolve.

If Wi-Fi has not been configured, the clock starts a setup network named **StudentClock-AP**. If a configured network is not reached after about 25 seconds at startup, the clock also starts this fallback network. After a runtime Wi-Fi loss, it tries to restore the access point after about 60 seconds. The display shows the address to open in a browser.

The current sketch has these web pages:

| Page | URL | Main use |
|---|---|---|
| Timer Settings | `/` | Configure the exam timer; add, edit, delete, and view saved study subjects and their elapsed time |
| Alarms | `/alarms` | Manage repeating daily alarms |
| Reminders | `/reminders` | Manage dated one-time reminders |
| Timetable & Exams | `/timetable` | Enter/view weekly timetable rows and dated exam rows |
| Clock Control | `/dashboard` | View device status and control timer/mode functions; stop an active alarm |
| Configuration | `/config` | Wi-Fi, weather, timezone, display, manual time, and Telegram setup |
| System Diagnostics | `/sysLogs` | View heap/network/storage/reset details and inspect LittleFS files |
| Firmware Update | `/update` | Upload firmware over the local network |

Pages require HTTP Basic Authentication. The current source has these credentials hard-coded:

| Item | Current value in this sketch |
|---|---|
| Web username | `admin` |
| Web password | `76543217` |
| Setup AP password | `76543217` |

These are shared defaults, not per-user secrets. The web interface does not provide a setting to change them. Change the source values and rebuild before giving the device access to an untrusted network.

An active alarm does not block opening the pages or adding/editing/deleting stored data. The dashboard's timer-control actions (other than stopping the alarm) are rejected until the alarm is stopped; this keeps the active timer state from being changed accidentally.

The page sender streams embedded HTML in small chunks and yields between chunks. Browser API calls from these pages are serialized, and a failed GET is retried once. Those measures reduce incomplete-page and overlapping-request problems; they cannot prevent failures caused by a weak Wi-Fi link or a device/network timeout. A failed save response can be ambiguous: the device may have saved the row even if the browser did not receive confirmation. Refresh and check the table before submitting the same row again.

## 5. User configuration

Open **Configuration** (`/config`) to change the following settings.

### Wi-Fi

Scan for networks or enter an SSID and password, then save. The device restarts to apply new Wi-Fi credentials. Reset Wi-Fi clears the saved station credentials and returns the device to setup AP mode.

### Clock and timezone

When online, the clock requests network time from `pool.ntp.org` and `time.nist.gov`. Enter the local UTC offset in minutes. The allowed range is −720 to +840 minutes; for India, the default is **+330**. This is a fixed offset: daylight-saving changes are not calculated automatically.

Without internet time, a date/time can be entered manually from Configuration. There is no battery-backed RTC in the sketch, so after power loss or restart the clock needs NTP or a new manual time before scheduled events can be evaluated reliably.

### Weather

Weather is optional. Add an OpenWeather API key, a city/location (default `Hyderabad,IN`), and a fetch interval from 10 to 200 minutes (default 30). Weather comes from an external service, so it requires Wi-Fi/internet and a valid key. A failed retrieval can leave the previous weather text visible or no weather text available; it does not mean that local timers or stored data are unavailable.

### Display

TM1637 brightness ranges from 0 to 7 (default 2). LCD backlight scheduling is optional and disabled by default; the stored default schedule is 06:00 to 22:00. The schedule can span midnight.

### Exam timer

On Timer Settings, exam duration can be configured in hours and minutes, with optional half-hour and ten-minute alerts. The accepted ranges are 0–12 hours and 0–59 minutes; use a non-zero total duration.

### Telegram

Telegram is optional. Enter the full **BotFather token** (the value containing a colon), not the numeric bot ID. Add the bot to the intended Telegram group, then send `/start@YourBotName` in that group. The device captures and stores the group ID. The configuration page can clear the saved token or group link.

## 6. Timetable and exam schedule

The **Timetable & Exams** page stores two kinds of schedule rows:

* **Timetable:** recurring weekly rows with a timetable/class name, weekday, start/end time, and subject. The weekday selector retains its value after an entry so several subjects can be entered for the same day. The table is ordered Monday through Sunday.
* **Exams:** dated rows with an exam-set name, date, start/end time, and subject. The default order is date; a second sort option orders by exam-set name.

Several subjects can be entered for the same class and weekday when they have different, non-overlapping time ranges. Overlapping rows are rejected within the same timetable/class on the same weekday, and within the same exam set on the same date, even if the subject names differ. The same time can be used in a different class/set. Start and end are on the same day; an end time must be later than its start time.

The timetable/exam database limits are listed in [Database and record limits](#10-database-and-record-limits). Timetable rows are not automatically removed. Exam sets are permanently removed by maintenance when the latest exam date in a set is at least one calendar month old. Keep a separate copy if an old exam history is needed.

## 7. Alarms and reminders

### Daily alarms

An alarm is a daily repeating time with a name. The page displays time in 12-hour AM/PM format. Up to 10 alarms can be stored. Alarm names are kept in a 101-byte field (up to 100 bytes plus a terminator); use short names and avoid relying on more than 100 encoded bytes. Alarm names must be unique without regard to letter case. Different alarms may share a time; their names can be included in the active scroll.

### One-time reminders

Each reminder has a local date, time, and event text, for example `23/11/2026 07:00 AM — Submit Physics Record`. The list displays dates as `dd/mm/yyyy` and time as 12-hour AM/PM. Event text is limited to **100 Unicode characters**; the page shows a live count and warns when the limit is exceeded. The form uses autocomplete-off fields, but the reminder is saved on the device after submission.

Up to 100 reminders can be stored. A reminder is not an annual event: birthdays must be entered again for the next year. A monthly maintenance pass permanently deletes reminders with a date before the current local date. Expired reminders are not an archive.

### What happens when an event is due

The schedule index is rebuilt in RAM when the date changes or alarm/reminder data changes. It stores an event type, time, and reference, rather than copying every reminder message into a second persistent index file. The reminder text is read from LittleFS when it is needed for display. The RAM index can hold up to 110 events (100 reminders plus 10 alarms); it is not a separate database file.

The scheduler checks the current local minute. A reminder-only alarm can ring for up to two minutes. A daily alarm can ring for up to ten minutes. If another scheduled event occurs while an alarm session is active, its text is added to the scroll sequence; a normal alarm joining a reminder session raises the session's ceiling to ten minutes from the original session start. Button 1 or the Clock Control page's stop control can stop the alarm. The reminder becomes the active mode while a reminder is being shown, and its event text is available to the dashboard/status display.

## 8. Telegram features and behavior

When Wi-Fi, the bot token, and the group link are available, the linked group can use:

| Command | Result |
|---|---|
| `/start` | Welcome/help message for the linked group |
| `/help` | Command list |
| `/status` | Current device status |
| `/exam` | Today's exam list, with page/detail buttons when needed |
| `/exam <name>` | Search exams by set/name prefix |
| `/timetable` | Weekday menu |
| `/timetable 1` through `/timetable 7` | Show Monday through Sunday respectively |
| `/timetable <class>` | Search timetable by class/name prefix |
| `/reminder` | Show today's reminders, with paging buttons when needed |

The clock also attempts to send an upcoming reminder notice about 60 minutes before its trigger time. It makes a best effort while network and cloud work are available; it is not a guaranteed delivery service. Device power, internet access, Wi-Fi quality, and active alarms affect when it can send.

Telegram polling is scheduled about every 20 seconds when idle. After activity, the firmware can temporarily poll every six seconds for four polls. After a failed poll it waits about 60 seconds before retrying. The poll requests one update at a time, so a backlog of group commands can take time to drain. Updates are left unacknowledged when the device fails to process/reply, so they can be retried, but delivery is not guaranteed to be exactly once.

Telegram work is deliberately deferred while an alarm is sounding, within 30 seconds before a scheduled alarm/reminder, during OTA upload, when Wi-Fi is disconnected, when heap is below the connection threshold, and while the timetable page is actively being used. Recent web activity also gives the local interface a quiet period before cloud work resumes. Commands sent during these pauses may wait in Telegram until the device polls again.

The Telegram connection is reused when possible, closed on failure or low-memory conditions, and renewed after a maximum age of three hours. Poll calls use a configured 1.5-second HTTP timeout and may retry a failed reused GET once on a fresh connection. TLS certificate identity checking is **disabled in the current sketch** to reduce memory use. Telegram traffic is encrypted, but the device does not validate that the remote TLS certificate belongs to Telegram; this is a security trade-off in this firmware.

## 9. Why seconds can occasionally jump

The screen refresh is scheduled every 500 milliseconds, alarm checks every 100 milliseconds, and the buzzer is serviced from the main loop. This gives the display and controls frequent attention during ordinary local operation.

However, cloud requests are **not fully asynchronous**. Weather uses a synchronous HTTP request with a configured timeout of up to 3 seconds. Telegram uses synchronous HTTPS calls from the same main loop; a slow response, TLS setup, stale connection, retry, or weak Wi-Fi link can hold that loop longer than one display interval. Telegram code services the buzzer and display immediately before and after a request, but cannot guarantee refreshes at every 500-millisecond interval while the networking library is waiting for a response.

When the loop returns, the clock reads current time again, so the LCD may advance by two or more seconds instead of showing every second in sequence. This is a **display refresh delay**, not necessarily a clock losing that amount of time. The stopwatch uses elapsed milliseconds, but its displayed value can also update late. The buzzer and button response can be delayed during a blocking network wait. In particular, a passive buzzer needs software/PWM servicing and does not make network waits disappear.

Persistent Telegram connections reduce the cost of ordinary polls, but do not remove stalls caused by a poor connection, a server delay, or a reconnect. `yield()` helps the ESP8266 Wi-Fi/background system run; it does not make a synchronous request asynchronous or ensure the LCD is redrawn during the wait. Treat small occasional skips as a limitation of this ESP8266 firmware architecture, especially when external services are enabled.

The loop gives local buttons/display and active alarm logic priority before lower-priority cloud and maintenance work, and cloud work is paused around scheduled alarms. Those choices reduce interference; they do not provide hard real-time timing guarantees.

## 10. Database and record limits

The project uses two storage areas: an EEPROM-emulation block for compact configuration, and LittleFS files on the ESP8266 flash for lists, schedules, reminders, and Telegram state. The exact free LittleFS space depends on the board's flash size and firmware partition.

| Store | Contents | Maximum supported records / size |
|---|---|---|
| EEPROM emulation (`EEPROM.begin(512)`) | Wi-Fi credentials, weather key/location/interval, timezone offset, display settings, and exam timer settings | 512-byte EEPROM-emulation region reserved by the sketch; this is configuration, not a row table |
| `/subjects.json` | Subject names and accumulated study seconds | 10 subjects; JSON size varies with names and values |
| `/alarms.json` | Daily alarm names and hour/minute | 10 alarms; JSON size varies with names |
| `/timetable.bin` | Packed weekly timetable records | 8-byte header + up to 96 × 41-byte rows = **3,944 bytes** at capacity |
| `/exams.bin` | Packed dated exam records | 8-byte header + up to 96 × 44-byte rows = **4,232 bytes** at capacity |
| `/schedule_subjects.bin` | Shared subject-name catalog used by timetable/exam rows | 8-byte header + up to 32 × 34-byte records = **1,096 bytes** at capacity |
| `/reminders.bin` | Packed reminder date/time/text and notice flag | 8-byte header + up to 100 × 410-byte rows = **41,008 bytes** at capacity |
| `/telegram.bin` | Packed bot/group link, processed update ID, and notification state | About **114 bytes** for the current packed record |
| RAM daily event index | Today's alarm/reminder type, time, and references | Up to 110 entries; rebuilt as needed; not retained through restart |

The binary schedule/reminder files have a small header containing a format marker, version, and record size. Their rewrite paths use temporary and backup files such as `.tmp` and `.bak` to recover from an interrupted replacement. These are recovery companions, not separate user databases. Subject and alarm JSON files are rewritten directly when saved, so avoid removing power during a save.

The reminders database uses a 401-byte text field per record to support up to 100 Unicode characters, since a Unicode character may require multiple UTF-8 bytes. The schedule subject catalog and set names each allow 31 bytes plus a terminator. Adding more rows requires changing compiled limits and reviewing RAM, LittleFS, JSON/output buffers, and browser/Telegram pagination; the limits are not increased just by adding flash storage.

## 11. Other important limitations and safety notes

* **No battery-backed clock:** time must be synchronized after a restart or set manually. Internet time requires Wi-Fi with internet access.
* **Fixed timezone offset:** daylight-saving changes must be adjusted manually if relevant.
* **Internet dependency:** weather and Telegram need working internet. Local timers and stored records are on the device, but the web UI requires a local Wi-Fi connection to the device.
* **Not a real-time alarm:** network work, Wi-Fi recovery, flash writes, or browser requests can delay display/button/buzzer service. Do not rely on it for a safety-critical or high-consequence alarm.
* **Restart loses transient state:** an in-progress exam timer and active alarm session are held in RAM. Subject time is saved on stopping/switching; an unsaved running interval may be lost on power loss. The currently active event index and fired-event markers are also RAM state.
* **One-time reminders:** there is no recurring birthday/appointment rule. Re-enter future yearly events yourself.
* **Automatic deletion:** old reminders and sufficiently old exam sets are permanently deleted by maintenance. Download/copy records first if you need an archive.
* **Web security:** local pages use HTTP, not HTTPS. Basic Authentication and the hard-coded shared credentials are not suitable for an untrusted network. Keep the clock on a trusted local network and change the source credentials before deployment.
* **Telegram security:** the current memory-saving TLS mode skips certificate verification. Protect the bot token and avoid using a sensitive bot/group on untrusted networks.
* **Flash endurance and power:** data is written when users save or timer totals are committed. Avoid repeatedly power-cycling during writes. Use a stable power supply suitable for the ESP8266 and attached display/buzzer.
* **Capacity is fixed in firmware:** subject, alarm, schedule, and reminder limits are deliberate bounded limits for this ESP8266 build. Expanding them can increase RAM, processing, and flash use and needs code changes.

## 12. Suggested first-use sequence

1. Power the device and wait for the LCD to show either the setup AP address or the connected Wi-Fi address.
2. Connect to `StudentClock-AP` if needed and open the address shown on the LCD. Sign in with the current web credentials.
3. In Configuration, enter the home Wi-Fi credentials and save. The device restarts. If it does not join the network, use the fallback AP again and check the SSID/password.
4. Set the timezone offset. Add an OpenWeather key/location only if weather is wanted. Use manual time only when network time is unavailable.
5. In Timer Settings, set exam duration and add subjects.
6. Add daily alarms on Alarms, dated events on Reminders, and class/exam rows on Timetable & Exams.
7. Configure Telegram only if desired, using the full BotFather token and linking the target group with `/start@YourBotName`.
8. Visit Clock Control and System Diagnostics to verify the current mode, Wi-Fi, time, storage status, and available heap.

## 13. Troubleshooting quick reference

| Symptom | Check |
|---|---|
| `.local` address does not open | Use the IP shown on the LCD or Configuration page. Some phones/routers do not resolve mDNS consistently. |
| Device shows waiting for Wi-Fi/time | Confirm Wi-Fi credentials and internet access; use the fallback AP and set time manually if needed. |
| Weather does not appear | Check API key, city/location, interval, internet access, and OpenWeather service response. A request may take up to its timeout. |
| Telegram does not reply immediately | Confirm bot token and group link; use `/start@YourBotName`; wait through an alarm/cloud pause or retry interval; check Wi-Fi and heap on System Diagnostics. |
| LCD skips a second during a cloud request | This can happen while a synchronous weather or Telegram request occupies the main loop. The underlying time may still be correct; check the clock again after the request. |
| A save reports a fetch/network error | Refresh the relevant table and check whether the row was saved before submitting it again. |
| A schedule/reminder cannot be added | Check the fixed record limit, field length, valid time/date, and overlapping-time rules for the same class/set. |
| Data appears missing after an interrupted save | Check System Diagnostics and the LittleFS files. Binary stores have recovery companions; keep a downloaded copy before deleting or changing files. |

## 14. Terms used in this guide

* **EEPROM emulation:** a small area of flash used like EEPROM for configuration settings.
* **LittleFS:** the ESP8266's flash file system used for JSON and packed binary data files.
* **Packed binary database:** fixed-size records written directly to a file to limit parsing and RAM overhead.
* **Daily event index:** a temporary RAM list of today's alarm/reminder times and references. It is not the full reminder text and is not a saved index file.
* **Synchronous network request:** the code waits for the network library to return before continuing its normal loop work.
* **mDNS:** a local-network naming service that lets some devices open a `.local` hostname instead of typing an IP address.

