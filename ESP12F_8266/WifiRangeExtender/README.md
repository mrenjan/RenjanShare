# ESP8266 WiFi Range Extender (`WifiRangeExtender`)

A lightweight, zero-heap ESP8266 Wi-Fi range extender firmware (`ESP-12F` / `ESP-07S`, 4 MB flash) built for long-running stability, local port forwarding, and incoming connection control—with no cloud or monthly fees.

> **Binary Release Only:** This repository provides the compiled `.bin` firmware free for personal use and redistribution, provided **"as-is" without warranty**. Source code remains private. See [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md) for open-source library credits.

---

## Features
- **MAC Allowlist (Incoming Connection Refusal):** Toggle **Restrict access** to block unauthorized clients automatically, manage devices live via **Allow** checkboxes (no reboot), and inspect the last 5 blocked MACs in **Recently Blocked**.
- **Capacity & Port Forwarding:** Up to **8 Wi-Fi clients** and **8 MAC rules** with dynamic TCP/UDP port forwarding (`Ext Port = 0` for Wi-Fi-only access).
- **Stable DHCP & Collision Handling:** Deterministic static DHCP reservations per mapped MAC (`60s` lease) and single-client deauth on duplicate-IP collisions without tearing down the AP.
- **Dual Passwords & Security:** Separate Wi-Fi AP and Admin web passwords, HTTP Basic Auth, and offline **Forgot Password?** recovery.
- **Maintenance & Diagnostics:** Optional 12-hour **Scheduled Daily Restart** (with disable checkbox), OTA firmware update (`/update`), File Manager (`/files`), `80/160 MHz` CPU clock option, live `/sysLogs` view, and one-click `crash.txt` export.
- **Performance:** Strictly stack-buffered C with zero dynamic heap churn and zero `String` operations.

---

## Flashing Requirements
- **Supported Boards:** `ESP-12F` or `ESP-07S` (**4 MB flash** required; not compatible with 1 MB boards)
- **Arduino/Flash Settings (used for this build):**
  - Flash Size: `4MB (FS:2MB OTA:~1019KB)`
  - MMU: `32KB cache + 32KB IRAM (balanced)`
  - CPU Frequency: `80 MHz` *(switchable to `160 MHz` in the web UI)*
- Download the latest `.bin` from **Releases** and flash it using `esptool` or a browser-based ESP flasher.

---

## Default Details (First Boot)
- **Extender Wi-Fi Name (AP):** `ESP_EXT_XXXXXX` *(last 6 characters from chip ID)*
- **Default Wi-Fi Password:** `76543217`
- **Setup Web Address:** `http://192.168.4.1/` *(or `http://ESP_EXT_XXXXXX.local/`)*
- **Admin Login:** Username **`admin`** | Password **`76543217`**

---

## Quick Setup Guide

### 1. Connect to Your Main Router
1. Connect a phone or laptop to `ESP_EXT_XXXXXX` using password `76543217` *(temporarily turn off mobile data/VPN if the page won't open)*.
2. Open **`http://192.168.4.1/`** *(use `http://`, not `https://`)* and sign in as **`admin`** / **`76543217`**.
3. Click **Scan Networks**, select your main Wi-Fi, and enter its password.
4. *(Optional)* Change **Extender Subnet IP** (default `192.168.4.1`; keep it on a different subnet from your main router, e.g. `192.168.5.1`).
5. *(Optional)* Keep **Target Device Port (Common Internal Port)** at `80` for standard web-based devices/sensors.
6. Change both the **Extender Wi-Fi (AP) Password** and **Admin Web Password** (`8–31` characters).
7. Click **Save & Restart** and wait ~15–20 seconds.

### 2. Configuring Devices & Port Forwarding (`/portmap`)
Open **Manage Sensor Port Forwarding** (`/portmap`) to add up to **8 rules**:
- **MAC Address:** Copy from **Connected Devices** on the main page (e.g., `AA:BB:CC:DD:EE:FF`).
- **Ext Port:** Pick a unique external port such as `8081`, `8082`, `8083` *(never use `80`, or you will override the extender's admin page)*. Use **`0`** (or blank) for **Wi-Fi-only** access.
- Click **Save Mappings & Restart**.
- Reach a mapped device from the main router network via `http://<Extender-Modem-IP>:8081/` or `http://ESP_EXT_XXXXXX.local:8081/`.

### 3. Blocking Unauthorized Devices (MAC Allowlist)
1. First, allow your trusted devices by checking **Allow** under **Connected Devices** *(live, no reboot)* or adding them in `/portmap` (`Ext Port = 0` for Wi-Fi-only devices).
2. Check **Restrict access (allowed MACs only)** on the main page, then save and restart.
3. Unlisted devices are automatically disconnected and logged under **Recently Blocked** (last 5 MACs) on `/sysLogs`.

*(Make sure the phone/laptop you're configuring from is allowed before enabling Restrict access.)*

### 4. Maintenance Pages
- **`/sysLogs`** — Uptime (`D:HH:MM:SS`), heap health, connected client count, port-forward status, **Recently Blocked** MACs, and **Copy for crash.txt**.
- **`/files`** — View, download, or delete LittleFS files (including `/config.json`).
- **`/update`** — Upload a new `.bin` firmware file over Wi-Fi (OTA).

---

## Forgot Admin Password
This firmware includes an offline **Forgot Password?** reset page (`/forgot_password`). Contact the developer with your device's **Chip ID** and **reset counter** to receive a one-time reset code, then set your own new password. The developer cannot view your existing password. *(After 3 wrong attempts, recovery locks for 60 seconds.)*

> Because this is a shared binary, reset codes are intended for convenience rather than high-security environments—always protect your network with a strong Wi-Fi password.

---

## Troubleshooting
- **Browser shows "This site can't be reached":** Make sure the URL begins with **`http://`** (not `https://`), disable mobile data/VPN temporarily, and try the numeric IP instead of `.local`.
- **Internet works, but a forwarded port won't open:** Verify the device MAC appears under **Connected Devices**, confirm **Ext Port** is not `0` or `80`, and check `/sysLogs` to confirm the rule shows **`ACTIVE` / `ONLINE`**.

---

## Third-Party Licenses & Support
Open-source libraries compiled into this binary (ESP8266 Arduino Core, Espressif Non-OS SDK, lwIP, LittleFS, BearSSL, and ArduinoJson) are credited in [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md).

If this firmware saved you some money or helped your project, donations are welcome *(optional)*: `[Add your donation link here]`.
