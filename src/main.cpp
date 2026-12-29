#include <Arduino.h>
#include <TFT_eSPI.h>

#include "config.h"
#include "contrast.h"
#include "esp_camera.h"

constexpr size_t CHUNK_SIZE = 256;  // Pixel pro SPI-Paket
constexpr int MAX_FRAME_ERRORS = 3;
constexpr int CAMERA_START_ATTEMPTS = 4;

TFT_eSPI tft;
ContrastMapper contrast;

// Zeigt den Fehler an und startet neu, statt fuer immer haengen zu bleiben
void failAndRestart(const char *message, esp_err_t error) {
  Serial.printf("%s: 0x%x (%s)\n", message, error, esp_err_to_name(error));
  tft.fillScreen(TFT_RED);
  tft.setTextColor(TFT_WHITE, TFT_RED);
  tft.setTextSize(2);
  tft.setTextDatum(MC_DATUM);
  tft.drawString(message, tft.width() / 2, tft.height() / 2 - 12);
  tft.drawString("0x" + String(error, HEX), tft.width() / 2, tft.height() / 2 + 12);
  delay(5000);
  ESP.restart();
}

esp_err_t startCamera() {
  camera_config_t config = {};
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
  config.pin_sccb_sda = SIOD_GPIO_NUM;
  config.pin_sccb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn     = PWDN_GPIO_NUM;
  config.pin_reset    = RESET_GPIO_NUM;

  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_GRAYSCALE;
  config.frame_size   = FRAMESIZE_240X240;    // Fuellt das runde Display ganz aus
  config.fb_location  = CAMERA_FB_IN_DRAM;    // PSRAM ist aus, siehe platformio.ini

  // Zwei Buffer: Die Kamera nimmt schon auf, waehrend das Display zeichnet
  config.fb_count  = 2;
  config.grab_mode = CAMERA_GRAB_LATEST;      // Immer das neueste Bild
  esp_err_t error = esp_camera_init(&config);
  if (error == ESP_OK) return ESP_OK;

  // Notfall: mit einem Buffer (weniger RAM, dafuer langsamer)
  Serial.printf("Zwei Buffer gehen nicht (0x%x), versuche einen\n", error);
  config.fb_count  = 1;
  config.grab_mode = CAMERA_GRAB_WHEN_EMPTY;
  return esp_camera_init(&config);
}

// Die Kamera meldet sich nach dem Einschalten manchmal nicht. Kurz stromlos
// schalten hilft dann meistens.
esp_err_t startCameraWithRetry() {
  esp_err_t error = ESP_FAIL;
  for (int attempt = 1; attempt <= CAMERA_START_ATTEMPTS; attempt++) {
    error = startCamera();
    if (error == ESP_OK) return ESP_OK;
    Serial.printf("Kamera-Start %d von %d fehlgeschlagen: 0x%x\n", attempt, CAMERA_START_ATTEMPTS, error);
    pinMode(PWDN_GPIO_NUM, OUTPUT);
    digitalWrite(PWDN_GPIO_NUM, HIGH);
    delay(300);
    digitalWrite(PWDN_GPIO_NUM, LOW);
    delay(300);
  }
  return error;
}

void tuneSensor() {
  sensor_t *sensor = esp_camera_sensor_get();
  if (!sensor) return;
  sensor->set_exposure_ctrl(sensor, 1);
  sensor->set_gain_ctrl(sensor, 1);
  sensor->set_gainceiling(sensor, MAX_GAIN);
  sensor->set_ae_level(sensor, EXPOSURE_LEVEL);
  sensor->set_aec2(sensor, LONG_EXPOSURE);
  sensor->set_vflip(sensor, FLIP_VERTICAL);
  sensor->set_hmirror(sensor, MIRROR_HORIZONTAL);
}

void drawFrame(const camera_fb_t *fb) {
  alignas(4) uint16_t chunk[CHUNK_SIZE];  // pushPixels liest 32-bit-weise
  const size_t total = fb->width * fb->height;

  tft.startWrite();
  tft.setAddrWindow((tft.width() - (int)fb->width) / 2,
                    (tft.height() - (int)fb->height) / 2, fb->width, fb->height);
  for (size_t done = 0; done < total;) {
    const size_t count = min(CHUNK_SIZE, total - done);
    for (size_t i = 0; i < count; i++) chunk[i] = contrast[fb->buf[done + i]];
    tft.pushPixels(chunk, count);
    done += count;
  }
  tft.endWrite();
}

void logFps() {
  static uint32_t frames = 0;
  static uint32_t since = millis();
  frames++;
  const uint32_t elapsed = millis() - since;
  if (elapsed < 5000) return;
  Serial.printf("%.1f FPS, %u Bytes RAM frei\n", frames * 1000.0f / elapsed, ESP.getFreeHeap());
  frames = 0;
  since = millis();
}

void setup() {
  Serial.begin(115200);

#if TFT_DC != FLASH_LED_GPIO_NUM
  // Blitz-LED sicher ausschalten, sie wuerde blenden
  pinMode(FLASH_LED_GPIO_NUM, OUTPUT);
  digitalWrite(FLASH_LED_GPIO_NUM, LOW);
#endif

  tft.init();
  tft.setRotation(DISPLAY_ROTATION);
  tft.fillScreen(TFT_BLACK);

  const esp_err_t error = startCameraWithRetry();
  if (error != ESP_OK) failAndRestart("Kamera-Fehler", error);
  tuneSensor();
}

void loop() {
  static int frameErrors = 0;

  camera_fb_t *fb = esp_camera_fb_get();
  if (!fb || fb->len < fb->width * fb->height) {
    if (fb) esp_camera_fb_return(fb);
    if (++frameErrors >= MAX_FRAME_ERRORS) failAndRestart("Kein Bild", ESP_ERR_TIMEOUT);
    return;
  }
  frameErrors = 0;

  if (AUTO_CONTRAST) contrast.update(fb->buf, fb->len, MIN_CONTRAST_SPAN);
  drawFrame(fb);
  esp_camera_fb_return(fb);
  logFps();
}
