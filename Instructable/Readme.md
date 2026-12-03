# Instructable

Bouwhandleiding voor de LineFollower: een lijnvolgende robot met een ESP32-S3, een DRV8833-motordriver, twee N20-motoren en een QTR-8A-lijnsensor.

Benodigd gereedschap: soldeerbout en soldeertin, kniptang, striptang, krimpkous, multimeter, 3D-printer, USB-kabel en een pc met VS Code + PlatformIO.

### stap 1: onderdelen bestellen
Bestel alle onderdelen uit de [bill of materials](../Bill%20of%20materials/Readme.md). Leg alles klaar en controleer of niets ontbreekt.

### stap 2: onderdelen 3D-printen
Print de onderdelen uit de map [Technische tekeningen/Mechanisch](../Technische%20tekeningen/Mechanisch):

| Bestand | Onderdeel | Aantal |
|---|---|:---:|
| [BaseFrame.STL](../Technische%20tekeningen/Mechanisch/BaseFrame.STL) | grondplaat van het chassis | 1 |
| [HatFrame.STL](../Technische%20tekeningen/Mechanisch/HatFrame.STL) | bovenframe | 1 |
| [MotorHolder.STL](../Technische%20tekeningen/Mechanisch/MotorHolder.STL) | houder voor één N20-motor | 2 |
| [Glider.STL](../Technische%20tekeningen/Mechanisch/Glider.STL) | glijpunt: het derde steunpunt naast de twee wielen | 1 |
| [BatteryHolder.STL](../Technische%20tekeningen/Mechanisch/BatteryHolder.STL) | houder voor één LiPo-cel | 2 |

Bekijk in de assemblage ([LineFollower Mechanisch.EASM](../Technische%20tekeningen/Mechanisch/LineFollower%20Mechanisch.EASM), te openen met eDrawings of SolidWorks) hoe alles samenkomt.
- PLA volstaat. Een laaghoogte van 0,4 mm en 20 % infill zijn een goed vertrekpunt.
- Verwijder na het printen alle support en controleer of de motoren en de print goed passen.

### stap 3: modules op de prototype-print solderen
Soldeer female pin headers op de prototype-print (90 × 70 mm) voor het ESP32-S3-breakout board, de DRV8833 en de QTR-8A. Zo kun je elke module later nog uitnemen of vervangen.
- Soldeer ook de schuifschakelaar (SW1), de drukknop (SW2), de twee LED's (D1, D2) en de twee weerstanden van 1 kΩ (R1, R2).
- Soldeer de male pin headers op de modules zelf als die er nog niet op zitten.
- Prik het ESP32-S3-board in het breakout board.

### stap 4: verbindingen solderen
Soldeer de verbindingen volgens het [elektrisch schema](../Technische%20tekeningen/LineFollower%20Elektrisch.pdf):

| Van | Naar |
|---|---|:---:|
| DRV8833 IN1 / IN2 / IN3 / IN4 | GPIO41 / GPIO40 / GPIO39 / GPIO38 |
| DRV8833 SLEEP | GPIO42 |
| DRV8833 FAULT | GPIO1 |
| DRV8833 OUT1 / OUT2 | motor A (links) |
| DRV8833 OUT3 / OUT4 | motor B (rechts) |
| DRV8833 VCC (VM) | batterij + (na de schakelaar) |
| QTR-8A LED1 … LED8 | GPIO18, 17, 16, 15, 7, 6, 5, 4 |
| QTR-8A VCC en LEDON | 3V3 |
| Start/Stop-knop | GPIO45 en GND |
| Driver Fault-LED (+ 1 kΩ) | GPIO46 → LED → GND |
| Busy-LED (+ 1 kΩ) | GPIO8 → LED → GND |

Let op:
- Verbind **alle GND's** met elkaar (batterij, breakout board, DRV8833 en QTR-8A). Zonder gemeenschappelijke massa reageert de motordriver niet.
- Plaats **geen externe pull-up** op GPIO45 of GPIO46. Dat zijn strapping-pinnen en dan kan de ESP32-S3 niet meer opstarten.
- De QTR-8A werkt op 3,3 V. Voor fellere IR-LED's mag je de twee "3.3V BYPASS"-pads van de sensor kortsluiten. Doe dat **nooit** als de sensor op 5 V werkt.
- Controleer na het solderen met de multimeter op kortsluiting, vooral tussen de voeding en GND.

### stap 5: chassis, motoren en wielen monteren
1. Bevestig elke N20-motor met een eigen MotorHolder op de BaseFrame. Een druppel secondelijm geeft extra stevigheid.
2. Druk de Pololu-wielen op de D-assen van de motoren.
3. Monteer de Glider op de BaseFrame. Zo staat de robot stabiel op drie punten: de twee wielen en de Glider.
4. Monteer de HatFrame op de BaseFrame, zoals in de assemblage.

### stap 6: lijnsensor monteren
Monteer de QTR-8A vooraan onder het chassis, haaks op de rijrichting, met **LED1 aan de linkerkant**.
- De sensor werkt het best op ongeveer **3 mm** boven de grond, en zeker niet hoger dan 6 mm (QTR-8A-datasheet).

### stap 7: batterijen aansluiten
Plaats elke LiPo-cel (CS-CWE700SL, 3,7 V) in een eigen 3D-geprinte BatteryHolder en bevestig beide houders op het chassis.
- Schakel de cellen **in serie**. Dat geeft 7,4 V, en 8,4 V als ze vol zijn.
- Sluit de plus via de ON/OFF-schakelaar aan op de voedingsingang van het breakout board en op VM van de DRV8833.
- Isoleer alle soldeerverbindingen met krimpkous om kortsluiting te vermijden.
- Controleer eerst of de voedingsingang van het breakout board 8,4 V aankan. Sluit de batterijen **nooit** aan op de 5V-pin.

### stap 8: code uploaden
1. Installeer [VS Code](https://code.visualstudio.com/) met de extensie **PlatformIO IDE**.
2. Open de map [Code/LineFollowerCode](../Code/LineFollowerCode) in VS Code.
3. Verbind het ESP32-S3-board via USB met de pc. Windows ziet het als "USB-Enhanced-SERIAL CH343". Installeer de CH343-driver van WCH als er geen COM-poort verschijnt.
4. Klik in PlatformIO op **Upload** en wacht tot je `SUCCESS` ziet.

De eerste keer staat de code in **hardwaretestmodus** (`HARDWARE_TEST = true` in `include/config.h`).

### stap 9: hardware testen
1. Open de seriële monitor (115200 baud) en zet de robot aan.
2. Bij het opstarten licht eerst de Driver Fault-LED op en daarna de Busy-LED, elk 0,5 s. Licht een LED niet op? Controleer dan de bedrading van die LED.
3. Houd de wielen van de tafel en druk op START. De robot laat motor A vooruit en achteruit draaien, daarna motor B, en dan beide samen.
   - Draait een motor de verkeerde kant op? Zet dan `INVERT_LEFT` of `INVERT_RIGHT` op `true` in `config.h` en upload opnieuw.
4. Schuif een zwarte lijn onder de sensor. In de seriële monitor moet `pos` negatief worden als de lijn links zit en positief als ze rechts zit. Is dat omgekeerd? Draai dan de volgorde van `SENSOR_PINS` in `config.h` om.

### stap 10: rijmodus activeren
Zet `HARDWARE_TEST` op `false` in `include/config.h` en upload de code opnieuw. Daarna mag de USB-kabel los.

### stap 11: gebruiken
Volg de stappen in de [gebruiksaanwijzing](../Gebruiksaanwijzing/Readme.md).
