#include <WiFi.h>
#include <WebServer.h>
#include <AutoConnect.h>
#include <AutoConnectCredential.h>
#include <OneButton.h>
#include <ESPmDNS.h>
#include "time.h"
#include "ESP32WebCam.h"
#include "WebPages.h"
#include "FeederServo.h"
#include "FeederWebPages.h"
#include "EMailWebPages.h"
#include "AuxWebPages.h"
#include "SPIFFSLog.h"
#include "NVSImpl.h"
#include "EMail.h"
#include "FAux.h"
#include "ClockWebPages.h"

WebServer Server;
AutoConnect Portal(Server);
AutoConnectConfig Config;

OneButton PushBt(ButtonPin, true, true);

const char Name[] = "Fish feeder ";
const char Ver[] = "v25.11.14.00";

// AutoConnectAUx entry point
const char* const _sensorUrl = "/_setting";
const char* const _setUrl = "/set";
const char* const _setDefUrl = "/setDef";
const char* const _feederUrl = "/_feeder";
const char* const _setFeederUrl = "/setFeeder";
const char* const _runFeederUrl = "/runFeeder";
const char* const _setDailyUrl = "/setDaily";
const char* const _setLogUrl = "/setLog";
// Endpoint that leads request to the root page to webcamview.html
const char* const _viewerUrl = "/webcam";
// Viewer-UI content
const char* const _logUrl = "/_log";
// email
const char* const _emailUrl = "/_email";
const char* const _setEMailUrl = "/setEMail";
// aux
const char* const _auxUrl = "/_aux";
const char* const _setAuxUrl = "/setAux";
const char* const _formatFSUrl = "/formatFS";
// clock
const char* const _clockUrl = "/_clock";
const char* const _setClockUrl = "/setTime";
const char* const _updateClockUrl = "/updateTime";

// ESP32WebCam instance
// Hosts a different web server than the one hosted by AutoConect.
ESP32WebCam webcam;

uint32_t getChipId()
{
    uint64_t macAddress = ESP.getEfuseMac();
    uint32_t id = 0;

    for (int i = 0; i < 17; i = i + 8)
    {
        id |= ((macAddress >> (40 - i)) & 0xff) << i;
    }
    return id;
}

// Assemble the query string for webcamview.html according the configuration
// by the sketch.
// The webcamview.html accepts the following query parameters:
// - host   (default: 0.0.0.0)
// - port   (default: 3000)
// - title  (default: hostname)
String viewerUrl()
{
    String url(_viewerUrl);
    url += "?host=";
    url += WiFi.localIP().toString();
    url += "&port=3000&title=FF_CAM-";
    url += String(getChipId(), HEX);
    return url;
}

void handleClock()
{
    time_t t;
    time(&t); // current time
    struct tm timeinfo;
    localtime_r(&t, &timeinfo);
    LogBuff[0] = 0;
    strftime(LogBuff, LOG_BUFFER_SIZE, "%A, %B %d %Y %H:%M:%S", &timeinfo);
    Serial.print("Handle Clock: ");
    Serial.println(LogBuff);
    Server.send(200, "text/plain", LogBuff);
}

void handleDHT()
{
    if (DHT11Enabled)
        DHT11.readHT();
    LogBuff[0] = 0;
    snprintf(LogBuff, LOG_BUFFER_SIZE, "H: %d %%; T: %d° C", DHT11.humidity, DHT11.temperature);
    Serial.print("Handle DHT: ");
    Serial.println(LogBuff);
    Server.send(200, "text/plain", LogBuff);
}

void handleLog()
{
    handleFileRead(Server, LogFile);
}

void handleRunFeeder()
{
    logln("Run feeder from AC");
    if (feeder.interval.enabled)
    {
        feeder.interval.setup(true); // will reset the time
        runFeeder(&feeder.interval);
    }
    else
        runFeeder(NULL);
    Server.sendHeader("Location", _feederUrl);
    Server.send(302, "text/plain", "");
    Server.client().stop();
}

void handleSetDaily()
{
    logln("Set daily from AC");
    feeder.morning.setup(true);
    feeder.noon.setup(true);
    feeder.evening.setup(true);
    Server.sendHeader("Location", _feederUrl);
    Server.send(302, "text/plain", "");
    Server.client().stop();
}

void handleSetLog()
{
    logln("Set log from AC");
    SMTP_SendLogAlarm.setup(true);
    SMTP_EraseLogAlarm.setup(true);
    Server.sendHeader("Location", _emailUrl);
    Server.send(302, "text/plain", "");
    Server.client().stop();
}

void handleUpdateTime()
{
    logln("Update time from AC");
    // init and get the time
    configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
    logstr("Local time: ");
    logLocalTime(); // wait for time
    Server.sendHeader("Location", _clockUrl);
    Server.send(302, "text/plain", "");
    Server.client().stop();
}

// Directs the request to the root to webcamview.html.
// This function exists only to assemble the query string.
void handleRootPage(void)
{
    Server.sendHeader("Location", viewerUrl());
    Server.send(302, "text/plain", "");
    Server.client().stop();
}

// Read webcamview.html from SPIFFS and send it to the client as response.
// The query string given by handleRootPage is taken over tby the 302-redirect.
void handleViewPage(void)
{
    if (WiFi.status() != WL_CONNECTED)
    {
        const char errMsg[] = "WiFi is disconnected.";

        logln(errMsg);
        Server.send(500, "text/plain", errMsg);
        return;
    }
    handleFileRead(Server, "/WebCamView.html");
}

String getSensor(AutoConnectAux& aux, PageArgument& args)
{
    AutoConnectAux& cameraSetup = *Portal.aux(_sensorUrl);
    camera_status_t status = {};
    if (ESP32Cam::getStatus(&status) != ESP_OK)
    {
        logln("Err: Failed to get camera sensor!");
    }
    // Framesize
    AutoConnectSelect& res = cameraSetup["res"].as<AutoConnectSelect>();
    switch (status.framesize)
    {
    case FRAMESIZE_UXGA:
        res.select("UXGA(1600x1200)");
        break;
    case FRAMESIZE_SXGA:
        res.select("SXGA(1280x1024)");
        break;
    case FRAMESIZE_XGA:
        res.select("XGA(1024x768)");
        break;
    case FRAMESIZE_SVGA:
        res.select("SVGA(800x600)");
        break;
    case FRAMESIZE_VGA:
        res.select("VGA(640x480)");
        break;
    case FRAMESIZE_CIF:
        res.select("CIF(400x296)");
        break;
    case FRAMESIZE_QVGA:
        res.select("QVGA(320x240)");
        break;
    case FRAMESIZE_HQVGA:
        res.select("HQVGA(240x176)");
        break;
    default:
        res.select("QQVGA(160x120)");
        break;
    }

    // Pixel granularity
    cameraSetup["qua"].as<AutoConnectRange>().value = status.quality;

    // Color solid adjustment
    cameraSetup["con"].as<AutoConnectRange>().value = status.contrast;
    cameraSetup["bri"].as<AutoConnectRange>().value = status.brightness;
    cameraSetup["sat"].as<AutoConnectRange>().value = status.saturation;

    // SE
    AutoConnectSelect& se = cameraSetup["se"].as<AutoConnectSelect>();
    switch (status.special_effect)
    {
    case 1:
        se.select("Negative");
        break;
    case 2:
        se.select("Grayscale");
        break;
    case 3:
        se.select("Red Tint");
        break;
    case 4:
        se.select("Green Tint");
        break;
    case 5:
        se.select("Blue Tint");
        break;
    case 6:
        se.select("Sepia");
        break;
    default: // 0
        se.select("No Effect");
        break;
    }
    // White Balance effection
    cameraSetup["awb"].as<AutoConnectCheckbox>().checked = status.awb ? true : false;
    cameraSetup["wbg"].as<AutoConnectCheckbox>().checked = status.awb_gain ? true : false;
    AutoConnectSelect& wbm = cameraSetup["wbm"].as<AutoConnectSelect>();
    switch (status.wb_mode)
    {
    case 1:
        wbm.select("Sunny");
        break;
    case 2:
        wbm.select("Cloudy");
        break;
    case 3:
        wbm.select("Office");
        break;
    case 4:
        wbm.select("Home");
        break;
    default: // 0
        wbm.select("Auto");
        break;
    }

    // Automatic Exposure Control, Turn off AEC to set the exposure level.
    cameraSetup["aec"].as<AutoConnectCheckbox>().checked = status.aec ? true : false;
    cameraSetup["dsp"].as<AutoConnectCheckbox>().checked = status.aec2 ? true : false;
    cameraSetup["ael"].as<AutoConnectRange>().value = status.ae_level;
    cameraSetup["exp"].as<AutoConnectRange>().value = (int)status.aec_value;

    // Automatic Gain Control
    cameraSetup["agc"].as<AutoConnectCheckbox>().checked = status.agc ? true : false;
    cameraSetup["agv"].as<AutoConnectRange>().value = status.agc_gain;
    cameraSetup["acl"].as<AutoConnectRange>().value = status.gainceiling;

    // Gamma (GMA) function is to compensate for the non-linear characteristics of
    // the sensor. Raw gamma compensates the image in the RAW domain.
    cameraSetup["gma"].as<AutoConnectCheckbox>().checked = status.raw_gma ? true : false;

    // Defect pixel cancellation, Black pixel and White pixel
    cameraSetup["bpc"].as<AutoConnectCheckbox>().checked = status.bpc ? true : false;
    cameraSetup["wpc"].as<AutoConnectCheckbox>().checked = status.wpc ? true : false;

    // Lense correction, According to the area where each pixel is located,
    // the module calculates a gain for the pixel, correcting each pixel with its
    // gain calculated to compensate for the light distribution due to lens curvature.
    cameraSetup["lec"].as<AutoConnectCheckbox>().checked = status.lenc ? true : false;

    // Mirror and Flip
    cameraSetup["hmi"].as<AutoConnectCheckbox>().checked = status.hmirror ? true : false;
    cameraSetup["vfl"].as<AutoConnectCheckbox>().checked = status.vflip ? true : false;

    // Reducing image frame UXGA to XGA
    cameraSetup["dcw"].as<AutoConnectCheckbox>().checked = status.dcw ? true : false;

    cameraSetup["colorbar"].as<AutoConnectCheckbox>().checked = status.colorbar ? true : false;

    cameraSetup["freq_hz"].as<AutoConnectInput>().value = ESP32Cam::xclk_freq_hz;
    cameraSetup["fb_count"].as<AutoConnectInput>().value = ESP32Cam::fb_count;

    return String();
}
// AutoConnectAux handler for CAMERA_SETUP_EXEC
// Read the camera status via the ESP32 Camera Driver and update it with the
// sensor parametes defined in each AutoConnect element in CAMERA_SETUP?PAGE.
String setSensor(AutoConnectAux& aux, PageArgument& args)
{
    AutoConnectAux& cameraSetup = *Portal.aux(_sensorUrl);
    camera_status_t status = {};
    // Take over the current settings
    ESP32Cam::getStatus(&status);

    // Framesize
    const String& resolution = cameraSetup["res"].as<AutoConnectSelect>().value();
    if (resolution == "UXGA(1600x1200)")
        status.framesize = FRAMESIZE_UXGA;
    else if (resolution == "SXGA(1280x1024)")
        status.framesize = FRAMESIZE_SXGA;
    else if (resolution == "XGA(1024x768)")
        status.framesize = FRAMESIZE_XGA;
    else if (resolution == "SVGA(800x600)")
        status.framesize = FRAMESIZE_SVGA;
    else if (resolution == "VGA(640x480)")
        status.framesize = FRAMESIZE_VGA;
    else if (resolution == "CIF(400x296)")
        status.framesize = FRAMESIZE_CIF;
    else if (resolution == "QVGA(320x240)")
        status.framesize = FRAMESIZE_QVGA;
    else if (resolution == "HQVGA(240x176)")
        status.framesize = FRAMESIZE_HQVGA;
    else if (resolution == "QQVGA(160x120)")
        status.framesize = FRAMESIZE_QQVGA;

    // Pixel granularity
    status.quality = (uint8_t)cameraSetup["qua"].as<AutoConnectRange>().value;

    // Color solid adjustment
    status.contrast = cameraSetup["con"].as<AutoConnectRange>().value;
    status.brightness = cameraSetup["bri"].as<AutoConnectRange>().value;
    status.saturation = cameraSetup["sat"].as<AutoConnectRange>().value;

    // SE
    const String& se = cameraSetup["se"].as<AutoConnectSelect>().value();
    if (se == "No Effect")
        status.special_effect = 0;
    if (se == "Negative")
        status.special_effect = 1;
    if (se == "Grayscale")
        status.special_effect = 2;
    if (se == "Red Tint")
        status.special_effect = 3;
    if (se == "Green Tint")
        status.special_effect = 4;
    if (se == "Blue Tint")
        status.special_effect = 5;
    if (se == "Sepia")
        status.special_effect = 6;

    // White Balance effection
    status.awb = cameraSetup["awb"].as<AutoConnectCheckbox>().checked ? 1 : 0;
    status.awb_gain = cameraSetup["wbg"].as<AutoConnectCheckbox>().checked ? 1 : 0;
    const String& wbMode = cameraSetup["wbm"].as<AutoConnectSelect>().value();
    if (wbMode == "Auto")
        status.wb_mode = 0;
    else if (wbMode == "Sunny")
        status.wb_mode = 1;
    else if (wbMode == "Cloudy")
        status.wb_mode = 2;
    else if (wbMode == "Office")
        status.wb_mode = 3;
    else if (wbMode == "Home")
        status.wb_mode = 4;

    // Automatic Exposure Control, Turn off AEC to set the exposure level.
    status.aec = cameraSetup["aec"].as<AutoConnectCheckbox>().checked ? 1 : 0;
    status.aec2 = cameraSetup["dsp"].as<AutoConnectCheckbox>().checked ? 1 : 0;
    status.ae_level = cameraSetup["ael"].as<AutoConnectRange>().value;
    status.aec_value = (uint16_t)cameraSetup["exp"].as<AutoConnectRange>().value;

    // Automatic Gain Control
    status.agc = cameraSetup["agc"].as<AutoConnectCheckbox>().checked ? 1 : 0;
    status.agc_gain = (uint8_t)cameraSetup["agv"].as<AutoConnectRange>().value;
    status.gainceiling = (uint8_t)cameraSetup["acl"].as<AutoConnectRange>().value;

    // Gamma (GMA) function is to compensate for the non-linear characteristics of
    // the sensor. Raw gamma compensates the image in the RAW domain.
    status.raw_gma = cameraSetup["gma"].as<AutoConnectCheckbox>().checked ? 1 : 0;

    // Defect pixel cancellation, Black pixel and White pixel
    status.bpc = cameraSetup["bpc"].as<AutoConnectCheckbox>().checked ? 1 : 0;
    status.wpc = cameraSetup["wpc"].as<AutoConnectCheckbox>().checked ? 1 : 0;

    // Lense correction, According to the area where each pixel is located,
    // the module calculates a gain for the pixel, correcting each pixel with its
    // gain calculated to compensate for the light distribution due to lens curvature.
    status.lenc = cameraSetup["lec"].as<AutoConnectCheckbox>().checked ? 1 : 0;

    // Mirror and Flip
    status.hmirror = cameraSetup["hmi"].as<AutoConnectCheckbox>().checked ? 1 : 0;
    status.vflip = cameraSetup["vfl"].as<AutoConnectCheckbox>().checked ? 1 : 0;

    // Reducing image frame UXGA to XGA
    status.dcw = cameraSetup["dcw"].as<AutoConnectCheckbox>().checked ? 1 : 0;

    status.colorbar = cameraSetup["colorbar"].as<AutoConnectCheckbox>().checked ? 1 : 0;

    ESP32Cam::xclk_freq_hz = (int)(cameraSetup["freq_hz"].as<AutoConnectInput>().value.toInt());
    ESP32Cam::fb_count = (uint8_t)(cameraSetup["fb_count"].as<AutoConnectInput>().value.toInt());

    // Reflecting the setting values on the sensor
    if (ESP32Cam::setStatus(status) != ESP_OK)
        logln("Err: Failed to set camera sensor!");
    else
        ESP32Cam::saveSettings();

    // Sends a redirect to forward to the root page displaying the streaming from
    // the camera.
    aux.redirect(viewerUrl().c_str());
    return String();
}

void handleDefSensor()
{
    logln("Cam def settings!");
    ESP32Cam::defaults();
    ESP32Cam::loadDefSettings();
    ESP32Cam::saveSettings();
    Server.sendHeader("Location", _sensorUrl);
    Server.send(302, "text/plain", "");
    Server.client().stop();
}

// helppers
namespace
{
    bool getEnabled(AutoConnectAux& aux, const char* name)
    {
        const String& enabled = aux[name].as<AutoConnectSelect>().value();
        return (enabled == "Enabled");
    }
    void setEnabled(AutoConnectAux& aux, const char* name, bool enabled)
    {
        aux[name].as<AutoConnectSelect>().select(enabled ? "Enabled" : "Disabled");
    }

    long getHM(AutoConnectAux& aux, const char* name)
    {
        long v = 0;
        const String& hm = aux[name].value;
        int i = hm.indexOf(':');
        if ((i < 0) && (i >= (int)hm.length()))
        {
            v = hm.toInt();
            v *= 60;
            return v;
        }
        if (i > 0)
        {
            String hs = hm.substring(0, (unsigned int)i);
            v = hs.toInt();
            v *= 3600;
        }
        String ms = hm.substring((unsigned int)(i + 1));
        long m = ms.toInt();
        m *= 60;
        v += m;
        return v;
    }

    void setHM(AutoConnectAux& aux, const char* name, long v)
    {
        long h = v / 3600;
        long m = v - h * 3600;
        m /= 60;
        String hms = String(h);
        hms += String(':');
        hms += String(m);
        aux[name].value = hms;
    }
}

// AutoConnectAux handler for FEEDER_SETUP_EXEC
String setFeeder(AutoConnectAux& aux, PageArgument& args)
{
    AutoConnectAux& feederSetup = *Portal.aux(_feederUrl);

    feeder.interval.enabled = getEnabled(feederSetup, "int_enabled");
    feeder.interval.inc = (long)(feederSetup["int_inc"].as<AutoConnectInput>().value.toFloat() * 3600);
    feeder.interval.value = (int)(feederSetup["int_val"].as<AutoConnectInput>().value.toFloat() * 10);

    feeder.morning.enabled = getEnabled(feederSetup, "m_enabled");
    feeder.morning.inc = getHM(feederSetup, "m_inc");
    feeder.morning.value = (int)(feederSetup["m_val"].as<AutoConnectInput>().value.toFloat() * 10);

    feeder.noon.enabled = getEnabled(feederSetup, "n_enabled");
    feeder.noon.inc = getHM(feederSetup, "n_inc");
    feeder.noon.value = (int)(feederSetup["n_val"].as<AutoConnectInput>().value.toFloat() * 10);

    feeder.evening.enabled = getEnabled(feederSetup, "e_enabled");
    feeder.evening.inc = getHM(feederSetup, "e_inc");
    feeder.evening.value = (int)(feederSetup["e_val"].as<AutoConnectInput>().value.toFloat() * 10);

    // save settings
    feeder.save();
    feeder.setup(false);
    // Sends a redirect to the log page
    aux.redirect(_logUrl);
    return String();
}

String getFeeder(AutoConnectAux& aux, PageArgument& args)
{
    AutoConnectAux& feederSetup = *Portal.aux(_feederUrl);

    setEnabled(feederSetup, "int_enabled", feeder.interval.enabled);
    feederSetup["int_inc"].value = ((float)feeder.interval.inc / 3600);
    feederSetup["int_val"].value = ((float)feeder.interval.value / 10.0);
    feederSetup["int_next"].value = feeder.interval.getNextAsStr();

    setEnabled(feederSetup, "m_enabled", feeder.morning.enabled);
    setHM(feederSetup, "m_inc", feeder.morning.inc);
    feederSetup["m_val"].value = ((float)feeder.morning.value / 10.0);
    feederSetup["m_next"].value = feeder.morning.getNextAsStr();

    setEnabled(feederSetup, "n_enabled", feeder.noon.enabled);
    setHM(feederSetup, "n_inc", feeder.noon.inc);
    feederSetup["n_val"].value = ((float)feeder.noon.value / 10.0);
    feederSetup["n_next"].value = feeder.noon.getNextAsStr();

    setEnabled(feederSetup, "e_enabled", feeder.evening.enabled);
    setHM(feederSetup, "e_inc", feeder.evening.inc);
    feederSetup["e_val"].value = ((float)feeder.evening.value / 10.0);
    feederSetup["e_next"].value = feeder.evening.getNextAsStr();

    return String();
}

// AutoConnectAux handler for EMAIL_SETUP_EXEC
String setEMail(AutoConnectAux& aux, PageArgument& args)
{
    AutoConnectAux& emailSetup = *Portal.aux(_emailUrl);

    SMTP_Enabled = getEnabled(emailSetup, "enabled");
    SMTP_Host = emailSetup["host"].value;
    SMTP_Port = (uint16_t)emailSetup["port"].as<AutoConnectInput>().value.toInt();
    FROM_Name = emailSetup["f_name"].value;
    FROM_EMail = emailSetup["f_email"].value;
    const String& pw1 = emailSetup["pw1"].value;
    const String& pw2 = emailSetup["pw2"].value;
    if (pw1 == pw2)
    {
        FROM_Password = pw1;
        // log
    }
    TO_Name = emailSetup["t_name"].value;
    TO_EMail = emailSetup["t_email"].value;
    EMail_Subject = emailSetup["subject"].value;

    SMTP_SendLogAlarm.enabled = getEnabled(emailSetup, "sendlog_enabled");
    SMTP_SendLogAlarm.inc = getHM(emailSetup, "sendlog_hm");

    SMTP_EraseLogAlarm.enabled = getEnabled(emailSetup, "eraselog_enabled");
    long d = (long)emailSetup["eraselog_d"].as<AutoConnectInput>().value.toInt();
    long hm = getHM(emailSetup, "eraselog_hm");
    SMTP_EraseLogAlarm.inc = d * 3600 * 24 + hm;

    SMTP_Debug = (int)emailSetup["debug"].as<AutoConnectInput>().value.toInt();
    SMTP_MaxTry = (uint16_t)emailSetup["max_try"].as<AutoConnectInput>().value.toInt();
    // save settings
    smtpSave();
    // Sends a redirect to the log page
    aux.redirect(_logUrl);
    return String();
}

String getEMail(AutoConnectAux& aux, PageArgument& args)
{
    AutoConnectAux& emailSetup = *Portal.aux(_emailUrl);
    setEnabled(emailSetup, "enabled", SMTP_Enabled);
    emailSetup["host"].value = SMTP_Host;
    emailSetup["port"].value = SMTP_Port;
    emailSetup["f_name"].value = FROM_Name;
    emailSetup["f_email"].value = FROM_EMail;
    emailSetup["pw1"].value = FROM_Password;
    emailSetup["pw2"].value = FROM_Password;
    emailSetup["t_name"].value = TO_Name;
    emailSetup["t_email"].value = TO_EMail;
    emailSetup["subject"].value = EMail_Subject;

    setEnabled(emailSetup, "sendlog_enabled", SMTP_SendLogAlarm.enabled);
    setHM(emailSetup, "sendlog_hm", SMTP_SendLogAlarm.inc);
    emailSetup["sendlog_next"].value = SMTP_SendLogAlarm.getNextAsStr();

    long v = SMTP_EraseLogAlarm.inc;
    long d = v / (3600 * 24); // 24h
    long hm = v - d * 3600 * 24;
    setEnabled(emailSetup, "eraselog_enabled", SMTP_EraseLogAlarm.enabled);
    emailSetup["eraselog_d"].value = d;
    setHM(emailSetup, "eraselog_hm", hm);
    emailSetup["eraselog_next"].value = SMTP_EraseLogAlarm.getNextAsStr();

    emailSetup["debug"].value = SMTP_Debug;
    emailSetup["max_try"].value = SMTP_MaxTry;

    return String();
}

// AutoConnectAux handler for AUX_SETUP_EXEC
String setAux(AutoConnectAux& aux, PageArgument& args)
{
    AutoConnectAux& auxSetup = *Portal.aux(_auxUrl);

    DHT11Enabled = getEnabled(auxSetup, "dht_enabled");
    DHT11Delay = (unsigned long)(auxSetup["dht_int"].as<AutoConnectInput>().value.toFloat() * 1000);

    LedEnabled = getEnabled(auxSetup, "led_enabled");
    LedBlink = getEnabled(auxSetup, "led_blink");
    LedOn = (unsigned long)(auxSetup["led_on"].as<AutoConnectInput>().value.toFloat() * 1000);
    LedOff = (unsigned long)(auxSetup["led_off"].as<AutoConnectInput>().value.toFloat() * 1000);
    LedOffShort = (unsigned long)(auxSetup["led_off_s"].as<AutoConnectInput>().value.toFloat() * 1000);

    RestartAlarm.inc = (long)(auxSetup["cpr_timeout"].as<AutoConnectInput>().value.toFloat() * 60);

    // save settings
    saveAux();
    setupAux();

    // Sends a redirect to the log page
    aux.redirect(_logUrl);
    return String();
}

String getAux(AutoConnectAux& aux, PageArgument& args)
{
    AutoConnectAux& auxSetup = *Portal.aux(_auxUrl);

    setEnabled(auxSetup, "dht_enabled", DHT11Enabled);
    auxSetup["dht_int"].value = ((float)DHT11Delay / 1000);

    setEnabled(auxSetup, "led_enabled", LedEnabled);
    setEnabled(auxSetup, "led_blink", LedBlink);
    auxSetup["led_on"].value = ((float)LedOn / 1000);
    auxSetup["led_off"].value = ((float)LedOff / 1000);
    auxSetup["led_off_s"].value = ((float)LedOffShort / 1000);

    auxSetup["cpr_timeout"].value = ((float)RestartAlarm.inc / 60);

    return String();
}

String handleFormatFS(AutoConnectAux& aux, PageArgument& args)
{
    Serial.print("Format ... ");
    bool f = SPIFFS.format();
    Serial.print(f ? "OK" : "Error");
    //try to log the result
    logln("Format SPIFFS from AC");
    if (f)
        logln("SPIFFS formatted.");
    else
        logln("Err: SPIFFS format failed!");
    // Sends a redirect to the log page
    aux.redirect(_logUrl);
    return String();
}

// AutoConnectAux handler for CLOCK_SETUP_EXEC
String setClock(AutoConnectAux& aux, PageArgument& args)
{
    AutoConnectAux& clockSetup = *Portal.aux(_clockUrl);
    feeder.saveTime.enabled = getEnabled(clockSetup, "clks_enabled");
    feeder.saveTime.inc = (long)(clockSetup["clks_int"].as<AutoConnectInput>().value.toFloat() * 3600);
    // ntp
    gmtOffset_sec = (long)(clockSetup["gmtOffset_sec"].as<AutoConnectInput>().value.toFloat() * 3600);
    daylightOffset_sec = (long)(clockSetup["daylightOffset_sec"].as<AutoConnectInput>().value.toFloat() * 3600);
    // set time
    const String& d = clockSetup["set_date"].value;
    const String& t = clockSetup["set_time"].value;
    logln("Set time: ");
    if ((d.length() > 0) && (t.length() > 0))
    {
        logln(d.c_str());
        logln(t.c_str());
        struct tm tmv;
        bool fClcok = false;
        if (sscanf(d.c_str(), "%d-%d-%d", &tmv.tm_year, &tmv.tm_mon, &tmv.tm_mday) == 3)
        {
            tmv.tm_year -= 1900;
            tmv.tm_mon--;
            if (sscanf(t.c_str(), "%d:%d.%d", &tmv.tm_hour, &tmv.tm_min, &tmv.tm_sec) == 3)
            {
                time_t tt = mktime(&tmv);
                struct timeval tv = {.tv_sec = tt, .tv_usec = 0};
                settimeofday(&tv, NULL);
                logln("Time updated:");
                fClcok = true;
            }
        }
        if (!fClcok)
        {
            logln("Time NOT updated:");
        }
        logLocalTime();
    }
    // save time settings
    feeder.saveTimeS();
    feeder.setupTimeS(false);
    // Sends a redirect to the log page
    aux.redirect(_logUrl);
    return String();
}

String getClock(AutoConnectAux& aux, PageArgument& args)
{
    AutoConnectAux& clockSetup = *Portal.aux(_clockUrl);
    setEnabled(clockSetup, "clks_enabled", feeder.saveTime.enabled);
    clockSetup["clks_int"].value = ((float)feeder.saveTime.inc / 3600);
    // ntp
    clockSetup["gmtOffset_sec"].value = (gmtOffset_sec / 3600);
    clockSetup["daylightOffset_sec"].value = (daylightOffset_sec / 3600);
    // set time
    clockSetup["set_date"].value = "";
    clockSetup["set_time"].value = "";
    return String();
}

void disconnectImpl()
{
    WiFi.disconnect();
    Config.immediateStart = true;
    Portal.config(Config);
    if (Portal.begin())
    {
        String str("WiFi connected: ");
        str += WiFi.localIP().toString();
        logln(str.c_str());
    }
}

void btnDoubleClick()
{
    logln("DoubleClick");
    disconnectImpl();
}

void btnLongPressStart()
{
    logln("Factory reset!");
    Led.blink(5);                       // blink 5 times fast
    ESP_ERROR_CHECK(nvs_flash_erase()); // erase default partition
    ESP_ERROR_CHECK(nvs_flash_init());  // re-init
    logln("Delete all credentials:");
    AutoConnectCredential credential;
    station_config_t config;
    uint8_t ent = credential.entries();
    while (ent--)
    {
        credential.load((int8_t)0, &config);
        logln((const char*)&config.ssid[0]);
        credential.del((const char*)&config.ssid[0]);
    }
    logln("Disconnect.");
    disconnectImpl();
}

void btnClick()
{
    logln("Click");
    // on click - do not send e-mail
    bool oldVal = SMTP_Enabled;
    SMTP_Enabled = false;
    if (feeder.interval.enabled)
    {
        feeder.interval.setup(true); // will reset the time
        runFeeder(&feeder.interval);
    }
    else
        runFeeder(NULL);
    SMTP_Enabled = oldVal;
}

bool startCP(IPAddress& ip)
{
    Led.setOn();
    String msg("C.P. started, IP:");
    msg += ip.toString();
    logln(msg.c_str());
    //[2022/8/11] - on captive portal time is not updated
    feeder.updateTime();
    AutoConnectCredential credential;
    uint8_t ent = credential.entries();
    if ((ent > 0) && (RestartAlarm.inc > 0))
    { // do not restart if no credentials are set
        RestartAlarm.enabled = true;
        RestartAlarm.setup(true);
    }
    return true;
}

void setup()
{
    delay(1000);
    Serial.begin(115200);
    Serial.println();

    if (!SPIFFS.begin(true))
    {
        Serial.println("An Error has occurred while mounting SPIFFS");
        HasSPIFFS = false;
    }
    else
    {
        HasSPIFFS = true;
    }

    NVSImpl::Setup();
    setupLog();
    // Attach the button functions
    PushBt.attachClick(btnClick);
    PushBt.attachDoubleClick(btnDoubleClick);
    PushBt.setPressTicks(3000);                     // 3 sec
    PushBt.attachLongPressStart(btnLongPressStart); // factory reset

    logln("--------------------");
    logstr(Name);
    logln(Ver);
    feeder.init(); // before camera!
    initAux();
    loadAux();
    setupAux();
    Led.setOff();
    // Initialize the image sensor during the start phase of the sketch.
    ESP32Cam::setup(); // create semaphore and set led pins
    esp_err_t err = ESP32Cam::init();
    if (err != ESP_OK)
    {
        LogBuff[0] = 0;
        snprintf(LogBuff, LOG_BUFFER_SIZE, "Camera init failed 0x%04x", err);
        logln(LogBuff);
    }
    else
        // Loading the image sensor configurarion UI provided by AutoConnectAux.
        // camera
        if (Portal.load(FPSTR(CAMERA_SETUP_PAGE)))
            Portal.on(_sensorUrl, getSensor);
    if (Portal.load(FPSTR(CAMERA_SETUP_EXEC)))
        Portal.on(_setUrl, setSensor);
    Server.on(_setDefUrl, handleDefSensor);
    // feeder
    if (Portal.load(FPSTR(FEEDER_SETUP_PAGE)))
        Portal.on(_feederUrl, getFeeder);
    if (Portal.load(FPSTR(FEEDER_SETUP_EXEC)))
        Portal.on(_setFeederUrl, setFeeder);
    Server.on(_runFeederUrl, handleRunFeeder);
    Server.on(_setDailyUrl, handleSetDaily);
    Server.on(_setLogUrl, handleSetLog);
    // email
    if (Portal.load(FPSTR(EMAIL_SETUP_PAGE)))
        Portal.on(_emailUrl, getEMail);
    if (Portal.load(FPSTR(EMAIL_SETUP_EXEC)))
        Portal.on(_setEMailUrl, setEMail);
    // aux
    if (Portal.load(FPSTR(AUX_SETUP_PAGE)))
        Portal.on(_auxUrl, getAux);
    if (Portal.load(FPSTR(AUX_SETUP_EXEC)))
        Portal.on(_setAuxUrl, setAux);
    if (Portal.load(FPSTR(AUX_FORMAT_EXEC)))
        Portal.on(_formatFSUrl, handleFormatFS);
    // clock
    if (Portal.load(FPSTR(CLOCK_SETUP_PAGE)))
        Portal.on(_clockUrl, getClock);
    if (Portal.load(FPSTR(CLOCK_SETUP_EXEC)))
        Portal.on(_setClockUrl, setClock);
    Server.on(_updateClockUrl, handleUpdateTime);
    // This sketch has two endpoints. One assigns the root page as the
    // entrance, and the other assigns a redirector to lead to the viewer-UI
    Server.on("/", handleRootPage);
    Server.on(_viewerUrl, handleViewPage);
    Server.on(_logUrl, handleLog);
    Server.on("/clock", handleClock);
    Server.on("/dht", handleDHT);
    // list directory
    Server.on("/list", HTTP_GET, []()
              { handleFileList(Server); });
    // load editor
    Server.on("/edit", HTTP_GET, []()
              { if(!handleFileRead(Server, "/edit.htm")) Server.send(404, "text/plain", "FileNotFound"); });
    // create file
    Server.on("/edit", HTTP_PUT, []()
              { handleFileCreate(Server); });
    // delete file
    Server.on("/edit", HTTP_DELETE, []()
              { handleFileDelete(Server); });
    // first callback is called after the request has ended with all parsed arguments
    // second callback handles file uploads at that location
    Server.on(
        "/edit", HTTP_POST, []()
        { Server.send(200, "text/plain", ""); },
        []()
        { handleFileUpload(Server); });
    // called when the url is not defined here - use it to load content from SPIFFS
    Portal.onNotFound([]()
                      { if(!handleFileRead(Server, Server.uri())) Server.send(404, "text/plain", "FileNotFound"); });
    // config
    Config.title = Name;
    Config.title += Ver;
    Config.ota = AC_OTA_BUILTIN;
    Config.otaExtraCaption = Ver;
    Config.apid = "FF_AP-";
    Config.apid += String(getChipId(), HEX);
    String auxStr("AP id: ");
    auxStr += Config.apid;
    logln(auxStr.c_str());
    Config.psk = "fishfeeder";
    Config.ticker = true; // Setting up WiFi connection indicator
    Config.tickerPort = 33;
    Config.tickerOn = LOW;
    Config.autoReconnect = true;
    Config.reconnectInterval = 6;
    //[7/28/2023] - hot-fix, before adding timeout CP block all
    Config.portalTimeout = 90000; // It will time out in 90 seconds
    Config.retainPortal = true;
    Portal.config(Config);
    // add file browser
    Portal.append("/edit", "Edit");
    Portal.append("/_log", "Log");
    Portal.onDetect(startCP); // call-back for AP start
    if (Portal.begin())
    {
        Led.setOff();
        auxStr = "WiFi connected: ";
        auxStr += WiFi.localIP().toString();
        logln(auxStr.c_str());
        // Allow hostname.local reach in the local segment by mDNS.
        MDNS.begin(WiFi.getHostname());
        MDNS.addService("http", "tcp", 80);
        LogBuff[0] = 0;
        snprintf(LogBuff, LOG_BUFFER_SIZE, "AutoConnect portal %s.local started", WiFi.getHostname());
        logln(LogBuff);
        // init and get the time
        configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
        // Activate ESP32WebCam while WiFi is connected.
        err = webcam.startCameraServer();
        if (err == ESP_OK)
        {
            LogBuff[0] = 0;
            snprintf(LogBuff, LOG_BUFFER_SIZE,
                     "Camera streaming server  %s ready, port 3000", WiFi.localIP().toString().c_str());
            logln(LogBuff);
            LogBuff[0] = 0;
            snprintf(LogBuff, LOG_BUFFER_SIZE,
                     "Endpoint Capture:%s, Stream:%s",
                     ESP32WebCam::_PATH_CAPTURE,
                     ESP32WebCam::_PATH_STREAM);
            logln(LogBuff);
            ESP32Cam::saveDefSettings();
            ESP32Cam::loadSettings();
        }
        else
        {
            LogBuff[0] = 0;
            snprintf(LogBuff, LOG_BUFFER_SIZE, "Camera server start failed 0x%04x\n", err);
            logln(LogBuff);
        }
    }
    smtpSetup();
    logSPIFFS();
    logMem();

    logstr("Local time: ");
    logLocalTime(); // wait for time
    if (!localTimeOK)
        Led.setDOn(LedOffShort);
    // after wifi an time set
    feeder.setup(false);
    smtpAlarmsSetup(false);

    NVSImpl::NVSLog();
    logln("**********");
}

wl_status_t WiFiStatus = WL_IDLE_STATUS;

void loop()
{
    PushBt.tick(); // Check the button
    wl_status_t wls = WiFi.status();
    if (WiFiStatus != wls)
        Led.setDOff((wls == WL_CONNECTED) ? LedOff : LedOffShort);
    if ((wls == WL_CONNECTED) && !localTimeOK)
    {
        logLocalTime(); // wait for time
        if (localTimeOK)
            Led.setDOn(LedOn);
    }
    WiFiStatus = wls;
    Portal.handleClient();
    feeder.loop();
    smtpLoop();
    // dht11
    if (DHT11.update())
    {
        //... mqtt
    }
    Led.update();
    RestartAlarm.update();
    // Allow CPU to switch to other tasks.
    delay(2);
}
