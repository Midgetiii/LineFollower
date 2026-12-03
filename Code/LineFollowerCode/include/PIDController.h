#pragma once
class PIDController {
public:
    PIDController(float kp,float ki,float kd,float outMax):kp(kp),ki(ki),kd(kd),outMax(outMax){}
    float update(float error,float dt);
    void reset();
private:
    float kp,ki,kd,outMax,integral=0,previous=0,dFiltered=0;
    bool first=true;
};
