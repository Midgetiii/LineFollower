#include <Preferences.h>
#include "config.h"
#include "Settings.h"

Settings settings;

namespace {
constexpr const char* NS="linefollower";
constexpr uint32_t VERSION=1;   // verhogen als de struct verandert, dan worden oude waarden genegeerd
}

void Settings::loadDefaults(){
    baseSpeed=Config::BASE_SPEED; kp=Config::KP; ki=Config::KI; kd=Config::KD;
    maxCorrection=Config::MAX_CORRECTION;
    searchSpeed=Config::SEARCH_SPEED; lostTimeoutMs=Config::LOST_TIMEOUT_MS; minPwm=Config::MIN_PWM;
    calSpeed=Config::CAL_SPEED; calMs=Config::CAL_MS; loopMs=Config::LOOP_MS;
    debug=Config::SERIAL_DEBUG;
}

bool Settings::load(){
    loadDefaults();
    Preferences p;
    if(!p.begin(NS,true)) return false;
    bool ok=p.getUInt("ver",0)==VERSION && p.getBytesLength("data")==sizeof(Settings);
    if(ok) p.getBytes("data",this,sizeof(Settings));
    p.end();
    return ok;
}

void Settings::save() const {
    Preferences p;
    p.begin(NS,false);
    p.putUInt("ver",VERSION);
    p.putBytes("data",this,sizeof(Settings));
    p.end();
}
