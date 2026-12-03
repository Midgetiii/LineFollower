#pragma once
// Ontdenderde drukknop, actief laag (INPUT_PULLUP).
class Button {
public:
    explicit Button(int pin):pin(pin){}
    void begin();
    void update();
    bool wasPressed();   // true één keer per druk
private:
    int pin;
    bool stable=true, lastRaw=true, edge=false;   // 'ingedrukt' bij opstart: geen valse druk
    unsigned long changedAt=0;
};
