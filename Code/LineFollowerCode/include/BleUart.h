#pragma once
#include <Arduino.h>
// Bluetooth LE seriële verbinding (Nordic UART Service), want de ESP32-S3 heeft geen klassieke Bluetooth.
// Te gebruiken met bv. de app "Serial Bluetooth Terminal" (Android) of "nRF Connect".
namespace BleUart {
void begin(const char* name);
void loop();                          // verstuurt gebufferde tekst; aanroepen vanuit loop()
bool connected();
void write(const uint8_t* data,size_t len);
bool readLine(String& line);          // true als er een volledige regel ontvangen is
}
