#include <Arduino.h>
#include "config.h"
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

void setup(){
    Serial0.begin(115200);
    for(int p:{Config::LED_FAULT,Config::LED_BUSY}){pinMode(p,OUTPUT);digitalWrite(p,LOW);}
    motors.begin(); sensors.begin(); startButton.begin();
    // LED-test bij opstart
    digitalWrite(Config::LED_FAULT,HIGH);delay(500);digitalWrite(Config::LED_FAULT,LOW);
    digitalWrite(Config::LED_BUSY,HIGH);delay(500);digitalWrite(Config::LED_BUSY,LOW);
    if(Config::HARDWARE_TEST) Serial0.println("Hardwaretest: druk START; opnieuw drukken stopt de test.");
    else machine.begin();
}

void loop(){
    startButton.update();
    bool pressed=startButton.wasPressed();
    if(Config::HARDWARE_TEST) test.update(pressed);
    else machine.update(pressed);

    // sensorwaarden printen, maar niet tijdens kalibreren of rijden (vertraagt de regellus)
    bool quiet=!Config::HARDWARE_TEST && machine.state()!=StateMachine::State::IDLE;
    static unsigned long last=0;
    if(Config::SERIAL_DEBUG && !quiet && millis()-last>=250){
        last=millis();
        Serial0.printf("START:%s nFAULT:%s | ",digitalRead(Config::START)==LOW?"in":"uit",
                       Config::FAULT<0?"--":(digitalRead(Config::FAULT)==LOW?"LAAG":"ok"));
        sensors.read();sensors.print();
    }
}
