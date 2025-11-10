#include <Arduino.h>
#include "EMail.h"
#include "NVSImpl.h"
#include "SPIFFSLog.h"

String SMTP_Host = "smtp.gmail.com";
uint16_t SMTP_Port = 465;
int SMTP_Debug = 1;
uint16_t SMTP_MaxTry = 10;
bool SMTP_Enabled = false;
String FROM_Name = "FishFeeder";
String FROM_EMail = "";
String FROM_Password = "";
String TO_Name = "";
String TO_EMail = "";
String EMail_Subject = "Feeder - notification";

Alarm SMTP_SendLogAlarm;
Alarm SMTP_EraseLogAlarm;

SMTPSession SMTP;

void smtpInitMail(ESP_Mail_Session &session, SMTP_Message &message)
{
    // Set the session config
    session.server.host_name = SMTP_Host.c_str();
    session.server.port = SMTP_Port;
    session.login.email = FROM_EMail.c_str();
    session.login.password = FROM_Password.c_str();
    session.login.user_domain = "";

    // Enable the chunked data transfer with pipelining for large message if server supported
    message.enable.chunking = true;
    // Set the message headers
    message.sender.name = FROM_Name.c_str();
    message.sender.email = FROM_EMail.c_str();
    message.subject = EMail_Subject.c_str();
    message.addRecipient(TO_Name.c_str(), TO_EMail.c_str());

    message.text.charSet = "us-ascii";
    message.text.transfer_encoding = Content_Transfer_Encoding::enc_qp;
    message.priority = esp_mail_smtp_priority::esp_mail_smtp_priority_normal;
    message.response.notify = esp_mail_smtp_notify_success | esp_mail_smtp_notify_failure | esp_mail_smtp_notify_delay;
}

void smtpSendLog(Alarm *pAlarm)
{
    ESP_Mail_Session session;
    SMTP_Message message;
    smtpInitMail(session, message);
    // Send raw text message
    String textMsg = "Log file\n";
    time_t t;
    time(&t);
    struct tm timeinfo;
    localtime_r(&t, &timeinfo);
    LogBuff[0] = 0;
    strftime(LogBuff, LOG_BUFFER_SIZE, "%A, %B %d %Y %H:%M:%S", &timeinfo);
    textMsg += LogBuff;
    textMsg += "\nWiFi connected: ";
    textMsg += WiFi.localIP().toString();
    message.text.content = textMsg.c_str();
    // The attachment data item
    SMTP_Attachment att;
    // Set the attachment info e.g.
    // file name, MIME type, file path, file storage type,
    // transfer encoding and content encoding
    att.descr.filename = "log.txt";
    att.descr.mime = "text/plain";
    att.file.path = LogFile;
    att.file.storage_type = esp_mail_file_storage_type_flash;
    att.descr.transfer_encoding = Content_Transfer_Encoding::enc_base64;
    // Add attachment to the message
    message.addAttachment(att);
    // Connect to server with the session config
    if (!SMTP.connect(&session))
        return;
    // Start sending Email and close the session
    if (!MailClient.sendMail(&SMTP, &message))
    {
        textMsg = "Error sending Email, ";
        textMsg += SMTP.errorReason();
        logln(textMsg.c_str());
    }
    else
    {
        logln("Log email sent");
    }
}

void smtpEraseLog(Alarm *pAlarm)
{
    resetLog();
}

void smtpSetup()
{
    // alarms - init before load
    SMTP_SendLogAlarm.onAlarm = smtpSendLog;
    SMTP_SendLogAlarm.inc = Alarm::Sec(6, 30, 0);
    SMTP_SendLogAlarm.daily = true;
    SMTP_SendLogAlarm.enabled = true;
    SMTP_SendLogAlarm.name = "Send log";
    SMTP_SendLogAlarm.nvsn = "a_sendlog";

    SMTP_EraseLogAlarm.onAlarm = smtpEraseLog;
    SMTP_EraseLogAlarm.inc = Alarm::Sec(24 * 7, 0, 0);
    SMTP_EraseLogAlarm.daily = true;
    SMTP_EraseLogAlarm.enabled = true;
    SMTP_EraseLogAlarm.name = "Reset log";
    SMTP_EraseLogAlarm.nvsn = "a_resetlog";

    smtpLoad();

    SMTP.debug(SMTP_Debug);
    SMTP.callback(smtpCallback);
}

void smtpAlarmsSetup(bool clear)
{
    SMTP_SendLogAlarm.setup(clear);
    SMTP_EraseLogAlarm.setup(clear);
}
// run alarms
void smtpLoop()
{
    SMTP_SendLogAlarm.update();
    SMTP_EraseLogAlarm.update();
}

void smtpSendMail(bool sendPhotos, Alarm *pAlarm, const String &htStr)
{
    if (!SMTP_Enabled)
        return;
    ESP_Mail_Session session;
    SMTP_Message message;
    smtpInitMail(session, message);
    // Send raw text message
    String textMsg = "Feeder activated\n";
    time_t t;
    time(&t);
    struct tm timeinfo;
    localtime_r(&t, &timeinfo);
    LogBuff[0] = 0;
    strftime(LogBuff, LOG_BUFFER_SIZE, "%A, %B %d %Y %H:%M:%S", &timeinfo);
    textMsg += LogBuff;
    if (pAlarm)
    {
        textMsg += "\nSource : ";
        textMsg += pAlarm->name;
    }
    if (htStr.length() > 0)
    {
        textMsg += "\n";
        textMsg += htStr;
    }
    textMsg += "\nWiFi connected: ";
    textMsg += WiFi.localIP().toString();
    message.text.content = textMsg.c_str();
    if (sendPhotos)
    {
        // The attachment data item
        SMTP_Attachment att;
        // Set the attachment info e.g.
        // file name, MIME type, file path, file storage type,
        // transfer encoding and content encoding
        att.descr.filename = "photo01.jpg";
        att.descr.mime = "image/jpg";
        att.file.path = "/photo01.jpg";
        att.file.storage_type = esp_mail_file_storage_type_flash;
        att.descr.transfer_encoding = Content_Transfer_Encoding::enc_base64;
        // Add attachment to the message
        message.addAttachment(att);
        message.resetAttachItem(att);
        att.descr.filename = "photo02.jpg";
        att.descr.mime = "image/jpg";
        att.file.path = "/photo02.jpg";
        att.file.storage_type = esp_mail_file_storage_type_flash;
        att.descr.transfer_encoding = Content_Transfer_Encoding::enc_base64;
        // Add attachment to the message
        message.addAttachment(att);
    }
    // Connect to server with the session config
    if (!SMTP.connect(&session))
        return;
    // Start sending Email and close the session
    if (!MailClient.sendMail(&SMTP, &message))
    {
        textMsg = "Error sending Email, ";
        textMsg += SMTP.errorReason();
        logln(textMsg.c_str());
        //[2022/08/11] - on I/O error try to send only text
        if (sendPhotos)
            smtpSendMail(false, pAlarm, htStr);
    }
    else
    {
        logln("Email sent");
    }
}

void smtpCallback(SMTP_Status status)
{
    Serial.println(status.info());
}

void smtpSave()
{
    logln("Save e-mail settings:");
    NVSImpl nvs("email", NVS_READWRITE);
    nvs.set_str("host", SMTP_Host);
    nvs.set_u16("port", SMTP_Port);
    nvs.set_i32("debug", SMTP_Debug);
    nvs.set_u8("enabled", SMTP_Enabled ? 1 : 0);
    nvs.set_str("fname", FROM_Name);
    nvs.set_str("fmail", FROM_EMail);
    nvs.set_str("fpw", FROM_Password);
    nvs.set_str("tname", TO_Name);
    nvs.set_str("tmail", TO_EMail);
    nvs.set_str("subj", EMail_Subject);
    nvs.set_u16("maxtry", SMTP_MaxTry);
    SMTP_SendLogAlarm.save();
    SMTP_EraseLogAlarm.save();
    smtpLog();
}
void smtpLoad()
{
    NVSImpl nvs("email", NVS_READONLY);
    nvs.get_str("host", SMTP_Host);
    nvs.get_u16("port", SMTP_Port);
    int32_t i32 = 0;
    if (nvs.get_i32("debug", i32))
        SMTP_Debug = (int)i32;
    uint8_t u8 = 0;
    if (nvs.get_u8("enabled", u8))
        SMTP_Enabled = (u8 != 0);
    nvs.get_str("fname", FROM_Name);
    nvs.get_str("fmail", FROM_EMail);
    nvs.get_str("fpw", FROM_Password);
    nvs.get_str("tname", TO_Name);
    nvs.get_str("tmail", TO_EMail);
    nvs.get_str("subj", EMail_Subject);
    nvs.get_u16("maxtry", SMTP_MaxTry);
    SMTP_SendLogAlarm.load();
    SMTP_EraseLogAlarm.load();
    smtpLog();
}

void smtpLog()
{
    logstr("EMail");
    if (SMTP_Enabled)
        logln(" - enabled");
    else
        logln(" - disabled");
    logstr("Host: ");
    logln(SMTP_Host.c_str());
    LogBuff[0] = 0;
    snprintf(LogBuff, LOG_BUFFER_SIZE, "Port: %u", SMTP_Port);
    logln(LogBuff);
    LogBuff[0] = 0;
    snprintf(LogBuff, LOG_BUFFER_SIZE, "Debug: %d", SMTP_Debug);
    logln(LogBuff);

    logstr("From name: ");
    logln(FROM_Name.c_str());
    logstr("From email: ");
    logln(FROM_EMail.c_str());
    logstr("To name: ");
    logln(TO_Name.c_str());
    logstr("To email: ");
    logln(TO_EMail.c_str());
    logstr("Subject: ");
    logln(EMail_Subject.c_str());
    LogBuff[0] = 0;
    snprintf(LogBuff, LOG_BUFFER_SIZE, "Max try: %u", SMTP_MaxTry);
    logln(LogBuff);
    // only on serial
    Serial.print("Password: ");
    Serial.println(FROM_Password.c_str());
    //!!!
    //logln("Password: ");
    //logln(FROM_Password.c_str());
}