#include <Arduino.h>
#include "config.h"
#include "StateMachine.h"

void StateMachine::begin(){ enter(State::IDLE); }

void StateMachine::enter(State s){
    current=s; enteredAt=millis();
    switch(s){
        case State::IDLE:
            follower.stop(); motors.enable(false);
            digitalWrite(Config::LED_BUSY,LOW);
            Serial0.println(sensors.isCalibrated()?"Klaar: druk START om te rijden.":"Zet de robot op de lijn en druk START om te kalibreren.");
            break;
        case State::CALIBRATE:
            Serial0.println("Kalibreren: robot draait heen en weer over de lijn...");
            sensors.resetCalibration(); motors.enable(true);
            break;
        case State::RUN:
            Serial0.println("Rijden. Druk START om te stoppen.");
            digitalWrite(Config::LED_BUSY,HIGH);
            follower.start(); lastControlUs=micros();
            break;
        case State::FAULT:
            follower.stop(); motors.enable(false);
            digitalWrite(Config::LED_BUSY,LOW); digitalWrite(Config::LED_FAULT,HIGH);
            Serial0.println("DRV8833 fout (nFAULT laag)! Druk START om te resetten.");
            break;
    }
}

void StateMachine::updateCalibration(unsigned long t){
    sensors.calibrate();
    digitalWrite(Config::LED_BUSY,(t/150)%2);   // knipperen
    // kwart naar rechts, half naar links, kwart naar rechts: eindigt weer boven de lijn
    const unsigned long q=Config::CAL_MS/4; const int s=Config::CAL_SPEED;
    if(t<q || (t>=3*q && t<Config::CAL_MS)) motors.drive(s,-s);
    else if(t<3*q) motors.drive(-s,s);
    else {
        motors.stop();
        Serial0.println(sensors.isCalibrated()?"Kalibratie OK.":"Kalibratie mislukt: te weinig contrast op een of meer sensoren.");
        enter(State::IDLE);
    }
}

void StateMachine::update(bool pressed){
    if(current!=State::FAULT && motors.fault()){enter(State::FAULT);return;}
    switch(current){
        case State::IDLE:
            if(pressed) enter(sensors.isCalibrated()?State::RUN:State::CALIBRATE);
            break;
        case State::CALIBRATE:
            if(pressed){enter(State::IDLE);break;}
            updateCalibration(millis()-enteredAt);
            break;
        case State::RUN: {
            if(pressed){enter(State::IDLE);break;}
            unsigned long us=micros();
            if(us-lastControlUs<Config::LOOP_MS*1000UL) break;
            float dt=(us-lastControlUs)/1e6f; lastControlUs=us;
            if(!follower.update(dt)){Serial0.println("Lijn kwijt, gestopt.");enter(State::IDLE);}
            break;
        }
        case State::FAULT:
            if(pressed){digitalWrite(Config::LED_FAULT,LOW);enter(State::IDLE);}
            break;
    }
}
