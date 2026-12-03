#pragma once
#include <Arduino.h>
// Serial0 = UART0. Zonder USB-CDC-on-boot (zoals bij dit board) heet UART0 'Serial' en bestaat Serial0 niet.
#if !ARDUINO_USB_CDC_ON_BOOT
#define Serial0 Serial
#endif
// Alle pinnen en instellingen op één plek. Pinnen volgens LineFollower Elektrisch.pdf.
// Vermijd GPIO33-37: die zijn bezet door de octale PSRAM op de N16R8.
namespace Config {
// --- DRV8833 ---
constexpr int IN1=41, IN2=40, IN3=39, IN4=38, SLEEP=42;   // motor A (links) = IN1/IN2, motor B (rechts) = IN3/IN4
constexpr int FAULT=1;               // nFAULT (open-drain, actief laag); -1 = niet aangesloten
constexpr bool INVERT_LEFT=false;    // zet op true als motor A achteruit draait bij een positieve snelheid
constexpr bool INVERT_RIGHT=false;
constexpr bool SLOW_DECAY=true;      // true = remmen tijdens PWM-uit (lineairder), false = vrijloop
constexpr uint32_t PWM_FREQ=20000;   // Hz, boven het hoorbare bereik
constexpr int MIN_PWM=40;            // N20 draait niet onder deze duty (0..255), afstellen

// --- Bediening ---
// GPIO46 is een strapping-pin (standaard pull-down); LED + 1 kΩ naar GND houdt hem laag, dus veilig.
constexpr int LED_FAULT=46, LED_BUSY=8;
// START actief laag (INPUT_PULLUP). GPIO45 is een strapping-pin (VDD_SPI, standaard pull-down = 3,3 V):
// de knop mag enkel naar GND trekken, dus GEEN externe pull-up op deze pin plaatsen.
constexpr int START=45;
constexpr unsigned long DEBOUNCE_MS=30;

// --- QTR-8A (index 0 = meest linkse sensor) ---
constexpr int SENSOR_COUNT=8;
// QTR LED1..LED8. GPIO15-18 zijn ADC2: niet bruikbaar zolang Wi-Fi actief is.
// Draai de volgorde om als LED1 rechts zit (controleer met 'pos' in de seriële monitor).
constexpr int SENSOR_PINS[SENSOR_COUNT]={18,17,16,15,7,6,5,4};
constexpr bool LINE_IS_HIGH=true;    // zwarte lijn op witte ondergrond geeft een hoge spanning
constexpr int MIN_CONTRAST=200;      // minimaal verschil (ruwe ADC) tussen lijn en ondergrond per sensor
constexpr int NOISE_FLOOR=50;        // genormaliseerde waarden (0..1000) hieronder tellen niet mee
constexpr int LINE_THRESHOLD=300;    // minstens één sensor moet hierboven zitten, anders is de lijn kwijt

// --- Kalibratie ---
constexpr unsigned long CAL_MS=3000; // robot draait heen en weer over de lijn
constexpr int CAL_SPEED=80;

// --- Regeling ---
constexpr int BASE_SPEED=100;
constexpr float KP=20, KI=0, KD=0;
constexpr float MAX_CORRECTION=200;  // begrenzing van de PID-uitgang
constexpr float I_LIMIT=10;          // begrenzing van de integraal
constexpr float D_FILTER=0.3f;       // laagdoorlaatfilter op de D-term (0..1, 1 = geen filter)
constexpr unsigned long LOOP_MS=5;   // regelperiode
constexpr int SEARCH_SPEED=120;      // draaisnelheid bij het zoeken naar de lijn
constexpr unsigned long LOST_TIMEOUT_MS=500;

// LET OP: snelheden, PID, MIN_PWM, kalibratie- en zoekinstellingen hierboven zijn STANDAARDWAARDEN.
// Ze zijn live aan te passen via Bluetooth/serieel ('set kp 18') en met 'save' in flash te bewaren;
// bewaarde waarden gaan voor. 'defaults' + 'save' zet ze terug op deze waarden.

// --- Bluetooth (BLE, Nordic UART Service) ---
constexpr bool BLUETOOTH=true;
constexpr const char* BLE_NAME="LineFollower";
// Opgelet: GPIO15-18 (sensoren) zitten op ADC2. Gedragen de sensorwaarden zich vreemd met Bluetooth aan,
// zet dan BLUETOOTH=false om te testen.

// --- Debug / test ---
constexpr bool SERIAL_DEBUG=true;    // standaard: sensorwaarden printen (niet tijdens het rijden); 'debug on|off'
constexpr int TEST_SPEED=150;
constexpr bool HARDWARE_TEST=true;   // false = rijmodus
}
