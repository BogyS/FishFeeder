#include <esp32-hal.h>
#include <img_converters.h>
#include "ESP32Cam.h"
#include "SPIFFSLog.h"
#include "NVSImpl.h"

namespace ESP32Cam
{
  volatile SemaphoreHandle_t xMutex = NULL;

  int xclk_freq_hz = 16000000; // 20000000;
  uint8_t fb_count = 1;

  
  static const char *CAMERA_SETUP_NVS_KEYNAME = "cam_st";
  static const char *CAMERA_STATUS_SIZE_NVS_KEY = "sts";
  static const char *CAMERA_FREQ_NVS_KEY = "freq";
  static const char *CAMERA_FB_NVS_KEY = "fb";

  static const char *ESP32CAM_NVS_KEYNAME = "cam_s";
  static const char *ESP32CAM_NVS_KEYDEF = "cam_d";

  void defaults()
  {
    xclk_freq_hz = 16000000;
    fb_count = 1;
  }

  esp_err_t init()
  {
    esp_log_level_set("*", ESP_LOG_ERROR);
    // Sensor configuration
    camera_config_t config = {}; // 0 init
    config.pin_pwdn = PWDN_GPIO_NUM;
    config.pin_reset = RESET_GPIO_NUM;
    config.pin_xclk = XCLK_GPIO_NUM;
    config.pin_sccb_sda = SIOD_GPIO_NUM;
    config.pin_sccb_scl = SIOC_GPIO_NUM;
    config.pin_d7 = Y9_GPIO_NUM;
    config.pin_d6 = Y8_GPIO_NUM;
    config.pin_d5 = Y7_GPIO_NUM;
    config.pin_d4 = Y6_GPIO_NUM;
    config.pin_d3 = Y5_GPIO_NUM;
    config.pin_d2 = Y4_GPIO_NUM;
    config.pin_d1 = Y3_GPIO_NUM;
    config.pin_d0 = Y2_GPIO_NUM;
    config.pin_vsync = VSYNC_GPIO_NUM;
    config.pin_href = HREF_GPIO_NUM;
    config.pin_pclk = PCLK_GPIO_NUM;
    config.xclk_freq_hz = xclk_freq_hz;
    config.ledc_timer = LEDC_TIMER_0;
    config.ledc_channel = LEDC_CHANNEL_0;
    config.pixel_format = PIXFORMAT_JPEG;
    config.frame_size = FRAMESIZE_SVGA;
    config.jpeg_quality = 10;
    config.fb_count = fb_count;
    config.fb_location = CAMERA_FB_IN_PSRAM;
    config.grab_mode = CAMERA_GRAB_WHEN_EMPTY;
    config.sccb_i2c_port = 0; //???
    // Camera initialization
    esp_err_t err = esp_camera_init(&config);
    //if (err != ESP_OK)
    //  ESP_LOGE(ESP32CAM_LOGE_TAG, "%s init failed 0x%04x", ESP32CAM_NVS_KEYNAME, err);

    return err;
  }

  esp_err_t getStatus(camera_status_t *status)
  {
    sensor_t *_sensor = esp_camera_sensor_get();
    if (!_sensor)
      return ESP_FAIL;
    memcpy(status, (const void *)&_sensor->status, sizeof(camera_status_t));
    return ESP_OK;
  }

  esp_err_t setStatus(const camera_status_t &status)
  {
    sensor_t *_sensor = esp_camera_sensor_get();
    if (!_sensor)
      return ESP_FAIL;
    if (_sensor->pixformat == PIXFORMAT_JPEG)
      _sensor->set_framesize(_sensor, status.framesize);
    _sensor->set_quality(_sensor, status.quality);
    _sensor->set_brightness(_sensor, status.brightness);
    _sensor->set_contrast(_sensor, status.contrast);
    _sensor->set_saturation(_sensor, status.saturation);
    _sensor->set_sharpness(_sensor, status.sharpness);
    _sensor->set_denoise(_sensor, status.denoise);
    _sensor->set_special_effect(_sensor, status.special_effect);
    _sensor->set_whitebal(_sensor, status.awb);
    _sensor->set_wb_mode(_sensor, status.wb_mode);
    _sensor->set_awb_gain(_sensor, status.awb_gain);
    _sensor->set_exposure_ctrl(_sensor, status.aec);
    _sensor->set_aec2(_sensor, status.aec2);
    _sensor->set_ae_level(_sensor, status.ae_level);
    _sensor->set_aec_value(_sensor, status.aec_value);
    _sensor->set_gain_ctrl(_sensor, status.agc);
    _sensor->set_agc_gain(_sensor, status.agc_gain);
    _sensor->set_gainceiling(_sensor, (gainceiling_t)status.gainceiling);
    _sensor->set_bpc(_sensor, status.bpc);
    _sensor->set_wpc(_sensor, status.wpc);
    _sensor->set_raw_gma(_sensor, status.raw_gma);
    _sensor->set_lenc(_sensor, status.lenc);
    _sensor->set_hmirror(_sensor, status.hmirror);
    _sensor->set_vflip(_sensor, status.vflip);
    _sensor->set_dcw(_sensor, status.dcw);
    _sensor->set_colorbar(_sensor, status.colorbar);
    return ESP_OK;
  }

  bool loadSettings()
  {
    return (esp_camera_load_from_nvs(ESP32CAM_NVS_KEYNAME) == ESP_OK);
  }
  bool saveSettings()
  {
    NVSImpl nvs(CAMERA_SETUP_NVS_KEYNAME);
    nvs.set_i32(CAMERA_FREQ_NVS_KEY, (int32_t)xclk_freq_hz);
    nvs.set_u8(CAMERA_FB_NVS_KEY, (uint8_t)fb_count);

    return (esp_camera_save_to_nvs(ESP32CAM_NVS_KEYNAME) == ESP_OK);
  }

  bool loadDefSettings()
  {
    return (esp_camera_load_from_nvs(ESP32CAM_NVS_KEYDEF) == ESP_OK);
  }
  bool saveDefSettings()
  {
    return (esp_camera_save_to_nvs(ESP32CAM_NVS_KEYDEF) == ESP_OK);
  }

  void setup() // must be called from main setup
  {
    // Create semaphore to inform us when the timer has fired
    xMutex = xSemaphoreCreateMutex();
    xSemaphoreGive(xMutex);

    pinMode(FLASH_PIN, OUTPUT);

    NVSImpl nvs(CAMERA_SETUP_NVS_KEYNAME);
    uint16_t sts = (uint16_t)sizeof(camera_status_t);
    if (nvs.get_u16(CAMERA_STATUS_SIZE_NVS_KEY, sts))
    {
      if (sts != (uint16_t)sizeof(camera_status_t))
      {
        // ups status size changed - delete old saved values
        logln("CAM: status size changed - delete old saved values!");
        NVSImpl::Erase(ESP32CAM_NVS_KEYNAME);
        NVSImpl::Erase(ESP32CAM_NVS_KEYDEF);
      }
    }
    //set the current size
    nvs.set_u16(CAMERA_STATUS_SIZE_NVS_KEY, (uint16_t)sizeof(camera_status_t));
    int32_t i32;
    if (nvs.get_i32(CAMERA_FREQ_NVS_KEY, i32))
      xclk_freq_hz = (int)i32;
    uint8_t ui8;
    if (nvs.get_u8(CAMERA_FB_NVS_KEY, ui8))
      fb_count = ui8;
    // delete old nvs settings
    NVSImpl::Erase("ESP32Cam");
    NVSImpl::Erase("cam_def");
  }

  void deq()
  {
    xSemaphoreGive(xMutex);
  }

  portBASE_TYPE enq(TickType_t ms)
  {
    if (ms != portMAX_DELAY)
      ms = ms / portTICK_PERIOD_MS;
    return xSemaphoreTake(xMutex, ms);
  }

  void savePhoto2Spiffs(const char *path, uint16_t maxTry)
  {
    if (!HasSPIFFS)
      return;
    uint16_t cTry = 0;
    while( cTry < maxTry )
    {
      File file = SPIFFS.open(path, "w");
      if (!file)
        return;
      camera_fb_t *fb = esp_camera_fb_get();
      if( fb )
      {
        if (fb->format == PIXFORMAT_JPEG)
          file.write(fb->buf, fb->len);
        esp_camera_fb_return(fb);
      }
      file.close();
      if( checkFile(path) )
        return;
      cTry++;
    }
  }
} //namespace ESP32Cam

