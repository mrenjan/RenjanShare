# ESP-12F / ESP-07S Wi-Fi Range Extender (`WifiRangeExtender`)

A lightweight, zero-heap ESP8266 Wi-Fi range extender firmware (`ESP-12F` / `ESP-07S`, **4 MB flash**) built for long-running stability, incoming connection control, and local port forwarding—no cloud or monthly fees.

> **Binary Release Only:** This folder (`ESP12F_8266/WifiRangeExtender/`) distributes the compiled `.bin` firmware free for personal use and redistribution, **"as-is" without warranty**. Source code (`.ino`) remains private. Open-source library credits are in [THIRD\_PARTY\_NOTICES.md](https://www.google.com/search?q=THIRD_PARTY_NOTICES.md).

## Initial Configuration (First Boot)

| Setting | Default Value | 
| ----- | ----- | 
| **Extender Wi-Fi Name (AP)** | `ESP_EXT_XXXXXX` *(last 6 characters from chip ID)* | 
| **Default Wi-Fi (AP) Password** | `765432178` | 
| **Setup Web URL** | `http://192.168.4.1/` *(or `http://ESP_EXT_XXXXXX.local/`)* | 
| **Admin Username** | `admin` | 
| **Default Admin Password** | `765432178` | 

### Quick Setup Steps

1. On a phone or laptop, connect to the `ESP_EXT_XXXXXX` Wi-Fi network using password **`765432178`** *(temporarily turn off mobile data/VPN if the setup page won't open)*.

2. Open **`http://192.168.4.1/`** *(type `http://`, not `https://`)* and sign in as **`admin`** / **`765432178`**.

3. Click **Scan Networks**, select your main router Wi-Fi, and enter its password.

4. *(Optional)* Change **Extender Subnet IP** (default `192.168.4.1`; use a different subnet from your main router, e.g., `192.168.5.1`).

5. *(Optional)* Keep **Target Device Port (Common Internal Port)** at `80` for standard web-based devices/sensors.

6. Change both the **Extender Wi-Fi (AP) Password** and the **Admin Web Password** (`8–31` characters).

7. Click **Save & Restart** and wait \~15–20 seconds for the extender to connect to your router.

8. Once connected, you can reach the admin page from your main router Wi-Fi via **`http://ESP_EXT_XXXXXX.local/`** or the extender's **Modem IP** shown in your router's client list.

## Hardware & Circuit Connections

See the schematic in this folder: [ESP-12F / ESP-07S Simple 2-Resistor Circuit (esp12f\_circuit.svg)](https://www.google.com/search?q=.%2Fesp12f_circuit.svg)



### Component List (Minimum Run + Flashing Setup)

* **U1:** `ESP-12F` or `ESP-07S` (**4 MB flash** required; 1 MB boards are not supported)

* **PSU:** `5V / 2A` DC adapter *(minimum 1A recommended)*

* **U2:** `AMS1117-3.3` voltage regulator (`3.3V / 1A` LDO)

* **C1:** `1000 µF / 10V` electrolytic capacitor on the `3.3V` output *(prevents Wi-Fi TX brownout resets)*

* **C2:** `0.1 µF` (104) ceramic capacitor on the `3.3V` output close to `VCC`/`GND`

* **Cin:** `10 µF` capacitor on the `5V` regulator input

* **R1, R2:** **`2 × 10 kΩ`** resistors (`EN/CH_PD` pull-up to `3.3V`, `GPIO15` pull-down to `GND`)

* **SW1:** Switch between `GPIO0` and `GND` *(Close = Flash mode, Open = Run mode)*

* **USB-TTL Adapter (3.3V logic, flashing only):** Connect `TX → RXD`, `RX → TXD`, and `GND → GND` *(do **not** connect its `+5V` or `3V3` pin)*

### Pin Summary

| ESP-12F / ESP-07S Pin | Connection | 
| ----- | ----- | 
| `VCC` | `3.3V` regulated output *(never connect `5V` directly)* | 
| `GND` | Common ground (`0V`) | 
| `EN / CH_PD` | `10 kΩ` pull-up to `3.3V` (`R1`) | 
| `GPIO 15` | `10 kΩ` pull-down to `GND` (`R2`) | 
| `GPIO 0` | Switch (`SW1`) to `GND` *(Open = Run, Close during power-on/reset = Flash)* | 
| `RESET` | Leave open for normal run *(briefly tap to `GND` for manual reset)* | 
| `GPIO 2` | Onboard status LED | 
| `TX` / `RX` | To USB-TTL `RXD` / `TXD` *(only when flashing)* | 

### Flashing Settings

* **Binary File:** `WifiRangeExtender.ino.nodemcu.bin`

* **Flash Size:** `4MB (FS:2MB OTA:~1019KB)`

* **MMU:** `32KB cache + 32KB IRAM (balanced)`

* **CPU Frequency:** `80 MHz` *(switchable to `160 MHz` in the web UI)*

## Project Features

### Kick Off & Block Unwanted Users (Incoming Connection Refusal)

The standout feature of this extender is **owner-controlled access**:

* **MAC Allowlist Mode:** Enable **Restrict access (allowed MACs only)** on the main page and any unlisted device that tries to join your extender's Wi-Fi is **automatically disconnected** (`wifi_softap_deauth`).

* **Live Allow / Kick Checkboxes:** Under **Connected Devices**, check or uncheck **Allow** next to any connected MAC to permit or kick that device **immediately—no reboot required**.

* **Recently Blocked Log:** The last **5** blocked MAC addresses are recorded under **Recently Blocked** on `/sysLogs` so you can see who tried to connect.

* *(Tip: Always allow your own phone/laptop **before** turning on Restrict access.)*

### Other Key Features

* **Capacity & Port Forwarding (`/portmap`):** Up to **8 simultaneous Wi-Fi clients** and **8 MAC rules** with dynamic TCP/UDP port forwarding. Use unique external ports like `8081`, `8082`, `8083` *(never use `80`, or you will override the extender's admin page)*. Enter **`0`** (or blank) for Wi-Fi-only access without port forwarding.

### Important: NAT Mode (No Transparent IP Bridge)

This extender (`WifiRangeExtender`, **single-hop** — *not* `WifiCascadeExtender`) operates as a **NAT/NAPT device**, not a transparent Layer-2 bridge. Devices connected to the extender sit on its own private subnet (e.g., `192.168.4.x`), so your **main router cannot directly see or reach their private IPs**. To access a downstream device from your main Wi-Fi network, map its **MAC address to an external port** in `/portmap` and open the extender's URL with that port number.

**Example:**
Suppose a sensor with MAC `AA:BB:CC:DD:EE:FF` is connected to the extender and runs its own web page on port `80`.

| MAC Address | Ext Port | Result | 
| ----- | ----- | ----- | 
| `AA:BB:CC:DD:EE:FF` | `8081` | Accessible from main Wi-Fi via `http://<Extender-Modem-IP>:8081/` or `http://ESP_EXT_XXXXXX.local:8081/` | 
| `11:22:33:44:55:66` | `0` *(or blank)* | Wi-Fi / internet access only (no incoming port forwarding) | 

*(All mapped devices forward to the single **Target Device Port (Common Internal Port)** on the main page, default `80`.)*

* **WAN Data Meter (64-bit TX / RX):** Tracks upstream public IPv4 traffic (bytes up to Terabytes, excluding local/private LAN traffic such as the admin page) right inside `/sysLogs`.

* **Built-in Wi-Fi Scanner (`/scan`):** Scans nearby 2.4 GHz networks and populates a dropdown on the main setup page.

* **Stable DHCP & Collision Handling:** Deterministic static DHCP reservations per mapped MAC (`60-minute` lease), duplicate AP client IP detection, and safe single-client deauth on collisions without dropping the entire SoftAP.

* **Routine NAPT Maintenance:** Automatically maintains the NAPT table to prevent long-running socket choking over multi-day uptime.

* **Dual Passwords & Security:** Separate Wi-Fi AP and Admin web passwords, HTTP Basic Auth, and an offline **Forgot Password?** reset page (`/forgot_password`).

* **Maintenance & Diagnostics:**

  * **Scheduled Daily Restart** (default `12:00 AM`, customizable hour or disable checkbox)

  * **Scheduled Daily Restart + NTP Time Sync:** Syncs time automatically via NTP (`in.pool.ntp.org` / `time.google.com` / `pool.ntp.org`, default `IST +5:30`) to run an optional daily reboot at your chosen hour (default `12:00 AM`).

  * **`/sysLogs`** — Uptime (`D:HH:MM:SS`), `Build ID`, free & **minimum free heap**, **64-bit WAN TX/RX data meter**, **Internet Health Probe**, **NAPT status**, **Duplicate AP Client IP** flag, connected client count, port-forward status, **Recently Blocked** MACs, and one-click **Copy for crash.txt**

  * **`/files`** — Built-in LittleFS File Manager (view, download, or delete `/config.json`)

  * **`/update`** — Over-the-air (OTA) `.bin` firmware upload

* **Performance:** Strictly stack-buffered C with zero dynamic heap churn and zero `String` operations.

## Forgot Admin Password

On the login prompt, cancel once to view the error screen, then click **Forgot Password?** (`/forgot_password`). Share your device's **Chip ID** and **reset counter** with the developer to receive a one-time reset code, then set your own new password. The developer cannot view your existing password. *(After 3 wrong attempts, recovery locks for 60 seconds.)*

> Because this is a shared binary, reset codes are intended for convenience rather than high-security environments—always keep a strong Wi-Fi password on your network.

## Troubleshooting

* **Browser shows "This site can't be reached":** Ensure the URL begins with **`http://`** (not `https://`), disable mobile data/VPN briefly, and try the numeric IP instead of `.local`.

* **Internet works on extender Wi-Fi, but a forwarded port won't open:** Verify the device's MAC is listed under **Connected Devices**, confirm **Ext Port** is not `0` or `80`, and check `/sysLogs` for **`ACTIVE` / `ONLINE`**.

## Support & Licenses

* **Third-Party Licenses:** [THIRD\_PARTY\_NOTICES.md](https://www.google.com/search?q=THIRD_PARTY_NOTICES.md)

* **Sponsor / Donate (optional):** https://github.com/sponsors/mrenjan