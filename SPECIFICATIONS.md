# Technical Specifications — ESP8266 Universal WiFi Gateway

**Firmware:** 3.2  
**Status:** Development / experimental; compile and hardware validation still required.

## Hardware target

| Component | Specification |
|---|---|
| MCU | ESP8266 |
| Development board | NodeMCU 1.0 (ESP-12E) |
| WiFi band | 2.4 GHz |
| Radio | Single radio, AP + STA mode |
| Programming | USB serial through development board |
| Power | USB supply appropriate for NodeMCU |
| External storage | Not required; settings use EEPROM emulation in onboard flash |

## Software target

| Item | Target |
|---|---|
| IDE | Arduino IDE |
| Arduino core | ESP8266 Arduino Core 3.1.2 |
| Board menu | NodeMCU 1.0 (ESP-12E Module) |
| Language | Arduino C++ |
| Serial | 115200 baud |
| Web server | ESP8266WebServer |
| Persistent configuration | EEPROM |
| Local name | esp-gateway.local (mDNS, if available) |
| Network forwarding | lwIP NAPT, if available in selected core configuration |

## Network architecture

- **Upstream STA:** Connects to an existing WiFi network.
- **Downstream AP:** Gateway creates a local WiFi network for client devices.
- **AP address:** 192.168.4.1 by default.
- **AP subnet:** 255.255.255.0 by default.
- **AP channel:** Configured initially as channel 6; AP and STA share the ESP8266 radio and channel behavior.
- **NAT/NAPT:** Intended to forward client traffic through the upstream connection; feature depends on compatible lwIP/core support and needs testing on target hardware.
- **First-time provisioning:** At least one existing WiFi profile must be configured in source code before initial upload. After connecting to the gateway AP and opening the web portal, additional profiles can be saved.

## Firmware features in v3.2

- AP + STA operation
- 10 stored WiFi profiles
- Automatic attempts to connect saved networks
- Optional open network fallback, selectable from web settings
- WiFi scan and manual upstream connection
- Web dashboard and Basic Authentication
- Save/update/delete profiles
- AP SSID and password configuration
- Web login credentials configuration
- System/network status output
- Periodic serial diagnostics every 15 seconds
- Serial command interface: HELP, STATUS, SCAN, RECONNECT
- NAT initialization attempt and state reporting
- mDNS service announcement when available

## Diagnostic information

Dashboard and Serial Monitor report the supported values including:

- STA connection state and SSID
- STA IP, gateway, subnet, DNS, RSSI, channel and MAC
- AP SSID, IP, gateway, subnet, MAC, channel and connected client count
- NAT initialization status and simple internet reachability check
- Free heap, CPU frequency, uptime and reset reason
- Flash size, sketch size and remaining sketch space
- Number of saved profiles and open-network fallback setting

The largest heap block, heap fragmentation, detailed stack metrics, per-client IP/MAC listing, and active MAC-blocking enforcement are not provided in this firmware release.

## Web portal

Portal address: **http://192.168.4.1/**  
Default AP SSID: **ESP-Gateway-Setup**  
Default AP password: **ChangeMe123**  
Default portal username: **admin**  
Default portal password: **ChangePortalPassword**

Change all default credentials before using the gateway outside a private test setup. The web portal uses unencrypted HTTP and Basic Authentication.

## Known limitations

- Firmware has not been compiled or tested on hardware as part of this repository update.
- Captive portal authentication is not automatically bypassed.
- Open WiFi fallback can be risky and should be disabled if not desired.
- NAT/NAPT compatibility depends on ESP8266 core and lwIP build configuration.
- ESP8266 has limited RAM, throughput, and one shared 2.4 GHz radio.
- Web portal reconnection/scanning may temporarily affect responsiveness.
- Notifications (email/SMS/webhook), MAC blocklist enforcement, and per-client details are not implemented.
- This is not a production-grade router/firewall replacement.

## Release verification checklist

- [ ] Compile using the intended ESP8266 core and board target
- [ ] First boot with one valid configured WiFi profile
- [ ] AP remains accessible while STA connects
- [ ] Web portal authentication
- [ ] WiFi scan and manual connect
- [ ] Save/update/delete profile and reboot to confirm persistence
- [ ] Add additional profiles from portal
- [ ] Open fallback on/off behavior
- [ ] AP client connects and receives network configuration
- [ ] NAT/NAPT forwarding test from AP client
- [ ] Serial commands and periodic AP/STA reporting
- [ ] Settings persistence after restart
