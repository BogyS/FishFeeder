#ifndef updatable_h_20210304
#define updatable_h_20210304

#include <Arduino.h>

class Updatable
{
protected:
    unsigned long Time;     //last change time
public:
    Updatable() : Time(0) {}
    virtual ~Updatable() {}                                //virtual destructor

    virtual void setup() {}
    virtual void info() const {}
    virtual bool update() { return false; }
    virtual unsigned long time() const { return Time; } //last change time
};

#endif  //updatable_h_20210304