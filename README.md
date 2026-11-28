# ESP8266 Universal WiFi Gateway

A NodeMCU ESP8266-based WiFi gateway/repeater. The device connects to an upstream WiFi network and provides its own access point for downstream devices. A web portal is included for setup, saved WiFi profiles, manual connections, and diagnostics.

**Status:** Development / experimental. This firmware has not been compiled or hardware-verified in this repository environment. Please verify it in Arduino IDE before flashing.

## Features

- STA + AP simultaneous WiFi mode
- Up to 10 saved WiFi profiles stored in EEPROM
- Automatic attempts to connect to saved profiles
- Optional open-network fallback (can be disabled in the web settings)
- Gateway AP remains available during upstream connection attempts
- Web dashboard with STA and AP information
- WiFi scanning and manual connection
- Add/update/delete saved profiles
- System diagnostics: free heap, CPU MHz, uptime, reset reason, flash/sketch information
- STA network diagnostics: SSID, IP, gateway, subnet, DNS, RSSI, channel and MAC
- AP diagnostics: SSID, IP, subnet, MAC, channel and connected-client count
- NAT/NAPT internet forwarding (depends on selected ESP8266 core/lwIP build support)
- Serial commands: `HELP`, `STATUS`, `SCAN`, `RECONNECT`
- mDNS hostname: `esp-gateway.local` (when mDNS is available)

**Not implemented in this release:** active MAC blocking, email/SMS delivery, notification/webhook sending, per-client IP/MAC listing, captive-portal bypass. Contact information or notifications should not be assumed to work unless a future firmware adds a provider integration.

## Hardware

- NodeMCU 1.0 / ESP-12E ESP8266 development board
- USB cable and computer
- Stable USB power supply
- An existing WiFi network with internet access for initial configuration

## Software / Arduino IDE

- Arduino IDE
- ESP8266 Arduino Core **3.1.2** target
- Board: **NodeMCU 1.0 (ESP-12E Module)**
- Serial Monitor: **115200 baud**

Install the ESP8266 board package using Boards Manager. Select the NodeMCU 1.0 (ESP-12E Module), the correct COM port, and the ESP8266 core version 3.1.2. If the NAT/lwIP menu is present, choose a compatible lwIP variant with NAPT support (the project target is commonly configured with **lwIP v2 Higher Bandwidth**; menu options vary by package build).

## First start — requires an existing WiFi network

**For the first startup, configure at least one existing WiFi network that is already available and provides internet access.** Enter its SSID and password in the first profile in the firmware source before uploading. The example values `YOUR_HOME_WIFI` and `YOUR_WIFI_PASSWORD` are placeholders and must be replaced.

1. Download `ESP8266_Universal_Gateway.ino` and open it in Arduino IDE.
2. In the first-boot profile list near the top, replace `YOUR_HOME_WIFI` and `YOUR_WIFI_PASSWORD` with an existing WiFi network's credentials. Do not commit real passwords to a public repository.
3. Verify/compile the sketch and upload it to your NodeMCU.
4. Open Serial Monitor at **115200 baud** and watch the startup messages.
5. The gateway also starts its own access point: default SSID **ESP-Gateway-Setup**, password **ChangeMe123** (change these in the firmware/settings; change default credentials before deployment).
6. Connect your PC or phone to this AP. If the device warns that the WiFi has no internet, stay connected to it.
7. Open **http://192.168.4.1/** in your browser.
8. The web portal uses HTTP Basic Authentication. Default username **admin**, password **ChangePortalPassword**. Change these credentials in Settings.
9. Open **WiFi Scan** to see networks or manually enter an SSID/password and attempt a connection.
10. Open **Profiles** to save additional networks (up to 10 total). Profiles are tried in slot order. Use the open-network checkbox only for networks that are genuinely open and accessible.
11. Open **Settings** to rename the AP, change its password and web login, and enable/disable automatic open-network fallback.
12. Test connecting a client device to the gateway AP and check its internet access. NAT/NAPT support varies with core/build and should be confirmed on your hardware.

## Web portal pages

- **Dashboard:** Upstream STA information, gateway AP information, client count, NAT/internet status, memory, uptime, CPU, flash and reset information.
- **WiFi Scan:** Scan nearby networks and manually attempt a connection.
- **Profiles:** Add/update or remove saved upstream network profiles.
- **Settings:** Change AP SSID/password and portal username/password; toggle open-network fallback.

## Serial monitor commands

Set the Serial Monitor to **115200 baud**. Enter one command per line:

| Command | Action |
|---|---|
| `HELP` | List commands |
| `STATUS` | Print detailed STA/AP/system status |
| `SCAN` | Scan and print nearby networks |
| `RECONNECT` | Retry saved networks, then optional open-network fallback |

Status details are printed automatically every 15 seconds.

## Troubleshooting

- **Portal won't open:** Connect to the gateway AP and enter `http://192.168.4.1/`. Avoid switching to mobile data or another WiFi network while accessing it.
- **Authentication prompt:** Use the configured web username and password. Change the defaults.
- **No upstream connection:** Verify at least one saved profile is correct and within range. The first boot profile is configured in the sketch.
- **No downstream internet:** Check upstream status and NAT status on the dashboard/Serial Monitor. NAPT depends on the core's lwIP configuration.
- **Public WiFi asks for a login page:** Captive portal sign-in is not bypassed automatically; some networks cannot be used with this gateway.
- **Slow reconnect:** Reconnection attempts may temporarily delay web service because connection attempts and scans are resource-intensive.
- **Compile errors:** Confirm board and core selections, then share the complete compiler error log and line number.

## Security / limitations

- Change default AP and web login credentials before use.
- Do not commit private WiFi credentials, passwords, phone numbers, or email addresses.
- Open-network fallback may connect to an unsecured network. Use only networks you are permitted to use.
- Captive portals, vouchers, SMS logins and other access controls are not bypassed.
- ESP8266 has limited RAM and a single 2.4 GHz radio; AP and STA share radio/channel constraints.
- NAT/NAPT is not guaranteed in every ESP8266 core configuration.
- The web interface uses HTTP and Basic Authentication; it is not encrypted. Do not use it over untrusted networks.
- This project is experimental and should not be used as the sole security boundary for a network.

## Repository files

- `ESP8266_Universal_Gateway.ino` — firmware source
- `README.md` — setup and operating guide
- `SPECIFICATIONS.md` — technical specifications and known limitations

## License

See [LICENSE](LICENSE).
