#pragma once
#include <Print.h>
// Uitvoer naar USB-serieel (Serial0) én Bluetooth. Gebruik Out.print/println/printf in plaats van Serial0.
class Log : public Print {
public:
    size_t write(uint8_t c) override;
    size_t write(const uint8_t* buf,size_t size) override;
};
extern Log Out;
