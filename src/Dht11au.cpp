#include "Dht11au.h"

Dht11AU::Dht11AU(uint8_t pin) : Pin(pin), LastTime(0), Delay(6000)
{
    // update();
}

void Dht11AU::setPin(uint8_t pin)
{
    this->Pin = pin;
}

void Dht11AU::setDelay(unsigned long val)
{
    this->Delay = val;
}

void Dht11AU::readHT()
{
    //int8_t chk = read(Pin);
    read(Pin);
    //serialPrint(chk);
}

// return true if updated
bool Dht11AU::update()
{
    if ((this->Pin == 0) || (this->Delay == 0))
        return false;
    // curent time
    unsigned long ct = millis();
    if ((LastTime == 0) ||
        (LastTime > ct) ||
        ((ct - LastTime) > this->Delay))
    {
        readHT();
        LastTime = millis();
        return true;
    }
    return false;
}
