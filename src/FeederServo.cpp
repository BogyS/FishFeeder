#include <Arduino.h>
#include "FeederServo.h"
#include "NVSImpl.h"
#include "EMail.h"
#include "FAux.h"

// ntp
const char *ntpServer = "pool.ntp.org";
long gmtOffset_sec = 7200;
int daylightOffset_sec = 3600;

Feeder feeder;

void feedingAnalogWrite(uint8_t channel, uint32_t value, uint32_t valueMax = 180)
{
    // calculate duty, 8191 from 2 ^ 13 - 1
    uint32_t duty = (8191 / valueMax) * min(value, valueMax);
    ledcWrite(channel, duty);
}

int DefFeedingTime = 18;
void runFeeder(Alarm *pAlarm)
{
    int feedingtime = DefFeedingTime; // some default
    if (pAlarm)
        feedingtime = pAlarm->value;
    LogBuff[0] = 0;
    snprintf(LogBuff, LOG_BUFFER_SIZE, "Start feeding for %.2f seconds.", (float)feedingtime / 10);
    logln(LogBuff);
    // take photo
    digitalWrite(FLASH_PIN, HIGH);
    ESP32Cam::savePhoto2Spiffs("/photo01.jpg", SMTP_MaxTry);
    digitalWrite(FLASH_PIN, LOW);
    // run the servo
    feedingAnalogWrite(4, 90);
    delay(feedingtime * 100);
    feedingAnalogWrite(4, 0);
    // second photo
    ESP32Cam::savePhoto2Spiffs("/photo02.jpg", SMTP_MaxTry);
    logSPIFFS();
    logstr("Feeding finished: ");
    logLocalTime();
    String htStr;
    if (DHT11Enabled)
    {
        DHT11.readHT();
        LogBuff[0] = 0;
        snprintf(LogBuff, LOG_BUFFER_SIZE, "Humidity: %d %%\nTemperature: %d\xB0 C", DHT11.humidity, DHT11.temperature);
        logln(LogBuff);
        htStr = String(LogBuff);
    }
    smtpSendMail(true, pAlarm, htStr);
}
// NVSImpl nvs("feeder", NVS_READWRITE);

void Feeder::init()
{
    pinMode(FeederPin, OUTPUT);
    // Feeder servo PWM
    ledcSetup(4, 50, 16);        // channel, freq, resolution
    ledcAttachPin(FeederPin, 4); // pin, channel

    // init the alarms
    interval.onAlarm = runFeeder;
    interval.inc = Alarm::Sec(12, 0, 0);
    interval.daily = false;
    interval.enabled = false;
    interval.name = "Fixed interval";
    interval.nvsn = "alarm_i";

    morning.onAlarm = runFeeder;
    morning.inc = Alarm::Sec(9, 30, 0);
    morning.daily = true;
    morning.enabled = true;
    morning.name = "Morning";
    morning.nvsn = "alarm_m";

    noon.onAlarm = runFeeder;
    noon.inc = Alarm::Sec(13, 0, 0);
    noon.daily = true;
    noon.enabled = false;
    noon.name = "Noon";
    noon.nvsn = "alarm_n";

    evening.onAlarm = runFeeder;
    evening.inc = Alarm::Sec(20, 30, 0);
    evening.daily = true;
    evening.enabled = true;
    evening.name = "Evening";
    evening.nvsn = "alarm_e";

    saveTime.inc = Alarm::Sec(1, 0, 0);
    saveTime.daily = false;
    saveTime.enabled = true;
    saveTime.name = "Save time";
    saveTime.nvsn = "alarm_t";
    saveTime.doLog = false; // do not write to log onAlarm

    load();
}

void Feeder::setup(bool clear)
{
    interval.setup(clear);
    morning.setup(clear);
    noon.setup(clear);
    evening.setup(clear);
    saveTime.setup(clear);
}

void Feeder::setupTimeS(bool clear)
{
    saveTime.setup(clear);
}

void Feeder::loop()
{
    interval.update();
    morning.update();
    noon.update();
    evening.update();
    saveTime.update();
}

void Feeder::save() const
{
    logln("Save feeder settings:");
    NVSImpl nvs("feeder", NVS_READWRITE);
    nvs.set_i32("gmtos", (int32_t)gmtOffset_sec);
    nvs.set_i32("dayos", (int32_t)daylightOffset_sec);

    interval.save();
    morning.save();
    noon.save();
    evening.save();
    saveTime.save();

    DefFeedingTime = interval.value;
}

void Feeder::saveTimeS() const
{
    logln("Save feeder time settings:");
    NVSImpl nvs("feeder", NVS_READWRITE);
    nvs.set_i32("gmtos", (int32_t)gmtOffset_sec);
    nvs.set_i32("dayos", (int32_t)daylightOffset_sec);
    saveTime.save();
}

void Feeder::load()
{
    NVSImpl nvs("feeder", NVS_READONLY);
    int32_t i32 = 0;
    if (nvs.get_i32("gmtos", i32))
        gmtOffset_sec = (long)i32;
    if (nvs.get_i32("dayos", i32))
        daylightOffset_sec = (int)i32;

    interval.load();
    morning.load();
    noon.load();
    evening.load();
    saveTime.load();

    DefFeedingTime = interval.value;
}

void Feeder::loadTimeS()
{
    NVSImpl nvs("feeder", NVS_READONLY);
    int32_t i32 = 0;
    if (nvs.get_i32("gmtos", i32))
        gmtOffset_sec = (long)i32;
    if (nvs.get_i32("dayos", i32))
        daylightOffset_sec = (int)i32;
    saveTime.load();
}

namespace
{
    void FFSetTimeZone(long offset, int daylight)
    {
        char cst[17] = {0};
        char cdt[17] = "DST";
        char tz[33] = {0};

        if (offset % 3600)
        {
            snprintf(cst, 17, "UTC%ld:%02u:%02u", offset / 3600, (unsigned int)abs((offset % 3600) / 60), (unsigned int)abs(offset % 60));
        }
        else
        {
            snprintf(cst, 17, "UTC%ld", offset / 3600);
        }
        if (daylight != 3600)
        {
            long tz_dst = offset - daylight;
            if (tz_dst % 3600)
            {
                snprintf(cdt, 17, "DST%ld:%02u:%02u", tz_dst / 3600, (unsigned int)abs((tz_dst % 3600) / 60), (unsigned int)abs(tz_dst % 60));
            }
            else
            {
                snprintf(cdt, 17, "DST%ld", tz_dst / 3600);
            }
        }
        snprintf(tz, 33, "%s%s", cst, cdt);
        setenv("TZ", tz, 1);
        tzset();

        logstr("Time zone: ");
        logln(tz);
    }
    ///////////////////////////////////////////////////////////////////////////
    bool VerifyYear(time_t t)
    {
        struct tm timeinfo;
        localtime_r(&t, &timeinfo);
        return (timeinfo.tm_year > (2021 - 1900));
    }
}

void Feeder::updateTime()
{
    time_t now;
    time(&now);
    if (VerifyYear(now))
        return; // time ok
    // get max from all last values
    now = morning.getLast();
    time_t t = noon.getLast();
    if (t > now)
        now = t;
    t = evening.getLast();
    if (t > now)
        now = t;
    t = saveTime.getLast();
    if (t > now)
        now = t;
    if (!VerifyYear(now))
    {
        // ups - no time was set
        logln("No valid time record, activate interval alarm!");
        interval.enabled = true;
        morning.enabled = false;
        noon.enabled = false;
        evening.enabled = false;
        saveTime.enabled = false; // no need to save invalid time
    }
    else
    {
        // now has last saved time
        struct timeval tv = {.tv_sec = now, .tv_usec = 0};
        settimeofday(&tv, NULL);
        FFSetTimeZone(-gmtOffset_sec, daylightOffset_sec);
        logln("Time updated from max time record.");
    }
    logstr("Time updated to : ");
    time(&now);     //[2023/07/31] - re-read the time
    logTime(now);
}
