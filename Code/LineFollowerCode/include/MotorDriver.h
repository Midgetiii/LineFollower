#pragma once
class MotorDriver {
public:
    void begin();
    void enable(bool enabled);           // nSLEEP
    void drive(int left, int right);     // -255..255
    void stop();                         // vrijloop
    void brake();                        // beide motoren kortsluiten
    bool fault() const;                  // true als nFAULT laag is
private:
    bool enabled=false;
    void setMotor(int a, int b, int speed, bool invert);
};
