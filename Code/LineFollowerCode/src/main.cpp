#include <Arduino.h>
#include "config.h"
#include "Settings.h"
#include "Log.h"
#include "BleUart.h"
#include "Commands.h"
#include "Button.h"
#include "MotorDriver.h"
#include "SensorArray.h"
#include "LineFollower.h"
#include "StateMachine.h"
#include "HardwareTest.h"

MotorDriver motors;
SensorArray sensors;
LineFollower follower(motors,sensors);
StateMachine machine(motors,sensors,follower);
HardwareTest test(motors);
Button startButton(Config::START);

// Commando's van USB-serieel en Bluetooth lezen en uitvoeren
void handleCommands(){
    static String serialLine;
    String line;
    bool got=false;
    while(Serial0.available()){
        char c=Serial0.read();
        if(c=='\n'||c=='\r'){ if(serialLine.length()){line=serialLine;serialLine="";got=true;break;} }
        else if(serialLine.length()<120) serialLine+=c;
    }
    if(!got) got=BleUart::readLine(line);
    if(!got) return;
    Out.printf("> %s\n",line.c_str());
    Commands::Action a=Commands::handle(line,sensors);
    if(a==Commands::Action::NONE) return;
    if(Config::HARDWARE_TEST){
        if(a==Commands::Action::CALIBRATE) Out.println("Kalibreren kan niet in hardwaretestmodus.");
        else test.update(true);   // start of stop de test, zoals de START-knop
    } else machine.command(a);
}

void setup(){
    Serial0.begin(115200);
    for(int p:{Config::LED_FAULT,Config::LED_BUSY}){pinMode(p,OUTPUT);digitalWrite(p,LOW);}
    bool stored=settings.load();
    if(Config::BLUETOOTH) BleUart::begin(Config::BLE_NAME);
    motors.begin(); sensors.begin(); startButton.begin();
    // LED-test bij opstart
    digitalWrite(Config::LED_FAULT,HIGH);delay(500);digitalWrite(Config::LED_FAULT,LOW);
    digitalWrite(Config::LED_BUSY,HIGH);delay(500);digitalWrite(Config::LED_BUSY,LOW);
    Out.println(stored?"Bewaarde instellingen geladen.":"Standaardinstellingen uit config.h.");
    if(Config::BLUETOOTH) Out.printf("Bluetooth actief als '%s'. Typ 'help' voor commando's.\n",Config::BLE_NAME);
    if(Config::HARDWARE_TEST) Out.println("Hardwaretest: druk START; opnieuw drukken stopt de test.");
    else machine.begin();
}

void loop(){
    startButton.update();
    bool pressed=startButton.wasPressed();
    if(Config::HARDWARE_TEST) test.update(pressed);
    else machine.update(pressed);
    handleCommands();
    if(Config::BLUETOOTH) BleUart::loop();

    // sensorwaarden printen, maar niet tijdens kalibreren of rijden (vertraagt de regellus)
    bool quiet=!Config::HARDWARE_TEST && machine.state()!=StateMachine::State::IDLE;
    static unsigned long last=0;
    if(settings.debug && !quiet && millis()-last>=250){
        last=millis();
        Out.printf("START:%s nFAULT:%s | ",digitalRead(Config::START)==LOW?"in":"uit",
                   Config::FAULT<0?"--":(digitalRead(Config::FAULT)==LOW?"LAAG":"ok"));
        sensors.read();sensors.print();
    }
}
