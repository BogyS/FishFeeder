#ifndef _FeederServo_h_20220104
#define _FeederServo_h_20220104

#include "SPIFFSLog.h"
#include "ESP32WebCam.h"
#include "Alarm.h"
#include "Pins.h"

// ntp
extern const char *ntpServer;  //"pool.ntp.org";
extern long gmtOffset_sec;     // 7200
extern int daylightOffset_sec; // 3200

class Feeder
{
public:
    void init();
    void setup(bool clear);
    void loop();
    void save() const;
    void load();
    //tim methods
    void updateTime();
    void saveTimeS() const;
    void loadTimeS();
    void setupTimeS(bool clear);

    // fixed alarms
    Alarm interval; // fixed interval
    Alarm morning;
    Alarm noon;
    Alarm evening;
    Alarm saveTime; //alarm used to save time once an hour
};

extern Feeder feeder;
extern int DefFeedingTime;
void runFeeder(Alarm *pAlarm);

#endif