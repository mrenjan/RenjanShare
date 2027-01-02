# Third-Party Open-Source Notices

This compiled binary (`WifiRangeExtender.ino.nodemcu.bin`) includes or links against the following open-source libraries and headers:

1. **Arduino Core for ESP8266 (v3.1.2)** — `ESP8266WiFi.h`, `WiFiClient.h`, `ESP8266WebServer.h`, `ESP8266mDNS.h`, `FS.h`, `LittleFS.h`, `Updater.h`, `LwipDhcpServer.h`
   - License: **LGPL-2.1**
   - Source: https://github.com/esp8266/Arduino
   - Full text: https://www.gnu.org/licenses/old-licenses/lgpl-2.1.html

2. **Espressif ESP8266 Non-OS SDK (v2.2.2-dev(38a443e))** *(bundled with ESP8266 Arduino Core)*
   - License: **Espressif MIT / SDK License**
   - Source: https://github.com/espressif/ESP8266_NONOS_SDK

3. **lwIP (TCP/IP & NAPT stack)** — `lwip/napt.h`, `lwip/dns.h` *(bundled with ESP8266 Arduino Core)*
   - License: **BSD 3-Clause**
   - Source: https://savannah.nongnu.org/projects/lwip/
   - Full text: https://opensource.org/license/bsd-3-clause

4. **LittleFS** — `LittleFS.h` *(bundled with ESP8266 Arduino Core)*
   - License: **BSD 3-Clause**
   - Source: https://github.com/littlefs-project/littlefs
   - Full text: https://opensource.org/license/bsd-3-clause

5. **BearSSL** — `bearssl/bearssl_hash.h` *(bundled with ESP8266 Arduino Core)*
   - License: **MIT**
   - Source: https://bearssl.org/

6. **ArduinoJson (v7.x)** — `ArduinoJson.h` *(Copyright (c) Benoit Blanchon)*
   - License: **MIT**
   - Source: https://github.com/bblanchon/ArduinoJson

7. **Standard C Library (`time.h` / newlib)** *(bundled with ESP8266 toolchain)*
   - License: Various BSD / permissive licenses
   - Source: https://sourceware.org/newlib/

---

## MIT License (Applies to ArduinoJson and BearSSL)

Copyright (c) Benoit Blanchon (ArduinoJson)  
Copyright (c) 2016 Thomas Pornin <pornin@bolet.org> (BearSSL)

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
