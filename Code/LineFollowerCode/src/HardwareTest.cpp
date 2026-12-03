#include <Arduino.h>
#include "config.h"
#include "Log.h"
#include "HardwareTest.h"

void HardwareTest::applyStep(){
    const int s=Config::TEST_SPEED;
    switch(step){
        case 0:Out.println("Motor A (links) vooruit");motors.drive(s,0);break;
        case 2:Out.println("Motor A (links) achteruit");motors.drive(-s,0);break;
        case 4:Out.println("Motor B (rechts) vooruit");motors.drive(0,s);break;
        case 6:Out.println("Motor B (rechts) achteruit");motors.drive(0,-s);break;
        case 8:Out.println("Beide motoren vooruit");motors.drive(s,s);break;
        default:motors.stop();break;
    }
}

void HardwareTest::finish(const char* msg){
    motors.enable(false);
    digitalWrite(Config::LED_BUSY,LOW);
    step=-1;
    Out.println(msg);
}

void HardwareTest::update(bool pressed){
    unsigned long now=millis();
    if(step<0){
        if(pressed){
            motors.enable(true);
            digitalWrite(Config::LED_BUSY,HIGH);
            digitalWrite(Config::LED_FAULT,LOW);
            step=0;changed=now;applyStep();
        }
        return;
    }
    if(motors.fault()){digitalWrite(Config::LED_FAULT,HIGH);finish("DRV8833 fout (nFAULT laag), test gestopt");return;}
    if(pressed){finish("Test gestopt");return;}
    if(step==8 && now-changed>=2000){finish("Test voltooid");return;}
    if(now-changed>=(step%2==0?2000UL:500UL)){++step;changed=now;applyStep();}
}
