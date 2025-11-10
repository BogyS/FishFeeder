#ifndef _EMAil_h_20220616
#define _EMAil_h_20220616

#include <Arduino.h>
#if defined(ESP32)
  #include <WiFi.h>
#elif defined(ESP8266)
  #include <ESP8266WiFi.h>
#endif
#include <ESP_Mail_Client.h>
#include "Alarm.h"

extern String SMTP_Host;        //"smtp.gmail.com"
extern uint16_t SMTP_Port;      //465
extern int SMTP_Debug;          //1
extern bool SMTP_Enabled;       //false
extern String FROM_Name;        //"FishFeeder"
extern String FROM_EMail;
extern String FROM_Password;    //app key
extern String TO_Name;
extern String TO_EMail;
extern String EMail_Subject;    //"Feeder - notification"

extern Alarm SMTP_SendLogAlarm;
extern Alarm SMTP_EraseLogAlarm;

extern uint16_t SMTP_MaxTry;    //10

extern SMTPSession SMTP;

void smtpSetup();
void smtpAlarmsSetup(bool clear);
void smtpSendMail(bool sendPhotos, Alarm* pAlarm, const String& htStr);
void smtpCallback(SMTP_Status status);
void smtpSave();
void smtpLoad();
void smtpLog();
void smtpLoop();  //run alarms

#endif  //_EMAil_h_20220616