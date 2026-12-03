#include <Arduino.h>
#include "config.h"
#include "HardwareTest.h"

void HardwareTest::applyStep(){
    const int s=Config::TEST_SPEED;
    switch(step){
        case 0:Serial0.println("Motor A (links) vooruit");motors.drive(s,0);break;
        case 2:Serial0.println("Motor A (links) achteruit");motors.drive(-s,0);break;
        case 4:Serial0.println("Motor B (rechts) vooruit");motors.drive(0,s);break;
        case 6:Serial0.println("Motor B (rechts) achteruit");motors.drive(0,-s);break;
        case 8:Serial0.println("Beide motoren vooruit");motors.drive(s,s);break;
        default:motors.stop();break;
    }
}

void HardwareTest::finish(const char* msg){
    motors.enable(false);
    digitalWrite(Config::LED_BUSY,LOW);
    step=-1;
    Serial0.println(msg);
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
