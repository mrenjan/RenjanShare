/* 
 * ESP-12F WiFi Range Extender with NAPT, Dynamic MAC Port Forwarding (Up to 8),
 * Dual AP/Admin Passwords, Basic Auth, HTTP POST Handlers, Zero-Heap Streaming,
 * File Manager, Connected Devices, Configurable CPU Clock (80/160 MHz), and NTP Scheduled Restart.
 * Do not remove any of these header content
 * Copyright (c) 2026 Manorenj
 * Licensed under the MIT License. See LICENSE file in the project root for full license information.
 */


#include <ESP8266WiFi.h>
#include <WiFiClient.h>
#include <ESP8266WebServer.h>
#include <ESP8266mDNS.h>
#include <ArduinoJson.h>
#include <FS.h>
#include <LittleFS.h>
#include <Updater.h>
#include <time.h>
#include <bearssl/bearssl_hash.h> 

extern "C" {
  #include <user_interface.h>
  bool wifi_softap_deauth(uint8_t *mac);
}

// ==========================================
// CENTRALIZED SYSTEM DEFAULTS
// ==========================================
#define DEFAULT_OTA          "1"   // "1" = Enabled by default, "0" = Disabled
#define DEFAULT_AUTO_RESTART "1"   // "1" = Enabled by default, "0" = Disabled
#define DEFAULT_RESTART_HOUR "0"   // 0 = 12:00 AM default
#define DEFAULT_RESTRICT_ACCESS "0" // "0" = Open (up to 8), "1" = Allowlist only
#define DEFAULT_CPU_FREQ     "80"  // 80 MHz default for lower power/heat
#define DEFAULT_SUBNET_IP    "192.168.4.1"
#define DEFAULT_AP_PASS      "76543218"
#define DEFAULT_ADMIN_PASS   "76543218"
#define DEFAULT_TZ_OFFSET    19800 // IST +5:30 in seconds

// ==========================================
// HARDWARE LED DEFINITIONS
// ==========================================
#define LED_PRIMARY 2   // Onboard LED on standard ESP-12F (GPIO2)
#define LED_SECONDARY 16 // Secondary LED on NodeMCU/Wemos boards (GPIO16)

// ==========================================
// SERIAL LOGGING CONFIGURATION
// ==========================================
#define ENABLE_SERIAL_LOG 0 // Set to 1 for serial debugging

#if ENABLE_SERIAL_LOG
  #define LOG_BEGIN(x) Serial.begin(x)
  #define LOGS(x)      Serial.println(F(x))
  #define LOGP(x)      Serial.print(x)
  #define LOGV(x)      Serial.println(x)
  #define LOGKVS(k, v) do { Serial.print(F(k)); Serial.println(v); } while(0)
  #define LOGF(...)    Serial.printf(__VA_ARGS__)
#else
  #define LOG_BEGIN(x)
  #define LOGS(x)
  #define LOGP(x)
  #define LOGV(x)
  #define LOGKVS(k, v)
  #define LOGF(...)
#endif

// ==========================================
// NAPT CONFIGURATION
// ==========================================
#if LWIP_FEATURES && !LWIP_IPV6

#include <lwip/napt.h>
#include <lwip/dns.h>
#include <LwipDhcpServer.h>

#define NAPT 300
#define NAPT_PORT 32 

// ==========================================
// GLOBALS & OBJECTS
// ==========================================
ESP8266WebServer server(80);
JsonDocument Config;

bool RepeaterIsWorking = true;
int ledState = HIGH; 
unsigned long previousMillis = 0;
unsigned long delay_time = 500; 
bool ota_enabled = false;

// AP Shutdown & Security Control (Native Char Arrays)
bool staConnected = false;
char globalDeviceName[32] = "";
IPAddress activeApIP(192, 168, 4, 1);
char activeApPassword[32] = DEFAULT_AP_PASS;
char activeAdminPassword[32] = DEFAULT_ADMIN_PASS;

// Scheduled Restart Flags
bool auto_restart_enabled = false;
uint8_t scheduled_restart_hour = 0;
unsigned long last_restart_time = 0;
long tz_offset_seconds = DEFAULT_TZ_OFFSET;
uint32_t wifi_reconnect_count = 0;
unsigned long last_ntp_sync_ms = 0;
uint32_t min_free_heap = 0xFFFFFFFFUL;

// NAPT State Flags
static bool global_napt_active = false;
static bool napt_initialized = false;
static bool global_duplicate_ip_detected = false;
enum WanHealthStatus { WAN_NOT_CHECKED, WAN_NO_UPLINK, WAN_PROBE_FAILED, WAN_OK };
static WanHealthStatus global_wan_health = WAN_NOT_CHECKED;

// Dynamic Port Forwarding & MAC Allowlist Tracking (Up to 8 Devices)
#define MAX_SENSORS 8
#define MAX_BLOCKED_HISTORY 5
bool restrict_access = false;
uint8_t blocked_macs[MAX_BLOCKED_HISTORY][6];
uint8_t blocked_mac_count = 0;
uint8_t blocked_mac_next = 0;
struct SensorRule {
  uint8_t mac[6];
  uint16_t ext_port;
  IPAddress active_ip;
  bool configured;
  bool seen; // Station visibility flag for mark-and-sweep cleanup
};

SensorRule sensors[MAX_SENSORS];
uint16_t global_target_port = 80;
unsigned long last_mac_check = 0;
bool previousStaConnected = false;
unsigned long last_wifi_check = 0;

// Store static CSS in Flash (PROGMEM)
const char STYLES_CSS[] PROGMEM = R"rawliteral(
body { font-family: Arial, sans-serif; background-color: #f4f4f9; text-align: center; padding: 20px; }
div.card { background: white; padding: 25px; border-radius: 10px; display: inline-block; box-shadow: 0px 0px 10px 0px #0000001a; max-width: 450px; width: 100%; text-align: left; }
h1, h2 { text-align: center; }
select, input[type='text'], input[type='password'] { padding: 10px; width: 100%; border-radius: 5px; border: 1px solid #ccc; box-sizing: border-box; margin-bottom: 12px; }
.pass-wrapper { position: relative; width: 100%; margin-bottom: 12px; }
.pass-wrapper input { margin-bottom: 0px !important; padding-right: 40px !important; }
.toggle-eye { position: absolute; right: 10px; top: 50%; transform: translateY(-50%); cursor: pointer; user-select: none; font-size: 16px; opacity: 0.6; }
.toggle-eye:hover { opacity: 1.0; }
.btn, input[type='submit'] { background: #007bff; color: white; border: none; padding: 10px 20px; cursor: pointer; border-radius: 5px; font-size: 15px; margin-top: 5px; text-decoration: none; display: inline-block; width: 100%; text-align: center; box-sizing: border-box;}
.btn-ota { background: #28a745; }
.btn-ota:hover { background: #218838; }
.btn-restart { background: #ffc107; color: #212529; font-weight: bold; }
.btn-restart:hover { background: #e0a800; }
.btn-del { background: #dc3545 !important; color: white !important; padding: 4px 8px !important; font-size: 12px !important; width: auto !important; margin: 0 !important; display: inline-block !important; }
.btn:hover { background: #0056b3; }
.info-box { background: #e9ecef; padding: 12px; border-radius: 5px; margin-bottom: 15px; font-size: 14px; line-height: 1.5; }
table { width: 100%; border-collapse: collapse; margin-top: 15px; }
th, td { padding: 8px; border: 1px solid #ddd; text-align: left; }
.dev-table { margin-top: 5px; font-size: 12px; }
.tight-input { padding: 6px !important; margin-bottom: 0px !important; font-size: 13px; }
)rawliteral";

// Inline the stylesheet on streamed pages to avoid a second browser request.
void send_styles_inline() {
  server.sendContent_P(PSTR("<style>"));
  server.sendContent_P(STYLES_CSS, sizeof(STYLES_CSS) - 1);
  server.sendContent_P(PSTR("</style>"));
}

// =====================================================
// FLASH MEMORY (PROGMEM) HTML PAGE STORAGE WITH PROGRESS BAR
// =====================================================
static const char HTTP_OTA_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>ESP8266 Firmware Update</title>
  <style>
    *{box-sizing:border-box;margin:0;padding:0;}
    body{font-family:-apple-system,BlinkMacSystemFont,"Segoe UI",Roboto,sans-serif;background-color:#f1f5f9;display:flex;justify-content:center;align-items:center;min-height:100vh;padding:20px;}
    .update-card{background:#fff;padding:32px 28px;border-radius:12px;box-shadow:0 10px 25px -5px rgba(0,0,0,0.08);width:100%;max-width:400px;text-align:center;}
    .update-card h2{color:#0f172a;font-size:1.35rem;font-weight:600;margin-bottom:24px;}
    .form-group{display:flex;flex-direction:column;gap:16px;}
    .file-input-wrapper{display:flex;gap:8px;align-items:center;}
    .choose-btn{background-color:#475569;color:#fff;padding:10px 14px;border-radius:6px;cursor:pointer;font-size:0.875rem;font-weight:500;white-space:nowrap;}
    .file-name-display{flex:1;padding:10px 12px;border:1px solid #cbd5e1;border-radius:6px;background-color:#f8fafc;color:#64748b;font-size:0.875rem;outline:none;width:100%;}
    .submit-btn{width:100%;padding:12px;background-color:#2563eb;color:#fff;border:none;border-radius:6px;font-size:0.95rem;font-weight:600;cursor:pointer;}
    .submit-btn:disabled{background-color:#94a3b8;cursor:not-allowed;}
    input[type="file"]{display:none;}
    .progress-box{display:none;margin-top:8px;}
    .progress-bar-bg{width:100%;background-color:#e2e8f0;border-radius:8px;height:12px;overflow:hidden;}
    .progress-bar-fill{width:0%;height:100%;background-color:#2563eb;transition:width 0.1s ease;}
    .progress-text{font-size:0.85rem;color:#475569;margin-top:6px;font-weight:500;}
    .status-text{font-size:0.9rem;font-weight:600;margin-top:12px;}
    .status-success{color:#16a34a;}
    .status-fail{color:#dc2626;}
  </style>
</head>
<body>
  <div class="update-card">
    <h2>ESP8266 Firmware Update</h2>
    <form id="upload-form" class="form-group">
      <div class="file-input-wrapper">
        <label for="firmware-file" class="choose-btn">Choose file</label>
        <input type="file" id="firmware-file" name="update" accept=".bin" onchange="updateFileName(this)">
        <input type="text" id="file-name-box" class="file-name-display" placeholder="No file chosen" disabled readonly>
      </div>
      <button type="submit" id="submit-btn" class="submit-btn">Update Firmware</button>
      
      <div id="progress-box" class="progress-box">
        <div class="progress-bar-bg">
          <div id="progress-fill" class="progress-bar-fill"></div>
        </div>
        <div id="progress-text" class="progress-text">0%</div>
      </div>
      <div id="status-msg" class="status-text"></div>
    </form>
  </div>
  <script>
    function updateFileName(input){
      const nameBox = document.getElementById('file-name-box');
      nameBox.value = (input.files && input.files.length > 0) ? input.files[0].name : '';
    }
    document.getElementById('upload-form').addEventListener('submit', function(e) {
      e.preventDefault();
      const fileInput = document.getElementById('firmware-file');
      if(!fileInput.files || fileInput.files.length === 0){
        alert('Please select a .bin file first.');
        return;
      }
      const formData = new FormData();
      formData.append('update', fileInput.files[0]);
      const xhr = new XMLHttpRequest();
      const submitBtn = document.getElementById('submit-btn');
      const progressBox = document.getElementById('progress-box');
      const progressFill = document.getElementById('progress-fill');
      const progressText = document.getElementById('progress-text');
      const statusMsg = document.getElementById('status-msg');

      submitBtn.disabled = true;
      progressBox.style.display = 'block';
      statusMsg.innerHTML = '';

          // Live percent tracking
      xhr.upload.addEventListener('progress', function(e) {
        if (e.lengthComputable) {
          const percent = Math.round((e.loaded / e.total) * 100);
          progressFill.style.width = percent + '%';
          progressText.innerText = percent + '% (' + Math.round(e.loaded / 1024) + ' KB / ' + Math.round(e.total / 1024) + ' KB)';
        }
      });
          // Completion handling
      xhr.addEventListener('load', function() {
        if (xhr.status === 200 && xhr.responseText.indexOf("SUCCESS") !== -1) {
          progressFill.style.backgroundColor = '#16a34a';
          statusMsg.className = 'status-text status-success';
          statusMsg.innerHTML = 'Update Successful!<br>Rebooting... Redirecting in 5s.';
          setTimeout(function() { window.location.href = '/'; }, 5000);
        } else {
          progressFill.style.backgroundColor = '#dc2626';
          statusMsg.className = 'status-text status-fail';
          statusMsg.innerText = 'OTA Failed!';
          submitBtn.disabled = false;
        }
      });
      xhr.addEventListener('error', function() {
        statusMsg.className = 'status-text status-fail';
        statusMsg.innerText = 'Network error or disconnection.';
        submitBtn.disabled = false;
      });
      xhr.open('POST', '/update', true);
      xhr.send(formData);
    });
  </script>
</body>
</html>
)rawliteral";

// ==========================================
// HELPER FUNCTIONS
// ==========================================

void set_leds(uint8_t state) {
  digitalWrite(LED_PRIMARY, state);
  digitalWrite(LED_SECONDARY, state);
}

bool configure_dhcp_pool(IPAddress apIP) {
  wifi_softap_dhcps_stop();
  WiFi.softAPDhcpServer().setLeaseTime(60); // 60-minute lease reduces stale RAM entries

  struct dhcps_lease custom_lease;
  custom_lease.enable = true;

  // Keep the AP's own address outside the DHCP pool, including when the
  // configured AP address uses an address in the usual .100-.200 range.
  uint8_t pool_start = 100;
  uint8_t pool_end = 150;
  if (apIP[3] >= pool_start && apIP[3] <= pool_end) {
    pool_start = 151;
    pool_end = 200;
  } else if (apIP[3] >= 151 && apIP[3] <= 200) {
    pool_start = 100;
    pool_end = 150;
  }

  IPAddress startIP = apIP; startIP[3] = pool_start;
  IPAddress endIP   = apIP; endIP[3]   = pool_end;
  
  custom_lease.start_ip.addr = (uint32_t)startIP;
  custom_lease.end_ip.addr   = (uint32_t)endIP;
  
  const bool lease_configured = wifi_softap_set_dhcps_lease(&custom_lease);
  bool static_leases_configured = lease_configured;

  // Static leases must be installed after the pool is set and before DHCP
  // starts or the SoftAP is advertised. Duplicate MAC entries are skipped.
  if (lease_configured) {
    auto& dhcp = WiFi.softAPDhcpServer();
    for (int i = 0; i < MAX_SENSORS; i++) {
      if (!sensors[i].configured) continue;

      bool mac_already_leased = false;
      for (int j = 0; j < i; j++) {
        if (sensors[j].configured && memcmp(sensors[j].mac, sensors[i].mac, 6) == 0) {
          mac_already_leased = true;
          break;
        }
      }

      if (!mac_already_leased && !dhcp.add_dhcps_lease(sensors[i].mac)) {
        static_leases_configured = false;
      }
    }
  }

  const bool dhcp_started = wifi_softap_dhcps_start();
  return lease_configured && static_leases_configured && dhcp_started;
}

bool is_mac_allowed(const uint8_t* mac) {
  for (int i = 0; i < MAX_SENSORS; i++) {
    if (sensors[i].configured && memcmp(sensors[i].mac, mac, 6) == 0) {
      return true;
    }
  }
  return false;
}

void record_blocked_mac(const uint8_t* mac) {
  for (uint8_t i = 0; i < blocked_mac_count; i++) {
    if (memcmp(blocked_macs[i], mac, 6) == 0) return;
  }
  memcpy(blocked_macs[blocked_mac_next], mac, 6);
  blocked_mac_next = (blocked_mac_next + 1) % MAX_BLOCKED_HISTORY;
  if (blocked_mac_count < MAX_BLOCKED_HISTORY) blocked_mac_count++;
}

void clear_blocked_mac(const uint8_t* mac) {
  for (uint8_t i = 0; i < blocked_mac_count; i++) {
    if (memcmp(blocked_macs[i], mac, 6) == 0) {
      for (uint8_t j = i; j + 1 < blocked_mac_count; j++) {
        memcpy(blocked_macs[j], blocked_macs[j + 1], 6);
      }
      blocked_mac_count--;
      blocked_mac_next = blocked_mac_count % MAX_BLOCKED_HISTORY;
      return;
    }
  }
}

void sync_sensors_to_config() {
  Config.remove("sensors");
  JsonArray fwd_list = Config["sensors"].to<JsonArray>();
  char macBuf[18];
  for (int i = 0; i < MAX_SENSORS; i++) {
    if (!sensors[i].configured) continue;
    snprintf(macBuf, sizeof(macBuf), "%02X:%02X:%02X:%02X:%02X:%02X",
             sensors[i].mac[0], sensors[i].mac[1], sensors[i].mac[2],
             sensors[i].mac[3], sensors[i].mac[4], sensors[i].mac[5]);
    JsonObject s = fwd_list.add<JsonObject>();
    s["mac"] = macBuf;
    s["port"] = sensors[i].ext_port;
  }
  File file = LittleFS.open("/config.json", "w");
  if (file) {
    serializeJson(Config, file);
    file.flush();
    file.close();
  }
}

bool parse_mac(const char* mac_str, uint8_t* mac_array) {
  if (strlen(mac_str) < 17) return false;
  unsigned int values[6];
  if (sscanf(mac_str, "%x:%x:%x:%x:%x:%x", &values[0], &values[1], &values[2], &values[3], &values[4], &values[5]) == 6) {
    for (int i = 0; i < 6; ++i) mac_array[i] = (uint8_t)values[i];
    return true;
  }
  return false;
}

bool load_config() {
  if (!LittleFS.exists("/config.json")) return false;

  File file = LittleFS.open("/config.json", "r");
  if (!file || file.size() == 0) {
    if (file) file.close();
    return false;
  }

  DeserializationError err = deserializeJson(Config, file);
  file.close();
  if (err) return false;

      // Robust Target Port Extraction (handles both JSON string "80" and integer 80)
  if (Config.containsKey("fwd_target_port")) {
    if (Config["fwd_target_port"].is<const char*>()) {
      global_target_port = atoi(Config["fwd_target_port"].as<const char*>());
    } else if (Config["fwd_target_port"].is<uint16_t>()) {
      global_target_port = Config["fwd_target_port"].as<uint16_t>();
    }
  }
  if (global_target_port == 0) global_target_port = 80;

  tz_offset_seconds = Config["tz_offset"] | DEFAULT_TZ_OFFSET;

      // Load Up to 8 Sensor Mappings
  JsonArray fwd_list = Config["sensors"].as<JsonArray>();
  int idx = 0;
  for (JsonObject s : fwd_list) {
    if (idx >= MAX_SENSORS) break;
    const char* m = s["mac"];
    int p = s["port"];
    
    if (m && strlen(m) > 0 && p >= 0 && p <= 65535) {
      if (parse_mac(m, sensors[idx].mac)) {
        sensors[idx].ext_port = p;
        sensors[idx].configured = true;
        sensors[idx].active_ip = INADDR_NONE;
        idx++;
      }
    }
  }
  
  for (; idx < MAX_SENSORS; idx++) {
    sensors[idx].configured = false;
  }
  return true;
}

// Port forwarding updater with core 3.1.2 return checks and duplicate-IP guard.
void update_dynamic_mac_port_forwarding() {
  static unsigned long last_deauth_ms = 0;
  if (global_target_port == 0) return;

  const bool can_forward = napt_initialized && global_napt_active &&
                           WiFi.status() == WL_CONNECTED;

  const IPAddress zero_ip(0, 0, 0, 0);
  bool any_duplicate_ip = false;
  bool have_deauth_candidate = false;
  uint8_t deauth_mac[6] = {0};

  for (int i = 0; i < MAX_SENSORS; i++) {
    if (sensors[i].configured) {
      sensors[i].seen = false;
    }
  }

  struct station_info *stat_info = wifi_softap_get_station_info();
  struct station_info *station_head = stat_info;
  while (stat_info != NULL) {
    if (restrict_access && !is_mac_allowed(stat_info->bssid)) {
      record_blocked_mac(stat_info->bssid);
      wifi_softap_deauth(stat_info->bssid);
      LOGF("[ACL] Blocked unauthorized MAC %02X:%02X:%02X:%02X:%02X:%02X\n",
           stat_info->bssid[0], stat_info->bssid[1], stat_info->bssid[2],
           stat_info->bssid[3], stat_info->bssid[4], stat_info->bssid[5]);
      stat_info = STAILQ_NEXT(stat_info, next);
      continue;
    }

    const IPAddress found_ip(stat_info->ip.addr);
    bool valid_ip = (found_ip != zero_ip && found_ip != INADDR_NONE);
    bool duplicate_ip = false;

    // The AP supports only a few clients. Check the station list in place so
    // a duplicate DHCP/static IP cannot direct a port map to the wrong MAC.
    if (valid_ip) {
      struct station_info *other = station_head;
      while (other != NULL) {
        if (other != stat_info && other->ip.addr == stat_info->ip.addr) {
          duplicate_ip = true;
          if (!have_deauth_candidate) {
            bool this_is_sensor = false;
            bool other_is_sensor = false;
            bool this_owns_ip = false;
            bool other_owns_ip = false;
            for (int s = 0; s < MAX_SENSORS; s++) {
              if (!sensors[s].configured) continue;
              if (memcmp(stat_info->bssid, sensors[s].mac, 6) == 0) {
                this_is_sensor = true;
                if (sensors[s].active_ip == found_ip) this_owns_ip = true;
              }
              if (memcmp(other->bssid, sensors[s].mac, 6) == 0) {
                other_is_sensor = true;
                if (sensors[s].active_ip == found_ip) other_owns_ip = true;
              }
            }
            // Prefer keeping an active/configured sensor; deauth the interloper/newer client
            if (!this_is_sensor && other_is_sensor) {
              memcpy(deauth_mac, stat_info->bssid, 6);
            } else if (this_is_sensor && !other_is_sensor) {
              memcpy(deauth_mac, other->bssid, 6);
            } else if (other_owns_ip && !this_owns_ip) {
              memcpy(deauth_mac, stat_info->bssid, 6);
            } else {
              memcpy(deauth_mac, other->bssid, 6);
            }
            have_deauth_candidate = true;
          }
          break;
        }
        other = STAILQ_NEXT(other, next);
      }
    }

    if (valid_ip && !duplicate_ip) {
      for (int i = 0; i < MAX_SENSORS; i++) {
        if (!sensors[i].configured || memcmp(stat_info->bssid, sensors[i].mac, 6) != 0) {
          continue;
        }

        sensors[i].seen = true;

        if (sensors[i].ext_port == 0) {
          // Allowed-only device (no port forwarding)
          sensors[i].active_ip = found_ip;
          break;
        }

        if (!can_forward) {
          if (sensors[i].active_ip != INADDR_NONE) {
            if (napt_initialized && sensors[i].ext_port > 0) {
              ip_portmap_remove(6, sensors[i].ext_port);
              ip_portmap_remove(17, sensors[i].ext_port);
            }
            sensors[i].active_ip = INADDR_NONE;
          }
          break;
        }

        if (found_ip != sensors[i].active_ip) {
          const u32_t maddr = (u32_t)WiFi.localIP();
          const u32_t daddr = (u32_t)found_ip;

          ip_portmap_remove(6, sensors[i].ext_port);
          ip_portmap_remove(17, sensors[i].ext_port);

          // Core 3.1.2 safe check: ip_portmap_add returns nonzero on success
          const bool tcp_ok = (ip_portmap_add(6, maddr, sensors[i].ext_port, daddr, global_target_port) != 0);
          const bool udp_ok = (ip_portmap_add(17, maddr, sensors[i].ext_port, daddr, global_target_port) != 0);

          if (tcp_ok && udp_ok) {
            sensors[i].active_ip = found_ip;
            LOGF("[Forwarder] MAC %02X:%02X:%02X:%02X:%02X:%02X Bound -> Ext Port %d\n",
                 sensors[i].mac[0], sensors[i].mac[1], sensors[i].mac[2], sensors[i].mac[3],
                 sensors[i].mac[4], sensors[i].mac[5], sensors[i].ext_port);
          } else {
            ip_portmap_remove(6, sensors[i].ext_port);
            ip_portmap_remove(17, sensors[i].ext_port);
            sensors[i].active_ip = INADDR_NONE;
          }
        }
        break;
      }
    } else if (duplicate_ip) {
      any_duplicate_ip = true;
      for (int i = 0; i < MAX_SENSORS; i++) {
        if (sensors[i].configured && memcmp(stat_info->bssid, sensors[i].mac, 6) == 0) {
          sensors[i].seen = true;
          if (sensors[i].active_ip != INADDR_NONE) {
            if (napt_initialized && sensors[i].ext_port > 0) {
              ip_portmap_remove(6, sensors[i].ext_port);
              ip_portmap_remove(17, sensors[i].ext_port);
            }
            sensors[i].active_ip = INADDR_NONE;
          }
          LOGF("[Forwarder] Duplicate AP client IP %d.%d.%d.%d; port %d held until unique\n",
               found_ip[0], found_ip[1], found_ip[2], found_ip[3], sensors[i].ext_port);
          break;
        }
      }
    } else {
      for (int i = 0; i < MAX_SENSORS; i++) {
        if (sensors[i].configured && memcmp(stat_info->bssid, sensors[i].mac, 6) == 0) {
          sensors[i].seen = true;
          break;
        }
      }
    }
    stat_info = STAILQ_NEXT(stat_info, next);
  }
  wifi_softap_free_station_info();

  for (int i = 0; i < MAX_SENSORS; i++) {
    if (sensors[i].configured && !sensors[i].seen && sensors[i].active_ip != INADDR_NONE) {
      if (napt_initialized && sensors[i].ext_port > 0) {
        ip_portmap_remove(6, sensors[i].ext_port);
        ip_portmap_remove(17, sensors[i].ext_port);
      }
      sensors[i].active_ip = INADDR_NONE;
      LOGF("[Forwarder] Unbound disconnected sensor at Ext Port %d\n", sensors[i].ext_port);
    }
  }

  if (any_duplicate_ip != global_duplicate_ip_detected) {
    global_duplicate_ip_detected = any_duplicate_ip;
    if (any_duplicate_ip) {
      LOGS("[DHCP] Duplicate AP client IP detected; conflicting forwarding is blocked.");
    } else {
      LOGS("[DHCP] AP client IP conflict cleared.");
    }
  }

  // Surgically refresh DHCP lease table and deauth ONLY the conflicting client
  // (leaving all other connected devices untouched) so it pulls a fresh unique IP.
  if (any_duplicate_ip && have_deauth_candidate &&
      (last_deauth_ms == 0 || (unsigned long)(millis() - last_deauth_ms) >= 30000UL)) {
    last_deauth_ms = millis();
    configure_dhcp_pool(activeApIP);
    wifi_softap_deauth(deauth_mac);
    LOGF("[DHCP] Deauthed duplicate-IP client %02X:%02X:%02X:%02X:%02X:%02X to force new lease\n",
         deauth_mac[0], deauth_mac[1], deauth_mac[2],
         deauth_mac[3], deauth_mac[4], deauth_mac[5]);
  }
}

// ==========================================
// SECURITY & UI RENDERING
// ==========================================
bool is_authenticated() {
  if (!server.authenticate("admin", activeAdminPassword)) {
    server.sendHeader("Connection", "close");
    server.sendHeader("WWW-Authenticate", "Basic realm=\"ESP_Extender_Admin_Zone\"");
    server.send_P(401, "text/html", PSTR(
      "<!DOCTYPE html><html><head><meta name='viewport' content='width=device-width,initial-scale=1'>"
      "<style>body{font-family:Arial,sans-serif;background:#f4f4f9;padding:20px;text-align:center}"
      ".card{background:#fff;padding:24px;border-radius:8px;max-width:340px;margin:40px auto;box-shadow:0 2px 6px rgba(0,0,0,0.12)}"
      ".btn{display:block;padding:10px;border-radius:5px;text-decoration:none;color:#fff;font-size:15px;margin-top:10px}"
      ".b1{background:#007bff}.b2{background:#fd7e14}</style></head><body><div class='card'>"
      "<h3>Authentication Required</h3>"
      "<p style='font-size:13px;color:#555'>Login cancelled or invalid credentials.</p>"
      "<a class='btn b1' href='/'>Log In Again</a>"
      "<a class='btn b2' href='/forgot_password'>Forgot Password?</a>"
      "</div></body></html>"));
    return false;
  }
  return true;
}

    // =====================================================
    // ZERO-HEAP PAGE HANDLER & SETUP HTTP OTA
    // =====================================================
void handleGetOTA() {
  if (!is_authenticated()) return;
  server.sendHeader("Connection", "close");
  server.send_P(200, "text/html", HTTP_OTA_HTML);
}

void setupHttpOTA() {
  if (!ota_enabled) return;
  if (WiFi.status() != WL_CONNECTED && WiFi.softAPIP() == IPAddress(0,0,0,0)) return;

      // 1. Serve the Update Web Page (GET) via FLASH PROGMEM Handler
  server.on("/update", HTTP_GET, handleGetOTA);
      // 2. Handle Firmware Upload (POST)
  server.on("/update", HTTP_POST, 
        // Finalization Handler
    []() {
      if (!is_authenticated()) return;
      server.sendHeader("Connection", "close");
      server.send_P(200, "text/plain", Update.hasError() ? PSTR("OTA FAIL") : PSTR("OTA SUCCESS"));
      delay(1000);
      ESP.restart();
    },
        // Stream Handler
    []() {
      if (!is_authenticated()) return;
      HTTPUpload& upload = server.upload();

      if (upload.status == UPLOAD_FILE_START) {
        uint32_t maxSketchSpace = (ESP.getFreeSketchSpace() - 0x1000) & ~0xFFF;
        Update.begin(maxSketchSpace, U_FLASH);
      } else if (upload.status == UPLOAD_FILE_WRITE) {
        Update.write(upload.buf, upload.currentSize);
      } else if (upload.status == UPLOAD_FILE_END) {
        Update.end(true);
      }
      yield();
    }
  );
}

// 64-bit precise WAN traffic tracking counters
uint64_t wanTxBytes = 0;
uint64_t wanRxBytes = 0;

static bool is_private_ipv4(IPAddress address) {
  const uint8_t a = address[0];
  const uint8_t b = address[1];

  return a == 0 || a == 10 || a == 127 || a >= 224 ||
         (a == 100 && b >= 64 && b <= 127) ||
         (a == 169 && b == 254) ||
         (a == 172 && b >= 16 && b <= 31) ||
         (a == 192 && b == 168);
}

static bool is_on_sta_subnet(IPAddress address) {
  const IPAddress local_ip = WiFi.localIP();
  const IPAddress subnet_mask = WiFi.subnetMask();
  const IPAddress zero_ip(0, 0, 0, 0);

  if (local_ip == zero_ip || subnet_mask == zero_ip) {
    return false;
  }

  for (uint8_t i = 0; i < 4; ++i) {
    if ((address[i] & subnet_mask[i]) != (local_ip[i] & subnet_mask[i])) {
      return false;
    }
  }
  return true;
}

void my_packet_meter(int netif_idx, const char* data, size_t len, int out, int success) {
  if (!success || !data || netif_idx != STATION_IF || len < 34) {
    return;
  }

  const uint8_t* p = reinterpret_cast<const uint8_t*>(data);

  // Ethernet EtherType: IPv4 (Filters out local ARP noise)
  if (p[12] != 0x08 || p[13] != 0x00) {
    return;
  }

  const uint8_t versionIhl = p[14];
  if ((versionIhl >> 4) != 4) {
    return;
  }

  const size_t ipHeaderLen = (versionIhl & 0x0F) * 4;
  if (ipHeaderLen < 20 || len < 14 + ipHeaderLen) {
    return;
  }

  const uint16_t ipPacketLen = (static_cast<uint16_t>(p[16]) << 8) | p[17];

  if (ipPacketLen < ipHeaderLen || ipPacketLen > len - 14) {
    return;
  }

  // On STATION_IF the peer is the destination for TX and source for RX.
  // Exclude local/LAN traffic (including the admin page opened via .local).
  const IPAddress remote_ip = out
      ? IPAddress(p[30], p[31], p[32], p[33])
      : IPAddress(p[26], p[27], p[28], p[29]);
  if (is_private_ipv4(remote_ip) || is_on_sta_subnet(remote_ip)) {
    return;
  }

  if (out) {
    wanTxBytes += ipPacketLen;  // Internet-bound upload traffic
  } else {
    wanRxBytes += ipPacketLen;  // Internet-bound download traffic
  }
}

// Declare SDK packet capture hook pointer
extern "C" {
  extern void (*phy_capture)(int netif_idx, const char* data, size_t len, int out, int success);
}

// Zero-heap 64-bit byte formatter (Supports up to Terabytes safely)
void format_bytes_64(uint64_t bytes, char* dest, size_t max_len) {
  if (bytes < 1024ULL) {
    snprintf(dest, max_len, "%llu B", (unsigned long long)bytes);
  } else if (bytes < (1024ULL * 1024ULL)) {
    snprintf(dest, max_len, "%.2f KB", (float)bytes / 1024.0f);
  } else if (bytes < (1024ULL * 1024ULL * 1024ULL)) {
    snprintf(dest, max_len, "%.2f MB", (float)bytes / (1024.0f * 1024.0f));
  } else if (bytes < (1024ULL * 1024ULL * 1024ULL * 1024ULL)) {
    snprintf(dest, max_len, "%.2f GB", (float)bytes / (1024.0f * 1024.0f * 1024.0f));
  } else {
    snprintf(dest, max_len, "%.2f TB", (float)bytes / (1024.0f * 1024.0f * 1024.0f * 1024.0f));
  }
}

    // Declare SDK packet capture hook pointer
extern "C" {
  extern void (*phy_capture)(int netif_idx, const char* data, size_t len, int out, int success);
}

    // 2. Zero-heap formatting helper using stack arrays
void format_bytes(uint32_t bytes, char* dest, size_t max_len) {
  if (bytes < 1024) {
    snprintf(dest, max_len, "%u B", bytes);
  } else if (bytes < (1024UL * 1024UL)) {
    snprintf(dest, max_len, "%.2f KB", (float)bytes / 1024.0f);
  } else if (bytes < (1024UL * 1024UL * 1024UL)) {
    snprintf(dest, max_len, "%.2f MB", (float)bytes / (1024.0f * 1024.0f));
  } else {
    snprintf(dest, max_len, "%.2f GB", (float)bytes / (1024.0f * 1024.0f * 1024.0f));
  }
}
// Formats WAN probe state for the diagnostics page.
const char* get_wan_health_label() {
  switch (global_wan_health) {
    case WAN_NO_UPLINK: return "No STA or gateway";
    case WAN_PROBE_FAILED: return "Failed";
    case WAN_OK: return "OK";
    default: return "Not checked yet";
  }
}

// Converts uptime seconds to days, hours, minutes, and seconds.
void format_uptime(unsigned long total_seconds, char* dest, size_t max_len) {
  unsigned long days = total_seconds / 86400UL;
  unsigned long hours = (total_seconds % 86400UL) / 3600UL;
  unsigned long minutes = (total_seconds % 3600UL) / 60UL;
  unsigned long seconds = total_seconds % 60UL;
  snprintf(dest, max_len, "%lu:%02lu:%02lu:%02lu", days, hours, minutes, seconds);
}

// 3. Updated Diagnostics Page Handler (using /sysLogs to avoid browser casing bugs)
void handleLogs() {
  if (!is_authenticated()) return;

  // Live station check
  struct station_info *stat_info = wifi_softap_get_station_info();
  for (int i = 0; i < MAX_SENSORS; i++) {
    if (sensors[i].configured) {
      sensors[i].seen = false;
      struct station_info *curr = stat_info;
      while (curr != NULL) {
        if (memcmp(curr->bssid, sensors[i].mac, 6) == 0) {
          sensors[i].seen = true;
          break;
        }
        curr = STAILQ_NEXT(curr, next);
      }
    }
  }
  wifi_softap_free_station_info();

  // Fetch crash registers from RTC memory
  struct rst_info *rinfo = ESP.getResetInfoPtr();

  server.sendHeader("Connection", "close");
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "text/html; charset=utf-8", "");

  server.sendContent_P(PSTR("<!DOCTYPE html><html><head>"));
  send_styles_inline();
  server.sendContent_P(PSTR("<meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\"><title>Diagnostics</title></head><body><div class=\"card\"><h2>System Diagnostics</h2>"));

  char buf[600]; 

  // Format upload, download, and synchronized time strings via stack buffers
  char tx_str[32], rx_str[32], time_str[48];
  format_bytes_64(wanTxBytes, tx_str, sizeof(tx_str));
  format_bytes_64(wanRxBytes, rx_str, sizeof(rx_str));

  // Extract synchronized NTP time safely
  time_t t_now = time(nullptr);
  struct tm* timeinfo = localtime(&t_now);
  if (timeinfo && timeinfo->tm_year > 70) {
    char date_time_buf[32];
    strftime(date_time_buf, sizeof(date_time_buf), "%Y-%m-%d %H:%M:%S", timeinfo);
    
    // Determine timezone label based on tz_offset_seconds (supports 19800/18000 for IST)
    const char* tz_label = "UTC";
    if (tz_offset_seconds == 19800 || tz_offset_seconds == 18000) {
      tz_label = "IST";
    } else if (tz_offset_seconds == 3600) {
      tz_label = "CET";
    } else if (tz_offset_seconds == -18000) {
      tz_label = "EST";
    }
    snprintf(time_str, sizeof(time_str), "%s (%s)", date_time_buf, tz_label);
  } else {
    snprintf(time_str, sizeof(time_str), "Not Synchronized");
  }

  // 1B. System Telemetry Block
  char sta_ip_str[16] = "Disconnected";
  if (WiFi.status() == WL_CONNECTED) {
    IPAddress sta_ip = WiFi.localIP();
    snprintf(sta_ip_str, sizeof(sta_ip_str), "%d.%d.%d.%d", sta_ip[0], sta_ip[1], sta_ip[2], sta_ip[3]);
  }

  IPAddress ap_ip = WiFi.softAPIP();
  char ap_ip_str[16];
  snprintf(ap_ip_str, sizeof(ap_ip_str), "%d.%d.%d.%d", ap_ip[0], ap_ip[1], ap_ip[2], ap_ip[3]);
  const char* duplicate_ip_status = global_duplicate_ip_detected ? "DETECTED (forwarding blocked)" : "None detected";

  snprintf_P(buf, sizeof(buf), PSTR("<div class=\"info-box\">"
                                    "<b>Upload Data (WAN TX):</b> %s<br>"
                                    "<b>Download Data (WAN RX):</b> %s</div>"),
             tx_str,
             rx_str);
  server.sendContent(buf);
  server.sendContent_P(PSTR("<small>Counts upstream IPv4 traffic to public addresses. Local/private LAN traffic, including this admin page on the main router network, is excluded.</small><br>"));

  // 2. Sensor Mapping Status Table
  server.sendContent_P(PSTR("<h3>Sensor Port Mappings</h3><table class=\"dev-table\"><tr><th>MAC</th><th>IP</th><th>Port</th><th>TCP</th><th>UDP</th><th>Status</th></tr>"));

  bool mapped = false;
  for (int i = 0; i < MAX_SENSORS; i++) {
    if (sensors[i].configured) {
      mapped = true;
      char macStr[18];
      snprintf(macStr, sizeof(macStr), "%02X:%02X:%02X:%02X:%02X:%02X",
               sensors[i].mac[0], sensors[i].mac[1], sensors[i].mac[2],
               sensors[i].mac[3], sensors[i].mac[4], sensors[i].mac[5]);

      char ipStr[16] = "Unassigned";
      if (sensors[i].active_ip != INADDR_NONE) {
        snprintf(ipStr, sizeof(ipStr), "%d.%d.%d.%d",
                 sensors[i].active_ip[0], sensors[i].active_ip[1],
                 sensors[i].active_ip[2], sensors[i].active_ip[3]);
      }

      const bool is_fwd = (sensors[i].ext_port > 0);
      const char* proto_state = is_fwd ? ((sensors[i].active_ip != INADDR_NONE) ? "ACTIVE" : "OFF") : "N/A";
      snprintf_P(buf, sizeof(buf), PSTR("<tr><td>%s</td><td>%s</td><td>%u</td><td>%s</td><td>%s</td><td>%s</td></tr>"),
                 macStr,
                 ipStr,
                 sensors[i].ext_port,
                 proto_state,
                 proto_state,
                 sensors[i].seen ? "<span style='color:green;'>ONLINE</span>" : "<span style='color:red;'>OFFLINE</span>");
      server.sendContent(buf);
    }
  }

  if (!mapped) {
    server.sendContent_P(PSTR("<tr><td colspan=\"6\"><i>No configured sensor rules.</i></td></tr>"));
  }

  server.sendContent_P(PSTR("</table><br>"));

  // Crash Analyzer Export (matches crash.txt format for full_error_desc_improved.py, zero-heap streaming)
  server.sendContent_P(PSTR("<h3>Exception Analyzer Export (crash.txt)</h3>"));
  server.sendContent_P(PSTR("<button type=\"button\" class=\"btn\" style=\"margin-bottom:10px;\" onclick=\"copyCrashTxt(this)\">Copy for crash.txt</button>"));
  server.sendContent_P(PSTR("<script>function copyCrashTxt(b){var t=document.getElementById('crashTxt').textContent;function ok(){b.textContent='Copied!';setTimeout(function(){b.textContent='Copy for crash.txt';},2000);}if(window.isSecureContext&&navigator.clipboard){navigator.clipboard.writeText(t).then(ok,fallback);}else{fallback();}function fallback(){var a=document.createElement('textarea');a.value=t;a.style.position='fixed';a.style.opacity='0';document.body.appendChild(a);a.focus();a.select();try{document.execCommand('copy')?ok():(b.textContent='Select & Ctrl+C');}catch(e){b.textContent='Select & Ctrl+C';}document.body.removeChild(a);}}</script>"));
  server.sendContent_P(PSTR("<pre id=\"crashTxt\" style=\"white-space:pre-wrap;font-size:12px;background:#111;color:#eee;padding:10px;border-radius:6px;overflow-x:auto\">"));

  snprintf_P(buf, sizeof(buf), PSTR("=== RESET / EXCEPTION INFORMATION ===\n"
                                    "Reset reason:%s\n"
                                    "Reset Info:%u\n"
                                    "Exception cause:%u\n"
                                    "EPC1:0x%08X\n"
                                    "EPC2:0x%08X\n"
                                    "EPC3:0x%08X\n"
                                    "DEPC:0x%08X\n"
                                    "Bad address:0x%08X\n\n"),
             ESP.getResetReason().c_str(),
             rinfo ? (unsigned int)rinfo->reason : 0U,
             rinfo ? (unsigned int)rinfo->exccause : 0U,
             rinfo ? rinfo->epc1 : 0U,
             rinfo ? rinfo->epc2 : 0U,
             rinfo ? rinfo->epc3 : 0U,
             rinfo ? rinfo->depc : 0U,
             rinfo ? rinfo->excvaddr : 0U);
  server.sendContent(buf);
  yield();

  char uptime_str[24];
  format_uptime((unsigned long)(millis() / 1000UL), uptime_str, sizeof(uptime_str));

  char ntp_age_str[24] = "Not Synced";
  if (timeinfo && timeinfo->tm_year > 70 && last_ntp_sync_ms > 0) {
    snprintf(ntp_age_str, sizeof(ntp_age_str), "%lu sec", (unsigned long)((millis() - last_ntp_sync_ms) / 1000UL));
  }

  snprintf_P(buf, sizeof(buf), PSTR("=== DEVICE / FIRMWARE ===\n"
                                    "Build ID:%s %s\n"
                                    "Chip ID:%X\n"
                                    "ESP8266 Core Version:%s\n"
                                    "SDK Version:%s\n"
                                    "CPU:%u MHz\n"
                                    "Uptime:%s\n"
                                    "Local time:%s\n"
                                    "NTP sync age:%s\n\n"),
             __DATE__, __TIME__,
             ESP.getChipId(),
             ESP.getCoreVersion().c_str(),
             ESP.getSdkVersion(),
             ESP.getCpuFreqMHz(),
             uptime_str,
             time_str,
             ntp_age_str);
  server.sendContent(buf);
  yield();

  uint32_t current_free_heap = ESP.getFreeHeap();
  uint32_t reported_min_heap = (min_free_heap < current_free_heap) ? min_free_heap : current_free_heap;

  snprintf_P(buf, sizeof(buf), PSTR("=== MEMORY / STORAGE ===\n"
                                    "Free heap:%u bytes\n"
                                    "Minimum free heap:%u bytes\n"
                                    "Largest free block:%u bytes\n"
                                    "Heap fragmentation:%u %%\n"
                                    "LittleFS status:%s\n\n"),
             current_free_heap,
             reported_min_heap,
             ESP.getMaxFreeBlockSize(),
             ESP.getHeapFragmentation(),
             LittleFS.exists("/config.json") ? "Mounted (config.json)" : "Mounted (no config)");
  server.sendContent(buf);
  yield();

  snprintf_P(buf, sizeof(buf), PSTR("=== NETWORK ===\n"
                                    "Wi-Fi status:%s\n"
                                    "RSSI:%d dBm\n"
                                    "Channel:%u\n"
                                    "STA IP:%s\n"
                                    "AP IP:%s\n"
                                    "Connected AP Clients:%u\n"
                                    "mDNS:%s.local\n"
                                    "Wi-Fi reconnect count:%lu\n\n"),
             (WiFi.status() == WL_CONNECTED) ? "Connected" : "AP / Disconnected",
             (WiFi.status() == WL_CONNECTED) ? WiFi.RSSI() : 0,
             WiFi.channel(),
             sta_ip_str,
             ap_ip_str,
             WiFi.softAPgetStationNum(),
             globalDeviceName,
             (unsigned long)wifi_reconnect_count);
  server.sendContent(buf);
  yield();

  char sched_str[24];
  if (auto_restart_enabled) {
    int h12 = scheduled_restart_hour % 12;
    if (h12 == 0) h12 = 12;
    snprintf(sched_str, sizeof(sched_str), "%d:00 %s", h12, (scheduled_restart_hour < 12) ? "AM" : "PM");
  } else {
    snprintf(sched_str, sizeof(sched_str), "Disabled (Continuous)");
  }

  snprintf_P(buf, sizeof(buf), PSTR("=== APPLICATION STATE ===\n"
                                    "NAPT Status:%s\n"
                                    "Internet Probe:%s\n"
                                    "Duplicate AP Client IP:%s\n"
                                    "Scheduled Restart:%s\n"
                                    "Restrict Access:%s\n</pre>"),
             global_napt_active ? "ACTIVE" : "INACTIVE / RETRYING",
             get_wan_health_label(),
             duplicate_ip_status,
             sched_str,
             restrict_access ? "ON (Allowlist)" : "OFF (Open)");
  server.sendContent(buf);

  server.sendContent_P(PSTR("<br><a class=\"btn\" href=\"/\">Back to Main Page</a></div></body></html>"));
  server.sendContent("");
}

    // =====================================================
    // ZERO-HEAP CHUNKED STREAMING PAGE RENDERERS
    // =====================================================
void stream_connected_devices() {
  server.sendContent_P(PSTR("<b>Connected Devices:</b><br>"));
  struct station_info *stat_info = wifi_softap_get_station_info();
  char buf[200];
  char macStr[18];

  if (stat_info != NULL) {
    server.sendContent_P(PSTR("<table class='dev-table'><tr><th>IP Address</th><th>MAC Address</th><th style='text-align:center;'>Allow</th></tr>"));
    while (stat_info != NULL) {
      IPAddress ip(stat_info->ip.addr);
      uint8_t* m = stat_info->bssid;
      const bool allowed = is_mac_allowed(m);
      snprintf(macStr, sizeof(macStr), "%02X:%02X:%02X:%02X:%02X:%02X",
               m[0], m[1], m[2], m[3], m[4], m[5]);
      snprintf(buf, sizeof(buf),
               "<tr><td>%d.%d.%d.%d</td><td>%s</td><td style='text-align:center;'>",
               ip[0], ip[1], ip[2], ip[3], macStr);
      server.sendContent(buf);
      snprintf(buf, sizeof(buf),
               "<form action='/toggle_mac' method='POST' style='margin:0;'>"
               "<input type='hidden' name='mac' value='%s'>"
               "<input type='hidden' name='allow' value='%d'>",
               macStr, allowed ? 0 : 1);
      server.sendContent(buf);
      server.sendContent_P(allowed
        ? PSTR("<input type='checkbox' checked onchange='this.form.submit();' style='width:auto;margin:0;cursor:pointer;'></form></td></tr>")
        : PSTR("<input type='checkbox' onchange='this.form.submit();' style='width:auto;margin:0;cursor:pointer;'></form></td></tr>"));
      stat_info = STAILQ_NEXT(stat_info, next);
    }
    server.sendContent_P(PSTR("</table>"));
    wifi_softap_free_station_info();
  } else {
    server.sendContent_P(PSTR("<i>No devices currently connected.</i><br>"));
  }

  if (blocked_mac_count > 0) {
    server.sendContent_P(PSTR("<br><b>Recently Blocked:</b><br><table class='dev-table'><tr><th>MAC Address</th><th style='text-align:center;'>Allow</th></tr>"));
    for (uint8_t i = 0; i < blocked_mac_count; i++) {
      uint8_t* m = blocked_macs[i];
      snprintf(macStr, sizeof(macStr), "%02X:%02X:%02X:%02X:%02X:%02X",
               m[0], m[1], m[2], m[3], m[4], m[5]);
      snprintf(buf, sizeof(buf),
               "<tr><td>%s</td><td style='text-align:center;'>",
               macStr);
      server.sendContent(buf);
      snprintf(buf, sizeof(buf),
               "<form action='/toggle_mac' method='POST' style='margin:0;'>"
               "<input type='hidden' name='mac' value='%s'>"
               "<input type='hidden' name='allow' value='1'>",
               macStr);
      server.sendContent(buf);
      server.sendContent_P(PSTR("<input type='checkbox' onchange='this.form.submit();' style='width:auto;margin:0;cursor:pointer;'></form></td></tr>"));
    }
    server.sendContent_P(PSTR("</table>"));
  }
}

void render_main_page_stream(bool trigger_scan = false) {
      // Perform a live portmap update without bouncing SoftAP mid-HTTP response
      update_dynamic_mac_port_forwarding();

  server.sendHeader("Connection", "close");
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "text/html", "");

  server.sendContent_P(PSTR("<!DOCTYPE html><html><head>"));
  send_styles_inline();
  server.sendContent_P(PSTR("<meta name='viewport' content='width=device-width, initial-scale=1.0'>"));
  
      // Password Visibility Toggle Script
  server.sendContent_P(PSTR("<script>function togglePass(id, btn){var x=document.getElementById(id);if(x.type==='password'){x.type='text';btn.innerHTML='&#128065;';}else{x.type='password';btn.innerHTML='&#128065;';}}</script></head><body><div class=\"card\"><h1>ESP Extender</h1>"));
  
      // Status Box
  server.sendContent_P(PSTR("<div class=\"info-box\"><b>Status:</b> "));
  server.sendContent_P((WiFi.status() == WL_CONNECTED) ? PSTR("<span style='color:green;'>Wi-Fi link connected</span>") : PSTR("<span style='color:red;'>Wi-Fi disconnected / Standalone AP</span>"));
  
  char buf[384];
  
      // Zero-allocation IP formatting
  char modem_ip_str[16] = "Not Connected";
  if (WiFi.status() == WL_CONNECTED) {
    IPAddress ip = WiFi.localIP();
    snprintf(modem_ip_str, sizeof(modem_ip_str), "%d.%d.%d.%d", ip[0], ip[1], ip[2], ip[3]);
  }

  IPAddress ap_ip = WiFi.softAPIP();
  IPAddress zero_ip(0, 0, 0, 0);
  char ap_ip_str[16];
  snprintf(ap_ip_str, sizeof(ap_ip_str), "%d.%d.%d.%d", ap_ip[0], ap_ip[1], ap_ip[2], ap_ip[3]);

  snprintf(buf, sizeof(buf), "<br><b>Modem IP:</b> %s<br><b>Extender AP IP:</b> %s<br><b>mDNS Domain:</b> http://%s.local<br><hr style='border:0; border-top:1px solid #ccc; margin:10px 0;'>",
           modem_ip_str,
           ap_ip_str,
           globalDeviceName);
  server.sendContent(buf);

  server.sendContent_P(PSTR("<b>Active Sensor Forwarding:</b><br>"));
  bool any_fwd = false;
  for (int i = 0; i < MAX_SENSORS; i++) {
    if (sensors[i].configured && sensors[i].ext_port > 0 && sensors[i].active_ip != INADDR_NONE) {
      IPAddress s_ip = sensors[i].active_ip;
      snprintf(buf, sizeof(buf), "Port <b>%d</b> &rarr; %d.%d.%d.%d<br>", 
               sensors[i].ext_port, s_ip[0], s_ip[1], s_ip[2], s_ip[3]);
      server.sendContent(buf);
      any_fwd = true;
    }
  }
  if (!any_fwd) server.sendContent_P(PSTR("<i style='font-size:12px;'>No active sensor rules.</i><br>"));

  server.sendContent_P(PSTR("<hr style='border:0; border-top:1px solid #ccc; margin:10px 0;'>"));
  stream_connected_devices();
  server.sendContent_P(PSTR("</div>"));

  // Using centralized defaults cleanly via unified fallbacks
  const char* saved_ota          = Config["ota"]          | DEFAULT_OTA;
  const char* saved_ssid         = Config["ssid"]         | "";
  const char* saved_ap           = Config["ap"]           | "";
  const char* saved_subnet_ip    = Config["subnet_ip"]    | DEFAULT_SUBNET_IP;
  const char* saved_auto_restart = Config["auto_restart"] | DEFAULT_AUTO_RESTART;
  const char* saved_cpu_freq     = Config["cpu_freq"]     | DEFAULT_CPU_FREQ;
  const char* saved_pass         = Config["pass"]         | "";
  const char* saved_ap_pass      = Config["ap_pass"]      | "";
  const char* saved_admin_pass   = Config["admin_pass"]   | "";

  if (strcmp(saved_ota, "1") == 0) {
    server.sendContent_P(PSTR("<a href=\"/update\" class=\"btn btn-ota\">Firmware Update (/update)</a><br><br>"));
  }

  server.sendContent_P(PSTR("<button class=\"btn\" onclick=\"window.location.href='/scan';\">Scan Networks</button><br><br>"));
  server.sendContent_P(PSTR("<form action=\"/credentials\" method=\"POST\">"));
  
      // Scanned Networks Dropdown
  server.sendContent_P(PSTR("<label for=\"scan_select\"><b>Scanned Networks:</b></label><br><select id=\"scan_select\" onchange=\"if(this.value) document.getElementById('ssid').value=this.value;\">"));
  server.sendContent_P(PSTR("<option value=\"\">-- Select Scanned Network --</option>"));
  
  if (trigger_scan) {
    int n = WiFi.scanNetworks(false); 
    if (n > 0) {
      for (int i = 0; i < n; ++i) {
        snprintf(buf, sizeof(buf), "<option value=\"%s\">%s (%d dBm)</option>", WiFi.SSID(i).c_str(), WiFi.SSID(i).c_str(), WiFi.RSSI(i));
        server.sendContent(buf);
      }
      WiFi.scanDelete();
    } else {
      server.sendContent_P(PSTR("<option value=\"\">No networks found</option>"));
    }
  }
  server.sendContent_P(PSTR("</select><br>"));

  snprintf(buf, sizeof(buf), "<label for=\"ssid\"><b>WiFi Network (SSID):</b></label><br><input type=\"text\" id=\"ssid\" name=\"ssid\" value=\"%s\" placeholder=\"Enter or select SSID\" required><br>", saved_ssid);
  server.sendContent(buf);

      // WiFi Password with Toggle Eye
  snprintf(buf, sizeof(buf), "<label for=\"pass\"><b>WiFi Password:</b></label><br><div class=\"pass-wrapper\"><input type=\"password\" id=\"pass\" name=\"pass\" value=\"%s\"><span class=\"toggle-eye\" onclick=\"togglePass('pass', this)\">&#128065;</span></div><br>", (saved_pass[0] != '\0') ? "***" : "");
  server.sendContent(buf);

  snprintf(buf, sizeof(buf), "<label for=\"ap\"><b>Extender AP Name:</b></label><br><input type=\"text\" id=\"ap\" name=\"ap\" value=\"%s\"><br>", saved_ap);
  server.sendContent(buf);

      // Extender AP Password with Toggle Eye
  snprintf(buf, sizeof(buf), "<label for=\"ap_pass\"><b>Extender AP Password (min 8 chars):</b></label><br><div class=\"pass-wrapper\"><input type=\"password\" id=\"ap_pass\" name=\"ap_pass\" value=\"%s\" minlength=\"8\" required><span class=\"toggle-eye\" onclick=\"togglePass('ap_pass', this)\">&#128065;</span></div><br>", (saved_ap_pass[0] != '\0') ? "***" : "");
  server.sendContent(buf);

      // Extender Admin Password with Toggle Eye
  snprintf(buf, sizeof(buf), "<label for=\"admin_pass\"><b>Extender Admin Password (min 8 chars):</b></label><br><div class=\"pass-wrapper\"><input type=\"password\" id=\"admin_pass\" name=\"admin_pass\" value=\"%s\" minlength=\"8\" required><span class=\"toggle-eye\" onclick=\"togglePass('admin_pass', this)\">&#128065;</span></div><br>", (saved_admin_pass[0] != '\0') ? "***" : "");
  server.sendContent(buf);

  snprintf(buf, sizeof(buf), "<label for=\"subnet_ip\"><b>Extender Subnet IP (Change 4.1 to 5.1 etc if multiple installation):</b></label><br><input type=\"text\" id=\"subnet_ip\" name=\"subnet_ip\" value=\"%s\"><br>", saved_subnet_ip);
  server.sendContent(buf);

      // Safe split rendering prevents buffer truncation for target port field
  server.sendContent_P(PSTR("<label for=\"fwd_target_port\"><b>Target Device Port (Common Internal Port):</b></label><br><span style=\"font-size:12px; color:#555;\">All forwarded sensors redirect to this port.</span><br>"));
  snprintf(buf, sizeof(buf), "<input type=\"text\" id=\"fwd_target_port\" name=\"fwd_target_port\" value=\"%u\"><br>", global_target_port);
  server.sendContent(buf);

  snprintf(buf, sizeof(buf), "<label for=\"tz_offset\"><b>Timezone Offset (Seconds):</b></label><br><span style=\"font-size:12px; color:#555;\">e.g. 19800 = IST (+5:30), 0 = UTC</span><br><input type=\"text\" id=\"tz_offset\" name=\"tz_offset\" value=\"%ld\"><br>", tz_offset_seconds);
  server.sendContent(buf);

  server.sendContent_P(PSTR("<a href=\"/portmap\" class=\"btn\" style=\"background-color:#17a2b8;\">Manage Sensor Port Forwarding</a><br><br>"));

  server.sendContent_P(PSTR("<label for=\"cpu_freq\"><b>CPU Clock Speed:</b></label><br><select id=\"cpu_freq\" name=\"cpu_freq\">"));
  if (strcmp(saved_cpu_freq, "160") == 0) {
    server.sendContent_P(PSTR("<option value=\"160\" selected>160 MHz (Max Speed & Throughput)</option><option value=\"80\">80 MHz (Low Power, Heat & Stability)</option>"));
  } else {
    server.sendContent_P(PSTR("<option value=\"160\">160 MHz (Max Speed & Throughput)</option><option value=\"80\" selected>80 MHz (Low Power, Heat & Stability)</option>"));
  }
  server.sendContent_P(PSTR("</select><br>"));

  const char* saved_restart_hour = Config["restart_hour"] | DEFAULT_RESTART_HOUR;
  int ui_restart_h = atoi(saved_restart_hour);
  if (ui_restart_h < 0 || ui_restart_h > 23) ui_restart_h = 0;
  const bool ui_restart_disabled = (strcmp(saved_auto_restart, "0") == 0);

  server.sendContent_P(PSTR("<label for=\"restart_hour\"><b>Scheduled Daily Restart:</b></label><br><select id=\"restart_hour\" name=\"restart_hour\">"));
  for (int h = 0; h < 24; h++) {
    int h12 = h % 12;
    if (h12 == 0) h12 = 12;
    const char* ampm = (h < 12) ? "AM" : "PM";
    snprintf(buf, sizeof(buf), "<option value=\"%d\"%s>%d:00 %s</option>",
             h, (h == ui_restart_h) ? " selected" : "", h12, ampm);
    server.sendContent(buf);
  }
  server.sendContent_P(PSTR("</select><br>"));
  snprintf(buf, sizeof(buf),
           "<label style=\"display:flex; align-items:center; gap:8px; font-size:14px; margin-bottom:12px;\">"
           "<input type=\"checkbox\" name=\"disable_restart\" value=\"1\"%s style=\"width:auto; margin:0;\">"
           "Disable scheduled restart</label>",
           ui_restart_disabled ? " checked" : "");
  server.sendContent(buf);
  const char* saved_restrict = Config["restrict_access"] | DEFAULT_RESTRICT_ACCESS;
  const bool ui_restrict = (strcmp(saved_restrict, "1") == 0);
  snprintf(buf, sizeof(buf),
           "<label style=\"display:flex; align-items:center; gap:8px; font-size:14px; margin-bottom:12px;\">"
           "<input type=\"checkbox\" name=\"restrict_access\" value=\"1\"%s style=\"width:auto; margin:0;\">"
           "Restrict access (allowed MACs only)</label>",
           ui_restrict ? " checked" : "");
  server.sendContent(buf);

  server.sendContent_P(PSTR("<label for=\"ota\"><b>Enable Firmware OTA Page?</b></label><br><select id=\"ota\" name=\"ota\">"));
  server.sendContent_P((strcmp(saved_ota, "1") == 0) ? PSTR("<option value=\"1\" selected>Yes</option><option value=\"0\">No</option>") : PSTR("<option value=\"1\">Yes</option><option value=\"0\" selected>No</option>"));
  server.sendContent_P(PSTR("</select><br>"));
  
  server.sendContent_P(PSTR("<input type=\"submit\" class=\"btn\" value=\"Save General Config & Restart\"><br></form>"));

  server.sendContent_P(PSTR("<form action=\"/restart_wifi\" method=\"POST\" style=\"margin-top:10px;\"><input type=\"submit\" class=\"btn btn-restart\" value=\"Restart WiFi / Device\" onclick=\"return confirm('Restart WiFi / Device now?');\"></form><br>"));
  server.sendContent_P(PSTR("<a href=\"/files\" style=\"color:#007bff; display:block; text-align:center;\">View & Manage Files</a>"));
  server.sendContent_P(PSTR("<a href=\"/sysLogs\" style=\"color:#007bff; display:block; text-align:center;\">Error Logs</a>"));
  server.sendContent_P(PSTR("<a href=\"/logout\" style=\"color:#dc3545; display:block; text-align:center; margin-top:15px; font-size: 14px;\">Log Out</a></div></body></html>"));
  server.sendContent("");
}

// ==========================================
// REMOTE PROVISIONING ENDPOINT (/wifiset)
// Accepts POST variables: "ssid" and "wifi_password"
// ==========================================
void handleExternalWifiSet() {
  if (!server.hasArg("ssid") || !server.hasArg("wifi_password")) {
    LOGS("[WARN] Remote /wifiset missing required parameters.");
    server.send(400, "text/plain", "Missing ssid or wifi_password");
    return;
  }

  String new_ssid = server.arg("ssid");
  String new_pass = server.arg("wifi_password");

  if (new_ssid.length() == 0) {
    server.send(400, "text/plain", "SSID cannot be empty");
    return;
  }

  // Update the JSON configuration document
  Config["ssid"] = new_ssid;
  Config["pass"] = new_pass;

  // Persist changes to LittleFS /config.json
  File file = LittleFS.open("/config.json", "w");
  if (!file) {
    LOGS("[ERROR] LittleFS open failed during remote /wifiset.");
    server.send(500, "text/plain", "Flash write failed");
    return;
  }

  if (serializeJson(Config, file) > 0) {
    file.flush();
    file.close();
    LOGS("[INFO] Remote credentials saved via /wifiset. Rebooting...");

    server.sendHeader("Connection", "close");
    server.send(200, "text/plain", "WiFi credentials saved. Rebooting...");

    delay(800);
    ESP.restart();
  } else {
    file.close();
    LOGS("[ERROR] JSON serialization failed during remote /wifiset.");
    server.send(500, "text/plain", "Flash write failed");
  }
}

// ==========================================
// SERVER ROUTES
// ==========================================
// =====================================================
// SHARED PASSWORD RECOVERY CONFIG (MUST MATCH BRIDGE TOOL)
// =====================================================
#define RECOVERY_SALT "k9T#mP2xQ7vL4nR8wZ5bY3cF7hJ" // Keep this same in bridge too
//#define RECOVERY_SALT_PUBLIC  "p7W@cK4mN9xR2vT6zB8dF3gH5jL"

#define RECOVERY_CODE_LEN 9
#define MIN_WEB_PASS_LEN  8
#define MAX_WEB_PASS_LEN  31 // Matches activeAdminPassword[32]

static const char RECOVERY_ALPHABET[] PROGMEM = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";

// Brute-force protection (zero heap)
static uint8_t resetFailCount = 0;
static unsigned long resetLockUntilMs = 0;

// Self-describing nonce (01..99 -> 01) persisted in /config.json (no EEPROM)
uint8_t loadResetNonce() {
  int n = Config["reset_nonce"] | 1;
  if (n < 1 || n > 99) n = 1;
  return (uint8_t)n;
}

void getDeviceIdWithNonce(char* out, size_t outSize) {
  snprintf(out, outSize, "%06X-%02u", ESP.getChipId(), loadResetNonce());
}

void generateRecoveryPasscode(const char* rawDeviceId, char* out, size_t outSize) {
  if (outSize < RECOVERY_CODE_LEN + 1) {
    if (outSize > 0) out[0] = '\0';
    return;
  }

  while (*rawDeviceId == ' ' || *rawDeviceId == '\t' || *rawDeviceId == '\r' || *rawDeviceId == '\n') {
    rawDeviceId++;
  }
  char normId[36];
  size_t len = 0;
  while (rawDeviceId[len] != '\0' && len < sizeof(normId) - 1) {
    char c = rawDeviceId[len];
    if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');
    normId[len++] = c;
  }
  while (len > 0 && (normId[len - 1] == ' ' || normId[len - 1] == '\t' ||
                     normId[len - 1] == '\r' || normId[len - 1] == '\n')) {
    len--;
  }
  normId[len] = '\0';

  if (len == 0) { out[0] = '\0'; return; }

  char input[96];
  int inputLen = snprintf(input, sizeof(input), "%s:%s", normId, RECOVERY_SALT);
  if (inputLen < 0) { out[0] = '\0'; return; }
  if ((size_t)inputLen >= sizeof(input)) inputLen = sizeof(input) - 1;

  br_sha256_context ctx;
  uint8_t hash[32];
  br_sha256_init(&ctx);
  br_sha256_update(&ctx, input, (size_t)inputLen);
  br_sha256_out(&ctx, hash);

  for (size_t i = 0; i < RECOVERY_CODE_LEN; ++i) {
    out[i] = (char)pgm_read_byte(&RECOVERY_ALPHABET[hash[i] % 36]);
  }
  out[RECOVERY_CODE_LEN] = '\0';
}

void normalizeCode(const char* src, char* dst, size_t dstSize) {
  while (*src == ' ' || *src == '\t' || *src == '\r' || *src == '\n') src++;
  size_t len = 0;
  while (src[len] != '\0' && len < dstSize - 1) {
    char c = src[len];
    if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');
    dst[len++] = c;
  }
  while (len > 0 && (dst[len - 1] == ' ' || dst[len - 1] == '\t' ||
                     dst[len - 1] == '\r' || dst[len - 1] == '\n')) {
    len--;
  }
  dst[len] = '\0';
}

// Zero-heap, unauthenticated "Forgot Password" page
void handleForgotPasswordPage() {
  char devId[16];
  getDeviceIdWithNonce(devId, sizeof(devId));

  server.sendHeader("Connection", "close");
  server.sendHeader("Cache-Control", "no-store");
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "text/html", "");

  server.sendContent_P(PSTR("<!DOCTYPE html><html><head><meta name='viewport' content='width=device-width,initial-scale=1'><style>"
    "body{font-family:Arial;background:#f4f4f4;padding:15px}"
    ".card{background:#fff;padding:20px;border-radius:8px;max-width:380px;margin:auto;box-shadow:0 2px 4px rgba(0,0,0,0.1)}"
    "input,button{width:100%;box-sizing:border-box;padding:10px;margin-top:8px;font-size:14px}"
    ".idbox{background:#eef;padding:10px;border-radius:4px;font-family:monospace;font-size:16px;font-weight:bold;text-align:center;margin:10px 0}"
    ".pw{position:relative;display:flex;align-items:center;margin-top:8px}"
    ".pw input{margin-top:0;padding-right:44px}"
    ".eye{position:absolute;right:2px;top:50%;transform:translateY(-50%);width:40px;height:40px;margin:0;padding:0;background:transparent;border:none;font-size:18px;cursor:pointer;touch-action:manipulation}"
    "button[type=submit]{background:#fd7e14;color:#fff;border:none;border-radius:4px;cursor:pointer;margin-top:14px}"
    "a{color:#007BFF;text-decoration:none}"
    "</style><script>"
    "function tp(id){var p=document.getElementById(id);if(p)p.type=(p.type==='password')?'text':'password';}"
    "function chk(){var a=document.getElementById('np').value,b=document.getElementById('cp').value;"
    "if(a.length<8||a.length>31){alert('New password must be 8 to 31 characters.');return false;}"
    "if(a!==b){alert('Passwords do not match.');return false;}return true;}"
    "</script></head><body><div class='card'><h3>Reset Web Password</h3>"
    "<p style='font-size:13px;color:#555'>Share this Device ID with support to receive your 9-character recovery code.</p>"
    "<div class='idbox'>"));
  server.sendContent(devId);
  server.sendContent_P(PSTR("</div><form action='/resetpassword' method='POST' onsubmit='return chk()'>"
    "<label>Username</label>"
    "<input name='username' type='text' value='admin' readonly>"
    "<label style='display:block;margin-top:10px'>Recovery Passcode</label>"
    "<div class='pw'><input id='rc' name='recovery_code' type='password' maxlength='9' required>"
    "<button type='button' class='eye' onclick=\"tp('rc')\">&#128065;</button></div>"
    "<label style='display:block;margin-top:10px'>New Password (8-31 chars)</label>"
    "<div class='pw'><input id='np' name='new_password' type='password' minlength='8' maxlength='31' required>"
    "<button type='button' class='eye' onclick=\"tp('np')\">&#128065;</button></div>"
    "<label style='display:block;margin-top:10px'>Confirm New Password</label>"
    "<div class='pw'><input id='cp' name='confirm_password' type='password' minlength='8' maxlength='31' required>"
    "<button type='button' class='eye' onclick=\"tp('cp')\">&#128065;</button></div>"
    "<button type='submit'>Set New Password</button></form>"
    "<p style='text-align:center;margin-top:12px'><a href='/'>&larr; Back to Login</a></p></div></body></html>"));
  server.sendContent("");
}

// Zero-heap, unauthenticated POST /resetpassword handler
void handleResetPassword() {
  // Brute-force lockout: 60s after 3 wrong recovery codes
  const unsigned long now = millis();
  if (resetFailCount >= 3 && (long)(resetLockUntilMs - now) > 0) {
    server.sendHeader("Connection", "close");
    server.send_P(429, PSTR("text/plain"), PSTR("Too many failed attempts. Wait 60 seconds."));
    return;
  }
  if (resetFailCount >= 3) {
    resetFailCount = 0;
  }

  if (!server.hasArg("recovery_code") || !server.hasArg("new_password")) {
    server.sendHeader("Connection", "close");
    server.send_P(400, PSTR("text/plain"), PSTR("Missing recovery_code or new_password"));
    return;
  }

  // Verify recovery passcode against Chip ID + nonce
  char devId[16];
  char expectedCode[RECOVERY_CODE_LEN + 1];
  char submittedCode[RECOVERY_CODE_LEN + 4];
  getDeviceIdWithNonce(devId, sizeof(devId));
  generateRecoveryPasscode(devId, expectedCode, sizeof(expectedCode));
  normalizeCode(server.arg("recovery_code").c_str(), submittedCode, sizeof(submittedCode));

  if (expectedCode[0] == '\0' || strcmp(submittedCode, expectedCode) != 0) {
    resetFailCount++;
    if (resetFailCount >= 3) {
      resetLockUntilMs = now + 60000UL;
    }
    server.sendHeader("Connection", "close");
    server.send_P(403, PSTR("text/plain"), PSTR("Invalid recovery code"));
    return;
  }

  resetFailCount = 0;

  // Validate new password length against activeAdminPassword[32]
  char newPass[MAX_WEB_PASS_LEN + 1];
  strlcpy(newPass, server.arg("new_password").c_str(), sizeof(newPass));
  size_t passLen = strlen(newPass);
  if (passLen < MIN_WEB_PASS_LEN || passLen > MAX_WEB_PASS_LEN) {
    server.sendHeader("Connection", "close");
    server.send_P(400, PSTR("text/plain"), PSTR("Password must be 8 to 31 characters."));
    return;
  }
  if (server.hasArg("confirm_password")) {
    char confirmPass[MAX_WEB_PASS_LEN + 1];
    strlcpy(confirmPass, server.arg("confirm_password").c_str(), sizeof(confirmPass));
    if (strcmp(newPass, confirmPass) != 0) {
      server.sendHeader("Connection", "close");
      server.send_P(400, PSTR("text/plain"), PSTR("Passwords do not match."));
      return;
    }
  }

  // Save new admin_pass and roll nonce (01..99 -> 01) atomically in /config.json
  uint8_t nextNonce = loadResetNonce();
  nextNonce = (nextNonce >= 99) ? 1 : (uint8_t)(nextNonce + 1);

  Config["admin_pass"] = newPass;
  Config["reset_nonce"] = nextNonce;

  File file = LittleFS.open("/config.json", "w");
  if (!file) {
    server.sendHeader("Connection", "close");
    server.send_P(500, PSTR("text/plain"), PSTR("Error saving password to config."));
    return;
  }

  if (serializeJson(Config, file) > 0) {
    file.flush();
    file.close();
    strlcpy(activeAdminPassword, newPass, sizeof(activeAdminPassword));
    server.sendHeader("Connection", "close");
    server.sendHeader("Cache-Control", "no-store");
    server.send_P(200, PSTR("text/plain"), PSTR("Password updated successfully. You can now log in as admin."));
  } else {
    file.close();
    server.sendHeader("Connection", "close");
    server.send_P(500, PSTR("text/plain"), PSTR("Error serializing config."));
  }
}

void create_server_routes() {
  server.on("/", HTTP_GET, []() {
    if (!is_authenticated()) return;
    render_main_page_stream(false);
  });

  server.on("/scan", HTTP_GET, []() {
    if (!is_authenticated()) return;
    render_main_page_stream(true);
  });

  server.on("/portmap", HTTP_GET, []() {
    if (!is_authenticated()) return;
    server.sendHeader("Connection", "close");
    server.setContentLength(CONTENT_LENGTH_UNKNOWN);
    server.send(200, "text/html", "");

    server.sendContent_P(PSTR("<!DOCTYPE html><html><head>"));
    send_styles_inline();
    server.sendContent_P(PSTR("<meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\"></head><body><div class=\"card\"><h2>Sensor Port Map</h2>"));
    server.sendContent_P(PSTR("<p style=\"font-size:14px; color:#555;\">Map up to 8 MAC addresses (port 0 = Wi-Fi allowed only, no forwarding).</p>"));
    server.sendContent_P(PSTR("<form action=\"/save_portmap\" method=\"POST\"><table><tr><th>MAC Address</th><th>External Port</th></tr>"));

    JsonArray fwd_list = Config["sensors"].as<JsonArray>();
    char buf[256];

    for(int i = 0; i < MAX_SENSORS; i++) {
       const char* m = "";
       char p_str[10] = "";
       if (i < (int)fwd_list.size()) {
           JsonObject s = fwd_list[i];
           m = s["mac"] | "";
           uint16_t p = s["port"] | 0;
           if (p > 0) snprintf(p_str, sizeof(p_str), "%u", p);
       }
       snprintf(buf, sizeof(buf), "<tr><td><input type=\"text\" class=\"tight-input\" name=\"m%d\" value=\"%s\" placeholder=\"AA:BB:CC...\"></td><td><input type=\"text\" class=\"tight-input\" name=\"p%d\" value=\"%s\" placeholder=\"8081\"></td></tr>",
                i, m, i, p_str);
       server.sendContent(buf);
    }
    
    server.sendContent_P(PSTR("</table><br><input type=\"submit\" class=\"btn\" value=\"Save Mappings & Restart\"><br>"));
    server.sendContent_P(PSTR("<a href=\"/\" style=\"display:block; text-align:center; margin-top:15px;\">Cancel / Back</a></form></div></body></html>"));
    server.sendContent("");
  });

// POST: Allow or Block a MAC address live without rebooting (zero heap)
  server.on("/toggle_mac", HTTP_POST, []() {
    if (!is_authenticated()) return;
    if (server.hasArg("mac") && server.hasArg("allow")) {
      uint8_t mac[6];
      if (parse_mac(server.arg("mac").c_str(), mac)) {
        const bool allow = (strcmp(server.arg("allow").c_str(), "1") == 0);
        if (allow) {
          if (!is_mac_allowed(mac)) {
            for (int i = 0; i < MAX_SENSORS; i++) {
              if (!sensors[i].configured) {
                memcpy(sensors[i].mac, mac, 6);
                sensors[i].ext_port = 0; // Allowed on Wi-Fi, no port forwarding
                sensors[i].active_ip = INADDR_NONE;
                sensors[i].configured = true;
                sensors[i].seen = false;
                clear_blocked_mac(mac);
                sync_sensors_to_config();
                break;
              }
            }
          } else {
            clear_blocked_mac(mac);
          }
        } else {
          bool changed = false;
          for (int i = 0; i < MAX_SENSORS; i++) {
            if (sensors[i].configured && memcmp(sensors[i].mac, mac, 6) == 0) {
              if (napt_initialized && sensors[i].ext_port > 0 && sensors[i].active_ip != INADDR_NONE) {
                ip_portmap_remove(6, sensors[i].ext_port);
                ip_portmap_remove(17, sensors[i].ext_port);
              }
              sensors[i].configured = false;
              sensors[i].ext_port = 0;
              sensors[i].active_ip = INADDR_NONE;
              sensors[i].seen = false;
              changed = true;
            }
          }
          if (changed) {
            sync_sensors_to_config();
          }
          if (restrict_access) {
            record_blocked_mac(mac);
            wifi_softap_deauth(mac);
          }
        }
      }
    }
    server.sendHeader("Location", "/");
    server.send(303);
  });

// Unauthenticated password recovery endpoints
  server.on("/forgot_password", HTTP_GET, handleForgotPasswordPage);
  server.on("/resetpassword", HTTP_POST, handleResetPassword);

// Remote provisioning endpoint
  server.on("/wifiset", HTTP_POST, handleExternalWifiSet);
  // POST: Save Port Mappings with Safe Stack Buffers (Zero Heap Churn)
  server.on("/save_portmap", HTTP_POST, []() {
    if (!is_authenticated()) return;

    Config.remove("sensors"); 
    JsonArray fwd_list = Config["sensors"].to<JsonArray>();

    uint16_t used_ports[MAX_SENSORS];
    int used_count = 0;

    char argM[8], argP[8];
    char macBuf[20], portBuf[10];

    for (int i = 0; i < MAX_SENSORS; i++) {
      snprintf(argM, sizeof(argM), "m%d", i);
      snprintf(argP, sizeof(argP), "p%d", i);

      if (server.hasArg(argM) && server.hasArg(argP)) {
          // Safe local copy prevents dangling pointers from temporary Strings
        strncpy(macBuf, server.arg(argM).c_str(), sizeof(macBuf) - 1);
        macBuf[sizeof(macBuf) - 1] = '\0';

        strncpy(portBuf, server.arg(argP).c_str(), sizeof(portBuf) - 1);
        portBuf[sizeof(portBuf) - 1] = '\0';

        int pVal = atoi(portBuf);
        if (strlen(macBuf) >= 17 && pVal >= 0 && pVal <= 65535) {
          bool is_duplicate = false;
          if (pVal > 0) {
            for (int j = 0; j < used_count; j++) {
              if (used_ports[j] == (uint16_t)pVal) {
                is_duplicate = true;
                break;
              }
            }
          }
          if (!is_duplicate) {
            if (pVal > 0) used_ports[used_count++] = (uint16_t)pVal;
            JsonObject s = fwd_list.add<JsonObject>();
            s["mac"] = macBuf;
            s["port"] = pVal;
          }
        }
      }
    }

    File file = LittleFS.open("/config.json", "w");
    if (file) {
      serializeJson(Config, file);
      file.close();
    }

    server.sendHeader("Connection", "close");
    server.send_P(200, "text/html", PSTR("<!DOCTYPE html><html><head><link rel=\"stylesheet\" href=\"/styles.css\"><meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\"></head><body><div class=\"card\" style=\"text-align:center;\"><h2>Mappings Saved!</h2><p>Rebooting to apply rules...</p><script>setTimeout(function(){window.location.href='/';}, 5000);</script></div></body></html>"));
    delay(1000);
    ESP.restart();
  });

      // POST: Device Restart
  server.on("/restart_wifi", HTTP_POST, []() {
    if (!is_authenticated()) return;
    server.sendHeader("Connection", "close");
    server.send_P(200, "text/html", PSTR("<!DOCTYPE html><html><head><link rel=\"stylesheet\" href=\"/styles.css\"><meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\"></head><body><div class=\"card\" style=\"text-align:center;\"><h2>Restarting Device...</h2><p>Please wait 10 seconds...</p><script>setTimeout(function(){window.location.href='/';}, 10000);</script></div></body></html>"));
    delay(1000);
    ESP.restart();
  });

  server.on("/logout", HTTP_GET, []() {
    server.requestAuthentication(BASIC_AUTH, "ESP_Extender_Admin_Zone");
    server.sendHeader("Connection", "close");
    server.send_P(401, "text/html", PSTR("<!DOCTYPE html><html><head><link rel=\"stylesheet\" href=\"/styles.css\"><meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\"></head><body><div class=\"card\" style=\"text-align:center;\"><h2>Logged Out</h2><a class=\"btn\" href=\"/\">Log In Again</a></div></body></html>"));
  });

  server.on("/styles.css", HTTP_GET, []() {
    server.send_P(200, "text/css", STYLES_CSS);
  });

      // Zero-Heap File Manager Streaming Page
  server.on("/files", HTTP_GET, []() {
    if (!is_authenticated()) return;
    server.sendHeader("Connection", "close");
    server.setContentLength(CONTENT_LENGTH_UNKNOWN);
    server.send(200, "text/html", "");

    server.sendContent_P(PSTR("<!DOCTYPE html><html><head>"));
    send_styles_inline();
    server.sendContent_P(PSTR("<meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\"></head><body><div class=\"card\"><h1>ESP File Manager</h1>"));
    server.sendContent_P(PSTR("<table><tr><th>File Name</th><th>Size</th><th>Action</th></tr>"));
    
    Dir dir = LittleFS.openDir("/");
    char buf[384];
    while (dir.next()) {
      snprintf(buf, sizeof(buf), 
        "<tr><td>%s</td><td>%u B</td><td><a href=\"/download?file=%s\">Download</a> | "
        "<form action=\"/delete\" method=\"POST\" style=\"display:inline;\"><input type=\"hidden\" name=\"file\" value=\"%s\"><input type=\"submit\" value=\"Delete\" class=\"btn btn-del\" onclick=\"return confirm('Delete %s?');\"></form></td></tr>",
        dir.fileName().c_str(), dir.fileSize(), dir.fileName().c_str(), dir.fileName().c_str(), dir.fileName().c_str());
      server.sendContent(buf);
    }
    
    server.sendContent_P(PSTR("</table><br><a class=\"btn\" href=\"/\">Back to Main Page</a></div></body></html>"));
    server.sendContent("");
  });

  server.on("/download", HTTP_GET, []() {
    if (!is_authenticated()) return;
    if (!server.hasArg("file")) { server.send(400, "text/plain", "Missing file parameter"); return; }
    const char* fname = server.arg("file").c_str();
    if (!LittleFS.exists(fname)) { server.send(404, "text/plain", "File Not Found"); return; }
    File f = LittleFS.open(fname, "r");
    server.sendHeader("Connection", "close");
    server.streamFile(f, "application/octet-stream");
    f.close();
  });

      // POST: File Deletion with Heap-Friendly Pointer Compares
  server.on("/delete", HTTP_POST, []() {
    if (!is_authenticated()) return;
    if (server.hasArg("file")) {
      const char* fname = server.arg("file").c_str();
      LittleFS.remove(fname);

      if (strcmp(fname, "/config.json") == 0 || strcmp(fname, "config.json") == 0) {
        Config.clear();
        for (int i = 0; i < MAX_SENSORS; i++) {
          sensors[i].configured = false;
          sensors[i].active_ip = INADDR_NONE;
        }
      }
    }
    server.sendHeader("Location", "/files");
    server.send(303);
  });

      // Diagnostics Log page
  server.on("/sysLogs", HTTP_GET, handleLogs);

      // POST: Save Configuration Handler
  server.on("/credentials", HTTP_POST, []() {
    if (!is_authenticated()) return;

    if (server.hasArg("ssid")) Config["ssid"] = server.arg("ssid");

        // Only update passwords if modified from mask "***"
    if (server.hasArg("pass") && strcmp(server.arg("pass").c_str(), "***") != 0) {
      Config["pass"] = server.arg("pass");
    }
    if (server.hasArg("ap")) Config["ap"] = server.arg("ap");

    if (server.hasArg("ap_pass") && strcmp(server.arg("ap_pass").c_str(), "***") != 0) {
      if (strlen(server.arg("ap_pass").c_str()) >= 8) Config["ap_pass"] = server.arg("ap_pass");
    }

    if (server.hasArg("admin_pass") && strcmp(server.arg("admin_pass").c_str(), "***") != 0) {
      if (strlen(server.arg("admin_pass").c_str()) >= 8) Config["admin_pass"] = server.arg("admin_pass");
    }

    if (server.hasArg("ota")) Config["ota"] = server.arg("ota");
    if (server.hasArg("restart_hour")) {
      int rh = atoi(server.arg("restart_hour").c_str());
      if (rh < 0 || rh > 23) rh = 0;
      char rh_buf[4];
      snprintf(rh_buf, sizeof(rh_buf), "%d", rh);
      Config["restart_hour"] = rh_buf;
    }
    Config["auto_restart"] = (server.hasArg("disable_restart") && strcmp(server.arg("disable_restart").c_str(), "1") == 0) ? "0" : "1";
    Config["restrict_access"] = (server.hasArg("restrict_access") && strcmp(server.arg("restrict_access").c_str(), "1") == 0) ? "1" : "0";
    if (server.hasArg("cpu_freq")) Config["cpu_freq"] = server.arg("cpu_freq");
    if (server.hasArg("subnet_ip")) Config["subnet_ip"] = server.arg("subnet_ip");
    if (server.hasArg("fwd_target_port")) Config["fwd_target_port"] = server.arg("fwd_target_port");
    if (server.hasArg("tz_offset")) Config["tz_offset"] = atoi(server.arg("tz_offset").c_str());

    File file = LittleFS.open("/config.json", "w");
    if (!file) {
      server.send(500, "text/plain", "Error saving config");
      return;
    }
    
    if (serializeJson(Config, file) > 0) {
      file.flush();
      file.close(); 
      server.sendHeader("Connection", "close");
      server.send_P(200, "text/html", PSTR("<!DOCTYPE html><html><head><link rel=\"stylesheet\" href=\"/styles.css\"><meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\"></head><body><div class=\"card\" style=\"text-align:center;\"><h2>Credentials Saved!</h2><p>Rebooting device...</p><script>setTimeout(function(){window.location.href='/';}, 5000);</script></div></body></html>"));
      delay(1000);
      ESP.restart();
    } else {
      file.close();
      server.send(500, "text/plain", "Error saving config");
    }
  });
}

// Bulletproof Wi-Fi Connection Supervisor incorporating the DHCP 30s timeout watchdog
void handle_wifi_connection_supervisor() {
  const unsigned long now = millis();

  if ((unsigned long)(now - last_wifi_check) < 2000UL) {
    return;
  }
  last_wifi_check = now;

  const bool currently_connected = (WiFi.status() == WL_CONNECTED);
  const IPAddress current_local_ip = WiFi.localIP();
  const IPAddress zero_ip(0, 0, 0, 0);

  const bool ip_ready =
      currently_connected &&
      current_local_ip != zero_ip &&
      current_local_ip != INADDR_NONE;

  const char* saved_ssid = Config["ssid"] | "";
  const char* saved_pass = Config["pass"] | "";
  const bool have_saved_ssid =
      saved_ssid[0] != '\0' && strcmp(saved_ssid, "null") != 0;
  static IPAddress previous_local_ip(0, 0, 0, 0);
  static bool supervisor_initialized = false;

  static unsigned long last_retry = 0;
  static unsigned long no_ip_since = 0;
  static bool no_ip_timer_running = false;

  if (!ip_ready) {
    if (currently_connected) {
      if (!no_ip_timer_running) {
        no_ip_since = now;
        no_ip_timer_running = true;
      }
    } else {
      no_ip_timer_running = false;
    }

    if (previousStaConnected || staConnected || global_napt_active) {
      (void)ip_napt_enable_no(SOFTAP_IF, 0);
      global_napt_active = false;

      if (napt_initialized) {
        for (int i = 0; i < MAX_SENSORS; i++) {
          if (sensors[i].configured && sensors[i].ext_port > 0 && sensors[i].active_ip != INADDR_NONE) {
            ip_portmap_remove(6, sensors[i].ext_port);
            ip_portmap_remove(17, sensors[i].ext_port);
          }
          sensors[i].active_ip = INADDR_NONE;
        }
      }

      staConnected = false;
      previousStaConnected = false;
    }

    // DHCP stall watchdog: restart STA association if IP hangs for 30s
    if (currently_connected &&
        have_saved_ssid &&
        no_ip_timer_running &&
        (unsigned long)(now - no_ip_since) >= 30000UL) {
      (void)WiFi.disconnect(false);
      last_retry = now;
      no_ip_since = now;
    }

    if (!currently_connected &&
        have_saved_ssid &&
        (unsigned long)(now - last_retry) >= 15000UL) {
      last_retry = now;
      wifi_reconnect_count++;
      WiFi.begin(saved_ssid, saved_pass);
    }

    return;
  }

  no_ip_timer_running = false;
  last_retry = now;

  const bool connection_transition =
      !supervisor_initialized ||
      !previousStaConnected ||
      current_local_ip != previous_local_ip;

  supervisor_initialized = true;

  bool refresh_port_maps = false;

  if (connection_transition) {
    staConnected = true;
    previousStaConnected = true;
    previous_local_ip = current_local_ip;
    last_restart_time = now;

    (void)ip_napt_enable_no(SOFTAP_IF, 0);
    global_napt_active = false;

    if (napt_initialized) {
      for (int i = 0; i < MAX_SENSORS; i++) {
        if (sensors[i].configured && sensors[i].ext_port > 0 && sensors[i].active_ip != INADDR_NONE) {
          ip_portmap_remove(6, sensors[i].ext_port);
          ip_portmap_remove(17, sensors[i].ext_port);
        }
        sensors[i].active_ip = INADDR_NONE;
      }
    }

    refresh_port_maps = true;
  }

  if (!napt_initialized) {
    const err_t init_ret = ip_napt_init(NAPT, NAPT_PORT);
    // ERR_BUF handles core 3.1.2 re-initialization safely
    if (init_ret != ERR_OK && init_ret != ERR_BUF) {
      return; 
    }
    napt_initialized = true;
  }

  if (!global_napt_active) {
    const err_t enable_ret = ip_napt_enable_no(SOFTAP_IF, 1);
    if (enable_ret != ERR_OK) {
      return; 
    }
    global_napt_active = true;
    phy_capture = my_packet_meter;
    refresh_port_maps = true;
  }

  if (refresh_port_maps) {
    update_dynamic_mac_port_forwarding();
  }
}

static bool tcp_probe(IPAddress address, uint16_t port) {
  WiFiClient probe;
  probe.setTimeout(1200);

  const bool connected = (probe.connect(address, port) == 1);
  probe.stop();
  return connected;
}

void perform_napt_maintenance() {
  static unsigned long last_check_ms = 0;
  static unsigned long last_recovery_ms = 0;
  static uint8_t consecutive_failures = 0;
  static bool recovery_attempted = false;

  const unsigned long now = millis();

  // Check external reachability every five minutes.
  const unsigned long CHECK_INTERVAL_MS = 5UL * 60UL * 1000UL;
  const unsigned long RECOVERY_COOLDOWN_MS = 10UL * 60UL * 1000UL;
  const uint8_t FAILURES_BEFORE_RECOVERY = 3; // Reconnect after about 15 minutes of failed probes.

  if ((unsigned long)(now - last_check_ms) < CHECK_INTERVAL_MS) {
    return;
  }
  last_check_ms = now;

  // Let the existing Wi-Fi supervisor handle disconnection or missing IP.
  if (WiFi.status() != WL_CONNECTED) {
    global_wan_health = WAN_NO_UPLINK;
    consecutive_failures = 0;
    return;
  }

  const IPAddress zero_ip(0, 0, 0, 0);
  const IPAddress local_ip = WiFi.localIP();
  if (local_ip == zero_ip) {
    global_wan_health = WAN_NO_UPLINK;
    consecutive_failures = 0;
    return;
  }

  // Probe external endpoints so a broken/missing gateway is treated as an
  // upstream failure and can be recovered.
  bool wan_alive = tcp_probe(IPAddress(8, 8, 8, 8), 53);

  if (!wan_alive) {
    wan_alive = tcp_probe(IPAddress(1, 1, 1, 1), 443);
  }

  if (wan_alive) {
    global_wan_health = WAN_OK;
    consecutive_failures = 0;
    return;
  }

  global_wan_health = WAN_PROBE_FAILED;

  if (consecutive_failures < FAILURES_BEFORE_RECOVERY) {
    ++consecutive_failures;
  }

  if (consecutive_failures < FAILURES_BEFORE_RECOVERY) {
    LOGF("[Health] External connectivity probe failed (%u/%u)\n",
         consecutive_failures, FAILURES_BEFORE_RECOVERY);
    return;
  }

  if (recovery_attempted &&
      (unsigned long)(now - last_recovery_ms) < RECOVERY_COOLDOWN_MS) {
    return;
  }

  consecutive_failures = 0;
  recovery_attempted = true;
  last_recovery_ms = now;

  LOGF("[Health] External probes failed repeatedly; reconnecting STA\n");

  // Make the supervisor reassert NAPT and rebuild mappings after reconnect.
  (void)ip_napt_enable_no(SOFTAP_IF, 0);
  global_napt_active = false;

  if (napt_initialized) {
    for (int i = 0; i < MAX_SENSORS; ++i) {
      if (!sensors[i].configured) {
        continue;
      }

      if (sensors[i].ext_port > 0) {
        (void)ip_portmap_remove(6, sensors[i].ext_port);
        (void)ip_portmap_remove(17, sensors[i].ext_port);
      }
      sensors[i].active_ip = INADDR_NONE;
    }
  }

  // The existing supervisor will retry WiFi.begin() after it sees the
  // station disconnect. The SoftAP is not explicitly shut down here.
  (void)WiFi.disconnect(false);
}
// Configurable NTP Sync Interval Variable
// Change to: 
//   12UL * 3600UL * 1000UL  -> for 12 Hours
//   24UL * 3600UL * 1000UL  -> for 24 Hours
unsigned long ntp_sync_interval_ms = 24UL * 3600UL * 1000UL; 

void handle_ntp_sync() {
  static unsigned long last_ntp_sync_request = 0;
  static bool sync_configured = false;
  const unsigned long INITIAL_SYNC_RETRY_MS = 60000UL;
  const unsigned long now = millis();

  if (WiFi.status() == WL_CONNECTED) {
    time_t t_now = time(nullptr);
    struct tm* timeinfo = localtime(&t_now);

    const bool time_uninitialized = (!timeinfo || timeinfo->tm_year <= 70);
    const bool initial_attempt = !sync_configured;
    const bool retry_unsynced_clock =
        time_uninitialized && sync_configured &&
        (unsigned long)(now - last_ntp_sync_request) >= INITIAL_SYNC_RETRY_MS;
    const bool periodic_sync =
        !time_uninitialized && sync_configured &&
        (unsigned long)(now - last_ntp_sync_request) >= ntp_sync_interval_ms;

    if (initial_attempt || retry_unsynced_clock || periodic_sync) {
      configTime(tz_offset_seconds, 0, "in.pool.ntp.org", "time.google.com", "pool.ntp.org");
      last_ntp_sync_request = now;
      last_ntp_sync_ms = now;
      sync_configured = true;
    }
  } else {
    // Restart NTP setup once after the station reconnects.
    sync_configured = false;
  }
}

// ==========================================
// MAIN SETUP
// ==========================================
void setup() {
  delay(1000);
  
  pinMode(LED_PRIMARY, OUTPUT);
  pinMode(LED_SECONDARY, OUTPUT);
  set_leds(HIGH); 

  LOG_BEGIN(115200);

  if (!LittleFS.begin()) return;

  // Zero-heap chip ID string generation
  snprintf(globalDeviceName, sizeof(globalDeviceName), "ESP_EXT_%06X", ESP.getChipId());

  load_config();

  // Apply Stored CPU Clock Speed Early (Default from centralized macro)
  const char* cpu_setting = Config["cpu_freq"] | DEFAULT_CPU_FREQ;
  uint8_t target_freq = (strcmp(cpu_setting, "160") == 0) ? 160 : 80;
  system_update_cpu_freq(target_freq);

  // Safe extraction for credentials without JsonVariant pointer slicing
  const char* ssid       = "";
  const char* pass       = "";
  const char* ap         = "";
  const char* ap_pass    = DEFAULT_AP_PASS;
  const char* admin_pass = DEFAULT_ADMIN_PASS;

  if (Config.containsKey("ssid") && Config["ssid"].is<const char*>()) {
    ssid = Config["ssid"].as<const char*>();
  }
  if (Config.containsKey("pass") && Config["pass"].is<const char*>()) {
    pass = Config["pass"].as<const char*>();
  }
  if (Config.containsKey("ap") && Config["ap"].is<const char*>()) {
    ap = Config["ap"].as<const char*>();
  }
  if (Config.containsKey("ap_pass") && Config["ap_pass"].is<const char*>()) {
    const char* temp_ap = Config["ap_pass"].as<const char*>();
    if (temp_ap && strlen(temp_ap) >= 8) ap_pass = temp_ap;
  }
  if (Config.containsKey("admin_pass") && Config["admin_pass"].is<const char*>()) {
    const char* temp_admin = Config["admin_pass"].as<const char*>();
    if (temp_admin && strlen(temp_admin) >= 8) admin_pass = temp_admin;
  }

  // Centralized defaults applied in setup()
  const char* ota_setting        = Config["ota"]          | DEFAULT_OTA;
  const char* auto_restart_saved = Config["auto_restart"] | DEFAULT_AUTO_RESTART; 
  const char* subnetIpStr        = Config["subnet_ip"]    | DEFAULT_SUBNET_IP;

  strncpy(activeApPassword, ap_pass, sizeof(activeApPassword) - 1);
  activeApPassword[sizeof(activeApPassword) - 1] = '\0';

  strncpy(activeAdminPassword, admin_pass, sizeof(activeAdminPassword) - 1);
  activeAdminPassword[sizeof(activeAdminPassword) - 1] = '\0';

  ota_enabled = (strcmp(ota_setting, "1") == 0);
  auto_restart_enabled = (strcmp(auto_restart_saved, "0") != 0);
  int rh_init = atoi(Config["restart_hour"] | DEFAULT_RESTART_HOUR);
  if (rh_init < 0 || rh_init > 23) rh_init = 0;
  scheduled_restart_hour = (uint8_t)rh_init;
  const char* restrict_saved = Config["restrict_access"] | DEFAULT_RESTRICT_ACCESS;
  restrict_access = (strcmp(restrict_saved, "1") == 0);

  const char* ap_name = (ap[0] != '\0') ? ap : globalDeviceName;

  IPAddress apIP;
  if (!apIP.fromString(subnetIpStr)) {
    apIP.fromString(DEFAULT_SUBNET_IP);
  }
  if (apIP[3] == 0 || apIP[3] == 255) {
    apIP.fromString(DEFAULT_SUBNET_IP);
  }
  activeApIP = apIP;

  // Wi-Fi credentials and AP settings are managed by LittleFS in this sketch.
  // Keep SDK persistence off so starting SoftAP does not restore stale AP/DHCP settings.
  WiFi.persistent(false);

  // Non-blocking boot architecture: Start SoftAP immediately so local clients 
  // (like motor controllers) connect instantly without waiting for the modem.
  if (ssid[0] == '\0' || strcmp(ssid, "null") == 0) { 
    WiFi.mode(WIFI_AP);
    WiFi.setOutputPower(17.5);
    WiFi.softAPConfig(apIP, apIP, IPAddress(255, 255, 255, 0));
    // Set the custom DHCP range before the SSID is advertised to clients.
    if (!configure_dhcp_pool(apIP)) LOGS("[DHCP] Failed to set AP lease range.");
    WiFi.softAP(globalDeviceName, activeApPassword, 1, 0, 8);
    delay_time = 1000; 
  } else {
    WiFi.mode(WIFI_AP_STA);
    WiFi.setOutputPower(19.5); 
    WiFi.setSleepMode(WIFI_NONE_SLEEP);
    WiFi.hostname(globalDeviceName);

    // Launch SoftAP instantly
    WiFi.softAPConfig(apIP, apIP, IPAddress(255, 255, 255, 0));
    // Set the custom DHCP range before the SSID is advertised to clients.
    if (!configure_dhcp_pool(apIP)) LOGS("[DHCP] Failed to set AP lease range.");
    WiFi.softAP(ap_name, activeApPassword, 1, 0, 8); 
    WiFi.softAPDhcpServer().setDns(IPAddress(8, 8, 8, 8)); 

    // Kick off non-blocking STA connection in background
    WiFi.begin(ssid, pass);
    delay_time = 5000; 
  }

  if (MDNS.begin(globalDeviceName)) {
    MDNS.addService("http", "tcp", 80);
  }

  create_server_routes();
  
  if (ota_enabled) {
    setupHttpOTA();
  }
  
  server.begin();
  RepeaterIsWorking = true;
}

#else

void setup() {
  LOG_BEGIN(115200);
  RepeaterIsWorking = false;
  set_leds(HIGH); 
}

#endif

// ==========================================
// MAIN LOOP
// ==========================================
void loop() {
  server.handleClient();
  MDNS.update();

      // Throttled Wi-Fi link monitoring
  // Background Supervisors & Maintenance Routines
  handle_wifi_connection_supervisor();
  handle_ntp_sync();
  // Run routine NAPT table maintenance to prevent 26+ hour socket choking
  perform_napt_maintenance();
 // Check station status and update dynamic port forwarding every 15s
  if (millis() - last_mac_check > 15000) {
    last_mac_check = millis();
    uint32_t fh = ESP.getFreeHeap();
    if (fh < min_free_heap) min_free_heap = fh;
    update_dynamic_mac_port_forwarding();
  }

  // Scheduled daily reboot routine (requires >= 90s uptime to avoid same-minute boot loops)
  if (auto_restart_enabled && staConnected && millis() > 90000UL) {
    time_t now = time(nullptr);
    struct tm* timeinfo = localtime(&now);
    if (timeinfo && timeinfo->tm_year > 70 &&
        timeinfo->tm_hour == scheduled_restart_hour &&
        timeinfo->tm_min == 0) {
      delay(100);
      ESP.restart();
    }
  }

  if (RepeaterIsWorking) {
    unsigned long currentMillis = millis();
    if (currentMillis - previousMillis >= delay_time) {
      previousMillis = currentMillis;
      ledState = !ledState;
      set_leds(ledState);
    }
  }
} 
