# ESP8266 Gateway FULL — Specifications (English)

## Overview
Full-feature source based on the user's original V3.1 sketch, with original broad feature set retained and sensitive Wi-Fi/contact values replaced by placeholders. Target board NodeMCU 1.0 (ESP-12E), ESP8266 Core 3.1.2, 115200 baud.

## Features present in source
- 10 compile-time Wi-Fi profiles
- Automatic connection attempts in profile order
- Optional open Wi-Fi fallback
- AP+STA mode and AP configuration
- NAT/NAPT setup calls
- Web portal with Dashboard, System, WiFi, Scan, Devices and Blocklist pages
- Manual connection status monitoring
- System monitor: free heap, largest block/fragmentation when UMM_INFO available, free stack, CPU clock, chip/flash IDs, configured/physical flash, sketch/free sketch, reset reason/info, uptime and LittleFS usage
- LittleFS blocklist persistence for up to 30 MAC addresses (storage only; enforcement absent)
- Webhook request framework; TLS certificate validation disabled in source
- mDNS host name
- Serial status for STA and AP, periodic output, commands HELP/STATUS/SCAN/RECON

## Interfaces and target configuration
| Item | Target / behavior |
|---|---|
| Board | NodeMCU 1.0 (ESP-12E) |
| ESP8266 Core | 3.1.2 target |
| Serial | 115200 baud |
| Web | HTTP server, port 80 |
| AP address | 192.168.4.1 |
| Profiles | 10 source-defined profiles |
| Blocklist capacity | 30 MAC entries |
| Filesystem | LittleFS |
| mDNS | esp-gateway.local |

## Not implemented / not guaranteed
MAC enforcement, detailed client IP/MAC enumeration, universal captive portal automation, direct email/SMS delivery, verified NAPT functionality, compile success and hardware behavior are not guaranteed. The original source includes potentially blocking Wi-Fi connection loops. Review and test before deployment.
