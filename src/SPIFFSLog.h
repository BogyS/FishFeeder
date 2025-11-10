#ifndef _SPIFFSLog_h_20220108
#define _SPIFFSLog_h_20220108

#include <WebServer.h>
#include <SPIFFS.h>
#include "FSBrowser.h"

extern bool HasSPIFFS;
const char LogFile[] = "/log.txt";
#define LOG_BUFFER_SIZE 512
extern char LogBuff[LOG_BUFFER_SIZE];

extern bool localTimeOK;

void resetLog();
void setupLog();
void logstr(const char *msg); // print/ln
void logln();
void logln(const char *msg);
void logLocalTime();        // update localTimeOK
void logBuffTime(time_t t); // write time in LogBuff
void logTime(time_t t);
void logBuffHM(time_t t);
void logHM(time_t t);
void logSPIFFS();
void logMem();
//verify if file exist
bool checkFile( const char *path, size_t minSize = 100 );

#endif