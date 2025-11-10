#include <Arduino.h>
#include "FAux.h"
#include "NVSImpl.h"
#include "SPIFFSLog.h"

bool DHT11Enabled = false;
unsigned long DHT11Delay = 60000;

bool LedEnabled = false;
bool LedBlink = false;
unsigned long LedOn = 100;
unsigned long LedOff = 3000;
unsigned long LedOffShort = 600;

Dht11AU DHT11(0);      // def false
Blink Led(0, LedOn, LedOff); // def false

Alarm RestartAlarm;

void restartImpl( Alarm *pAlarm )
{
  logln("Restart!");
  logLocalTime();
  ESP.restart();
}

void initAux()
{
  // init the alarms
  RestartAlarm.onAlarm = restartImpl;
  RestartAlarm.inc = Alarm::Sec(0, 15, 0);
  RestartAlarm.daily = false;
  RestartAlarm.enabled = false;
  RestartAlarm.name = "On CP restart";
  RestartAlarm.nvsn = "alarm_cpr";
}

void setupAux()
{
  DHT11.setPin(DHT11Enabled ? DHT11Pin : 0);
  DHT11.setDelay(DHT11Delay);

  Led.setPin(LedEnabled ? LedPin : 0);
  Led.setD(LedBlink ? LedOn : 0, LedOff);
}

void saveAux()
{
  logln("Save aux settings:");
  NVSImpl nvs("f_aux", NVS_READWRITE);

  nvs.set_u8("dht11", DHT11Enabled ? 1 : 0);
  nvs.set_i32("dht11_d", (int32_t)DHT11Delay);

  nvs.set_u8("led", LedEnabled ? 1 : 0);
  nvs.set_u8("blink", LedBlink ? 1 : 0);
  nvs.set_i32("ledon", (int32_t)LedOn);
  nvs.set_i32("ledoff", (int32_t)LedOff);
  nvs.set_i32("ledoffs", (int32_t)LedOffShort);

  RestartAlarm.save();

  logAux();
}

void loadAux()
{
  logln("Load aux settings:");
  NVSImpl nvs("f_aux", NVS_READONLY);
  int32_t i32 = 0;
  uint8_t ui8 = 0;

  if (nvs.get_u8("dht11", ui8))
    DHT11Enabled = (ui8 != 0);
  if (nvs.get_i32("dht11_d", i32))
    DHT11Delay = (long)i32;

  if (nvs.get_u8("led", ui8))
    LedEnabled = (ui8 != 0);
  if (nvs.get_u8("blink", ui8))
    LedBlink = (ui8 != 0);
  if (nvs.get_i32("ledon", i32))
    LedOn = (long)i32;
  if (nvs.get_i32("ledoff", i32))
    LedOff = (long)i32;
  if (nvs.get_i32("ledoffs", i32))
    LedOffShort = (long)i32;

  RestartAlarm.load();
  RestartAlarm.enabled = false; //just to be sure
  
  logAux();
}

void logAux()
{
  logstr("DHT - ");
  logln(DHT11Enabled ? "enabled" : "disabled");
  LogBuff[0] = 0;
  snprintf(LogBuff, LOG_BUFFER_SIZE, "Delay (ms): %lu", DHT11Delay);
  logln(LogBuff);

  logstr("LED - ");
  logln(LedEnabled ? "enabled" : "disabled");
  logstr("Blink - ");
  logln(LedBlink ? "enabled" : "disabled");
  LogBuff[0] = 0;
  snprintf(LogBuff, LOG_BUFFER_SIZE, "Led on (ms): %lu", LedOn);
  logln(LogBuff);
  LogBuff[0] = 0;
  snprintf(LogBuff, LOG_BUFFER_SIZE, "Led off (ms): %lu", LedOff);
  logln(LogBuff);
  LogBuff[0] = 0;
  snprintf(LogBuff, LOG_BUFFER_SIZE, "Led off short (ms): %lu", LedOffShort);
  logln(LogBuff);
}