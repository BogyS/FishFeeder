#include "SPIFFSLog.h"

bool HasSPIFFS = false;
char LogBuff[LOG_BUFFER_SIZE];
bool localTimeOK = false;

void setupLog()
{
    LogBuff[0] = 0;
    if (!HasSPIFFS)
        return;
    if (SPIFFS.exists(LogFile))
        return;
    resetLog();
}

void resetLog()
{
    File f = SPIFFS.open(LogFile, "w");
    if (!f)
    {
        Serial.println("Log file open failed");
        return;
    }
    f.println("//Log file");
    f.close();
}

void logstr(const char *msg)
{
    Serial.print(msg);
    if (!HasSPIFFS)
        return;
    File f = SPIFFS.open(LogFile, "a");
    if (!f)
    {
        Serial.println("Log file open failed");
        return;
    }
    f.print(msg);
    f.close();
}
void logln(const char *msg)
{
    Serial.println(msg);
    if (!HasSPIFFS)
        return;
    File f = SPIFFS.open(LogFile, "a");
    if (!f)
    {
        Serial.println("Log file open failed");
        return;
    }
    f.println(msg);
    f.close();
}

void logln()
{
    logln("");
}

void logLocalTime()
{
    struct tm timeinfo;
    if (!getLocalTime(&timeinfo))
    {
        logln("Failed to obtain time");
        localTimeOK = false;
    }
    LogBuff[0] = 0;
    strftime(LogBuff, LOG_BUFFER_SIZE, "%A, %B %d %Y %H:%M:%S", &timeinfo);
    logln(LogBuff);
    localTimeOK = true;
}

void logBuffTime(time_t t)
{ // write time in LogBuff
    struct tm timeinfo;
    localtime_r(&t, &timeinfo);
    LogBuff[0] = 0;
    strftime(LogBuff, LOG_BUFFER_SIZE, "%A, %B %d %Y %H:%M:%S", &timeinfo);
}

void logTime(time_t t)
{
    logBuffTime(t);
    logln(LogBuff);
}

void logBuffHM(time_t t)
{
    struct tm timeinfo;
    localtime_r(&t, &timeinfo);
    LogBuff[0] = 0;
    strftime(LogBuff, LOG_BUFFER_SIZE, "%H:%M", &timeinfo);
}

void logHM(time_t t)
{
    logBuffHM(t);
    logln(LogBuff);
}

void logSPIFFS()
{
    if (!HasSPIFFS)
    {
        Serial.println("No SPIFFS!");
        return;
    }
    logstr("SPIFFS: ");
    logstr(formatBytes(SPIFFS.totalBytes()).c_str());
    logstr(" Used: ");
    logln(formatBytes(SPIFFS.usedBytes()).c_str());
}

void logMem()
{
    LogBuff[0] = 0;
    snprintf(LogBuff, LOG_BUFFER_SIZE, "Heap: %d", ESP.getHeapSize());
    logstr(LogBuff);
    LogBuff[0] = 0;
    snprintf(LogBuff, LOG_BUFFER_SIZE, " Free: %d", ESP.getFreeHeap());
    logln(LogBuff);
    LogBuff[0] = 0;
    snprintf(LogBuff, LOG_BUFFER_SIZE, "PSRAM: %d", ESP.getPsramSize());
    logstr(LogBuff);
    LogBuff[0] = 0;
    snprintf(LogBuff, LOG_BUFFER_SIZE, " Free: %d", ESP.getFreePsram());
    logln(LogBuff);
    if( !psramFound() )
    {
        logln("psramFound() - return false");
    }
    logln("Partition table:");
    logln("| Type | Sub |  Offset  |   Size   |       Label      |");
    logln("| ---- | --- | -------- | -------- | ---------------- |");
    esp_partition_iterator_t pi = esp_partition_find(ESP_PARTITION_TYPE_ANY, ESP_PARTITION_SUBTYPE_ANY, NULL);
    if (pi != NULL) {
        do {
            const esp_partition_t* p = esp_partition_get(pi);
            LogBuff[0] = 0;
            snprintf(LogBuff, LOG_BUFFER_SIZE, "|  %02x  | %02x  | 0x%06X | 0x%06X | %-16s |", 
            p->type, p->subtype, p->address, p->size, p->label);
            logln(LogBuff);
            pi = esp_partition_next(pi);
        } while( pi != NULL);
    }
    LogBuff[0] = 0;
    snprintf(LogBuff, LOG_BUFFER_SIZE, "Sketch size: %u", ESP.getSketchSize());
    logln(LogBuff);
    LogBuff[0] = 0;
    snprintf(LogBuff, LOG_BUFFER_SIZE, "Free size: %u", ESP.getFreeSketchSpace());
    logln(LogBuff);
}

//verify if file exist
bool checkFile(const char *path, size_t minSize) 
{
  File f = SPIFFS.open(path, "r");
  if(!f)
    return false;
  bool cf = ( f.size() > minSize );
  f.close();
  return cf; 
}

