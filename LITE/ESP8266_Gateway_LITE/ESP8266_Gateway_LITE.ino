/*
  ESP8266 UNIVERSAL GATEWAY LITE
  Version: 3.2 (repository release)
  Target: NodeMCU 1.0 (ESP-12E)
  ESP8266 Arduino Core: 3.1.2
  Serial Monitor: 115200 baud

  Features:
  - STA + AP mode
  - Gateway AP remains available while station connects
  - 10 saved WiFi profiles (EEPROM), priority by array order
  - Auto-connect to saved profiles; optional open-network fallback
  - Web dashboard, WiFi scan, profile management, manual connection
  - NAT/NAPT (when enabled and supported by selected lwIP/core build)
  - System diagnostics: free heap, CPU MHz, uptime, reset reason,
    STA/AP details, RSSI, IP details, client count, NAT state
  - Serial commands: HELP, STATUS, SCAN, RECONNECT
  - mDNS hostname (esp-gateway.local)
  - Notification contact fields are configuration only; no email/SMS
    delivery service is built in.
  - Blocklist storage is not implemented in this firmware release.

  IMPORTANT:
  Configure at least one existing WiFi network in the profile section
  below before the first boot. The web portal is then accessible via
  the gateway AP at http://192.168.4.1 and can be used to add profiles.
  Captive portal logins are not bypassed automatically.

  Change AP and web login credentials before public/real use.
*/

#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <ESP8266mDNS.h>
#include <EEPROM.h>
#include <lwip/napt.h>
#include <lwip/dns.h>

// ================= USER CONFIGURATION (EDIT BEFORE FIRST FLASH) =================
// Hardware target: NodeMCU 1.0 (ESP-12E). Keep passwords private.
// Profile slots are tried in order. Leave unused slots blank.
// Protected WiFi: set SSID and password; OPEN=0.
// Open WiFi: set SSID, leave password blank, and OPEN=1.
#define MAX_WIFI_PROFILES 10
#define EEPROM_SIZE 2048
#define EEPROM_MAGIC 0x47575432UL

#define WIFI_SSID_1 "YOUR_HOME_WIFI"
#define WIFI_PASSWORD_1 "YOUR_WIFI_PASSWORD"
#define WIFI_OPEN_1 0
#define WIFI_SSID_2 ""
#define WIFI_PASSWORD_2 ""
#define WIFI_OPEN_2 0
#define WIFI_SSID_3 ""
#define WIFI_PASSWORD_3 ""
#define WIFI_OPEN_3 0
#define WIFI_SSID_4 ""
#define WIFI_PASSWORD_4 ""
#define WIFI_OPEN_4 0
#define WIFI_SSID_5 ""
#define WIFI_PASSWORD_5 ""
#define WIFI_OPEN_5 0
#define WIFI_SSID_6 ""
#define WIFI_PASSWORD_6 ""
#define WIFI_OPEN_6 0
#define WIFI_SSID_7 ""
#define WIFI_PASSWORD_7 ""
#define WIFI_OPEN_7 0
#define WIFI_SSID_8 ""
#define WIFI_PASSWORD_8 ""
#define WIFI_OPEN_8 0
#define WIFI_SSID_9 ""
#define WIFI_PASSWORD_9 ""
#define WIFI_OPEN_9 0
#define WIFI_SSID_10 ""
#define WIFI_PASSWORD_10 ""
#define WIFI_OPEN_10 0

// Gateway setup hotspot (AP) credentials.
#define GATEWAY_AP_SSID "ESP-Gateway-Setup"
#define GATEWAY_AP_PASSWORD "ChangeMe123" // Minimum 8 characters

// Web portal login.
#define WEB_LOGIN_USERNAME "admin"
#define WEB_LOGIN_PASSWORD "ChangePortalPassword"

// Gateway behavior and network settings.
#define AUTO_OPEN_WIFI true        // Try nearby open WiFi if saved networks fail.
#define MDNS_HOSTNAME "esp-gateway" // Access as http://esp-gateway.local (where supported)
#define AP_CHANNEL 6               // WiFi channel 1-13; STA and AP share the radio
#define AP_IP_ADDRESS 192,168,4,1
#define AP_SUBNET_MASK 255,255,255,0
#define WEB_SERVER_PORT 80
#define SERIAL_MONITOR_BAUD 115200

// Timing and NAT settings.
#define STATUS_INTERVAL_MS 15000UL
#define CONNECT_TIMEOUT_MS 18000UL
#define INTERNET_CHECK_INTERVAL_MS 30000UL
#define NAT_TABLE_SIZE 1000
#define NAT_PORTMAP_SIZE 10
// ================= END USER CONFIGURATION ======================================

struct WiFiProfile {
  char ssid[33];
  char password[65];
  uint8_t open;
};

// Initial profiles are copied to EEPROM on first boot only.
// After that, manage WiFi profiles from the web portal. EEPROM is not
// automatically erased when these compile-time defaults are changed.
WiFiProfile initialProfiles[MAX_WIFI_PROFILES] = {
  {WIFI_SSID_1, WIFI_PASSWORD_1, WIFI_OPEN_1},
  {WIFI_SSID_2, WIFI_PASSWORD_2, WIFI_OPEN_2},
  {WIFI_SSID_3, WIFI_PASSWORD_3, WIFI_OPEN_3},
  {WIFI_SSID_4, WIFI_PASSWORD_4, WIFI_OPEN_4},
  {WIFI_SSID_5, WIFI_PASSWORD_5, WIFI_OPEN_5},
  {WIFI_SSID_6, WIFI_PASSWORD_6, WIFI_OPEN_6},
  {WIFI_SSID_7, WIFI_PASSWORD_7, WIFI_OPEN_7},
  {WIFI_SSID_8, WIFI_PASSWORD_8, WIFI_OPEN_8},
  {WIFI_SSID_9, WIFI_PASSWORD_9, WIFI_OPEN_9},
  {WIFI_SSID_10, WIFI_PASSWORD_10, WIFI_OPEN_10}
};

const char* DEFAULT_AP_SSID = GATEWAY_AP_SSID;
const char* DEFAULT_AP_PASSWORD = GATEWAY_AP_PASSWORD;
const char* DEFAULT_WEB_USER = WEB_LOGIN_USERNAME;
const char* DEFAULT_WEB_PASSWORD = WEB_LOGIN_PASSWORD;
const char* MDNS_HOST = MDNS_HOSTNAME;
const uint8_t AP_CHANNEL = AP_CHANNEL;
const IPAddress AP_IP(AP_IP_ADDRESS);
const IPAddress AP_MASK(AP_SUBNET_MASK);
const uint16_t WEB_PORT = WEB_SERVER_PORT;
const uint32_t SERIAL_BAUD = SERIAL_MONITOR_BAUD;

struct GatewayConfig {
  uint32_t magic;
  WiFiProfile profiles[MAX_WIFI_PROFILES];
  char apSsid[33];
  char apPassword[65];
  char webUser[33];
  char webPassword[65];
  uint8_t autoOpen;
};

GatewayConfig config;
ESP8266WebServer server(WEB_PORT);

bool natActive = false;
bool mdnsActive = false;
bool manualConnectRunning = false;
bool manualConnectDone = false;
bool manualConnectOK = false;
String manualSSID = "";
unsigned long manualConnectStarted = 0;
unsigned long lastStatusPrint = 0;
unsigned long lastInternetCheck = 0;
bool internetOK = false;
String serialBuffer;

String htmlEscape(String value) {
  value.replace("&", "&amp;");
  value.replace("<", "&lt;");
  value.replace(">", "&gt;");
  value.replace("\"", "&quot;");
  value.replace("'", "&#39;");
  return value;
}
String uptimeString() {
  unsigned long seconds = millis() / 1000UL;
  unsigned long days = seconds / 86400UL; seconds %= 86400UL;
  unsigned long hours = seconds / 3600UL; seconds %= 3600UL;
  unsigned long mins = seconds / 60UL; seconds %= 60UL;
  char out[40];
  snprintf(out, sizeof(out), "%lu d %02lu:%02lu:%02lu", days, hours, mins, seconds);
  return String(out);
}
void copyText(char* dst, size_t dstSize, const String& src) {
  if (!dstSize) return;
  memset(dst, 0, dstSize);
  src.substring(0, dstSize - 1).toCharArray(dst, dstSize);
}
int profileCount() {
  int count = 0;
  for (int i = 0; i < MAX_WIFI_PROFILES; i++) if (config.profiles[i].ssid[0]) count++;
  return count;
}
int findProfile(const String& ssid) {
  for (int i = 0; i < MAX_WIFI_PROFILES; i++)
    if (config.profiles[i].ssid[0] && ssid == String(config.profiles[i].ssid)) return i;
  return -1;
}
void defaults() {
  memset(&config, 0, sizeof(config));
  config.magic = EEPROM_MAGIC;
  for (int i = 0; i < MAX_WIFI_PROFILES; i++) config.profiles[i] = initialProfiles[i];
  copyText(config.apSsid, sizeof(config.apSsid), DEFAULT_AP_SSID);
  copyText(config.apPassword, sizeof(config.apPassword), DEFAULT_AP_PASSWORD);
  copyText(config.webUser, sizeof(config.webUser), DEFAULT_WEB_USER);
  copyText(config.webPassword, sizeof(config.webPassword), DEFAULT_WEB_PASSWORD);
  config.autoOpen = AUTO_OPEN_WIFI ? 1 : 0;
}
void loadConfig() {
  EEPROM.begin(EEPROM_SIZE);
  EEPROM.get(0, config);
  if (config.magic != EEPROM_MAGIC) {
    defaults();
    EEPROM.put(0, config);
    EEPROM.commit();
  }
}
void saveConfig() {
  config.magic = EEPROM_MAGIC;
  EEPROM.put(0, config);
  EEPROM.commit();
}
bool requireAuth() {
  if (server.authenticate(config.webUser, config.webPassword)) return true;
  server.requestAuthentication();
  return false;
}
String pageHeader(const String& title) {
  String s = F("<!DOCTYPE html><html><head><meta charset='utf-8'><meta name='viewport' content='width=device-width,initial-scale=1'>");
  s += "<title>" + title + F("</title><style>body{font-family:Arial,sans-serif;max-width:980px;margin:18px auto;padding:0 12px;background:#f4f6f8;color:#18212b}nav a{margin-right:12px}section{background:white;padding:14px;margin:12px 0;border-radius:8px;box-shadow:0 1px 5px #ccc}input,button,select{padding:9px;margin:4px;max-width:100%}table{border-collapse:collapse;width:100%;overflow-wrap:anywhere}td,th{border:1px solid #ccc;padding:7px;text-align:left}button{cursor:pointer}.good{color:green}.bad{color:#b00}.muted{color:#555}</style></head><body>");
  s += F("<h1>ESP8266 Universal Gateway</h1><nav><a href='/'>Dashboard</a><a href='/wifi'>WiFi Scan</a><a href='/profiles'>Profiles</a><a href='/settings'>Settings</a></nav><hr>");
  return s;
}
String pageFooter() { return F("<hr><small>ESP8266 Universal Gateway LITE firmware 3.2</small></body></html>"); }
String statusBadge(bool ok) { return ok ? F("<span class='good'>ONLINE / OK</span>") : F("<span class='bad'>OFFLINE / NO</span>"); }
String statusPage() {
  String s = pageHeader("Dashboard");
  // Show usable portal addresses prominently. STA address is only valid when connected.
  String staPortalIP = (WiFi.status() == WL_CONNECTED) ? WiFi.localIP().toString() : String("Not connected");
  String apPortalIP = WiFi.softAPIP().toString();
  s += F("<section><h2>Portal access addresses</h2><p><b>Home/router WiFi (STA):</b> ");
  if (WiFi.status() == WL_CONNECTED) {
    s += "<a href='http://" + staPortalIP + "/'>http://" + staPortalIP + "/</a>";
  } else {
    s += F("Not connected to a router WiFi network");
  }
  s += F("</p><p><b>ESP hotspot (AP):</b> ");
  s += "<a href='http://" + apPortalIP + "/'>http://" + apPortalIP + "/</a>";
  s += F("</p></section>");
  s += F("<section><h2>Upstream WiFi (STA)</h2><table>");
  s += "<tr><th>Status</th><td>" + String(WiFi.status() == WL_CONNECTED ? "Connected" : "Disconnected") + "</td></tr>";
  s += "<tr><th>SSID</th><td>" + htmlEscape(WiFi.status() == WL_CONNECTED ? WiFi.SSID() : String("-")) + "</td></tr>";
  s += "<tr><th>IP address / Portal (STA)</th><td><a href='http://" + WiFi.localIP().toString() + "/'>" + WiFi.localIP().toString() + "</a></td></tr>";
  s += "<tr><th>Gateway</th><td>" + WiFi.gatewayIP().toString() + "</td></tr>";
  s += "<tr><th>Subnet</th><td>" + WiFi.subnetMask().toString() + "</td></tr>";
  s += "<tr><th>DNS 1</th><td>" + WiFi.dnsIP(0).toString() + "</td></tr>";
  s += "<tr><th>RSSI</th><td>" + String(WiFi.status() == WL_CONNECTED ? WiFi.RSSI() : 0) + " dBm</td></tr>";
  s += "<tr><th>Channel</th><td>" + String(WiFi.channel()) + "</td></tr>";
  s += "<tr><th>MAC</th><td>" + WiFi.macAddress() + "</td></tr></table></section>";
  s += F("<section><h2>Gateway Access Point (AP)</h2><table>");
  s += "<tr><th>SSID</th><td>" + htmlEscape(config.apSsid) + "</td></tr>";
  s += "<tr><th>IP / Portal (AP)</th><td><a href='http://" + WiFi.softAPIP().toString() + "/'>" + WiFi.softAPIP().toString() + "</a></td></tr>";
  s += "<tr><th>Gateway</th><td>" + WiFi.softAPIP().toString() + "</td></tr>";
  s += "<tr><th>Subnet</th><td>255.255.255.0</td></tr>";
  s += "<tr><th>MAC</th><td>" + WiFi.softAPmacAddress() + "</td></tr>";
  s += "<tr><th>Radio channel</th><td>" + String(WiFi.channel()) + " (AP/STA share radio)</td></tr>";
  s += "<tr><th>Connected clients</th><td>" + String(WiFi.softAPgetStationNum()) + "</td></tr></table></section>";
  s += F("<section><h2>Network and System</h2><table>");
  s += "<tr><th>Internet check</th><td>" + String(internetOK ? "Reachable (TCP test)" : "Not verified / unavailable") + "</td></tr>";
  s += "<tr><th>NAT/NAPT</th><td>" + String(natActive ? "Enabled" : "Not enabled") + "</td></tr>";
  s += "<tr><th>Saved WiFi profiles</th><td>" + String(profileCount()) + " / 10</td></tr>";
  s += "<tr><th>Free heap</th><td>" + String(ESP.getFreeHeap()) + " bytes</td></tr>";
  s += "<tr><th>CPU frequency</th><td>" + String(ESP.getCpuFreqMHz()) + " MHz</td></tr>";
  s += "<tr><th>Uptime</th><td>" + uptimeString() + "</td></tr>";
  s += "<tr><th>Flash chip size</th><td>" + String(ESP.getFlashChipSize()) + " bytes</td></tr>";
  s += "<tr><th>Sketch size</th><td>" + String(ESP.getSketchSize()) + " bytes</td></tr>";
  s += "<tr><th>Free sketch space</th><td>" + String(ESP.getFreeSketchSpace()) + " bytes</td></tr>";
  s += "<tr><th>Reset reason</th><td>" + htmlEscape(ESP.getResetReason()) + "</td></tr>";
  s += "</table></section>";
  if (manualConnectRunning) s += "<section><b>Manual connection:</b> connecting to " + htmlEscape(manualSSID) + " ...</section>";
  else if (manualConnectDone) s += "<section><b>Manual connection:</b> " + String(manualConnectOK ? "connected successfully" : "failed / timed out") + " (" + htmlEscape(manualSSID) + ")</section>";
  s += pageFooter();
  return s;
}
void sendRedirect(const String& url) {
  server.sendHeader("Location", url, true);
  server.send(303, "text/plain", "Redirecting");
}
void handleDashboard() {
  if (!requireAuth()) return;
  server.send(200, "text/html", statusPage());
}
void handleScan() {
  if (!requireAuth()) return;
  int n = WiFi.scanNetworks(false, true);
  String s = pageHeader("WiFi Scan");
  s += F("<section><h2>Available WiFi networks</h2><p>Choose a network to attempt a manual connection. For networks with a login/captive portal, sign-in may need to be done separately.</p><form method='POST' action='/connect'>SSID: <input name='ssid' required> Password: <input name='password' type='password'><button>Connect</button></form><table><tr><th>SSID</th><th>RSSI</th><th>Channel</th><th>Security</th><th>Action</th></tr>");
  if (n < 0) n = 0;
  for (int i = 0; i < n; i++) {
    String ssid = WiFi.SSID(i);
    if (!ssid.length()) ssid = "(Hidden network)";
    String sec = (WiFi.encryptionType(i) == ENC_TYPE_NONE) ? "Open" : "Protected";
    s += "<tr><td>" + htmlEscape(ssid) + "</td><td>" + String(WiFi.RSSI(i)) + " dBm</td><td>" + String(WiFi.channel(i)) + "</td><td>" + sec + "</td><td><form method='POST' action='/connect'><input type='hidden' name='ssid' value='" + htmlEscape(WiFi.SSID(i)) + "'><input name='password' type='password' placeholder='Password (if needed)'><button>Connect</button></form></td></tr>";
  }
  s += F("</table><p><a href='/wifi'>Scan again</a></p></section>");
  s += pageFooter();
  WiFi.scanDelete();
  server.send(200, "text/html", s);
}
void handleProfiles() {
  if (!requireAuth()) return;
  String s = pageHeader("WiFi Profiles");
  s += F("<section><h2>Saved profiles</h2><p>Profiles are stored in EEPROM. The list order is connection priority.</p><table><tr><th>#</th><th>SSID</th><th>Type</th><th>Action</th></tr>");
  for (int i = 0; i < MAX_WIFI_PROFILES; i++) {
    if (!config.profiles[i].ssid[0]) continue;
    String ss = htmlEscape(config.profiles[i].ssid);
    s += "<tr><td>" + String(i + 1) + "</td><td>" + ss + "</td><td>" + (config.profiles[i].open ? "Open" : "Password protected") + "</td><td><form method='POST' action='/delete'><input type='hidden' name='slot' value='" + String(i) + "'><button>Delete</button></form></td></tr>";
  }
  s += F("</table><h3>Add / update profile</h3><form method='POST' action='/saveprofile'>SSID: <input name='ssid' maxlength='32' required> Password: <input name='password' type='password' maxlength='64'><label><input type='checkbox' name='open' value='1'> Open network</label><button>Save profile</button></form></section>");
  s += pageFooter();
  server.send(200, "text/html", s);
}
void handleSaveProfile() {
  if (!requireAuth()) return;
  String ssid = server.arg("ssid"); ssid.trim();
  String pass = server.arg("password");
  bool isOpen = server.hasArg("open");
  if (!ssid.length() || ssid.length() > 32 || (!isOpen && pass.length() < 8)) {
    server.send(400, "text/plain", "SSID required. Password-protected WiFi passwords must be 8-64 characters.");
    return;
  }
  int slot = findProfile(ssid);
  if (slot < 0) {
    for (int i = 0; i < MAX_WIFI_PROFILES; i++) if (!config.profiles[i].ssid[0]) { slot = i; break; }
  }
  if (slot < 0) { server.send(400, "text/plain", "Profile slots are full (10). Delete a profile first."); return; }
  copyText(config.profiles[slot].ssid, sizeof(config.profiles[slot].ssid), ssid);
  copyText(config.profiles[slot].password, sizeof(config.profiles[slot].password), pass);
  config.profiles[slot].open = isOpen ? 1 : 0;
  saveConfig();
  sendRedirect("/profiles");
}
void handleDeleteProfile() {
  if (!requireAuth()) return;
  int slot = server.arg("slot").toInt();
  if (slot < 0 || slot >= MAX_WIFI_PROFILES) { server.send(400, "text/plain", "Invalid profile slot."); return; }
  memset(&config.profiles[slot], 0, sizeof(WiFiProfile));
  saveConfig();
  sendRedirect("/profiles");
}
void handleConnect() {
  if (!requireAuth()) return;
  String ssid = server.arg("ssid"); ssid.trim();
  String pass = server.arg("password");
  if (!ssid.length()) { server.send(400, "text/plain", "SSID missing."); return; }
  manualSSID = ssid;
  manualConnectRunning = true;
  manualConnectDone = false;
  manualConnectOK = false;
  manualConnectStarted = millis();
  WiFi.disconnect(false);
  delay(100);
  WiFi.begin(ssid.c_str(), pass.c_str());
  sendRedirect("/");
}
void handleSettings() {
  if (!requireAuth()) return;
  String s = pageHeader("Settings");
  s += F("<section><h2>Gateway settings</h2><form method='POST' action='/savesettings'>");
  s += "AP SSID: <input name='apssid' maxlength='32' value='" + htmlEscape(config.apSsid) + "'><br>";
  s += "AP password: <input name='appass' type='password' maxlength='64' placeholder='Leave empty to keep current'><br>";
  s += "Web username: <input name='user' maxlength='32' value='" + htmlEscape(config.webUser) + "'><br>";
  s += "Web password: <input name='webpass' type='password' maxlength='64' placeholder='Leave empty to keep current'><br>";
  s += F("<label><input type='checkbox' name='openwifi' value='1' ");
  if (config.autoOpen) s += F("checked");
  s += F("> Try open WiFi fallback if no saved network connects</label><br><button>Save settings</button></form></section>");
  s += pageFooter();
  server.send(200, "text/html", s);
}
void handleSaveSettings() {
  if (!requireAuth()) return;
  String newSsid = server.arg("apssid"); newSsid.trim();
  String apPass = server.arg("appass");
  String user = server.arg("user"); user.trim();
  String webPass = server.arg("webpass");
  if (newSsid.length() < 1 || newSsid.length() > 32 || user.length() < 1 || user.length() > 32) {
    server.send(400, "text/plain", "AP SSID and web username are required.");
    return;
  }
  copyText(config.apSsid, sizeof(config.apSsid), newSsid);
  copyText(config.webUser, sizeof(config.webUser), user);
  if (apPass.length()) {
    if (apPass.length() < 8) { server.send(400, "text/plain", "AP password must be at least 8 characters."); return; }
    copyText(config.apPassword, sizeof(config.apPassword), apPass);
  }
  if (webPass.length()) copyText(config.webPassword, sizeof(config.webPassword), webPass);
  config.autoOpen = server.hasArg("openwifi") ? 1 : 0;
  saveConfig();
  server.send(200, "text/html", pageHeader("Saved") + "<section><p>Settings saved. AP name/password changes take effect after restart.</p><a href='/'>Return to dashboard</a></section>" + pageFooter());
}
bool connectProfile(const WiFiProfile& p, uint32_t timeoutMs) {
  if (!p.ssid[0]) return false;
  WiFi.begin(p.ssid, p.open ? "" : p.password);
  unsigned long started = millis();
  Serial.printf("[WiFi] Attempting profile: %s\n", p.ssid);
  while (WiFi.status() != WL_CONNECTED && millis() - started < timeoutMs) {
    delay(250);
    yield();
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("[WiFi] Connected to %s, IP %s, RSSI %d dBm\n", WiFi.SSID().c_str(), WiFi.localIP().toString().c_str(), WiFi.RSSI());
    return true;
  }
  WiFi.disconnect(false);
  return false;
}
bool connectSavedProfiles() {
  // Try configured profiles in stored slot order.
  for (int i = 0; i < MAX_WIFI_PROFILES; i++) {
    if (!config.profiles[i].ssid[0]) continue;
    if (connectProfile(config.profiles[i], CONNECT_TIMEOUT_MS)) return true;
  }
  return false;
}
bool tryOpenNetworks() {
  if (!config.autoOpen) return false;
  Serial.println(F("[WiFi] Searching for open networks (automatic join is optional)."));
  int n = WiFi.scanNetworks(false, true);
  int best = -1; int bestRssi = -1000;
  for (int i = 0; i < n; i++) {
    if (WiFi.encryptionType(i) == ENC_TYPE_NONE && WiFi.SSID(i).length() && WiFi.RSSI(i) > bestRssi) {
      best = i; bestRssi = WiFi.RSSI(i);
    }
  }
  if (best >= 0) {
    String openSSID = WiFi.SSID(best);
    WiFi.scanDelete();
    Serial.printf("[WiFi] Trying open network %s\n", openSSID.c_str());
    WiFi.begin(openSSID.c_str());
    unsigned long start = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - start < CONNECT_TIMEOUT_MS) { delay(250); yield(); }
    return WiFi.status() == WL_CONNECTED;
  }
  WiFi.scanDelete();
  return false;
}
void setupNAT() {
  if (WiFi.status() != WL_CONNECTED) { Serial.println(F("[NAT] Not enabled: upstream STA disconnected.")); return; }
  dhcps_set_dns(0, WiFi.dnsIP(0));
  dhcps_set_dns(1, WiFi.dnsIP(1));
  err_t result = ip_napt_init(NAT_TABLE_SIZE, NAT_PORTMAP_SIZE);
  if (result == ERR_OK) {
    ip_napt_enable_no(SOFTAP_IF, 1);
    natActive = true;
    Serial.println(F("[NAT] NAPT enabled."));
  } else {
    Serial.printf("[NAT] Init error: %d\n", (int)result);
    natActive = false;
  }
}
void checkInternet() {
  if (WiFi.status() != WL_CONNECTED) { internetOK = false; return; }
  WiFiClient client;
  client.setTimeout(1500);
  internetOK = client.connect("1.1.1.1", 80);
  client.stop();
}
void monitorManualConnection() {
  if (!manualConnectRunning) return;
  if (WiFi.status() == WL_CONNECTED) {
    manualConnectRunning = false; manualConnectDone = true; manualConnectOK = true;
    Serial.printf("[Manual WiFi] Connected: %s, IP %s\n", WiFi.SSID().c_str(), WiFi.localIP().toString().c_str());
    if (!natActive) setupNAT();
  } else if (millis() - manualConnectStarted > CONNECT_TIMEOUT_MS) {
    manualConnectRunning = false; manualConnectDone = true; manualConnectOK = false;
    Serial.println(F("[Manual WiFi] Timed out."));
  }
}
void printWiFiDetails() {
  Serial.println(F("\n========== WIFI STATUS =========="));
  Serial.println(F("--- UPSTREAM (STA) ---"));
  Serial.printf("Status: %s\n", WiFi.status() == WL_CONNECTED ? "CONNECTED" : "DISCONNECTED");
  Serial.printf("SSID: %s\n", WiFi.status() == WL_CONNECTED ? WiFi.SSID().c_str() : "(none)");
  Serial.printf("IP: %s\n", WiFi.localIP().toString().c_str());
  Serial.printf("Gateway: %s | Subnet: %s | DNS: %s\n", WiFi.gatewayIP().toString().c_str(), WiFi.subnetMask().toString().c_str(), WiFi.dnsIP(0).toString().c_str());
  Serial.printf("RSSI: %d dBm | Channel: %d | MAC: %s\n", WiFi.status() == WL_CONNECTED ? WiFi.RSSI() : 0, WiFi.channel(), WiFi.macAddress().c_str());
  Serial.println(F("--- GATEWAY ACCESS POINT (AP) ---"));
  Serial.printf("SSID: %s | IP: %s | Gateway: %s | Subnet: %s\n", config.apSsid, WiFi.softAPIP().toString().c_str(), WiFi.softAPIP().toString().c_str(), AP_MASK.toString().c_str());
  Serial.printf("MAC: %s | Channel: %d | Clients: %d\n", WiFi.softAPmacAddress().c_str(), WiFi.channel(), WiFi.softAPgetStationNum());
  Serial.printf("AP security: WPA2 (configured password)\n");
  Serial.printf("NAT: %s | Internet test: %s\n", natActive ? "ON" : "OFF", internetOK ? "ONLINE" : "NOT VERIFIED/OFFLINE");
  Serial.println(F("================================"));
}
void printSystemStatus() {
  printWiFiDetails();
  Serial.println(F("--- SYSTEM ---"));
  Serial.printf("Free heap: %u bytes | CPU: %u MHz\n", ESP.getFreeHeap(), ESP.getCpuFreqMHz());
  Serial.printf("Flash: %u bytes | Sketch: %u bytes | Free sketch: %u bytes\n", ESP.getFlashChipSize(), ESP.getSketchSize(), ESP.getFreeSketchSpace());
  Serial.printf("Uptime: %s | Reset reason: %s\n", uptimeString().c_str(), ESP.getResetReason().c_str());
  Serial.printf("Profiles: %d/10 | Open fallback: %s\n", profileCount(), config.autoOpen ? "ENABLED" : "DISABLED");
  Serial.println(F("Serial commands: STATUS, SCAN, RECONNECT, HELP"));
}
void serialScan() {
  Serial.println(F("[SCAN] Scanning WiFi networks..."));
  int n = WiFi.scanNetworks(false, true);
  for (int i = 0; i < n; i++) {
    Serial.printf("%2d | %-32s | %4d dBm | Ch %2d | %s\n", i, WiFi.SSID(i).c_str(), WiFi.RSSI(i), WiFi.channel(i), WiFi.encryptionType(i) == ENC_TYPE_NONE ? "OPEN" : "PROTECTED");
  }
  WiFi.scanDelete();
}
void reconnectWiFi() {
  Serial.println(F("[WiFi] Reconnecting saved profiles..."));
  WiFi.disconnect(false);
  if (connectSavedProfiles() || tryOpenNetworks()) {
    setupNAT();
  } else Serial.println(F("[WiFi] No upstream network found."));
}
void handleSerialCommand(String command) {
  command.trim(); command.toUpperCase();
  if (command == "STATUS") printSystemStatus();
  else if (command == "SCAN") serialScan();
  else if (command == "RECONNECT") reconnectWiFi();
  else if (command == "HELP") Serial.println(F("Commands: STATUS, SCAN, RECONNECT, HELP"));
  else if (command.length()) Serial.println(F("Unknown command. Type HELP."));
}
void serialInput() {
  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c == '\n' || c == '\r') {
      if (serialBuffer.length()) { handleSerialCommand(serialBuffer); serialBuffer = ""; }
    } else if (serialBuffer.length() < 80) serialBuffer += c;
  }
}
void startAP() {
  WiFi.softAPdisconnect(false);
  WiFi.softAPConfig(AP_IP, AP_IP, AP_MASK);
  bool ok = WiFi.softAP(config.apSsid, config.apPassword, AP_CHANNEL, false, 8);
  Serial.printf("[AP] Start %s; SSID=%s; IP=%s; clients=%d\n", ok ? "OK" : "FAILED", config.apSsid, WiFi.softAPIP().toString().c_str(), WiFi.softAPgetStationNum());
}
void setupRoutes() {
  server.on("/", HTTP_GET, handleDashboard);
  server.on("/wifi", HTTP_GET, handleScan);
  server.on("/profiles", HTTP_GET, handleProfiles);
  server.on("/saveprofile", HTTP_POST, handleSaveProfile);
  server.on("/delete", HTTP_POST, handleDeleteProfile);
  server.on("/connect", HTTP_POST, handleConnect);
  server.on("/settings", HTTP_GET, handleSettings);
  server.on("/savesettings", HTTP_POST, handleSaveSettings);
  server.on("/favicon.ico", HTTP_GET, [](){ server.send(204, "text/plain", ""); });
  server.onNotFound([](){ if (!requireAuth()) return; server.send(404, "text/plain", "Not found"); });
  server.begin();
}
void setup() {
  Serial.begin(SERIAL_BAUD);
  delay(300);
  Serial.println(F("\n\n=== ESP8266 UNIVERSAL GATEWAY v3.2 ==="));
  loadConfig();
  WiFi.mode(WIFI_AP_STA);
  WiFi.setSleepMode(WIFI_NONE_SLEEP);
  WiFi.setAutoReconnect(true);
  startAP();
  setupRoutes();
  Serial.println(F("[WiFi] Connecting configured profiles..."));
  if (!connectSavedProfiles() && !tryOpenNetworks()) {
    Serial.println(F("[WiFi] Upstream not connected at boot; AP portal remains available."));
  } else setupNAT();
  if (MDNS.begin(MDNS_HOST)) {
    MDNS.addService("http", "tcp", WEB_PORT);
    mdnsActive = true;
    Serial.printf("[mDNS] http://%s.local\n", MDNS_HOST);
  } else Serial.println(F("[mDNS] Failed to start."));
  checkInternet();
  printSystemStatus();
  lastStatusPrint = millis();
  lastInternetCheck = millis();
}
void loop() {
  server.handleClient();
  if (mdnsActive) MDNS.update();
  serialInput();
  monitorManualConnection();
  if (millis() - lastInternetCheck >= INTERNET_CHECK_INTERVAL_MS) {
    lastInternetCheck = millis();
    checkInternet();
  }
  if (WiFi.status() != WL_CONNECTED && !manualConnectRunning && millis() > 30000UL) {
    // Reconnection attempts are deliberately throttled to avoid blocking portal service too often.
    static unsigned long lastReconnect = 0;
    if (millis() - lastReconnect > 60000UL) {
      lastReconnect = millis();
      reconnectWiFi();
    }
  }
  if (millis() - lastStatusPrint >= STATUS_INTERVAL_MS) {
    lastStatusPrint = millis();
    printSystemStatus();
  }
  delay(2);
}
