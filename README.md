# ESP8266 Universal WiFi Gateway

A NodeMCU ESP8266-based WiFi gateway/repeater project. It is designed to connect to an upstream WiFi network and provide a separate access point for local devices, with a web dashboard for configuration and diagnostics.

> **Project status:** Development project. Feature availability and reliability depend on the exact firmware revision and ESP8266 core version. Not every feature described as planned or supported has been verified on every setup.

## Features

- Station (STA) + Access Point (AP) operation
- Up to 10 configurable WiFi profiles with automatic connection/fallback
- Optional open-network scanning and connection (networks requiring captive-portal sign-in may need manual interaction and may not be usable)
- Gateway access point for local devices
- NAT/NAPT internet forwarding (depends on ESP8266 core/build support)
- Web dashboard and configuration portal
- WiFi scanning and manual upstream connection
- System diagnostics: heap/free memory, uptime, CPU frequency, reset information, WiFi status/RSSI and network details, where supported by the firmware
- Serial status output and diagnostic commands
- Optional webhook-based notification framework (requires an external service and configuration)
- LittleFS-based persistent settings (where implemented by the firmware)

## Hardware

- NodeMCU 1.0 / ESP-12E ESP8266 development board
- USB cable and a computer for programming
- Stable USB power supply
- Upstream WiFi network for initial setup

## Software

- Arduino IDE
- ESP8266 Arduino Core **3.1.2** (the version used for development)
- Board: **NodeMCU 1.0 (ESP-12E Module)**

Install/select the ESP8266 board package using the Arduino IDE Boards Manager. Select the NodeMCU 1.0 (ESP-12E Module) board, the correct COM port, and the core version used by this project.

## First-time setup (important)

**For the first startup, configure at least one existing WiFi network that the gateway can connect to and that already provides internet access.** The first network is needed to bring the gateway online and access its configuration portal reliably.

1. Open the firmware source in Arduino IDE.
2. Locate the WiFi profile/configuration section.
3. Enter at least one existing WiFi network's SSID and password. Use placeholders only when sharing the source publicly; never commit personal credentials.
4. Verify the sketch and upload it to the NodeMCU.
5. Open Serial Monitor at **115200 baud** and wait for startup/status messages.
6. Connect your computer or phone to the gateway's own access point. The AP name and password are defined in the firmware configuration; use the values configured in your copy.
7. Open the gateway web page. The default local address is typically **http://192.168.4.1/**. If enabled and available, mDNS may also resolve as **http://esp-gateway.local/**.
8. Sign in if the firmware's web authentication is enabled. Use the credentials configured in the sketch.
9. Use the WiFi scan/manual-connect page to find and add further networks. Save profiles and set priorities as available in your firmware.
10. After adding networks, test reconnect/fallback behavior and internet access through the gateway.

## Operating the web interface

Depending on the firmware build, the portal may provide:

- Dashboard with upstream connection and gateway AP status
- WiFi scanner and manual connection form
- Saved WiFi profiles and priority/fallback behavior
- System information and memory diagnostics
- AP client count
- Network and NAT status
- Notification/webhook settings

Names, menu locations, and available controls may differ between revisions.

## Serial monitor

Use **115200 baud**. Serial diagnostics are intended to show connection and system state and help troubleshooting. The firmware may also accept commands such as `STATUS`, `SCAN`, `RECON`, and `HELP`; command availability depends on the version.

## Troubleshooting

- **Cannot access the portal:** Confirm you are connected to the gateway's AP, then try `http://192.168.4.1/`. Temporarily disable mobile data/VPN if the phone switches away from the AP.
- **No internet through the gateway:** Confirm the upstream network works, verify the upstream connection in the dashboard/Serial Monitor, and check NAT/NAPT status. NAT support depends on the installed core/firmware.
- **First setup fails:** Ensure at least one configured existing WiFi network is available and its SSID/password are correct.
- **Network asks for a login page:** Captive portals are not universally supported. Some public/hotel networks require a browser login and may not be usable as an automatic upstream.
- **WiFi reconnects slowly:** The ESP8266 has limited resources; scans and reconnect attempts can temporarily interrupt the web interface.
- **Compilation errors:** Use the ESP8266 Arduino Core version specified above and verify the selected NodeMCU board. Report the full compiler output and firmware version.

## Security and limitations

- Use strong AP and portal credentials; change any default credentials before deployment.
- Do not publish personal WiFi SSIDs/passwords, notification credentials, or other secrets.
- Open WiFi does not mean bypassing access controls. Captive portal or other authentication requirements must be handled legitimately and may not be compatible.
- The ESP8266 has limited RAM and only one 2.4 GHz WiFi radio. AP and STA operation share radio/channel constraints.
- A MAC-address blocklist interface, if present, should not be assumed to actively disconnect or prevent devices unless enforcement is confirmed in the firmware.
- Webhook notifications require an external provider and configuration. They are not automatically a working email or SMS service.
- The gateway is not a replacement for a secure commercial router/firewall.

## Files

- `ESP8266_Universal_Gateway.ino` — firmware source (to be added/updated)
- `README.md` — installation and user guide
- `SPECIFICATIONS.md` — technical overview and limitations

## License

See [LICENSE](LICENSE).
