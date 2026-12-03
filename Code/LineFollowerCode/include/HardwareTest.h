#pragma once
#include "MotorDriver.h"
// Testreeks: motor A vooruit/achteruit, motor B vooruit/achteruit, beide. START start, opnieuw drukken stopt.
class HardwareTest {
public:
    explicit HardwareTest(MotorDriver& motors):motors(motors){}
    void update(bool pressed);
private:
    MotorDriver& motors;
    int step=-1;
    unsigned long changed=0;
    void applyStep();
    void finish(const char* msg);
};
