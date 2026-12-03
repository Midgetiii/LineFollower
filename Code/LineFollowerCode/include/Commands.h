#pragma once
#include <Arduino.h>
class SensorArray;
// Tekstcommando's, zelfde voor Bluetooth en USB-serieel. Typ 'help' voor de lijst.
namespace Commands {
enum class Action { NONE, START, STOP, CALIBRATE };
Action handle(String line,SensorArray& sensors);   // acties die de toestandsmachine moet uitvoeren
}
