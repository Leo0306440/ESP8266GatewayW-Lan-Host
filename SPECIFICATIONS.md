# Technical Specifications — ESP8266 Universal WiFi Gateway

## Project overview

A small WiFi gateway/repeater built around the ESP8266 NodeMCU board. It connects as a station to an upstream WiFi network and can simultaneously operate an access point for downstream devices. Internet forwarding is provided through NAT/NAPT when supported and enabled in the firmware.

**Status:** Development / experimental. This document describes the intended architecture and known project configuration. Verify implementation against the firmware release you are using.

## Hardware specifications

| Item | Specification |
|---|---|
| MCU / WiFi | ESP8266 |
| Board target | NodeMCU 1.0 (ESP-12E) |
| Radio | 2.4 GHz WiFi (single radio) |
| Modes | Station (STA), Access Point (AP), AP+STA |
| Programming interface | USB / serial via development board |
| Power | USB supply appropriate for the NodeMCU board |
| External storage | No required external storage; persistent storage may use onboard flash / LittleFS |

## Development environment

| Item | Target setting |
|---|---|
| IDE | Arduino IDE |
| ESP8266 Arduino Core | 3.1.2 |
| Board selection | NodeMCU 1.0 (ESP-12E Module) |
| Serial baud rate | 115200 |
| Firmware language | Arduino C++ |

## Network design

- **Upstream:** ESP8266 STA connects to a configured WiFi network.
- **Downstream:** ESP8266 AP provides a local network for user devices.
- **Forwarding:** NAT/NAPT is intended to share upstream connectivity with downstream clients.
- **Radio constraint:** AP and STA share the ESP8266's single radio; channel behavior and performance are constrained by the upstream network.
- **Initial provisioning:** At least one known, existing WiFi network with internet access must be configured for first startup. After connecting to that network and accessing the portal, users can add further network profiles.

## Intended features

- Up to 10 saved WiFi profiles (firmware/configuration dependent)
- Automatic upstream selection and fallback among configured profiles
- Optional open WiFi connection attempts
- Web configuration and status dashboard
- WiFi scanning and manual upstream connection
- System diagnostics and serial reporting
- AP client count reporting
- mDNS access (if enabled and available)
- Persistent settings using onboard flash/LittleFS (if implemented)
- Webhook notification framework (requires external service configuration)

## Monitoring / diagnostics

Depending on firmware build, monitoring may report:

- Free heap / RAM
- Largest free heap block and heap fragmentation only when supported by the core/build
- Stack availability (if supported)
- CPU frequency
- Uptime and reset reason
- STA connection state, SSID, IP, gateway, subnet, DNS, RSSI, channel and MAC
- Gateway AP SSID, IP, gateway, subnet, MAC, radio channel and connected-client count
- NAT/NAPT and internet-check status

Not all memory metrics are exposed by every ESP8266 Arduino Core build. The firmware should omit unsupported metrics rather than call unavailable APIs.

## Web portal

Typical portal access address: **http://192.168.4.1/** when connected to the gateway AP. mDNS may provide **http://esp-gateway.local/** when enabled and resolvable on the client device.

Portal features and authentication depend on firmware configuration. AP SSID/password and portal username/password should be changed from example values before public deployment.

## Known limitations and cautions

- ESP8266 has constrained RAM, processing power, and a single 2.4 GHz radio.
- WiFi scans and reconnect attempts can disrupt responsiveness.
- Captive-portal login support is not universal; public networks requiring browser-based authentication may not be connectable automatically.
- NAT/NAPT availability is dependent on the selected ESP8266 core and firmware integration.
- Webhook notification support is not itself an email/SMS delivery provider.
- A stored MAC blocklist must not be assumed to enforce blocking unless firmware enforcement is implemented and tested.
- This is an experimental gateway project and should not be used as the sole security boundary for a network.

## Verification checklist

Before considering a release stable, test on the target NodeMCU:

- [ ] Compile using the specified board and ESP8266 core
- [ ] First boot with one configured working upstream network
- [ ] Gateway AP remains available while STA connects
- [ ] Portal login and WiFi scan
- [ ] Add/save a second WiFi profile
- [ ] Manual connection and automatic fallback
- [ ] Downstream client obtains an address
- [ ] NAT/NAPT internet access from a downstream client
- [ ] Serial diagnostics and periodic status output
- [ ] Reboot and confirm saved settings persist
- [ ] Verify all advertised management/security features actually work

## Versioning

Keep this document aligned with the firmware release. Firmware changes should be tested on real hardware and reflected in the README and specifications before being marked stable.
