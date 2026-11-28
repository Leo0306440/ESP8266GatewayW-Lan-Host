/*
  ============================================================
  ESP8266 UNIVERSAL GATEWAY FULL V3.1
  ============================================================
  Board: NodeMCU 1.0 (ESP-12E)
  ESP8266 Core: 3.1.2
  Serial: 115200 baud

  FUNCTIONS:
  - 10 WiFi profiles
  - Automatic WiFi connection
  - Open WiFi fallback
  - Access Point + Station
  - NAT / NAPT
  - Web interface
  - Non-blocking manual WiFi connection monitoring
  - WiFi scan
  - System monitor
  - LittleFS blocklist storage
  - Webhook framework
  - mDNS
  - Serial monitoring for BOTH WiFi interfaces
  - Serial commands: STATUS, SCAN, RECON, HELP

  IMPORTANT:
  - Blocklist currently stores MACs, does not enforce blocking
  - Captive portal login cannot be universally automated
  - Webhook TLS currently uses setInsecure()
  ============================================================
*/

#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <ESP8266mDNS.h>
#include <ESP8266HTTPClient.h>
#include <WiFiClientSecure.h>
#include <LittleFS.h>
#include <FS.h>
#include <lwip/napt.h>
#include <lwip/dns.h>
#include <user_interface.h>

// ============================================================
// 1. WIFI PROFILE STRUCTURE
// ============================================================

struct WiFiProfile {
  const char* ssid;
  const char* password;
};

// ============================================================
// 2. USER CONFIGURATION - EDIT THIS SECTION BEFORE FLASHING
// ============================================================
// WiFi profiles are attempted in order. Use placeholders only in public Git.
// For open networks leave the password blank. (The FULL version's profile
// array supports saved credentials; open networks are auto-scanned fallback.)
#define WIFI_SSID_1 "YOUR_HOME_WIFI"
#define WIFI_PASSWORD_1 "YOUR_WIFI_PASSWORD"
#define WIFI_SSID_2 "YOUR_WIFI_2"
#define WIFI_PASSWORD_2 "YOUR_WIFI_PASSWORD_2"
#define WIFI_SSID_3 "YOUR_WIFI_3"
#define WIFI_PASSWORD_3 "YOUR_WIFI_PASSWORD_3"
#define WIFI_SSID_4 "YOUR_WIFI_4"
#define WIFI_PASSWORD_4 "YOUR_WIFI_PASSWORD_4"
#define WIFI_SSID_5 "YOUR_WIFI_5"
#define WIFI_PASSWORD_5 "YOUR_WIFI_PASSWORD_5"
#define WIFI_SSID_6 "YOUR_WIFI_6"
#define WIFI_PASSWORD_6 "YOUR_WIFI_PASSWORD_6"
#define WIFI_SSID_7 "YOUR_WIFI_7"
#define WIFI_PASSWORD_7 "YOUR_WIFI_PASSWORD_7"
#define WIFI_SSID_8 "YOUR_WIFI_8"
#define WIFI_PASSWORD_8 "YOUR_WIFI_PASSWORD_8"
#define WIFI_SSID_9 "YOUR_WIFI_9"
#define WIFI_PASSWORD_9 "YOUR_WIFI_PASSWORD_9"
#define WIFI_SSID_10 "YOUR_WIFI_10"
#define WIFI_PASSWORD_10 "YOUR_WIFI_PASSWORD_10"

#define GATEWAY_AP_SSID "ESP8266-Gateway"
#define GATEWAY_AP_PASSWORD "CHANGE_THIS_AP_PASSWORD"
#define PORTAL_USERNAME "admin"
#define PORTAL_PASSWORD "CHANGE_THIS_ADMIN_PASSWORD"
#define MDNS_HOST_NAME "esp-gateway"
#define CONTACT_EMAIL "YOUR_EMAIL@example.com"
#define CONTACT_PHONE "YOUR_PHONE_NUMBER"
#define WEBHOOK_URL ""

#define AUTO_JOIN_OPEN_WIFI true
#define ENABLE_NAPT_ROUTING true
#define STATUS_LED_PIN LED_BUILTIN
#define LED_ACTIVE_LOW true
#define WIFI_CONNECT_TIMEOUT_MS 15000UL
#define INTERNET_CHECK_INTERVAL_MS 30000UL
#define WIFI_RECONNECT_INTERVAL_MS 15000UL
#define SERIAL_STATUS_INTERVAL_MS 15000UL
#define WEB_SERVER_PORT 80
#define SERIAL_BAUD_RATE 115200
#define NAPT_TABLE_SIZE 1000
#define NAPT_PORTMAP_SIZE 10
#define AP_IP_ADDRESS 192,168,4,1
#define AP_GATEWAY_ADDRESS 192,168,4,1
#define AP_SUBNET_MASK 255,255,255,0

const char* AP_SSID = GATEWAY_AP_SSID;
const char* AP_PASSWORD = GATEWAY_AP_PASSWORD;
const char* WEB_USERNAME = PORTAL_USERNAME;
const char* WEB_PASSWORD = PORTAL_PASSWORD;
const char* MDNS_HOSTNAME = MDNS_HOST_NAME;
const char* EMAIL_ADDRESS = CONTACT_EMAIL;
const char* PHONE_NUMBER = CONTACT_PHONE;
const char* NOTIFICATION_WEBHOOK_URL = WEBHOOK_URL;
const bool ENABLE_OPEN_WIFI_FALLBACK = AUTO_JOIN_OPEN_WIFI;
const bool ENABLE_NAPT = ENABLE_NAPT_ROUTING;
const bool LED_ACTIVE_LOW_VALUE = LED_ACTIVE_LOW;
const unsigned long WIFI_CONNECT_TIMEOUT = WIFI_CONNECT_TIMEOUT_MS;
const unsigned long INTERNET_CHECK_INTERVAL = INTERNET_CHECK_INTERVAL_MS;
const unsigned long RECONNECT_INTERVAL = WIFI_RECONNECT_INTERVAL_MS;
const unsigned long SERIAL_STATUS_INTERVAL = SERIAL_STATUS_INTERVAL_MS;
IPAddress AP_IP(AP_IP_ADDRESS);
IPAddress AP_GATEWAY(AP_GATEWAY_ADDRESS);
IPAddress AP_SUBNET(AP_SUBNET_MASK);

// ============================================================
// 3. WIFI PROFILES
// Replace placeholder SSIDs/passwords before use. Never commit real credentials.
// ============================================================

WiFiProfile profiles[] = {
  {WIFI_SSID_1, WIFI_PASSWORD_1},
  {WIFI_SSID_2, WIFI_PASSWORD_2},
  {WIFI_SSID_3, WIFI_PASSWORD_3},
  {WIFI_SSID_4, WIFI_PASSWORD_4},
  {WIFI_SSID_5, WIFI_PASSWORD_5},
  {WIFI_SSID_6, WIFI_PASSWORD_6},
  {WIFI_SSID_7, WIFI_PASSWORD_7},
  {WIFI_SSID_8, WIFI_PASSWORD_8},
  {WIFI_SSID_9, WIFI_PASSWORD_9},
  {WIFI_SSID_10, WIFI_PASSWORD_10}
};

const int PROFILE_COUNT = sizeof(profiles) / sizeof(profiles[0]);

// ============================================================
// 4. GLOBALS
// ============================================================

ESP8266WebServer server(WEB_SERVER_PORT);

bool filesystemOK = false;
bool naptEnabled = false;
bool internetAvailable = false;

String connectedSSID = "";
String lastConnectionMethod = "";
String lastWiFiStatus = "Not connected";

unsigned long lastInternetCheck = 0;
unsigned long lastReconnectCheck = 0;
unsigned long lastSerialStatus = 0;
unsigned long bootTime = 0;

// Manual connection state
bool manualConnectActive = false;
bool manualConnectFinished = false;
bool manualConnectSuccess = false;

String manualConnectSSID = "";
unsigned long manualConnectStart = 0;

// Blocklist
#define BLOCKLIST_FILE "/blocked.txt"

String blockedMACs[30];
int blockedMACCount = 0;

// ============================================================
// 5. HELPERS
// ============================================================

String htmlEscape(String s) {
  s.replace("&", "&amp;");
  s.replace("<", "&lt;");
  s.replace(">", "&gt;");
  s.replace("\"", "&quot;");
  s.replace("'", "&#39;");
  return s;
}

String jsonEscape(String s) {
  s.replace("\\", "\\\\");
  s.replace("\"", "\\\"");
  s.replace("\r", "\\r");
  s.replace("\n", "\\n");
  return s;
}

String uptimeString() {
  unsigned long s = millis() / 1000;
  unsigned long days = s / 86400;
  s %= 86400;
  unsigned long hours = s / 3600;
  s %= 3600;
  unsigned long minutes = s / 60;
  s %= 60;

  char buf[40];
  snprintf(buf, sizeof(buf), "%lu days %02lu:%02lu:%02lu",
           days, hours, minutes, s);
  return String(buf);
}

String wifiStatusString() {
  switch (WiFi.status()) {
    case WL_CONNECTED: return "Connected";
    case WL_IDLE_STATUS: return "Idle";
    case WL_NO_SSID_AVAIL: return "SSID unavailable";
    case WL_CONNECT_FAILED: return "Connection failed";
    case WL_CONNECTION_LOST: return "Connection lost";
    case WL_DISCONNECTED: return "Disconnected";
    default: return "Unknown";
  }
}

void setLED(bool on) {
  digitalWrite(STATUS_LED_PIN,
    LED_ACTIVE_LOW ? (on ? LOW : HIGH) : (on ? HIGH : LOW));
}

bool isPlaceholderProfile(int i) {
  if (i < 0 || i >= PROFILE_COUNT) return true;
  String s = profiles[i].ssid;
  String p = profiles[i].password;
  return s.startsWith("WLAN_") && p.startsWith("PASSWORT_");
}

bool validProfile(int i) {
  if (i < 0 || i >= PROFILE_COUNT) return false;
  if (!profiles[i].ssid || strlen(profiles[i].ssid) == 0) return false;
  return !isPlaceholderProfile(i);
}

bool isMACValid(String mac) {
  mac.toUpperCase();
  if (mac.length() != 17) return false;

  for (int i = 0; i < 17; i++) {
    if (i % 3 == 2) {
      if (mac[i] != ':') return false;
    } else {
      char c = mac[i];
      if (!((c >= '0' && c <= '9') ||
            (c >= 'A' && c <= 'F'))) return false;
    }
  }
  return true;
}

// ============================================================
// 6. FILESYSTEM
// ============================================================

void initFilesystem() {
  filesystemOK = LittleFS.begin();
  Serial.println(filesystemOK ? "[FS] LittleFS mounted" :
                               "[FS] LittleFS mount failed");
}

// ============================================================
// 7. BLOCKLIST STORAGE
// ============================================================

void loadBlocklist() {
  blockedMACCount = 0;
  if (!filesystemOK || !LittleFS.exists(BLOCKLIST_FILE)) return;

  File f = LittleFS.open(BLOCKLIST_FILE, "r");
  if (!f) return;

  while (f.available() && blockedMACCount < 30) {
    String mac = f.readStringUntil('\n');
    mac.trim();
    mac.toUpperCase();

    if (isMACValid(mac)) {
      blockedMACs[blockedMACCount++] = mac;
    }
  }
  f.close();
}

void saveBlocklist() {
  if (!filesystemOK) return;

  File f = LittleFS.open(BLOCKLIST_FILE, "w");
  if (!f) return;

  for (int i = 0; i < blockedMACCount; i++) {
    f.println(blockedMACs[i]);
  }
  f.close();
}

bool isMACBlocked(String mac) {
  mac.toUpperCase();
  for (int i = 0; i < blockedMACCount; i++) {
    if (blockedMACs[i] == mac) return true;
  }
  return false;
}

bool addBlockedMAC(String mac) {
  mac.trim();
  mac.toUpperCase();

  if (!isMACValid(mac) || isMACBlocked(mac) ||
      blockedMACCount >= 30) return false;

  blockedMACs[blockedMACCount++] = mac;
  saveBlocklist();
  return true;
}

bool removeBlockedMAC(String mac) {
  mac.trim();
  mac.toUpperCase();

  for (int i = 0; i < blockedMACCount; i++) {
    if (blockedMACs[i] == mac) {
      for (int j = i; j < blockedMACCount - 1; j++)
        blockedMACs[j] = blockedMACs[j + 1];

      blockedMACCount--;
      saveBlocklist();
      return true;
    }
  }
  return false;
}

// ============================================================
// 8. INTERNET CHECK
// ============================================================

bool checkInternet() {
  if (WiFi.status() != WL_CONNECTED) {
    internetAvailable = false;
    return false;
  }

  WiFiClient c;
  bool ok = c.connect(IPAddress(1, 1, 1, 1), 80);
  c.stop();

  internetAvailable = ok;
  return ok;
}

// ============================================================
// 9. NOTIFICATIONS
// ============================================================

void sendNotification(String message) {
  Serial.println("[NOTIFICATION] " + message);

  if (strlen(NOTIFICATION_WEBHOOK_URL) == 0) {
    Serial.println("[NOTIFICATION] Webhook not configured");
    return;
  }

  if (WiFi.status() != WL_CONNECTED) return;

  WiFiClientSecure client;
  client.setInsecure();

  HTTPClient https;
  if (!https.begin(client, NOTIFICATION_WEBHOOK_URL)) return;

  https.addHeader("Content-Type", "application/json");

  String payload = "{\"message\":\"" + jsonEscape(message) +
                   "\",\"email\":\"" + jsonEscape(EMAIL_ADDRESS) +
                   "\",\"phone\":\"" + jsonEscape(PHONE_NUMBER) + "\"}";

  int code = https.POST(payload);
  Serial.printf("[NOTIFICATION] HTTP %d\n", code);
  https.end();
}

// ============================================================
// 10. WIFI PROFILE CONNECTION
// ============================================================

bool connectToProfile(int index) {
  if (!validProfile(index)) return false;

  Serial.printf("[WIFI] Trying profile %d: %s\n",
                index + 1, profiles[index].ssid);

  WiFi.begin(profiles[index].ssid, profiles[index].password);

  unsigned long start = millis();

  while (millis() - start < WIFI_CONNECT_TIMEOUT) {
    if (WiFi.status() == WL_CONNECTED) {
      connectedSSID = profiles[index].ssid;
      lastConnectionMethod = "Saved profile";
      lastWiFiStatus = "Connected";
      return true;
    }
    delay(250);
    yield();
  }

  WiFi.disconnect(false);
  return false;
}

bool connectToSavedNetworks() {
  for (int i = 0; i < PROFILE_COUNT; i++) {
    if (validProfile(i) && connectToProfile(i)) return true;
  }
  return false;
}

// ============================================================
// 11. OPEN WIFI FALLBACK
// ============================================================

bool connectToOpenWiFi() {
  if (!ENABLE_OPEN_WIFI_FALLBACK) return false;

  Serial.println("[WIFI] Scanning for open WiFi");

  WiFi.disconnect(false);
  int count = WiFi.scanNetworks();

  int best = -1;
  int bestRSSI = -1000;

  for (int i = 0; i < count; i++) {
    if (WiFi.SSID(i).length() == 0) continue;

    if (WiFi.encryptionType(i) == ENC_TYPE_NONE &&
        WiFi.RSSI(i) > bestRSSI) {
      best = i;
      bestRSSI = WiFi.RSSI(i);
    }
  }

  if (best < 0) {
    WiFi.scanDelete();
    return false;
  }

  String ssid = WiFi.SSID(best);
  Serial.printf("[WIFI] Trying open network: %s\n", ssid.c_str());

  WiFi.begin(ssid.c_str());

  unsigned long start = millis();

  while (millis() - start < WIFI_CONNECT_TIMEOUT) {
    if (WiFi.status() == WL_CONNECTED) {
      connectedSSID = ssid;
      lastConnectionMethod = "Open WiFi";
      lastWiFiStatus = "Connected";
      WiFi.scanDelete();
      return true;
    }

    delay(250);
    yield();
  }

  WiFi.disconnect(false);
  WiFi.scanDelete();
  return false;
}

// ============================================================
// 12. UPSTREAM CONNECTION
// ============================================================

void connectUpstreamWiFi() {
  Serial.println("[WIFI] Starting upstream connection");

  WiFi.mode(WIFI_AP_STA);
  WiFi.setAutoReconnect(true);

  if (connectToSavedNetworks()) {
    lastWiFiStatus = "Connected to saved profile";
    return;
  }

  if (connectToOpenWiFi()) {
    lastWiFiStatus = "Connected to open WiFi";
    sendNotification("Gateway connected to open WiFi");
    return;
  }

  lastWiFiStatus = "No upstream WiFi";
  connectedSSID = "";
  lastConnectionMethod = "";
  Serial.println("[WIFI] No upstream connection");
}

// ============================================================
// 13. ACCESS POINT
// ============================================================

void startAccessPoint() {
  WiFi.mode(WIFI_AP_STA);

  WiFi.softAPConfig(AP_IP, AP_GATEWAY, AP_SUBNET);

  bool ok = WiFi.softAP(AP_SSID, AP_PASSWORD);

  Serial.println(ok ? "[AP] Started" : "[AP] Start failed");
}

// ============================================================
// 14. NAT
// ============================================================

void setupNAPT() {
  if (!ENABLE_NAPT) {
    Serial.println("[NAT] Disabled");
    return;
  }

  ip_napt_init(NAPT_TABLE_SIZE, NAPT_PORTMAP_SIZE);
  ip_napt_enable_no(SOFTAP_IF, 1);

  naptEnabled = true;
  Serial.println("[NAT] NAPT enabled");
}

// ============================================================
// 15. SYSTEM MONITOR HTML
// ============================================================

String systemMonitorHTML() {
  String h = "<h2>System Monitor</h2><table>";

  h += "<tr><td>Free Heap RAM</td><td>" +
       String(ESP.getFreeHeap()) + " bytes</td></tr>";

#if defined(UMM_INFO)
  h += "<tr><td>Largest Free RAM Block</td><td>" +
       String(ESP.getMaxFreeBlockSize()) + " bytes</td></tr>";

  h += "<tr><td>Heap Fragmentation</td><td>" +
       String(ESP.getHeapFragmentation()) + "%</td></tr>";
#else
  h += "<tr><td>Largest Free RAM Block</td><td>UMM_INFO unavailable</td></tr>";
  h += "<tr><td>Heap Fragmentation</td><td>UMM_INFO unavailable</td></tr>";
#endif

  h += "<tr><td>Free Stack</td><td>" +
       String(ESP.getFreeContStack()) + " words</td></tr>";

  h += "<tr><td>CPU Clock</td><td>" +
       String(ESP.getCpuFreqMHz()) + " MHz</td></tr>";

  h += "<tr><td>Chip ID</td><td>" +
       String(ESP.getChipId(), HEX) + "</td></tr>";

  h += "<tr><td>Flash ID</td><td>" +
       String(ESP.getFlashChipId(), HEX) + "</td></tr>";

  h += "<tr><td>Configured Flash</td><td>" +
       String(ESP.getFlashChipSize()) + " bytes</td></tr>";

  h += "<tr><td>Physical Flash</td><td>" +
       String(ESP.getFlashChipRealSize()) + " bytes</td></tr>";

  h += "<tr><td>Sketch Size</td><td>" +
       String(ESP.getSketchSize()) + " bytes</td></tr>";

  h += "<tr><td>Free Sketch Space</td><td>" +
       String(ESP.getFreeSketchSpace()) + " bytes</td></tr>";

  h += "<tr><td>Reset Reason</td><td>" +
       htmlEscape(ESP.getResetReason()) + "</td></tr>";

  h += "<tr><td>Reset Info</td><td>" +
       htmlEscape(ESP.getResetInfo()) + "</td></tr>";

  h += "<tr><td>Uptime</td><td>" + uptimeString() + "</td></tr>";

  if (filesystemOK) {
    FSInfo info;
    if (LittleFS.info(info)) {
      h += "<tr><td>LittleFS Total</td><td>" +
           String(info.totalBytes) + "</td></tr>";

      h += "<tr><td>LittleFS Used</td><td>" +
           String(info.usedBytes) + "</td></tr>";

      h += "<tr><td>LittleFS Free</td><td>" +
           String(info.totalBytes - info.usedBytes) + "</td></tr>";

      h += "<tr><td>LittleFS Block Size</td><td>" +
           String(info.blockSize) + "</td></tr>";
    }
  } else {
    h += "<tr><td>LittleFS</td><td>Not mounted</td></tr>";
  }

  h += "</table>";
  return h;
}

// ============================================================
// 16. WEB PAGE TEMPLATE
// ============================================================

String pageHeader(String title) {
  String h = "<!DOCTYPE html><html><head><meta charset='UTF-8'>";
  h += "<meta name='viewport' content='width=device-width,initial-scale=1'>";
  h += "<title>" + htmlEscape(title) + "</title>";

  h += "<style>";
  h += "body{font-family:Arial;background:#101820;color:#eee;margin:0;padding:15px}";
  h += "h1,h2{color:#00c2ff}";
  h += ".card{background:#1b2835;padding:15px;margin:12px 0;border-radius:10px}";
  h += "a,button{background:#0077aa;color:white;padding:10px;border:0;border-radius:5px;text-decoration:none;display:inline-block;margin:4px;cursor:pointer}";
  h += "input{padding:10px;margin:5px;width:90%;max-width:400px}";
  h += "table{width:100%;border-collapse:collapse}";
  h += "td,th{padding:8px;border-bottom:1px solid #444;text-align:left;word-break:break-word}";
  h += ".good{color:#00e676}.bad{color:#ff5252}.warn{color:#ffca28}";
  h += "</style></head><body>";

  h += "<h1>ESP8266 Universal Gateway</h1>";
  h += "<div class='card'>";
  h += "<a href='/'>Dashboard</a><a href='/system'>System</a>";
  h += "<a href='/wifi'>WiFi</a><a href='/scan'>Scan</a>";
  h += "<a href='/devices'>Devices</a><a href='/blocklist'>Blocklist</a>";
  h += "</div>";

  return h;
}

String pageFooter() {
  return "<hr><small>ESP8266 Gateway FULL V3.1 | Core 3.1.2</small></body></html>";
}

// ============================================================
// 17. DASHBOARD
// ============================================================

String dashboardHTML() {
  String h = pageHeader("Dashboard");

  h += "<div class='card'><h2>Upstream WiFi (STA)</h2><table>";

  h += "<tr><td>Status</td><td>" + htmlEscape(wifiStatusString()) + "</td></tr>";
  h += "<tr><td>SSID</td><td>" + htmlEscape(connectedSSID) + "</td></tr>";
  h += "<tr><td>Connection type</td><td>" + htmlEscape(lastConnectionMethod) + "</td></tr>";
  h += "<tr><td>IP</td><td>" + WiFi.localIP().toString() + "</td></tr>";
  h += "<tr><td>Gateway</td><td>" + WiFi.gatewayIP().toString() + "</td></tr>";
  h += "<tr><td>Subnet</td><td>" + WiFi.subnetMask().toString() + "</td></tr>";
  h += "<tr><td>DNS</td><td>" + WiFi.dnsIP().toString() + "</td></tr>";

  h += "<tr><td>RSSI</td><td>";
  h += WiFi.status() == WL_CONNECTED ? String(WiFi.RSSI()) + " dBm" : "N/A";
  h += "</td></tr></table></div>";

  h += "<div class='card'><h2>Own Access Point (AP)</h2><table>";

  h += "<tr><td>Status</td><td>Running</td></tr>";
  h += "<tr><td>SSID</td><td>" + htmlEscape(AP_SSID) + "</td></tr>";
  h += "<tr><td>IP</td><td>" + WiFi.softAPIP().toString() + "</td></tr>";
  h += "<tr><td>Gateway</td><td>" + AP_GATEWAY.toString() + "</td></tr>";
  h += "<tr><td>Subnet</td><td>" + AP_SUBNET.toString() + "</td></tr>";
  h += "<tr><td>Clients</td><td>" + String(WiFi.softAPgetStationNum()) + "</td></tr>";

  h += "</table></div>";

  h += "<div class='card'><h2>Internet / NAT</h2>";
  h += "<p>Internet: ";
  h += internetAvailable ? "<span class='good'>Available</span>" :
                          "<span class='bad'>Unavailable</span>";
  h += "</p><p>NAT: ";
  h += naptEnabled ? "<span class='good'>Enabled</span>" :
                     "<span class='warn'>Disabled</span>";
  h += "</p><p>Uptime: " + uptimeString() + "</p></div>";

  h += "<div class='card'><h2>Actions</h2>";
  h += "<a href='/reconnect'>Reconnect</a>";
  h += "<a href='/checkinternet'>Check Internet</a>";
  h += "<a href='/scan'>Scan WiFi</a></div>";

  return h + pageFooter();
}

// ============================================================
// 18. SCAN PAGE
// ============================================================

String scanHTML() {
  String h = pageHeader("WiFi Scan");
  h += "<div class='card'><h2>Available Networks</h2><a href='/scan'>Refresh</a>";

  int count = WiFi.scanNetworks();

  if (count <= 0) {
    h += "<p>No networks found.</p>";
  } else {
    h += "<table><tr><th>SSID</th><th>RSSI</th><th>Security</th><th>Channel</th></tr>";

    for (int i = 0; i < count; i++) {
      h += "<tr><td>" + htmlEscape(WiFi.SSID(i)) + "</td>";
      h += "<td>" + String(WiFi.RSSI(i)) + " dBm</td>";
      h += "<td>" + String(WiFi.encryptionType(i) == ENC_TYPE_NONE ? "Open" : "Secured") + "</td>";
      h += "<td>" + String(WiFi.channel(i)) + "</td></tr>";
    }
    h += "</table>";
  }

  WiFi.scanDelete();
  return h + "</div>" + pageFooter();
}

// ============================================================
// 19. WIFI PAGE
// ============================================================

String wifiHTML() {
  String h = pageHeader("WiFi Settings");

  h += "<div class='card'><h2>Manual Connection</h2>";
  h += "<form action='/connect' method='POST'>";
  h += "<label>SSID</label><br><input name='ssid' required><br>";
  h += "<label>Password (leave empty for open network)</label><br>";
  h += "<input name='password' type='password'><br>";
  h += "<button type='submit'>Connect</button></form></div>";

  h += "<div class='card'><h2>Connection</h2>";
  h += "<p>Status: " + htmlEscape(wifiStatusString()) + "</p>";
  h += "<p>SSID: " + htmlEscape(connectedSSID) + "</p>";
  h += "<p>IP: " + WiFi.localIP().toString() + "</p>";
  h += "<p>RSSI: ";
  h += WiFi.status() == WL_CONNECTED ? String(WiFi.RSSI()) + " dBm" : "N/A";
  h += "</p></div>";

  return h + pageFooter();
}

// ============================================================
// 20. DEVICES PAGE
// ============================================================

String devicesHTML() {
  String h = pageHeader("Devices");

  h += "<div class='card'><h2>Access Point Devices</h2>";
  h += "<p>Connected devices: " + String(WiFi.softAPgetStationNum()) + "</p>";
  h += "<p>Client MAC/IP enumeration is not implemented in this version.</p>";
  h += "<p>The blocklist currently saves MAC addresses but does not enforce blocking.</p>";
  h += "</div>";

  return h + pageFooter();
}

// ============================================================
// 21. BLOCKLIST PAGE
// ============================================================

String blocklistHTML() {
  String h = pageHeader("Blocklist");

  h += "<div class='card'><h2>Stored MAC Addresses</h2>";
  h += "<p>Stored list only; blocking is not enforced yet.</p>";
  h += "<table><tr><th>MAC</th><th>Action</th></tr>";

  for (int i = 0; i < blockedMACCount; i++) {
    h += "<tr><td>" + htmlEscape(blockedMACs[i]) + "</td><td>";
    h += "<form action='/unblock' method='POST'>";
    h += "<input type='hidden' name='mac' value='" + htmlEscape(blockedMACs[i]) + "'>";
    h += "<button>Remove</button></form></td></tr>";
  }

  h += "</table><h3>Add MAC</h3>";
  h += "<form action='/block' method='POST'>";
  h += "<input name='mac' placeholder='AA:BB:CC:DD:EE:FF' required>";
  h += "<button>Add</button></form></div>";

  return h + pageFooter();
}

// ============================================================
// 22. SYSTEM PAGE
// ============================================================

String systemHTML() {
  String h = pageHeader("System");

  h += "<div class='card'>" + systemMonitorHTML() + "</div>";

  h += "<div class='card'><h2>Upstream STA</h2><table>";
  h += "<tr><td>Status</td><td>" + htmlEscape(wifiStatusString()) + "</td></tr>";
  h += "<tr><td>SSID</td><td>" + htmlEscape(connectedSSID) + "</td></tr>";
  h += "<tr><td>IP</td><td>" + WiFi.localIP().toString() + "</td></tr>";
  h += "<tr><td>Gateway</td><td>" + WiFi.gatewayIP().toString() + "</td></tr>";
  h += "<tr><td>Subnet</td><td>" + WiFi.subnetMask().toString() + "</td></tr>";
  h += "<tr><td>DNS</td><td>" + WiFi.dnsIP().toString() + "</td></tr>";
  h += "</table></div>";

  h += "<div class='card'><h2>Own Access Point</h2><table>";
  h += "<tr><td>Status</td><td>Running</td></tr>";
  h += "<tr><td>SSID</td><td>" + htmlEscape(AP_SSID) + "</td></tr>";
  h += "<tr><td>IP</td><td>" + WiFi.softAPIP().toString() + "</td></tr>";
  h += "<tr><td>Gateway</td><td>" + AP_GATEWAY.toString() + "</td></tr>";
  h += "<tr><td>Subnet</td><td>" + AP_SUBNET.toString() + "</td></tr>";
  h += "<tr><td>Clients</td><td>" + String(WiFi.softAPgetStationNum()) + "</td></tr>";
  h += "</table></div>";

  h += "<div class='card'><h2>Network</h2><table>";
  h += "<tr><td>Internet</td><td>" + String(internetAvailable ? "Available" : "Unavailable") + "</td></tr>";
  h += "<tr><td>NAT</td><td>" + String(naptEnabled ? "Enabled" : "Disabled") + "</td></tr>";
  h += "</table></div>";

  return h + pageFooter();
}

// ============================================================
// 23. AUTHENTICATION
// ============================================================

bool requireAuth() {
  if (server.authenticate(WEB_USERNAME, WEB_PASSWORD)) return true;
  server.requestAuthentication();
  return false;
}

// ============================================================
// 24. WEB ROUTES
// ============================================================

void setupRoutes() {

  server.on("/", HTTP_GET, []() {
    if (!requireAuth()) return;
    server.send(200, "text/html", dashboardHTML());
  });

  server.on("/system", HTTP_GET, []() {
    if (!requireAuth()) return;
    server.send(200, "text/html", systemHTML());
  });

  server.on("/wifi", HTTP_GET, []() {
    if (!requireAuth()) return;
    server.send(200, "text/html", wifiHTML());
  });

  server.on("/scan", HTTP_GET, []() {
    if (!requireAuth()) return;
    server.send(200, "text/html", scanHTML());
  });

  server.on("/devices", HTTP_GET, []() {
    if (!requireAuth()) return;
    server.send(200, "text/html", devicesHTML());
  });

  server.on("/blocklist", HTTP_GET, []() {
    if (!requireAuth()) return;
    server.send(200, "text/html", blocklistHTML());
  });

  // MANUAL CONNECTION - non-blocking
  server.on("/connect", HTTP_POST, []() {
    if (!requireAuth()) return;

    String ssid = server.arg("ssid");
    String password = server.arg("password");
    ssid.trim();

    if (!ssid.length()) {
      server.send(400, "text/plain", "SSID missing");
      return;
    }

    manualConnectActive = true;
    manualConnectFinished = false;
    manualConnectSuccess = false;
    manualConnectSSID = ssid;
    manualConnectStart = millis();

    lastWiFiStatus = "Manual connection in progress";

    // Keep AP+STA mode and AP accessible
    WiFi.mode(WIFI_AP_STA);

    // Disconnect upstream station only; AP remains active
    WiFi.disconnect(false);

    delay(100);

    WiFi.begin(ssid.c_str(), password.c_str());

    String h = pageHeader("Connecting");
    h += "<div class='card'><h2>Connecting</h2>";
    h += "<p>SSID: " + htmlEscape(ssid) + "</p>";
    h += "<p id='status'>CONNECTING</p>";
    h += "<script>";
    h += "function poll(){fetch('/connectstatus').then(r=>r.text()).then(t=>{";
    h += "document.getElementById('status').innerText=t;";
    h += "if(t.startsWith('SUCCESS')||t.startsWith('FAILED')){";
    h += "setTimeout(()=>location.href='/',2500);";
    h += "}else{setTimeout(poll,1000);}}).catch(()=>setTimeout(poll,2000));}";
    h += "poll();</script>";
    h += "<a href='/'>Dashboard</a></div>";

    server.send(200, "text/html", h + pageFooter());
  });

  server.on("/connectstatus", HTTP_GET, []() {
    if (!requireAuth()) return;

    if (manualConnectActive) {
      server.send(200, "text/plain", "CONNECTING");
    } else if (manualConnectFinished && manualConnectSuccess) {
      server.send(200, "text/plain",
        "SUCCESS - Connected to " + manualConnectSSID +
        " - IP: " + WiFi.localIP().toString());
    } else if (manualConnectFinished) {
      server.send(200, "text/plain", "FAILED - Connection timeout");
    } else {
      server.send(200, "text/plain", "IDLE");
    }
  });

  server.on("/reconnect", HTTP_GET, []() {
    if (!requireAuth()) return;

    server.send(200, "text/html",
      pageHeader("Reconnect") +
      "<div class='card'><p>Reconnect started. Return to dashboard shortly.</p></div>" +
      pageFooter());

    connectUpstreamWiFi();
  });

  server.on("/checkinternet", HTTP_GET, []() {
    if (!requireAuth()) return;

    bool ok = checkInternet();

    server.send(200, "text/html",
      pageHeader("Internet Check") +
      "<div class='card'><h2>" +
      String(ok ? "Internet available" : "Internet unavailable") +
      "</h2><a href='/'>Back</a></div>" +
      pageFooter());
  });

  server.on("/block", HTTP_POST, []() {
    if (!requireAuth()) return;

    bool ok = addBlockedMAC(server.arg("mac"));

    server.send(ok ? 200 : 400, "text/html",
      pageHeader("Blocklist") +
      "<div class='card'><p>" +
      String(ok ? "MAC saved" : "Invalid MAC or list full") +
      "</p><a href='/blocklist'>Back</a></div>" +
      pageFooter());
  });

  server.on("/unblock", HTTP_POST, []() {
    if (!requireAuth()) return;

    bool ok = removeBlockedMAC(server.arg("mac"));

    server.send(200, "text/html",
      pageHeader("Blocklist") +
      "<div class='card'><p>" +
      String(ok ? "MAC removed" : "MAC not found") +
      "</p><a href='/blocklist'>Back</a></div>" +
      pageFooter());
  });

  server.on("/api/status", HTTP_GET, []() {
    if (!requireAuth()) return;

    String j = "{";
    j += "\"sta_status\":\"" + jsonEscape(wifiStatusString()) + "\",";
    j += "\"sta_ssid\":\"" + jsonEscape(connectedSSID) + "\",";
    j += "\"sta_ip\":\"" + WiFi.localIP().toString() + "\",";
    j += "\"sta_gateway\":\"" + WiFi.gatewayIP().toString() + "\",";
    j += "\"sta_subnet\":\"" + WiFi.subnetMask().toString() + "\",";
    j += "\"sta_dns\":\"" + WiFi.dnsIP().toString() + "\",";
    j += "\"sta_rssi\":" + String(WiFi.status() == WL_CONNECTED ? WiFi.RSSI() : 0) + ",";
    j += "\"ap_ssid\":\"" + jsonEscape(AP_SSID) + "\",";
    j += "\"ap_ip\":\"" + WiFi.softAPIP().toString() + "\",";
    j += "\"ap_gateway\":\"" + AP_GATEWAY.toString() + "\",";
    j += "\"ap_subnet\":\"" + AP_SUBNET.toString() + "\",";
    j += "\"ap_clients\":" + String(WiFi.softAPgetStationNum()) + ",";
    j += "\"internet\":" + String(internetAvailable ? "true" : "false") + ",";
    j += "\"napt\":" + String(naptEnabled ? "true" : "false") + ",";
    j += "\"uptime\":\"" + uptimeString() + "\"";
    j += "}";

    server.send(200, "application/json", j);
  });

  server.onNotFound([]() {
    if (!requireAuth()) return;
    server.send(404, "text/html",
      pageHeader("404") +
      "<div class='card'><h2>Page not found</h2></div>" +
      pageFooter());
  });
}

// ============================================================
// 25. SERIAL MONITOR - BOTH WLAN INTERFACES
// ============================================================

void printWiFiDetails() {
  Serial.println();
  Serial.println("================================================");
  Serial.println("             WIFI NETWORK STATUS");
  Serial.println("================================================");

  // STA / UPSTREAM
  Serial.println();
  Serial.println("[STA] UPSTREAM WIFI");

  Serial.print("Status       : ");
  Serial.println(wifiStatusString());

  Serial.print("SSID         : ");
  Serial.println(WiFi.status() == WL_CONNECTED ? connectedSSID : "(not connected)");

  Serial.print("Connection   : ");
  Serial.println(lastConnectionMethod.length() ? lastConnectionMethod : "None");
  Serial.print("IP Address   : ");
  Serial.println(WiFi.localIP());

  Serial.print("Gateway      : ");
  Serial.println(WiFi.gatewayIP());

  Serial.print("Subnet       : ");
  Serial.println(WiFi.subnetMask());

  Serial.print("DNS          : ");
  Serial.println(WiFi.dnsIP());

  Serial.print("Signal RSSI  : ");
  if (WiFi.status() == WL_CONNECTED) {
    Serial.print(WiFi.RSSI());
    Serial.println(" dBm");
  } else {
    Serial.println("N/A");
  }

  Serial.print("Channel      : ");
  Serial.println(WiFi.channel());

  Serial.print("MAC          : ");
  Serial.println(WiFi.macAddress());

  // AP / OWN WIFI
  Serial.println();
  Serial.println("[AP] OWN GATEWAY WIFI");

  Serial.print("Status       : ");
  Serial.println("Running");

  Serial.print("SSID         : ");
  Serial.println(AP_SSID);

  Serial.print("IP Address   : ");
  Serial.println(WiFi.softAPIP());

  Serial.print("Gateway      : ");
  Serial.println(AP_GATEWAY);

  Serial.print("Subnet       : ");
  Serial.println(AP_SUBNET);

  Serial.print("MAC          : ");
  Serial.println(WiFi.softAPmacAddress());

  Serial.print("Channel      : ");
  Serial.println(WiFi.channel());

  Serial.print("Encryption   : ");
  Serial.println("WPA2 (if password configured)");

  Serial.print("Clients      : ");
  Serial.println(WiFi.softAPgetStationNum());

  // NETWORK STATUS
  Serial.println();
  Serial.println("[NETWORK]");

  Serial.print("Internet     : ");
  Serial.println(internetAvailable ? "AVAILABLE" : "UNAVAILABLE");

  Serial.print("NAPT / NAT  : ");
  Serial.println(naptEnabled ? "ENABLED" : "DISABLED");

  Serial.print("Manual WiFi : ");
  if (manualConnectActive) {
    Serial.println("CONNECTING");
  } else if (manualConnectFinished && manualConnectSuccess) {
    Serial.println("SUCCESS");
  } else if (manualConnectFinished) {
    Serial.println("FAILED");
  } else {
    Serial.println("IDLE");
  }

  Serial.println("================================================");
}

// ============================================================
// 26. SERIAL STATUS
// ============================================================

void printStatus() {
  printWiFiDetails();

  Serial.println();
  Serial.println("[SYSTEM]");

  Serial.print("Free heap    : ");
  Serial.print(ESP.getFreeHeap());
  Serial.println(" bytes");

  Serial.print("CPU          : ");
  Serial.print(ESP.getCpuFreqMHz());
  Serial.println(" MHz");

  Serial.print("Uptime       : ");
  Serial.println(uptimeString());

  Serial.print("Reset reason : ");
  Serial.println(ESP.getResetReason());

  Serial.print("Reset info   : ");
  Serial.println(ESP.getResetInfo());

  Serial.println();
}

// ============================================================
// 27. SERIAL COMMANDS
// ============================================================

void serialScan() {
  Serial.println("[SCAN] Scanning WiFi...");

  int count = WiFi.scanNetworks();

  if (count <= 0) {
    Serial.println("No networks found.");
  } else {
    for (int i = 0; i < count; i++) {
      Serial.printf("%02d | %-25s | %4d dBm | CH %2d | %s\n",
        i + 1,
        WiFi.SSID(i).c_str(),
        WiFi.RSSI(i),
        WiFi.channel(i),
        WiFi.encryptionType(i) == ENC_TYPE_NONE ? "OPEN" : "SECURED");
    }
  }

  WiFi.scanDelete();
}

void printHelp() {
  Serial.println();
  Serial.println("========== COMMANDS ==========");
  Serial.println("STATUS - Detailed status of STA + AP + System");
  Serial.println("SCAN   - Scan nearby WiFi networks");
  Serial.println("RECON  - Reconnect upstream WiFi");
  Serial.println("HELP   - Show commands");
  Serial.println("=============================");
}

void handleSerial() {
  if (!Serial.available()) return;

  String cmd = Serial.readStringUntil('\n');
  cmd.trim();
  cmd.toUpperCase();

  if (cmd == "STATUS") {
    printStatus();
  } else if (cmd == "SCAN") {
    serialScan();
  } else if (cmd == "RECON") {
    Serial.println("[SERIAL] Reconnect requested");
    connectUpstreamWiFi();
  } else if (cmd == "HELP") {
    printHelp();
  } else if (cmd.length()) {
    Serial.println("Unknown command. Type HELP.");
  }
}

// ============================================================
// 28. MANUAL CONNECTION MONITOR
// ============================================================

void monitorManualConnection() {
  if (!manualConnectActive) return;

  if (WiFi.status() == WL_CONNECTED) {
    manualConnectActive = false;
    manualConnectFinished = true;
    manualConnectSuccess = true;

    connectedSSID = manualConnectSSID;
    lastConnectionMethod = "Manual connection";
    lastWiFiStatus = "Connected manually";

    Serial.println("[MANUAL WIFI] CONNECTION SUCCESS");
    Serial.print("[MANUAL WIFI] SSID: ");
    Serial.println(connectedSSID);

    Serial.print("[MANUAL WIFI] IP: ");
    Serial.println(WiFi.localIP());

    sendNotification("Manually connected to WiFi: " + connectedSSID);
  }
  else if (millis() - manualConnectStart >= WIFI_CONNECT_TIMEOUT) {
    manualConnectActive = false;
    manualConnectFinished = true;
    manualConnectSuccess = false;

    lastWiFiStatus = "Manual connection failed";

    Serial.println("[MANUAL WIFI] CONNECTION FAILED - TIMEOUT");
  }
}

// ============================================================
// 29. PERIODIC TASKS
// ============================================================

void periodicTasks() {
  unsigned long now = millis();

  monitorManualConnection();

  // Internet monitoring
  if (now - lastInternetCheck >= INTERNET_CHECK_INTERVAL) {
    lastInternetCheck = now;

    bool old = internetAvailable;
    checkInternet();

    if (old != internetAvailable) {
      sendNotification(internetAvailable ?
        "Internet connection restored" :
        "Internet connection lost");
    }
  }

  // Automatic reconnect when STA drops
  if (!manualConnectActive &&
      WiFi.status() != WL_CONNECTED &&
      now - lastReconnectCheck >= RECONNECT_INTERVAL) {

    lastReconnectCheck = now;
    Serial.println("[WIFI] Upstream disconnected - reconnecting");
    connectUpstreamWiFi();
  }

  // LED
  if (WiFi.status() == WL_CONNECTED) {
    setLED(true);
  } else {
    setLED((now / 500) % 2 == 0);
  }

  // Regular serial monitoring of BOTH interfaces
  if (now - lastSerialStatus >= SERIAL_STATUS_INTERVAL) {
    lastSerialStatus = now;
    printStatus();
  }
}

// ============================================================
// 30. SETUP
// ============================================================

void setup() {
  Serial.begin(SERIAL_BAUD_RATE);
  delay(500);

  bootTime = millis();

  Serial.println();
  Serial.println();
  Serial.println("============================================");
  Serial.println(" ESP8266 UNIVERSAL GATEWAY FULL V3.1");
  Serial.println("============================================");

  pinMode(STATUS_LED_PIN, OUTPUT);
  setLED(false);

  WiFi.persistent(false);
  WiFi.mode(WIFI_AP_STA);
  WiFi.hostname(MDNS_HOSTNAME);
  WiFi.setAutoReconnect(true);

  initFilesystem();
  loadBlocklist();

  // Start own AP FIRST
  startAccessPoint();

  // Connect upstream
  connectUpstreamWiFi();

  // NAT
  setupNAPT();

  // mDNS
  if (MDNS.begin(MDNS_HOSTNAME)) {
    Serial.println("[MDNS] Started");
    Serial.print("[MDNS] http://");
    Serial.print(MDNS_HOSTNAME);
    Serial.println(".local");
  } else {
    Serial.println("[MDNS] Start failed");
  }

  // Web server
  setupRoutes();
  server.begin();

  Serial.println("[WEB] Server started");
  Serial.print("[WEB] AP portal: http://");
  Serial.println(WiFi.softAPIP());

  Serial.print("[WEB] mDNS: http://");
  Serial.print(MDNS_HOSTNAME);
  Serial.println(".local");

  checkInternet();

  printHelp();
  printStatus();

  lastSerialStatus = millis();

  Serial.println("[SYSTEM] Setup complete");
}

// ============================================================
// 31. LOOP
// ============================================================

void loop() {
  server.handleClient();
  MDNS.update();
  handleSerial();
  periodicTasks();
  yield();
}