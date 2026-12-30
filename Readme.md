# RenjanShare — ESP8266 & IoT Firmware Releases

Public repository hosting precompiled firmware binaries (`.bin`), setup guides, and utilities for **ESP8266**, **ESP-12F**, and **ESP-07S** microcontrollers.

---

## Featured Projects

### [ESP8266 Wi-Fi Range Extender (`WifiRangeExtender`)](./ESP12F_8266/WifiRangeExtender)
A lightweight, zero-heap **ESP8266 Wi-Fi repeater and range extender firmware** (`WifiRangeExtender.ino.nodemcu.bin`) built for long-running stability on **ESP-12F** and **ESP-07S** (4 MB flash) modules.

* **Direct Links:** [Project Folder & Setup Guide](./ESP12F_8266/WifiRangeExtender) | [Download `.bin` Firmware](./ESP12F_8266/WifiRangeExtender/WifiRangeExtender.ino.nodemcu.bin) | [Web Landing Page](./ESP12F_8266/WifiRangeExtender/index.html)
* **Key Capabilities:**
  * **NAT Wi-Fi Repeater:** Extends existing 2.4 GHz Wi-Fi networks with no cloud dependency or monthly fees.
  * **Incoming Connection Control (MAC Allowlist):** Block unauthorized devices live without rebooting and view recently blocked MAC addresses.
  * **Dynamic Port Forwarding (`/portmap`):** Forward up to 8 TCP/UDP ports to connected local sensors or devices with deterministic static DHCP reservations.
  * **Built-In Web Management:** Configure via `http://192.168.4` with OTA firmware updates (`/update`), LittleFS file manager (`/files`), system diagnostics (`/sysLogs`), and offline password recovery.
  * **Zero-Heap Stability:** Written in stack-buffered C with zero dynamic heap churn for continuous 24/7 operation.

---

## Repository Structure

| Path | Description |
| :--- | :--- |
| [`ESP12F_8266/WifiRangeExtender`](./ESP12F_8266/WifiRangeExtender) | Precompiled ESP-12F / ESP-07S Wi-Fi Range Extender `.bin`, full setup documentation, and third-party notices. |

---

## License & Notices
Individual projects include their own terms and open-source attributions. See [`THIRD_PARTY_NOTICES.md`](./ESP12F_8266/WifiRangeExtender/THIRD_PARTY_NOTICES.md) inside each project folder for details.
