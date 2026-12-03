#pragma once
#include "config.h"
class SensorArray {
public:
    void begin();
    void read();
    void print() const;
    void resetCalibration();
    void calibrate();                    // read() en min/max per sensor bijwerken
    bool isCalibrated() const;
    int normalized(int i) const;         // 0 = ondergrond, 1000 = lijn
    bool position(float& result) const;  // -3.5..+3.5, false = lijn kwijt
private:
    int values[Config::SENSOR_COUNT]={};
    int calMin[Config::SENSOR_COUNT]={};
    int calMax[Config::SENSOR_COUNT]={};
};
