#pragma once
#include <stddef.h>
#include <stdint.h>

// Wandelt Graustufen in RGB565 um und spreizt dabei den Kontrast: Der im Bild
// tatsaechlich genutzte Helligkeitsbereich wird auf Schwarz bis Weiss gestreckt.
class ContrastMapper {
 public:
  ContrastMapper() { buildTable(); }

  // Passt den Bereich an das Bild an. Geglaettet, damit das Bild nicht flackert.
  void update(const uint8_t *pixels, size_t len, int minSpan) {
    constexpr size_t STEP = 7;  // Eine Stichprobe reicht und spart Rechenzeit
    uint32_t histogram[256] = {};
    uint32_t samples = 0;
    for (size_t i = 0; i < len; i += STEP) {
      histogram[pixels[i]]++;
      samples++;
    }
    if (samples == 0) return;

    // Die dunkelsten und hellsten 1 % ignorieren (Rauschen, Lichtpunkte)
    const uint32_t cut = samples / 100;
    int low = 0;
    for (uint32_t sum = histogram[0]; sum <= cut && low < 255;) sum += histogram[++low];
    int high = 255;
    for (uint32_t sum = histogram[255]; sum <= cut && high > 0;) sum += histogram[--high];

    // Mindestbreite, sonst wird bei flachem Bild nur Rauschen verstaerkt
    if (high - low < minSpan) {
      low = (low + high - minSpan) / 2;
      if (low < 0) low = 0;
      if (low > 255 - minSpan) low = 255 - minSpan;
      high = low + minSpan;
    }

    low_ += (low - low_) * 0.125f;
    high_ += (high - high_) * 0.125f;
    buildTable();
  }

  uint16_t operator[](uint8_t gray) const { return table_[gray]; }

 private:
  void buildTable() {
    const float scale = 255.0f / (high_ - low_);
    for (int i = 0; i < 256; i++) {
      float value = (i - low_) * scale;
      if (value < 0) value = 0;
      if (value > 255) value = 255;
      const uint8_t gray = static_cast<uint8_t>(value + 0.5f);
      const uint16_t rgb = ((gray >> 3) << 11) | ((gray >> 2) << 5) | (gray >> 3);
      // Das Display erwartet das High-Byte zuerst, der ESP32 speichert es zuletzt
      table_[i] = static_cast<uint16_t>((rgb << 8) | (rgb >> 8));
    }
  }

  float low_ = 0;
  float high_ = 255;
  uint16_t table_[256];
};
