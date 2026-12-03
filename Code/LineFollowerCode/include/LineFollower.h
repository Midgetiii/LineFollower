#pragma once
#include "config.h"
#include "MotorDriver.h"
#include "SensorArray.h"
#include "PIDController.h"
class LineFollower {
public:
    LineFollower(MotorDriver& motors,SensorArray& sensors):motors(motors),sensors(sensors){}
    void start();                // PID resetten en motoren inschakelen
    void stop();
    bool update(float dt);       // false = lijn te lang kwijt
private:
    MotorDriver& motors;
    SensorArray& sensors;
    PIDController pid;
    float lastError=0;
    bool lost=false;
    unsigned long lostSince=0;
};
