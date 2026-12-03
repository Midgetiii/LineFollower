#pragma once
// Instellingen die tijdens het draaien aanpasbaar zijn (via Bluetooth of USB-serieel).
// Standaardwaarden komen uit config.h; 'save' bewaart ze in het flashgeheugen (NVS).
struct Settings {
    float baseSpeed, kp, ki, kd, maxCorrection;
    float searchSpeed, lostTimeoutMs, minPwm;
    float calSpeed, calMs, loopMs;
    bool debug;
    void loadDefaults();
    bool load();        // false = niets bewaard, standaardwaarden gebruikt
    void save() const;
};
extern Settings settings;
