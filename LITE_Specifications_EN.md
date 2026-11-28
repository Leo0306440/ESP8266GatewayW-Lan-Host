# ESP8266 Gateway LITE — Specifications (English)

## Overview
Compact firmware release 3.2 for NodeMCU 1.0 / ESP-12E. Provides AP+STA gateway setup, a web portal, persistent Wi-Fi profiles, basic diagnostics and serial commands.

## Target
| Item | Specification |
|---|---|
| MCU / board | ESP8266; NodeMCU 1.0 (ESP-12E) |
| Core | ESP8266 Arduino Core 3.1.2 (target) |
| Serial | 115200 baud |
| Web server | HTTP, port 80 |
| AP address | 192.168.4.1 |
| Wi-Fi profiles | Up to 10; EEPROM persistence |
| Profile priority | Slot order |
| mDNS | esp-gateway.local |

## Included features
- Simultaneous AP+STA mode
- Profile-based upstream connection and optional open-network fallback
- Wi-Fi scan and manual connection
- Profile add/update/delete through portal
- AP and portal credential configuration
- Dashboard and system diagnostics: heap, CPU MHz, uptime, flash/sketch information, reset reason, network IP details, RSSI, AP clients, internet test and NAT state
- Serial commands HELP, STATUS, SCAN, RECONNECT
- NAT/NAPT initialization attempted when upstream is connected

## Storage
Wi-Fi profiles and gateway settings are stored in EEPROM. Blocklist storage is not part of this LITE release.

## Limitations
Captive portal automation, built-in email/SMS, enforced MAC blocking, per-client MAC/IP enumeration, and guaranteed NAPT operation are not provided. HTTP Basic authentication is not encrypted. Compile and hardware verification are outstanding.
