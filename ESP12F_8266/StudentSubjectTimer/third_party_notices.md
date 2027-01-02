# Third-Party Notices

This binary distribution of **StudentSubjectTimer** (`ESP12F_8266/StudentSubjectTimer`) incorporates or interfaces with the following third-party open-source software and external services. Each component remains the property of its respective copyright holders and is subject to its respective license terms.

## 1. Embedded Libraries & Core Frameworks

### ESP8266 Arduino Core (incl. `ESP8266WiFi`, `ESP8266mDNS`, `ESP8266HTTPClient`, `WiFiClientSecure`, `ESP8266WebServer`, `LittleFS`, `EEPROM`, `Wire`, `user_interface.h`)

* **Copyright:** © ESP8266 Community / Ivan Grokhotkov and contributors

* **License:** GNU Lesser General Public License v2.1 (LGPL-2.1)

* **Source:** https://github.com/esp8266/Arduino

### Espressif ESP8266 NonOS SDK (bundled via ESP8266 Arduino Core)

* **Copyright:** © Espressif Systems (Shanghai) Co., Ltd.

* **License:** Espressif MIT-style / Proprietary Binary License (as redistributed in ESP8266 Arduino Core)

* **Source:** https://github.com/espressif/ESP8266_NONOS_SDK

### BearSSL (bundled via `WiFiClientSecure` in ESP8266 Arduino Core)

* **Copyright:** © 2016 Thomas Pornin `<pornin@bolet.org>`

* **License:** MIT License

* **Source:** https://www.bearssl.org/

### newlib / C Standard Library (bundled via `xtensa-lx106-elf-gcc`: `time.h`, `stddef.h`, `stdarg.h`, `ctype.h`)

* **Copyright:** © Red Hat Incorporated and contributors

* **License:** BSD-style / Permissive open-source licenses (see `newlib` `COPYING.NEWLIB`)

* **Source:** https://sourceware.org/newlib/

### ArduinoJson

* **Copyright:** © 2014–2025 Benoit Blanchon

* **License:** MIT License

* **Source:** https://github.com/bblanchon/ArduinoJson

### LiquidCrystal_I2C

* **Copyright:** © Frank de Brabander / Marco Schwartz / contributors

* **License:** MIT License (with portions derived from Arduino LiquidCrystal under LGPL-2.1)

* **Source:** https://github.com/johnrickman/LiquidCrystal_I2C

### TM1637Display *(included when built with TM1637 7-segment display support)*

* **Copyright:** © 2014 Avishay Orpaz and contributors

* **License:** GNU Lesser General Public License v2.1 (LGPL-2.1)

* **Source:** https://github.com/avishorp/TM1637

## 2. External Web Services & APIs (Optional User Configuration)

### OpenWeatherMap API

* **Provider:** OpenWeather Ltd.

* **Notice:** Users must supply their own API key and comply with OpenWeatherMap's Terms of Service and rate limits.

* **URL:** https://openweathermap.org/terms

### Telegram Bot API

* **Provider:** Telegram FZ-LLC

* **Notice:** Users must create and configure their own bot token via `@BotFather` and comply with the Telegram Bot API Terms of Service.

* **URL:** https://core.telegram.org/bots

## 3. Disclaimer

All third-party trademarks, service names, and copyrights belong to their respective owners. Inclusion in this notice does not imply endorsement by any third party. The compiled firmware is provided **"as is"** without warranty of any kind; the maintainer assumes no liability for data loss, hardware damage, or service interruptions.