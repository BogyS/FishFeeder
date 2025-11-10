#ifndef blink_h_20210307
#define blink_h_20210307

#include <Arduino.h>
#include "updatable.h"

class Blink : public Updatable
{
    uint8_t Pin;        // blink pin
    unsigned long DOn;  // delay on
    unsigned long DOff; // delay off
    bool On;            // state
public:
    Blink(uint8_t pin, unsigned long dOn = 100, unsigned long dOff = 600);

    void setPin(uint8_t pin);
    bool isOn() const { return On; }
    void setD(unsigned long dOn, unsigned long dOff)
    {
        DOn = dOn;
        DOff = dOff;
    }
    void setDOn(unsigned long dOn) { DOn = dOn; }
    void setDOff(unsigned long dOff) { DOff = dOff; }
    void setOn();
    void setOff();
    void blink(uint8_t no, bool fast = true);
    virtual bool update(); // called from loop
};

#endif // blink_h_20210307
