# ESP8266 Gateway FULL — Operation Manual (English)

## Target and preparation
- NodeMCU 1.0 / ESP-12E, ESP8266 Arduino Core 3.1.2 target, serial 115200 baud.
- Use the separate FULL firmware source, not the LITE source.
- Replace all Wi-Fi profile placeholders with credentials for networks you are authorized to use. Replace AP/web credentials and contact placeholders before use. Never commit secrets.
- The source has not been locally compiled or hardware-tested in this environment.

## First boot
1. Open the FULL sketch in Arduino IDE.
2. Edit the 10-entry profile array. The source contains placeholder SSIDs and passwords.
3. Set AP password and web password to strong unique values; AP password must be at least 8 characters.
4. Select NodeMCU 1.0 (ESP-12E), configure flash layout, compile and upload.
5. Connect to the configured gateway AP and visit `http://192.168.4.1`. The FULL source's default AP name is `ESP8266-Gateway`; the password is a placeholder and must be replaced.
6. Login using the configured web username/password.

## Web pages
- **Dashboard:** upstream STA and AP details, client count, internet/NAT status and uptime.
- **System:** heap, CPU, stack, chip/flash IDs and sizes, sketch/free sketch space, reset details, uptime, and LittleFS usage when mounted.
- **WiFi:** manual SSID/password connection; blank password for open networks.
- **Scan:** nearby network list with signal/security/channel.
- **Devices:** AP client count; per-client enumeration is not implemented.
- **Blocklist:** add/remove MAC addresses. The file is stored in LittleFS, but enforcement is not implemented.

## Serial commands
Type `HELP`, `STATUS`, `SCAN`, or `RECON` at 115200 baud.

## Known limitations and security
- Open-network fallback is enabled by a source-level flag; open networks may be untrusted.
- Captive portal login is not automatically handled.
- Blocklist is storage only; it does not prevent clients from connecting.
- Email, SMS and webhook are not a complete notification service. Webhook code is a framework; TLS uses insecure certificate validation in the supplied source.
- NAT/NAPT API availability depends on the ESP8266 core/lwIP configuration.
- Basic authentication over plain HTTP is not encrypted.
- Change placeholders and default credentials; do not share real network/contact details.
