# ESP8266 Gateway LITE — Technische Spezifikationen (Deutsch)

## Übersicht
Kompakte Firmware-Version 3.2 für NodeMCU 1.0 / ESP-12E. Enthält AP+STA-Gatewaybetrieb, Webportal, dauerhaft gespeicherte WLAN-Profile, grundlegende Diagnose und serielle Befehle.

## Zielplattform
| Merkmal | Spezifikation |
|---|---|
| MCU / Board | ESP8266; NodeMCU 1.0 (ESP-12E) |
| Core | ESP8266 Arduino Core 3.1.2 (Zielversion) |
| Seriell | 115200 Baud |
| Webserver | HTTP, Port 80 |
| AP-Adresse | 192.168.4.1 |
| WLAN-Profile | Bis zu 10; EEPROM-Speicherung |
| Profilpriorität | Reihenfolge der Slots |
| mDNS | esp-gateway.local |

## Funktionen
- Gleichzeitiger AP+STA-Modus
- Verbindung über gespeicherte Profile und optionaler Fallback auf offene WLANs
- WLAN-Scan und manuelle Verbindung
- Profile im Webportal hinzufügen, aktualisieren und löschen
- AP- und Portal-Zugangsdaten einstellbar
- Dashboard/Systemdiagnose: Heap, CPU MHz, Uptime, Flash-/Sketch-Werte, Resetgrund, Netzwerk-IP-Werte, RSSI, AP-Clients, Internet-Test und NAT-Status
- Serielle Befehle HELP, STATUS, SCAN, RECONNECT
- NAT/NAPT wird bei bestehender Upstream-Verbindung versucht

## Speicherung
WLAN-Profile und Gateway-Einstellungen werden im EEPROM gespeichert. Eine Blocklist-Speicherung gehört nicht zur LITE-Version.

## Einschränkungen
Captive-Portal-Automatisierung, eingebauter E-Mail-/SMS-Versand, wirksame MAC-Sperren, Auflistung einzelner Client-MAC/IP-Adressen und garantierter NAPT-Betrieb sind nicht enthalten. HTTP Basic Auth ist unverschlüsselt. Kompilier- und Hardwaretests stehen aus.
