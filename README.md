# ESP8266 Universal Gateway

This repository is organized into two firmware variants:

- **LITE** — compact firmware; source: `ESP8266_Universal_Gateway.ino` (root).
- **FULL** — based on the original longer V3.1 sketch, retaining the broader system monitor, LittleFS blocklist storage, webhook framework, and expanded portal.

## Documentation / Dokumentation

### LITE
- [Operation Manual (English)](LITE_Operation_Manual_EN.md)
- [Bedienungsanleitung (Deutsch)](LITE_Operation_Manual_DE.md)
- [Specifications (English)](LITE_Specifications_EN.md)
- [Technische Spezifikationen (Deutsch)](LITE_Specifications_DE.md)

### FULL
- [Operation Manual (English)](FULL_Operation_Manual_EN.md)
- [Bedienungsanleitung (Deutsch)](FULL_Operation_Manual_DE.md)
- [Specifications (English)](FULL_Specifications_EN.md)
- [Technische Spezifikationen (Deutsch)](FULL_Specifications_DE.md)

## Security

All Wi-Fi/contact details must be placeholders in public repository code. Replace credentials locally before compiling. Change default portal passwords. HTTP Basic Authentication is not encrypted, and public/open Wi-Fi use has security risks.

## Verification

The sketches are not compiled or hardware-tested in this environment. NAT/NAPT support is core/lwIP-dependent. Captive portal sign-in automation is not implemented. See the variant-specific documents for feature limitations.

---

# Deutsch

Das Repository enthält zwei Firmware-Varianten:

- **LITE** — kompakte Firmware; Quellcode: `ESP8266_Universal_Gateway.ino` im Root.
- **FULL** — basiert auf dem ursprünglichen umfangreichen V3.1-Sketch und behält den erweiterten Systemmonitor, LittleFS-Blocklist-Speicher, Webhook-Grundgerüst und umfangreichere Webseiten bei.

Die Anleitungen und Spezifikationen für beide Versionen sind jeweils auf Englisch und Deutsch verlinkt.

**Sicherheit:** In öffentlichen Repositorys nur Platzhalter für WLAN- und Kontaktdaten verwenden. Zugangsdaten vor dem Kompilieren lokal eintragen und Standardpasswörter ändern. HTTP Basic Auth ist nicht verschlüsselt.

**Teststatus:** Beide Sketches sind hier nicht kompiliert oder am Gerät getestet. NAT/NAPT hängt vom Core/lwIP ab; Captive-Portal-Anmeldungen werden nicht automatisiert.
