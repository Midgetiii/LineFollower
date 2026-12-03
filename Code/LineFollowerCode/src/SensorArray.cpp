#include "SensorArray.h"
#include "Log.h"

void SensorArray::begin(){
    analogReadResolution(12);
    for(int p:Config::SENSOR_PINS) pinMode(p,INPUT);
    resetCalibration();
}

void SensorArray::read(){
    for(int i=0;i<Config::SENSOR_COUNT;i++) values[i]=analogRead(Config::SENSOR_PINS[i]);
}

void SensorArray::resetCalibration(){
    for(int i=0;i<Config::SENSOR_COUNT;i++){calMin[i]=4095;calMax[i]=0;}
}

void SensorArray::calibrate(){
    read();
    for(int i=0;i<Config::SENSOR_COUNT;i++){
        if(values[i]<calMin[i]) calMin[i]=values[i];
        if(values[i]>calMax[i]) calMax[i]=values[i];
    }
}

bool SensorArray::isCalibrated() const {
    for(int i=0;i<Config::SENSOR_COUNT;i++) if(calMax[i]-calMin[i]<Config::MIN_CONTRAST) return false;
    return true;
}

int SensorArray::normalized(int i) const {
    int lo=calMin[i], hi=calMax[i];
    if(hi-lo<Config::MIN_CONTRAST){lo=0;hi=4095;}   // niet gekalibreerd: volledig ADC-bereik
    int v=constrain((long)(values[i]-lo)*1000/(hi-lo),0L,1000L);
    return Config::LINE_IS_HIGH?v:1000-v;
}

bool SensorArray::position(float& result) const {
    long sum=0,weighted=0; int best=0;
    for(int i=0;i<Config::SENSOR_COUNT;i++){
        int v=normalized(i);
        if(v>best) best=v;
        if(v<Config::NOISE_FLOOR) continue;   // ondergrond trekt het zwaartepunt niet naar het midden
        sum+=v; weighted+=(long)v*i;
    }
    if(best<Config::LINE_THRESHOLD || sum==0) return false;
    result=(float)weighted/sum-(Config::SENSOR_COUNT-1)/2.0f;
    return true;
}

void SensorArray::print() const {
    for(int i=0;i<Config::SENSOR_COUNT;i++) Out.printf("S%d:%d\t",i+1,values[i]);
    float p;
    if(position(p)) Out.printf("pos:%.2f",p); else Out.print("pos:--");
    Out.println(isCalibrated()?"":"\t(niet gekalibreerd)");
}
