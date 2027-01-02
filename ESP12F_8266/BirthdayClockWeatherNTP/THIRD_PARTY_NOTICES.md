# Third-Party Notices

This compiled firmware (`BirthdayClockWeatherNTP.ino.bin`) is built using the following open-source libraries. The application's own source code remains private; all third-party libraries remain the property of their respective authors under the licenses summarized below.

---

## Summary of Components

| Component | Version / Source | License | Role |
| :--- | :--- | :--- | :--- |
| **ESP8266 Arduino Core** | `3.1.2` (`ESP8266WiFi`, `ESP8266WebServer`, `ESP8266HTTPClient`, `ESP8266mDNS`, `ESP8266HTTPUpdateServer`, `Wire`, `WiFiUdp`) | **LGPL-2.1** | Core MCU runtime, Wi-Fi, HTTP server, OTA, I²C, UDP |
| **LittleFS** | Bundled with ESP8266 Core `3.1.2` | **BSD-3-Clause** | On-chip flash filesystem |
| **BearSSL** (via `WiFiClientSecure`) | Bundled with ESP8266 Core `3.1.2` | **MIT** | Outbound TLS/HTTPS for Telegram Bot API |
| **ArduinoJson** | https://github.com/bblanchon/ArduinoJson | **MIT** | JSON parsing and serialization |
| **LiquidCrystal_I2C** | https://github.com/johnrickman/LiquidCrystal_I2C *(verify your installed fork)* | **MIT / Public Domain** *(check installed version's license file)* | 16×2 I²C LCD driver |

---

## License Texts & Notes

### 1. ESP8266 Arduino Core — GNU Lesser General Public License v2.1 (LGPL-2.1)
- Project: https://github.com/esp8266/Arduino
- License text: https://www.gnu.org/licenses/old-licenses/lgpl-2.1.html

> Note: This firmware links against the ESP8266 Arduino Core (`3.1.2`). Source code for the ESP8266 Arduino Core itself is available from the repository linked above.

### 2. LittleFS — BSD-3-Clause License
- Project: https://github.com/littlefs-project/littlefs
- Copyright (c) ARM Limited and contributors.

Redistribution and use in source and binary forms, with or without modification, are permitted provided that the following conditions are met:

1. Redistributions of source code must retain the above copyright notice, this list of conditions and the following disclaimer.
2. Redistributions in binary form must reproduce the above copyright notice, this list of conditions and the following disclaimer in the documentation and/or other materials provided with the distribution.
3. Neither the name of the copyright holder nor the names of its contributors may be used to endorse or promote products derived from this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

### 3. BearSSL — MIT License
- Project: https://bearssl.org/
- Copyright (c) 2016 Thomas Pornin <pornin@bolet.org>

### 4. ArduinoJson — MIT License
- Project: https://github.com/bblanchon/ArduinoJson
- Copyright (c) 2014-2024 Benoit Blanchon

### 5. LiquidCrystal_I2C
- Typical source: https://github.com/johnrickman/LiquidCrystal_I2C
- Please verify the exact `LICENSE` file shipped with the version installed in your Arduino `libraries/` folder.

#### Standard MIT License Text (Applies to BearSSL, ArduinoJson, and MIT-licensed libraries above)
Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated documentation files (the "Software"), to deal in the Software without restriction, including without limitation the rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and to permit persons to whom the Software is furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
