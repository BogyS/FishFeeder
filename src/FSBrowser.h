#ifndef _FSBrowser_h_20220612
#define _FSBrowser_h_20220612

#include <WebServer.h>
#include <SPIFFS.h>

bool handleFileRead(WebServer& server, String path);
void handleFileUpload(WebServer &server);
void handleFileDelete(WebServer &server);
void handleFileCreate(WebServer &server);
void handleFileList(WebServer &server);
String formatBytes(size_t bytes);

#endif