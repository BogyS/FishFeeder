/*
  ESP32 Camera Sensor interface class for Arduino.
  Date: 2021-12-27

  Copyright (c) 2021 Hieromon Ikasamo.
  This software is released under the MIT License.
  https://opensource.org/licenses/MIT

  This class is an interface to the ESP32 Camera Driver, and contains an HTTP
  server that can convert frame data captured by the ESP32 Camera Driver into
  JPEG format and respond as HTTP content.
  The supported camera sensor devices and general limitations follow the ESP32
  Camera Driver specification.

  It is the HTTP Server instance of EDP-IDF that sends out the JPEG image
  frames captured by the camera sensor as HTTP content. The HTTP server, which
  is invoked by ESP32Cam class, can coexist with the ESP32 Arduino core
  WebServer library, and can be used in sketches with a web interface, such as
  AutoConnect, by isolating the ports of each http server.

  Related information is as follows:
    ESP32 Camera Driver Repository on the GitHub:
      https://github.com/espressif/esp32-camera
    ESP-IDF HTTP Server documentation:
      https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/protocols/esp_http_server.html
*/

#ifndef _ESP32WEBCAM_H_
#define _ESP32WEBCAM_H_

#include <memory>
#include "ESP32Cam.h"

// Default HTTP Server port
#ifndef ESP32CAM_DEFAULT_HTTPPORT
#define ESP32CAM_DEFAULT_HTTPPORT 3000
#endif // !ESP32CAM_DEFAULT_HTTPPORT

class ESP32WebCam
{
public:
  static const char _PATH_CAPTURE[];
  static const char _PATH_STREAM[];

  ESP32WebCam() : _stream_d(nullptr) {}
  ~ESP32WebCam();

  esp_err_t startCameraServer();
protected:
  static esp_err_t _captureHandler(httpd_req_t *req);
  static esp_err_t _streamHandler(httpd_req_t *req);
  static esp_err_t _sendResponse(httpd_req_t *req, 
    const uint16_t status, const char *mime, 
    const char *body, ssize_t bodyLen = 0);

private:
  typedef struct
  {
    httpd_req_t *req;
    size_t len;
  } _jpgChunking_t;

  static size_t _jpgEncodeStream(void *arg, size_t index, const void *data, size_t len);
  static long _random(long max);

  httpd_handle_t _stream_d; /**< HTTP Server it activated */

  // MIME type and frame boundary for transferring Motion-JPEG frames.
  static const char _ACCESS_CONTROL_ALLOW_ORIGIN[];
  static const char _CONTENT_DISPOSITION[];
  static const char _CONTENT_TYPE[];
  static const char _CONTENT_BOUNDARY[];
  static const char _CONTENT_PARTHEADER[];
};

#endif // !_ESP32WEBCAM_H_
