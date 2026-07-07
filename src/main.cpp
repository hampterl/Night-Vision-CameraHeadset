#include "esp_camera.h"
#include <TFT_eSPI.h>
#include <algorithm>

TFT_eSPI tft = TFT_eSPI();

// === AI THINKER PINOUT ===
#define PWDN_GPIO_NUM     32
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM      0
#define SIOD_GPIO_NUM     26
#define SIOC_GPIO_NUM     27

#define Y9_GPIO_NUM       35
#define Y8_GPIO_NUM       34
#define Y7_GPIO_NUM       39
#define Y6_GPIO_NUM       36
#define Y5_GPIO_NUM       21
#define Y4_GPIO_NUM       19
#define Y3_GPIO_NUM       18
#define Y2_GPIO_NUM        5
#define VSYNC_GPIO_NUM    25
#define HREF_GPIO_NUM     23
#define PCLK_GPIO_NUM     22

#define CHUNK_SIZE 256  // Optimal für SPI-Transfer

void setup() {
  Serial.begin(115200);
  
  // TFT
  tft.init();
  tft.setRotation(1);
  tft.fillScreen(TFT_BLACK);

  // Kamera
  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer   = LEDC_TIMER_0;
  config.pin_d0       = Y2_GPIO_NUM;
  config.pin_d1       = Y3_GPIO_NUM;
  config.pin_d2       = Y4_GPIO_NUM;
  config.pin_d3       = Y5_GPIO_NUM;
  config.pin_d4       = Y6_GPIO_NUM;
  config.pin_d5       = Y7_GPIO_NUM;
  config.pin_d6       = Y8_GPIO_NUM;
  config.pin_d7       = Y9_GPIO_NUM;
  config.pin_xclk     = XCLK_GPIO_NUM;
  config.pin_pclk     = PCLK_GPIO_NUM;
  config.pin_vsync    = VSYNC_GPIO_NUM;
  config.pin_href     = HREF_GPIO_NUM;
  config.pin_sscb_sda = SIOD_GPIO_NUM;
  config.pin_sscb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn     = PWDN_GPIO_NUM;
  config.pin_reset    = RESET_GPIO_NUM;

  config.xclk_freq_hz = 16500000;
  config.pixel_format = PIXFORMAT_GRAYSCALE; // Graustufen = schnell
  config.frame_size   = FRAMESIZE_QQVGA;     // 160x120
  config.fb_count     = 1;                   // WICHTIG: Nur 1 Buffer!
  config.grab_mode    = CAMERA_GRAB_WHEN_EMPTY; // Warte bis frei

  if (esp_camera_init(&config) != ESP_OK) {
    tft.fillScreen(TFT_RED);
    while (1);
  }
}

void loop() {
  camera_fb_t *fb = esp_camera_fb_get();
  if (!fb) return;

  int offsetX = (240 - 160) / 2; // 40
  int offsetY = (240 - 120) / 2; // 60
  
  tft.startWrite();
  tft.setAddrWindow(offsetX, offsetY, 160, 120);
  
  // Synchrone, blockierende Übertragung in Chunks
  uint16_t chunk[CHUNK_SIZE];
  int processed = 0;
  
  while (processed < fb->len) {
    int toProcess = std::min(CHUNK_SIZE, (int)(fb->len - processed));
    
    for (int i = 0; i < toProcess; i++) {
      uint8_t gray = fb->buf[processed + i];
      // Schnelle Graustufen-zu-RGB565 Konvertierung
      chunk[i] = ((gray >> 3) << 11) | ((gray >> 2) << 5) | (gray >> 3);
    }
    
    tft.pushPixels(chunk, toProcess);
    processed += toProcess;
  }
  
  tft.endWrite();
  
  esp_camera_fb_return(fb);
  // delay(10); // Optional: Reduziere für mehr FPS, erhöhe für Stabilität
}