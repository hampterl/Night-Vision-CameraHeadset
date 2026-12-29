#pragma once
#include "esp_camera.h"

// === Einstellungen zum Anpassen ===

// Bildausrichtung
constexpr uint8_t DISPLAY_ROTATION = 1;  // 0-3, in 90-Grad-Schritten
constexpr bool FLIP_VERTICAL = false;
constexpr bool MIRROR_HORIZONTAL = false;

// Helligkeit
constexpr int EXPOSURE_LEVEL = 1;  // -2 (dunkler) bis 2 (heller)
constexpr gainceiling_t MAX_GAIN = GAINCEILING_32X;  // Hoeher = heller, aber mehr Rauschen
constexpr bool LONG_EXPOSURE = false;  // true = heller im Dunkeln, evtl. weniger FPS

// Automatischer Kontrast
constexpr bool AUTO_CONTRAST = true;
constexpr int MIN_CONTRAST_SPAN = 48;  // Kleiner = staerkerer Kontrast, mehr Rauschen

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

#define FLASH_LED_GPIO_NUM 4  // Weisse Blitz-LED auf dem Board
