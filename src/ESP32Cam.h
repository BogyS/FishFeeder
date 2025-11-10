#ifndef _ESP32CAM_H_
#define _ESP32CAM_H_

#include <esp_err.h>
#include <esp_camera.h>
#include <esp_http_server.h>
#include "ESP32Cam_pins.h"

// When using the CORE_DEBUG_LEVEL macro switch to log the esp32cam class,
// TAG is an empty string.
#ifndef ESP32CAM_LOGE_TAG
#define ESP32CAM_LOGE_TAG
#endif // !ESP32CAM_LOGE_TAG

namespace ESP32Cam
{
  extern int xclk_freq_hz;
  extern uint8_t fb_count;

  esp_err_t init();
  esp_err_t getStatus(camera_status_t *status);
  esp_err_t setStatus(const camera_status_t &status);
  bool loadSettings();
  bool saveSettings();
  bool loadDefSettings();
  bool saveDefSettings();

  void savePhoto2Spiffs(const char *path, uint16_t maxTry);

  void defaults();
  void setup();  //must be called from main setup
  void deq();
  portBASE_TYPE enq(TickType_t ms);
};

#endif // !_ESP32CAM_H_
