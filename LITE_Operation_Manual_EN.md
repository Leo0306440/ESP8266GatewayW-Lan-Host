# ESP8266 Gateway LITE — Operation Manual (English)

## Hardware and software
- Board: NodeMCU 1.0 / ESP-12E (ESP8266)
- ESP8266 Arduino Core: 3.1.2
- Serial monitor: 115200 baud
- Firmware: LITE 3.2

## First setup
1. Open `ESP8266_Universal_Gateway.ino` in Arduino IDE.
2. In the first-boot profile array, replace `YOUR_HOME_WIFI` and `YOUR_WIFI_PASSWORD` with a Wi-Fi network you are authorized to use. Leave unused slots blank.
3. Select NodeMCU 1.0 (ESP-12E), set the appropriate flash layout, and compile/upload. This release has not been verified by a local compile or hardware test in this project environment.
4. Connect to the gateway AP. Default SSID: `ESP-Gateway-Setup`; default password: `ChangeMe123`.
5. Open `http://192.168.4.1`. Login: `admin`; default web password: `ChangePortalPassword`.
6. Change the AP and web credentials in Settings. Restart after AP credential changes.

## Pages
- **Dashboard:** upstream STA status, IP/gateway/subnet/DNS, RSSI, AP details, clients, internet test, NAT status, system values.
- **WiFi Scan:** scan nearby networks and submit a manual connection. Captive-portal sign-in is not automatically bypassed.
- **Profiles:** save/update/delete up to 10 profiles. Profiles are stored in EEPROM; slot order is connection priority.
- **Settings:** AP SSID/password, web username/password, and optional open-network fallback.

## Serial commands
At 115200 baud, enter one command per line: `HELP`, `STATUS`, `SCAN`, `RECONNECT`.

## Important limitations and security
- Open-network fallback is optional and may connect to an untrusted public network. Use only if you accept this risk.
- NAT/NAPT depends on the selected ESP8266 Core/lwIP build and is not guaranteed by this source alone.
- Captive-portal login is not automated.
- The internet check is a simple TCP reachability test, not a complete internet-quality test.
- HTTP Basic authentication is not encrypted. Do not expose the portal to untrusted networks.
- Change default AP and web passwords. Do not publish personal Wi-Fi credentials.
- Notification contact fields are configuration only; built-in email/SMS delivery is not included.
- Blocklist functionality is not implemented in LITE.
