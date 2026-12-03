#pragma once
#include "MotorDriver.h"
#include "SensorArray.h"
#include "LineFollower.h"
#include "Commands.h"
// Rijmodus: IDLE --START--> CALIBRATE (eerste keer) of RUN; START in RUN stopt.
class StateMachine {
public:
    enum class State { IDLE, CALIBRATE, RUN, FAULT };
    StateMachine(MotorDriver& motors,SensorArray& sensors,LineFollower& follower)
        :motors(motors),sensors(sensors),follower(follower){}
    void begin();
    void update(bool pressed);
    void command(Commands::Action action);   // start/stop/calibrate via Bluetooth of serieel
    State state() const { return current; }
private:
    MotorDriver& motors;
    SensorArray& sensors;
    LineFollower& follower;
    State current=State::IDLE;
    unsigned long enteredAt=0, lastControlUs=0;
    void enter(State s);
    void updateCalibration(unsigned long elapsed);
};
