# Gebruiksaanwijzing

### code aanpassen en uploaden
De code is een PlatformIO-project in [Code/LineFollowerCode](../Code/LineFollowerCode).
- Installeer VS Code met de extensie **PlatformIO IDE** en open die map.
- Verbind de robot via USB. Het board gebruikt een CH343-USB-chip. Verschijnt er geen COM-poort? Installeer dan de CH343-driver van WCH.
- Gebruik **Upload** om de code te uploaden en **Serial Monitor** (115200 baud) om de berichten van de robot te lezen.
- Sluit de seriële monitor voordat je uploadt, anders is de COM-poort bezet.

### opladen / vervangen batterijen
De robot werkt op twee LiPo-cellen (CS-CWE700SL, 3,7 V) in serie: 7,4 V nominaal, 8,4 V als ze vol zijn.
- Laad de cellen op met een lader die geschikt is voor 3,7 V LiPo-cellen. Laad nooit zonder toezicht en gebruik geen beschadigde of opgezwollen cellen.
- Zet de robot uit (ON/OFF-schakelaar) voordat je de batterijen loskoppelt of vervangt.
- Wordt de robot traag of valt hij uit? Laad dan de batterijen op. Lege LiPo-cellen kunnen zichzelf uitschakelen en komen pas weer tot leven op een lader.

### bediening
De robot heeft één START-knop en twee LED's:

| LED | Betekenis |
|---|---|
| Busy-LED knippert | kalibratie bezig |
| Busy-LED brandt | robot rijdt |
| Driver Fault-LED brandt | fout in de motordriver (overstroom of oververhitting) |
| beide LED's na elkaar kort aan | opstarttest na het inschakelen |

### kalibratie
De robot moet na elke keer inschakelen opnieuw gekalibreerd worden. De kalibratie wordt niet bewaard.
1. Zet de robot aan en plaats hem **met de sensor boven de lijn**.
2. Druk op START. De robot draait 3 seconden heen en weer over de lijn en de Busy-LED knippert. Zo leert elke sensor het verschil tussen de lijn en de ondergrond.
3. In de seriële monitor verschijnt `Kalibratie OK.`
   - Zie je `Kalibratie mislukt: te weinig contrast`? Controleer dan of de sensor boven de lijn stond, of de sensor op ongeveer 3 mm hoogte zit, en of de lijn genoeg contrasteert met de ondergrond. Druk daarna opnieuw op START.

### start/stop
- Na een geslaagde kalibratie: druk op START. De Busy-LED gaat branden en de robot volgt de lijn.
- Druk nogmaals op START om te stoppen.
- Verliest de robot de lijn, dan draait hij eerst naar de kant waar hij de lijn het laatst zag. Vindt hij de lijn niet binnen 0,5 s terug, dan stopt hij. Druk op START om opnieuw te starten.
- Brandt de Driver Fault-LED? Dan heeft de motordriver een fout gemeld en zijn de motoren uitgeschakeld. Laat de robot even afkoelen, controleer of er niets vastzit en druk op START om de fout te wissen.

### draadloze communicatie (Bluetooth)
De robot heeft Bluetooth Low Energy (BLE). Klassieke Bluetooth (zoals bij PuTTY via een COM-poort) kan niet, want de ESP32-S3 ondersteunt enkel BLE.

#### verbinden
1. Zet de robot aan. In de seriële monitor verschijnt `Bluetooth actief als 'LineFollower'`.
2. Installeer op je smartphone de app **Serial Bluetooth Terminal** (Android) of een andere BLE-terminal-app (bv. **nRF Connect**, **LightBlue**).
3. Zoek in de app bij **Bluetooth LE**-apparaten naar **LineFollower** en verbind. Je hoeft niet eerst te koppelen via de Bluetooth-instellingen van je telefoon.
4. Typ `help` en verstuur. De robot antwoordt met de lijst van commando's.

Dezelfde commando's werken ook via USB in de seriële monitor (115200 baud). Alles wat de robot meldt, verschijnt zowel in de app als in de seriële monitor.

#### commando's
| Commando | Werking |
|---|---|
| `help` | lijst van commando's |
| `show` | alle instellingen met hun huidige waarde en bereik |
| `set <naam> <waarde>` | instelling wijzigen, bv. `set kp 18`. Werkt meteen, ook tijdens het rijden. |
| `save` | instellingen bewaren in het flashgeheugen (blijven na uitschakelen) |
| `defaults` | standaardwaarden uit `config.h` terugzetten (daarna `save` om te bewaren) |
| `start` / `stop` | rijden starten of stoppen, zoals de START-knop |
| `calibrate` | opnieuw kalibreren |
| `sensors` | sensorwaarden en positie één keer tonen |
| `debug on` / `debug off` | sensorwaarden elke 250 ms tonen in stilstand, of niet |

### instellingen
Deze instellingen pas je aan met `set <naam> <waarde>`, zonder opnieuw te uploaden. Bewaar ze met `save`.

| Naam | Standaard | Betekenis |
|---|---:|---|
| `speed` | 100 | basissnelheid (0…255) |
| `kp` | 20 | P-versterking: hoe sterk de robot bijstuurt |
| `ki` | 0 | I-versterking |
| `kd` | 0 | D-versterking: dempt het slingeren |
| `maxcorr` | 200 | maximale stuurcorrectie van de PID-regelaar |
| `search` | 120 | draaisnelheid bij het zoeken naar de lijn |
| `lost` | 500 | hoe lang (ms) de robot zoekt voordat hij stopt |
| `minpwm` | 40 | minimale motorsturing waarbij de motoren nog draaien |
| `calspeed` / `caltime` | 80 / 3000 | snelheid en duur (ms) van de kalibratie |
| `loop` | 5 | regelperiode (ms) |

De standaardwaarden staan in [include/config.h](../Code/LineFollowerCode/include/config.h). Daar staan ook de vaste instellingen die je enkel via de code wijzigt, zoals de pinnen, `HARDWARE_TEST` (`true` = motortest in plaats van rijden) en `BLUETOOTH` (`false` = Bluetooth uit).

Zo stem je de regeling af:
1. Begin met een lage `speed` en alleen `kp`.
2. Verhoog `kp` tot de robot bochten goed neemt maar begint te slingeren.
3. Voeg een kleine `kd` toe om het slingeren te dempen.
4. Verhoog daarna stap voor stap `speed`.
5. Tevreden? Typ `save`.

### seriële monitor
In stilstand toont de robot elke 250 ms de toestand van de START-knop en van nFAULT, de 8 sensorwaarden en de berekende positie `pos`: −3,5 is links, 0 is het midden en +3,5 is rechts. Tijdens het kalibreren en het rijden staat deze uitvoer uit, zodat de regeling niet vertraagt.

### problemen oplossen

| Probleem | Controleer |
|---|---|
| Motoren draaien niet | Spanning op VM van de DRV8833 (7–8,4 V), gemeenschappelijke GND, en SLEEP (GPIO42) moet 3,3 V zijn tijdens het rijden. |
| Robot stuurt de verkeerde kant op | `pos` in de seriële monitor: draai zo nodig `SENSOR_PINS` om in `config.h`. |
| Eén motor draait achteruit | `INVERT_LEFT` / `INVERT_RIGHT` in `config.h`. |
| Motoren piepen of starten niet bij lage snelheid | Verhoog `MIN_PWM`. |
| Uploaden lukt niet ("port is busy") | Sluit de seriële monitor. |
| LineFollower niet zichtbaar in de app | Zoek bij Bluetooth **LE**-apparaten, niet bij gewone Bluetooth. Is de app al verbonden met een ander toestel? Dan is de robot onzichtbaar tot die verbinding verbroken is. |
| Sensorwaarden vreemd sinds Bluetooth aan staat | Test met `BLUETOOTH=false` in `config.h`. Sensoren op GPIO15-18 gebruiken ADC2. |
