# ESP8266 Gateway FULL — Technische Spezifikationen (Deutsch)

## Übersicht
Vollständige Quellcode-Version auf Basis des ursprünglichen V3.1-Sketches. Der breite ursprüngliche Funktionsumfang bleibt erhalten; persönliche WLAN-/Kontaktwerte wurden durch Platzhalter ersetzt. Ziel: NodeMCU 1.0 (ESP-12E), ESP8266 Core 3.1.2, 115200 Baud.

## Funktionen im Quellcode
- 10 WLAN-Profile im Quellcode
- Automatische Verbindungsversuche in Profilreihenfolge
- Optionaler Fallback auf offene WLANs
- AP+STA-Modus und AP-Konfiguration
- NAT/NAPT-Aufrufe
- Webportal mit Dashboard, System, WiFi, Scan, Devices und Blocklist
- Statusüberwachung manueller Verbindung
- Systemmonitor: freier Heap, größter Block/Fragmentierung bei UMM_INFO, freier Stack, CPU-Takt, Chip-/Flash-IDs, konfigurierte/physische Flashgröße, Sketch-/Freisketchspeicher, Resetgrund/-info, Uptime und LittleFS-Nutzung
- LittleFS-Blocklist mit Speicherung bis zu 30 MAC-Adressen (nur Speicherung, keine Durchsetzung)
- Webhook-Grundgerüst; TLS-Zertifikatsprüfung im Quellcode deaktiviert
- mDNS
- Serielle Statusausgabe für STA und AP, periodisch, Befehle HELP/STATUS/SCAN/RECON

## Schnittstellen und Zielkonfiguration
| Merkmal | Ziel / Verhalten |
|---|---|
| Board | NodeMCU 1.0 (ESP-12E) |
| ESP8266 Core | 3.1.2 Zielversion |
| Seriell | 115200 Baud |
| Web | HTTP-Server, Port 80 |
| AP-Adresse | 192.168.4.1 |
| Profile | 10 Profile im Sketch |
| Blocklist-Kapazität | 30 MAC-Einträge |
| Dateisystem | LittleFS |
| mDNS | esp-gateway.local |

## Nicht implementiert / nicht garantiert
MAC-Sperrdurchsetzung, detaillierte Client-IP-/MAC-Auflistung, universelle Captive-Portal-Automatisierung, direkter E-Mail-/SMS-Versand, verifizierter NAPT-Betrieb, erfolgreicher Kompiliervorgang und Hardwareverhalten sind nicht garantiert. Der Originalcode enthält potenziell blockierende WLAN-Verbindungsschleifen. Vor Einsatz prüfen und testen.
