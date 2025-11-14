#pragma once

//#pragma message ("[ESP MAIL] Custom_ESP_Mail_FS.h LOADED, using SPIFFS")

#ifdef ENABLE_IMAP
    #undef ENABLE_IMAP
#endif

// Use SPIFFS
#if defined(ESP32)
    #include <SPIFFS.h>
#endif
#undef ESP_MAIL_DEFAULT_FLASH_FS
#define ESP_MAIL_DEFAULT_FLASH_FS SPIFFS

// For ESP32, do not format SPIFFS or FFat if mounting failed
#ifdef ESP_MAIL_FORMAT_FLASH_IF_MOUNT_FAILED
    #undef ESP_MAIL_FORMAT_FLASH_IF_MOUNT_FAILED
#endif

//exclude all flash string that used for debug and error
//#define SILENT_MODE