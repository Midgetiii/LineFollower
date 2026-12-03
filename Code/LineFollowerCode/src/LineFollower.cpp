#include "LineFollower.h"
#include "Settings.h"

void LineFollower::start(){
    pid.reset(); lastError=0; lost=false;
    motors.enable(true);
}

void LineFollower::stop(){
    pid.reset();
    motors.stop();
}

bool LineFollower::update(float dt){
    float error;
    sensors.read();
    if(!sensors.position(error)){
        // lijn kwijt: draai naar de kant waar we hem het laatst zagen
        if(!lost){lost=true;lostSince=millis();pid.reset();}
        if(millis()-lostSince>=(unsigned long)settings.lostTimeoutMs){motors.brake();return false;}
        int s=(int)settings.searchSpeed;
        if(lastError>=0) motors.drive(s,-s); else motors.drive(-s,s);
        return true;
    }
    lost=false;
    lastError=error;
    // error > 0: lijn rechts van het midden -> linkerwiel sneller
    pid.setGains(settings.kp,settings.ki,settings.kd,settings.maxCorrection);   // live aanpasbaar via Bluetooth
    int base=(int)settings.baseSpeed;
    int correction=(int)pid.update(error,dt);
    motors.drive(constrain(base+correction,-255,255),
                 constrain(base-correction,-255,255));
    return true;
}
