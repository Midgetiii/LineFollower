#include <Arduino.h>
#include "config.h"
#include "Log.h"
#include "StateMachine.h"
#include "Settings.h"

void StateMachine::begin(){ enter(State::IDLE); }

void StateMachine::enter(State s){
    current=s; enteredAt=millis();
    switch(s){
        case State::IDLE:
            follower.stop(); motors.enable(false);
            digitalWrite(Config::LED_BUSY,LOW);
            Out.println(sensors.isCalibrated()?"Klaar: druk START om te rijden.":"Zet de robot op de lijn en druk START om te kalibreren.");
            break;
        case State::CALIBRATE:
            Out.println("Kalibreren: robot draait heen en weer over de lijn...");
            sensors.resetCalibration(); motors.enable(true);
            break;
        case State::RUN:
            Out.println("Rijden. Druk START om te stoppen.");
            digitalWrite(Config::LED_BUSY,HIGH);
            follower.start(); lastControlUs=micros();
            break;
        case State::FAULT:
            follower.stop(); motors.enable(false);
            digitalWrite(Config::LED_BUSY,LOW); digitalWrite(Config::LED_FAULT,HIGH);
            Out.println("DRV8833 fout (nFAULT laag)! Druk START om te resetten.");
            break;
    }
}

void StateMachine::updateCalibration(unsigned long t){
    sensors.calibrate();
    digitalWrite(Config::LED_BUSY,(t/150)%2);   // knipperen
    // kwart naar rechts, half naar links, kwart naar rechts: eindigt weer boven de lijn
    const unsigned long cal=(unsigned long)settings.calMs, q=cal/4; const int s=(int)settings.calSpeed;
    if(t<q || (t>=3*q && t<cal)) motors.drive(s,-s);
    else if(t<3*q) motors.drive(-s,s);
    else {
        motors.stop();
        Out.println(sensors.isCalibrated()?"Kalibratie OK.":"Kalibratie mislukt: te weinig contrast op een of meer sensoren.");
        enter(State::IDLE);
    }
}

void StateMachine::command(Commands::Action action){
    using A=Commands::Action;
    switch(action){
        case A::START:
            if(current==State::IDLE) enter(sensors.isCalibrated()?State::RUN:State::CALIBRATE);
            else Out.println("Al bezig. Gebruik 'stop'.");
            break;
        case A::STOP:
            if(current==State::FAULT) digitalWrite(Config::LED_FAULT,LOW);
            if(current!=State::IDLE) enter(State::IDLE);
            break;
        case A::CALIBRATE:
            if(current==State::IDLE) enter(State::CALIBRATE);
            else Out.println("Eerst stoppen met 'stop'.");
            break;
        case A::NONE: break;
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
            if(us-lastControlUs<(unsigned long)(settings.loopMs*1000)) break;
            float dt=(us-lastControlUs)/1e6f; lastControlUs=us;
            if(!follower.update(dt)){Out.println("Lijn kwijt, gestopt.");enter(State::IDLE);}
            break;
        }
        case State::FAULT:
            if(pressed){digitalWrite(Config::LED_FAULT,LOW);enter(State::IDLE);}
            break;
    }
}
