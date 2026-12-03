#include "Commands.h"
#include "Settings.h"
#include "SensorArray.h"
#include "Log.h"

namespace {
struct Param { const char* name; float* value; float min, max; const char* info; };
Param params[]={
    {"speed",    &settings.baseSpeed,     0, 255,   "basissnelheid"},
    {"kp",       &settings.kp,            0, 1000,  "P-versterking"},
    {"ki",       &settings.ki,            0, 1000,  "I-versterking"},
    {"kd",       &settings.kd,            0, 1000,  "D-versterking"},
    {"maxcorr",  &settings.maxCorrection, 0, 510,   "max. PID-correctie"},
    {"search",   &settings.searchSpeed,   0, 255,   "draaisnelheid bij lijn kwijt"},
    {"lost",     &settings.lostTimeoutMs, 0, 10000, "zoektijd voor stoppen (ms)"},
    {"minpwm",   &settings.minPwm,        0, 255,   "minimale motor-PWM"},
    {"calspeed", &settings.calSpeed,      0, 255,   "draaisnelheid kalibratie"},
    {"caltime",  &settings.calMs,       500, 20000, "duur kalibratie (ms)"},
    {"loop",     &settings.loopMs,        1, 100,   "regelperiode (ms)"},
};

void printHelp(){
    Out.println("Commando's:");
    Out.println("  help                 deze lijst");
    Out.println("  show                 alle instellingen");
    Out.println("  set <naam> <waarde>  instelling wijzigen, bv. 'set kp 18'");
    Out.println("  save                 instellingen bewaren (blijven na uitschakelen)");
    Out.println("  defaults             standaardwaarden uit config.h terugzetten");
    Out.println("  start / stop         rijden starten of stoppen (zelfde als START-knop)");
    Out.println("  calibrate            opnieuw kalibreren");
    Out.println("  sensors              sensorwaarden en positie tonen");
    Out.println("  debug on|off         sensorwaarden elke 250 ms tonen in stilstand");
}

void printSettings(){
    for(const Param& p:params) Out.printf("  %-9s = %g\t(%s, %g..%g)\n",p.name,*p.value,p.info,p.min,p.max);
    Out.printf("  debug     = %s\n",settings.debug?"on":"off");
}
}

namespace Commands {

Action handle(String line,SensorArray& sensors){
    line.trim(); line.toLowerCase();
    int sp=line.indexOf(' ');
    String cmd=sp<0?line:line.substring(0,sp);
    String args=sp<0?"":line.substring(sp+1); args.trim();

    if(cmd=="help"||cmd=="?") printHelp();
    else if(cmd=="show") printSettings();
    else if(cmd=="set"){
        int sp2=args.indexOf(' ');
        String name=sp2<0?args:args.substring(0,sp2);
        String val=sp2<0?"":args.substring(sp2+1); val.trim();
        for(Param& p:params){
            if(name!=p.name) continue;
            if(val.length()==0){Out.println("Gebruik: set <naam> <waarde>");return Action::NONE;}
            float v=val.toFloat();
            if(v<p.min||v>p.max){Out.printf("Waarde buiten bereik (%g..%g)\n",p.min,p.max);return Action::NONE;}
            *p.value=v;
            Out.printf("%s = %g (typ 'save' om te bewaren)\n",p.name,v);
            return Action::NONE;
        }
        Out.printf("Onbekende instelling '%s'. Typ 'show' voor de lijst.\n",name.c_str());
    }
    else if(cmd=="save"){settings.save();Out.println("Instellingen bewaard.");}
    else if(cmd=="defaults"){settings.loadDefaults();Out.println("Standaardwaarden teruggezet (typ 'save' om te bewaren).");}
    else if(cmd=="start") return Action::START;
    else if(cmd=="stop") return Action::STOP;
    else if(cmd=="calibrate") return Action::CALIBRATE;
    else if(cmd=="sensors"){sensors.read();sensors.print();}
    else if(cmd=="debug"){
        if(args=="on") settings.debug=true;
        else if(args=="off") settings.debug=false;
        else settings.debug=!settings.debug;
        Out.printf("debug %s\n",settings.debug?"aan":"uit");
    }
    else Out.printf("Onbekend commando '%s'. Typ 'help'.\n",cmd.c_str());
    return Action::NONE;
}

}
