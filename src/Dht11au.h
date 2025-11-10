#ifndef dht11au_h
#define dht11au_h

#include "dht11.h"

#if defined(ARDUINO) && (ARDUINO >= 100)
#include <Arduino.h>
#else
#include <WProgram.h>
#endif

// auto update
class Dht11AU : public dht11
{
public:
    Dht11AU(uint8_t pin);
    bool update(); // return true if updated
    void setPin(uint8_t pin);
    void setDelay(unsigned long val);
    void readHT();
private:
    //void serialPrint(int8_t chk);

    uint8_t Pin;
    //bool SerialPrint;
    unsigned long LastTime;
    unsigned long Delay;
};

#endif // dht11au_h
