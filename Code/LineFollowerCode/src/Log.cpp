#include "config.h"
#include "Log.h"
#include "BleUart.h"

Log Out;

size_t Log::write(uint8_t c){ return write(&c,1); }

size_t Log::write(const uint8_t* buf,size_t size){
    Serial0.write(buf,size);
    BleUart::write(buf,size);
    return size;
}
