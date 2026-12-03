#include <Arduino.h>
#include "config.h"
#include "PIDController.h"

float PIDController::update(float error,float dt){
    if(dt<=0) return 0;
    // D-term met laagdoorlaatfilter, geen D op de eerste meting
    float raw=first?0:(error-previous)/dt;
    dFiltered=first?0:dFiltered+Config::D_FILTER*(raw-dFiltered);
    previous=error; first=false;

    float p=kp*error, d=kd*dFiltered;
    float newIntegral=constrain(integral+error*dt,-Config::I_LIMIT,Config::I_LIMIT);
    float out=p+ki*newIntegral+d;
    // anti-windup: niet verder integreren als de uitgang al verzadigd is in dezelfde richting
    if(fabsf(out)<=outMax || (out>0)!=(error>0)) integral=newIntegral;
    out=p+ki*integral+d;
    return constrain(out,-outMax,outMax);
}

void PIDController::reset(){integral=previous=dFiltered=0;first=true;}
