# ESP8266 Universal Gateway

Two independently flashable Arduino firmware sketches are provided:

- **LITE V3.2**: compact firmware — [open sketch](LITE/ESP8266_Gateway_LITE/ESP8266_Gateway_LITE.ino)
- **FULL V3.1**: extended firmware — [open sketch](FULL/ESP8266_Gateway_FULL/ESP8266_Gateway_FULL.ino)

Both target NodeMCU 1.0 (ESP-12E) with ESP8266 Arduino Core 3.1.2. The full English configuration section is located at the top of each sketch.

## Documentation

### LITE
- [Operation Manual EN](LITE_Operation_Manual_EN.md)
- [Operation Manual DE](LITE_Operation_Manual_DE.md)
- [Specifications EN](LITE_Specifications_EN.md)
- [Specifications DE](LITE_Specifications_DE.md)

### FULL
- [Operation Manual EN](FULL_Operation_Manual_EN.md)
- [Operation Manual DE](FULL_Operation_Manual_DE.md)
- [Specifications EN](FULL_Specifications_EN.md)
- [Specifications DE](FULL_Specifications_DE.md)

## Arduino IDE
Open each `.ino` file from its matching sketch folder. Do not mix the firmware variants.

## Security and verification
Use placeholders in public Git. Enter real WiFi credentials, webhook URLs, and contact details locally, not in public commits. Change default portal passwords. HTTP Basic Authentication is not encrypted. Captive portal login is not automated. NAT/NAPT depends on ESP8266 core/lwIP support. Neither sketch has been compiled or hardware-tested here.
