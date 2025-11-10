/*
  ESP32 Camera Sensor Web interface class implementation.
  Date: 2021-12-28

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
  is invoked by the esp32cam class, can coexist with the ESP32 Arduino core
  WebServer library, and can be used in sketches with a web interface, such as
  AutoConnect, by isolating the ports of each server.

  Related information is as follows:
    ESP32 Camera Driver Repository on the GitHub: https://github.com/espressif/esp32-camera
    ESP-IDF HTTP Server documentation:
      https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/protocols/esp_http_server.html
*/

#include <esp32-hal.h>
#include <FS.h>
#include <SD.h>
#include <SD_MMC.h>
#include "SPIFFSLog.h"
#include "ESP32WebCam.h"

const char ESP32WebCam::_PATH_CAPTURE[] = "/_capture";
const char ESP32WebCam::_PATH_STREAM[] = "/_stream";

// The ESP32Cam class is for streaming image data captured by ESP32-CAM on the
// Arduino framework via HTTP-based real-time transfer and uses one of the MIMEs,
// multipart/x-mixed-replace. https://www.w3.org/Protocols/rfc1341/7_2_Multipart.html
// The body part of the response is made up of multiple resources in order,
// and the dividing point of resource is defined by the following string.
const char ESP32WebCam::_ACCESS_CONTROL_ALLOW_ORIGIN[] = "Access-Control-Allow-Origin";
const char ESP32WebCam::_CONTENT_DISPOSITION[] = "Content-Disposition";
const char ESP32WebCam::_CONTENT_TYPE[] = "multipart/x-mixed-replace;boundary=%s";
const char ESP32WebCam::_CONTENT_BOUNDARY[] = "\r\n--%s\r\n";
const char ESP32WebCam::_CONTENT_PARTHEADER[] = "Content-Type:image/jpeg\r\nContent-Length:%u\r\n\r\n";

/**
 * ESP32WebCam destructor
 * Stop HTTP Server and purge ESP32Cam instance
 */
ESP32WebCam::~ESP32WebCam()
{
  if (_stream_d)
  {
    httpd_stop(_stream_d);
    _stream_d = nullptr;
  }
  esp_camera_deinit();
}

/**
 * Start Web server that allows to stream motion JPEG.
 * Streaming handler, capture handler and port number can be specified.
 * @return ESP_OK
 * @return ESP_ERR_HTTPD_TASK
 */
esp_err_t ESP32WebCam::startCameraServer()
{
  if (_stream_d)
  { // The HTTP server is already up and running.
    //ESP_LOGE(ESP32CAM_LOGE_TAG, "HTTP server is already started");
    return ESP_FAIL;
  }
  // Configure the httpd
  httpd_config_t serverConfig = HTTPD_DEFAULT_CONFIG();
  serverConfig.server_port = ESP32CAM_DEFAULT_HTTPPORT;
  // The requested number of handlers is 3 which is occupied by _capture, _prompt, and _stream.
  serverConfig.max_uri_handlers = 3;
  // The default stack size 4096 of the httpd task is insufficient to restart the SD
  // file system. Increase the stack size.
  serverConfig.stack_size = 8192;
  // Start httpd with the port number
  esp_err_t rc = httpd_start(&_stream_d, &serverConfig);

  if (rc == ESP_OK)
  {
    // Register streamUrl handler
    httpd_uri_t streamUri = {};
        streamUri.uri = ESP32WebCam::_PATH_STREAM;
        streamUri.method = HTTP_GET;
        streamUri.handler = ESP32WebCam::_streamHandler;
        streamUri.user_ctx = nullptr;
    // Register captureUrl handler
    httpd_uri_t captureUri = {};
        captureUri.uri = ESP32WebCam::_PATH_CAPTURE;
        captureUri.method = HTTP_GET;
        captureUri.handler = ESP32WebCam::_captureHandler;
        captureUri.user_ctx = nullptr;
    rc = httpd_register_uri_handler(_stream_d, &captureUri);
    //if (rc != ESP_OK)
    //  ESP_LOGE(ESP32CAM_LOGE_TAG, "%s handler could not register 0x%04x", ESP32WebCam::_PATH_CAPTURE, rc);
    rc = httpd_register_uri_handler(_stream_d, &streamUri);
    //if (rc != ESP_OK)
    //  ESP_LOGE(ESP32CAM_LOGE_TAG, "%s handler could not register 0x%04x", ESP32WebCam::_PATH_STREAM, rc);
  }
  //else
  //  ESP_LOGE(ESP32CAM_LOGE_TAG, "ESP32Cam httpd could not start 0x%04x", rc);

  return rc;
}

/**
 * Responds with a response content consisting of a single body.
 * The response to this function will contain the Access-Control-Allow-Origin: ANY header.
 * @param  req     HTTP request
 * @param  status  HTTP response code to be sent.
 * @param  mime    MIME type of the body to be sent content.
 * @param  body    The content body to be sent.
 * @param  bodyLen Content body length. It is optional.
 */
esp_err_t ESP32WebCam::_sendResponse(httpd_req_t *req, 
  uint16_t status, const char *mime, 
  const char *body, ssize_t bodyLen)
{
  const char *cStatus = "";

  switch (status)
  {
  case 200:
    cStatus = HTTPD_200;
    break;
  case 202:
    cStatus = "202 Accepted";
    break;
  case 400:
    cStatus = HTTPD_400;
    break;
  case 500:
    cStatus = HTTPD_500;
    break;
  }
  if (!bodyLen)
    bodyLen = strlen(body);
  httpd_resp_set_status(req, cStatus);
  httpd_resp_set_type(req, mime);
  httpd_resp_set_hdr(req, ESP32WebCam::_ACCESS_CONTROL_ALLOW_ORIGIN, "*");
  //if (status > 299)
  //{
  //  ESP_LOGE(ESP32CAM_LOGE_TAG, "%s", body);
  //}
  return httpd_resp_send(req, body, bodyLen);
}

/**
 * Chunking send converted JPEG image. This function will call back from frame2jpg_cb.
 * It writes the bytes of the output JPEG
 */
size_t ESP32WebCam::_jpgEncodeStream(void *arg, size_t index, const void *data, size_t len)
{
  _jpgChunking_t *j = reinterpret_cast<_jpgChunking_t *>(arg);

  if (!index)
    j->len = 0;
  if (httpd_resp_send_chunk(j->req, (const char *)data, len) != ESP_OK)
    return 0;

  j->len += len;
  return len;
}

/**
 * Capturing a still image from the image sensor and transferring it via HTTP
 * content. This function is an internal, static entry and URI handler.
 * If the format of the current sensor is other than JPEG, the response code
 * 200 will be sent along with a simple text message.
 * Also, if the capture of the image frame fails, a 500 response will be
 * returned to the client.
 * @param  req      The httpd_req_t structure passed from httpd.
 * @return ESP_OK   Image data has sent
 * @return ESP_FAIL
 */
esp_err_t ESP32WebCam::_captureHandler(httpd_req_t *req)
{
  esp_err_t rc;

  camera_fb_t *fb = esp_camera_fb_get();
  if (fb)
  {
    if (fb->format == PIXFORMAT_JPEG)
    {
      // Specifies it can be displayed inside the Web page.
      httpd_resp_set_hdr(req, ESP32WebCam::_CONTENT_DISPOSITION, "inline");
      rc = _sendResponse(req, 200, "image/jpeg", reinterpret_cast<const char *>(fb->buf), fb->len);
    }
    else
    {
      // Respond with JPEG converted buffer.
      httpd_resp_set_status(req, HTTPD_200);
      httpd_resp_set_type(req, "image/jpeg");
      httpd_resp_set_hdr(req, ESP32WebCam::_CONTENT_DISPOSITION, "inline");
      httpd_resp_set_hdr(req, ESP32WebCam::_ACCESS_CONTROL_ALLOW_ORIGIN, "*");

      _jpgChunking_t jChunk = {req, 0};
      rc = frame2jpg_cb(fb, 80, _jpgEncodeStream, &jChunk) ? ESP_OK : ESP_FAIL;
      httpd_resp_send_chunk(req, NULL, 0);
    }
    esp_camera_fb_return(fb);
  }
  else
  {
    _sendResponse(req, HTTPD_500_INTERNAL_SERVER_ERROR, "text/plain", "failed to esp_camera_fb_get");
    rc = ESP_FAIL;
  }
  return rc;
}

/**
 * The URL handler for streaming repeatedly sends the image data captured by
 * the sensor as a series of JPEG frames (Motion-JPEG) of multipart content.
 * @param  req      The httpd_req_t structure passed from httpd.
 * @return ESP_OK   Image data has sent
 * @return ESP_FAIL
 */
esp_err_t ESP32WebCam::_streamHandler(httpd_req_t *req)
{
  static const char bcharsnospace[] = "'()+,-./0123456789:=?abcdefghijklmnopqrstuvwxyz_ABCDEFGHIJKLMNOPQRSTUVWXYZ";
  char boundary[33];
  char mime[sizeof(_CONTENT_TYPE) + sizeof(boundary)];
  char contentBoundary[sizeof(boundary) + 6];

  // Assemble a boundary string from pseudo-random numbers.
  srand(esp_timer_get_time());
  uint8_t c = 0;
  while (c < sizeof(boundary) - 1)
    boundary[c++] = bcharsnospace[(int)_random(sizeof(bcharsnospace) - 1)];
  boundary[c] = '\0';
  sprintf(mime, _CONTENT_TYPE, (const char *)boundary);
  sprintf(contentBoundary, _CONTENT_BOUNDARY, (const char *)boundary);

  // Send headers
  // HTTP/1.1 200
  // Content-Type: multipart/x-mixed-replace;boundary={contentBoundary}
  // Access-Control-Allow-Origin: *
  // X-Framerate: 60
  httpd_resp_set_type(req, mime);
  httpd_resp_set_hdr(req, ESP32WebCam::_ACCESS_CONTROL_ALLOW_ORIGIN, "*");
  httpd_resp_set_hdr(req, "X-Framerate", "60");

  // Repeated transmission of captured JPEG frames
  esp_err_t rc = ESP_OK;
  while (rc == ESP_OK)
  {
    uint8_t *jpegBuffer;
    size_t jpegSize;

    // Indicates the output buffer of the image sensor.
    camera_fb_t *fb = esp_camera_fb_get();

    if (fb)
    {
      if (fb->format == PIXFORMAT_JPEG)
      {
        // If the pixel format of the image sensor is JPEG, it can be read
        // directly from the frame buffer.
        jpegBuffer = fb->buf;
        jpegSize = fb->len;
      }
      else
      {
        // If the scene is not in JPEG format, it will attempt to revert to
        // JPEG, but this does not always work. Since most of the failures are
        // due to lack of memory, you can avoid conversion errors by reducing
        // the JPEG quality of the resulting image.
        bool jpegcc = frame2jpg(fb, 80, &jpegBuffer, &jpegSize);
        esp_camera_fb_return(fb);
        fb = nullptr;
        if (!jpegcc)
        {
          _sendResponse(req, 500, "text/plain", "_streamHandler failed to frame2jpg");
          rc = ESP_FAIL;
          break;
        }
      }
    }
    else
    {
      _sendResponse(req, 500, "text/plain", "_streamHandler failed to esp_camera_fb_get");
      rc = ESP_FAIL;
      break;
    }

    // The body of the content is sent in chunks.
    // Transfer-Encoding: chunked
    // [CRLF]
    // --{contentBoundary}
    // Content-Type: image/jpeg
    // Content-Length: {jpegSize}
    // [CRLF]
    // JPEG Frame - One shot from {jpegBuffer}
    // REPEAT IMMEDIATELY FROM [CRLF]--{contentBoundary}
    if (ESP32Cam::enq(5000) == pdTRUE)
    {
      if ((rc = httpd_resp_send_chunk(req, contentBoundary, sizeof(contentBoundary))) == ESP_OK)
      {
        char partialHeader[sizeof(_CONTENT_PARTHEADER) + 12];
        int hdrSize = sprintf(partialHeader, _CONTENT_PARTHEADER, jpegSize);
        if ((rc = httpd_resp_send_chunk(req, (const char *)partialHeader, hdrSize)) == ESP_OK)
        {
          rc = httpd_resp_send_chunk(req, (const char *)jpegBuffer, jpegSize);
        }
      }
      ESP32Cam::deq();
    }

    if (fb)
    {
      esp_camera_fb_return(fb);
      fb = nullptr;
      jpegBuffer = nullptr;
    }
    else if (jpegBuffer)
    {
      free(jpegBuffer);
      jpegBuffer = nullptr;
    }
  }

  return rc;
}

/**
 * Generates pseudo-random numbers.
 * This function is only quoted for boundary string generation for multipart
 * content.
 * @param  max  Maximum range of random numbers to be generated.
 * @return A generated random number.
 */
long ESP32WebCam::_random(long max)
{
  uint32_t x = esp_random();
  uint64_t m = uint64_t(x) * uint64_t(max);
  uint32_t l = uint32_t(m);
  if (l < max)
  {
    uint32_t t = -max;
    if (t >= max)
    {
      t -= max;
      if (t >= max)
        t %= max;
    }
    while (l < t)
    {
      x = esp_random();
      m = uint64_t(x) * uint64_t(max);
      l = uint32_t(m);
    }
  }
  return m >> 32;
}

