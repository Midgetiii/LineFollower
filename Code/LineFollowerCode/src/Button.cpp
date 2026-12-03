#include <Arduino.h>
#include "config.h"
#include "Button.h"

void Button::begin(){
    pinMode(pin,INPUT_PULLUP);
    stable=lastRaw=digitalRead(pin)==LOW;
    changedAt=millis();
}

void Button::update(){
    bool raw=digitalRead(pin)==LOW;
    unsigned long now=millis();
    if(raw!=lastRaw){lastRaw=raw;changedAt=now;return;}
    if(raw!=stable && now-changedAt>=Config::DEBOUNCE_MS){
        stable=raw;
        if(stable) edge=true;
    }
}

bool Button::wasPressed(){
    bool e=edge; edge=false; return e;
}
