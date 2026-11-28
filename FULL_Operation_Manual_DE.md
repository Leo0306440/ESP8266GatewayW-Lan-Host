# ESP8266 Gateway FULL — Bedienungsanleitung (Deutsch)

## Zielplattform und Vorbereitung
- NodeMCU 1.0 / ESP-12E, ESP8266 Arduino Core 3.1.2 als Ziel, seriell 115200 Baud.
- Verwende den separaten FULL-Sketch, nicht den LITE-Sketch.
- Ersetze sämtliche WLAN-Profil-Platzhalter durch Zugangsdaten von Netzen, die du verwenden darfst. AP-/Web-Zugangsdaten und Kontakt-Platzhalter ebenfalls ersetzen. Keine Geheimnisse committen.
- Der Sketch wurde hier nicht lokal kompiliert oder am Hardwaregerät getestet.

## Erster Start
1. FULL-Sketch in der Arduino IDE öffnen.
2. Die 10 Profileinträge bearbeiten; SSIDs und Passwörter sind Platzhalter.
3. AP- und Webpasswort durch starke, eigene Werte ersetzen. Das AP-Passwort muss mindestens 8 Zeichen haben.
4. NodeMCU 1.0 (ESP-12E) wählen, Flash-Layout konfigurieren, kompilieren und hochladen.
5. Mit dem Gateway-AP verbinden und `http://192.168.4.1` öffnen. Standard-AP-Name im FULL-Sketch: `ESP8266-Gateway`; das Passwort ist ein Platzhalter und muss geändert werden.
6. Mit den eingestellten Web-Zugangsdaten anmelden.

## Webseiten
- **Dashboard:** STA- und AP-Details, Clientzahl, Internet-/NAT-Status und Uptime.
- **System:** Heap, CPU, Stack, Chip-/Flash-ID und -Größen, Sketch-/Freispeicher, Reset-Informationen, Uptime und LittleFS-Werte (falls gemountet).
- **WiFi:** manuelle SSID-/Passwortverbindung; bei offenem WLAN Passwort leer lassen.
- **Scan:** WLAN-Liste mit Signal, Sicherheit und Kanal.
- **Devices:** AP-Clientzahl; einzelne Clients werden nicht aufgelistet.
- **Blocklist:** MAC-Adressen hinzufügen/entfernen. Speicherung in LittleFS, aber keine Durchsetzung der Sperre.

## Serielle Befehle
Bei 115200 Baud: `HELP`, `STATUS`, `SCAN`, `RECON`.

## Einschränkungen und Sicherheit
- Der Fallback auf offene WLANs wird im Quellcode eingestellt; offene Netze können unsicher sein.
- Captive-Portal-Anmeldungen werden nicht automatisch erledigt.
- Die Blocklist speichert nur Adressen und blockiert keine Geräte.
- E-Mail/SMS/Webhook sind kein vollständiger Benachrichtigungsdienst. Webhook ist ein Grundgerüst; TLS verwendet im gelieferten Quellcode unsichere Zertifikatsprüfung.
- NAT/NAPT-APIs hängen von ESP8266-Core-/lwIP-Konfiguration ab.
- Basic Auth über HTTP ist unverschlüsselt.
- Platzhalter und Standardpasswörter ändern; keine echten WLAN-/Kontaktdaten teilen.
