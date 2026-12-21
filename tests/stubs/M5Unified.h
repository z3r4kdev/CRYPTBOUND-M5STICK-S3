// Stub do M5Unified/M5GFX: desenho vira no-op, mas o texto e medido
// (fonte padrao 6x8) para pegar frases que vazam da tela de 240x135.
#pragma once
#include "Arduino.h"
#include <vector>

#ifdef CB_RENDER
// Modo renderizador (tools/render): usa a LovyanGFX DE VERDADE (do
// M5GFX) desenhando em memoria, para as imagens do README saírem do
// mesmo codigo de desenho do firmware, pixel a pixel.
#include <lgfx/v1/platforms/device.hpp>
#include <lgfx/v1/platforms/common.hpp>
#include <lgfx/v1/LGFXBase.hpp>
#include <lgfx/v1/LGFX_Sprite.hpp>
using namespace lgfx::textdatum;
using lgfx::textdatum_t;
struct TextOverflow { std::string text; int x, y; };
extern std::vector<TextOverflow> g_textOverflows;
extern long g_drawCalls;
class M5GFX : public lgfx::LGFX_Sprite {
 public:
  M5GFX() { setColorDepth(16); createSprite(240, 135); }
  void setRotation(int) {}  // a tela ja e 240x135 aqui
  void setBrightness(uint8_t b) { bright = b; }
  uint8_t getBrightness() const { return bright; }
  uint8_t bright = 128;
};
class M5Canvas : public lgfx::LGFX_Sprite {
 public:
  explicit M5Canvas(M5GFX*) {}
  void pushSprite(int, int) { pushes++; }
  long pushes = 0;
};
#else

enum textdatum_t { top_left = 0, middle_left = 4, middle_center = 5,
                   middle_right = 6 };

struct TextOverflow { std::string text; int x, y; };
extern std::vector<TextOverflow> g_textOverflows;
extern long g_drawCalls;
extern std::vector<std::string> g_drawnTexts;   // tudo o que foi escrito
extern bool g_recordTexts;                       // (so quando o teste pede)

namespace lgfx {
class LovyanGFX {
 public:
  virtual ~LovyanGFX() {}
  int width() const { return 240; }
  int height() const { return 135; }
#define D(...) { (void)sizeof(#__VA_ARGS__); g_drawCalls++; }
  void fillScreen(uint16_t) D()
  void fillRect(int, int, int, int, uint16_t) D()
  void drawRect(int, int, int, int, uint16_t) D()
  void fillRoundRect(int, int, int, int, int, uint16_t) D()
  void drawRoundRect(int, int, int, int, int, uint16_t) D()
  void drawFastHLine(int, int, int, uint16_t) D()
  void drawFastVLine(int, int, int, uint16_t) D()
  void drawLine(int, int, int, int, uint16_t) D()
  void drawPixel(int, int, uint16_t) D()
  void fillCircle(int, int, int, uint16_t) D()
  void drawCircle(int, int, int, uint16_t) D()
  void fillEllipse(int, int, int, int, uint16_t) D()
  void drawEllipse(int, int, int, int, uint16_t) D()
  void fillTriangle(int, int, int, int, int, int, uint16_t) D()
  void drawArc(int, int, int, int, float, float, uint16_t) D()
#undef D
  void setTextDatum(textdatum_t d) { datum_ = d; }
  void setTextSize(int s) { size_ = s; }
  void setTextColor(uint16_t) {}
  int textWidth(const char* s) const { return (int)std::strlen(s) * 6 * size_; }
  void drawString(const char* s, int x, int y) {
    g_drawCalls++;
    if (g_recordTexts && *s) g_drawnTexts.push_back(s);
    int w = textWidth(s), x0 = x;
    if (datum_ == middle_center) x0 = x - w / 2;
    else if (datum_ == middle_right) x0 = x - w;
    if (*s && (x0 < 0 || x0 + w > 240 || y < 0 || y > 135))
      g_textOverflows.push_back({s, x, y});
  }
 protected:
  textdatum_t datum_ = top_left;
  int size_ = 1;
};
}  // namespace lgfx

class M5GFX : public lgfx::LovyanGFX {
 public:
  void setRotation(int) {}
  void setBrightness(uint8_t b) { bright = b; }
  uint8_t getBrightness() const { return bright; }
  uint8_t bright = 128;
};

class M5Canvas : public lgfx::LovyanGFX {
 public:
  explicit M5Canvas(M5GFX*) {}
  void setColorDepth(int) {}
  void setPsram(bool) {}
  void* createSprite(int w, int h) { buf_.resize((size_t)w * h); return buf_.data(); }
  void pushSprite(int, int) { pushes++; }
  void* getBuffer() { return buf_.empty() ? nullptr : buf_.data(); }
  long pushes = 0;
 private:
  std::vector<uint16_t> buf_;
};

#endif  // CB_RENDER

struct FakeButton {
  bool pressed = false;
  bool isPressed() const { return pressed; }
};
struct FakeSpeaker {
  void begin() {}
  void setVolume(uint8_t v) { volume = v; }
  void tone(float, uint32_t, int = 0, bool = true) { tones++; }
  void stop() {}
  uint8_t volume = 0;
  long tones = 0;
};
struct FakePower {
  int32_t getBatteryLevel() { return level; }
  int32_t level = 77;
};
struct FakeConfig {};
struct FakeM5 {
  M5GFX Display;
  FakeSpeaker Speaker;
  FakeButton BtnA, BtnB;
  FakePower Power;
  FakeConfig config() { return {}; }
  void begin(const FakeConfig&) {}
  void update() {}
};
extern FakeM5 M5;
