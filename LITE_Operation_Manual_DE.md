# ESP8266 Gateway LITE — Bedienungsanleitung (Deutsch)

## Hardware und Software
- Board: NodeMCU 1.0 / ESP-12E (ESP8266)
- ESP8266 Arduino Core: 3.1.2
- Serieller Monitor: 115200 Baud
- Firmware: LITE 3.2

## Erstinstallation
1. `ESP8266_Universal_Gateway.ino` in der Arduino IDE öffnen.
2. Im WLAN-Profilbereich `YOUR_HOME_WIFI` und `YOUR_WIFI_PASSWORD` durch ein WLAN ersetzen, das du benutzen darfst. Nicht genutzte Profilplätze leer lassen.
3. NodeMCU 1.0 (ESP-12E) auswählen, passende Flash-Einstellung setzen, kompilieren und hochladen. Diese Version wurde hier nicht lokal kompiliert oder am Gerät getestet.
4. Mit dem Gateway-AP verbinden. Standard-SSID: `ESP-Gateway-Setup`; Passwort: `ChangeMe123`.
5. `http://192.168.4.1` öffnen. Login: `admin`; Standard-Webpasswort: `ChangePortalPassword`.
6. AP- und Web-Zugangsdaten unter Settings ändern. Nach Änderungen der AP-Daten neu starten.

## Seiten
- **Dashboard:** STA-Verbindung, IP/Gateway/Subnetz/DNS, Signalstärke, AP-Informationen, Clientzahl, Internet-Test, NAT-Status und Systemwerte.
- **WiFi Scan:** WLANs scannen und manuelle Verbindung starten. Captive-Portal-Anmeldungen werden nicht automatisch umgangen.
- **Profiles:** bis zu 10 WLAN-Profile speichern, aktualisieren oder löschen. Speicherung in EEPROM; die Reihenfolge bestimmt die Verbindungspriorität.
- **Settings:** AP-SSID/-Passwort, Web-Benutzer/-Passwort und optionaler Fallback auf offene WLANs.

## Serielle Befehle
Bei 115200 Baud jeweils einen Befehl pro Zeile: `HELP`, `STATUS`, `SCAN`, `RECONNECT`.

## Einschränkungen und Sicherheit
- Der Fallback auf offene WLANs kann öffentliche, unsichere Netze verwenden. Nur aktivieren, wenn du dieses Risiko akzeptierst.
- NAT/NAPT hängt vom verwendeten ESP8266-Core-/lwIP-Build ab und ist nicht garantiert.
- Captive-Portal-Anmeldungen werden nicht automatisiert.
- Der Internet-Test ist nur eine einfache TCP-Erreichbarkeitsprüfung.
- HTTP Basic Auth verschlüsselt die Verbindung nicht. Webinterface nicht in untrusted Netzwerken freigeben.
- Standardpasswörter ändern. Keine persönlichen WLAN-Zugangsdaten veröffentlichen.
- E-Mail-/SMS-Felder sind nur Konfiguration; Versand ist nicht eingebaut.
- Eine aktive MAC-Blocklist ist in LITE nicht implementiert.
