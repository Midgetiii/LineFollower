#pragma once
class PIDController {
public:
    void setGains(float kp,float ki,float kd,float outMax){this->kp=kp;this->ki=ki;this->kd=kd;this->outMax=outMax;}
    float update(float error,float dt);
    void reset();
private:
    float kp=0,ki=0,kd=0,outMax=0,integral=0,previous=0,dFiltered=0;
    bool first=true;
};
