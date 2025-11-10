#ifndef _FAux_h_20220719
#define _FAux_h_20220719

#include "Pins.h"
#include "Dht11au.h"
#include "blink.h"
#include "Alarm.h"              //[2023/03/31] - add alarm to restart

extern bool DHT11Enabled;        // def false
extern unsigned long DHT11Delay; // def 6000
extern Dht11AU DHT11;

extern bool LedEnabled;           // def false
extern bool LedBlink;             // def false
extern unsigned long LedOn;       // def 100
extern unsigned long LedOff;      // def 3000
extern unsigned long LedOffShort; // def 600
extern Blink Led;

extern Alarm RestartAlarm;

void initAux();
void setupAux();
void saveAux();
void loadAux();
void logAux();

#endif  //_FAux_h_20220719