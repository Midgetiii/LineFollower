#include <Arduino.h>
#include <initializer_list>
#include "config.h"
#include "MotorDriver.h"
#include "Settings.h"

void MotorDriver::begin(){
    pinMode(Config::SLEEP,OUTPUT); digitalWrite(Config::SLEEP,LOW);
    if(Config::FAULT>=0) pinMode(Config::FAULT,INPUT_PULLUP);   // nFAULT is open-drain
    for(int p : {Config::IN1,Config::IN2,Config::IN3,Config::IN4}) { pinMode(p,OUTPUT); digitalWrite(p,LOW); }
    analogWriteResolution(8);
    analogWriteFrequency(Config::PWM_FREQ);
    stop();
}

void MotorDriver::enable(bool on){
    if(!on) stop();
    digitalWrite(Config::SLEEP,on?HIGH:LOW);
    if(on && !enabled) delay(1);   // tWAKE: H-brug pas na max. 1 ms actief (DRV8833 datasheet)
    enabled=on;
}

// DRV8833 tabel 2: fast decay = PWM op één ingang, andere 0; slow decay = andere ingang 1, PWM geïnverteerd.
void MotorDriver::setMotor(int a,int b,int speed,bool invert){
    speed=constrain(speed,-255,255);
    if(invert) speed=-speed;
    if(speed==0){
        if(Config::SLOW_DECAY){analogWrite(a,255);analogWrite(b,255);}   // remmen
        else {analogWrite(a,0);analogWrite(b,0);}                         // vrijloop
        return;
    }
    int duty=map(abs(speed),1,255,(int)settings.minPwm,255);   // dode zone van de motor overslaan
    int fwd=speed>0?a:b, rev=speed>0?b:a;
    if(Config::SLOW_DECAY){analogWrite(fwd,255);analogWrite(rev,255-duty);}
    else {analogWrite(rev,0);analogWrite(fwd,duty);}
}

void MotorDriver::drive(int left,int right){
    setMotor(Config::IN1,Config::IN2,left,Config::INVERT_LEFT);
    setMotor(Config::IN3,Config::IN4,right,Config::INVERT_RIGHT);
}

void MotorDriver::stop(){
    for(int p : {Config::IN1,Config::IN2,Config::IN3,Config::IN4}) analogWrite(p,0);
}

void MotorDriver::brake(){
    for(int p : {Config::IN1,Config::IN2,Config::IN3,Config::IN4}) analogWrite(p,255);
}

bool MotorDriver::fault() const {
    return Config::FAULT>=0 && enabled && digitalRead(Config::FAULT)==LOW;
}
