#include "blink.h"

Blink::Blink(uint8_t pin, unsigned long dOn, unsigned long dOff) : Pin(pin), DOn(dOn), DOff(dOff), On(false)
{
    if (pin > 0)
        pinMode(pin, OUTPUT);
    this->Time = millis();
}

void Blink::setPin(uint8_t pin)
{
    this->Pin = pin;
    if (pin > 0)
        pinMode(pin, OUTPUT);
    this->Time = millis();
}

void Blink::setOn()
{
    if (this->Pin != 0)
        digitalWrite(this->Pin, HIGH);
    this->On = true;
}

void Blink::setOff()
{
    if (this->Pin != 0)
        digitalWrite(this->Pin, LOW);
    this->On = false;
}

void Blink::blink(uint8_t no, bool fast)
{
    if (this->Pin == 0)
        return;
    for (uint8_t n = 0; n < no; n++)
    {
        digitalWrite(this->Pin, HIGH);
        delay(this->DOn);
        digitalWrite(this->Pin, LOW);
        delay(fast ? this->DOn : this->DOff);
    }
    this->On = false;
}

// called from loop
bool Blink::update()
{
    if (this->Pin == 0)
        return false;
    if (this->DOn == 0)
    {
        if (this->On)
        {
            digitalWrite(this->Pin, LOW);
            this->On = false;
            return true;
        }
        return false;
    }
    if (this->DOff == 0)
    {
        if (!this->On)
        {
            digitalWrite(this->Pin, HIGH);
            this->On = true;
            return true;
        }
        return false;
    }
    // blink
    unsigned long dt = this->On ? this->DOn : this->DOff;
    if ((millis() - this->Time) < dt)
        return false;
    // change state
    digitalWrite(this->Pin, this->On ? LOW : HIGH);
    this->On = !this->On;
    this->Time = millis();
    return true;
}
