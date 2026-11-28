// A tiny pixel-art drawing kit for a 160x85 picture.
//
// The picture is shown on the 320x170 LCD with every pixel as a 2x2 block,
// which gives the chunky pixel-art look. This file has no Arduino code in
// it, so the same drawings can also be previewed on a laptop.
#pragma once

#include <stdint.h>
#include <string.h>

namespace pix {

constexpr int W = 160;
constexpr int H = 85;

// Makes a 16-bit LCD colour (RGB565) from red, green and blue (0-255).
constexpr uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) {
  return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

// Blends colour a toward colour b. amount 0 = all a, 1 = all b.
uint16_t mix(uint16_t a, uint16_t b, float amount);

// A 4x4 checker-like pattern (0..1) used to blend two colours with pixels.
float bayer(int x, int y);

// One colour in a sprite: which letter, and what colour it means.
struct Pal {
  char key;
  uint16_t color;
};

class Canvas {
 public:
  explicit Canvas(uint16_t *pixels) : fb(pixels) {}

  // Only pixels inside this box (inclusive) are drawn.
  void clip(int x0, int y0, int x1, int y1);
  void noClip();

  void put(int x, int y, uint16_t c);
  uint16_t get(int x, int y) const;
  void tint(int x, int y, uint16_t c, float amount);
  void fill(int x, int y, int w, int h, uint16_t c);
  void tintRect(int x, int y, int w, int h, uint16_t c, float amount);
  void hline(int x, int y, int w, uint16_t c);
  void vline(int x, int y, int h, uint16_t c);
  void frame(int x, int y, int w, int h, uint16_t c);

  // Draws a picture written as text: each letter is one pixel, '.' is
  // see-through. `skipColumns` hides that many columns from the left.
  void sprite(const char *const *rows, int h, int x, int y, const Pal *pal, int palCount,
              bool flip = false, int skipColumns = 0);

  // Text in the classic 5x7 pixel font, 6 pixels per letter.
  void text(const char *s, int x, int y, uint16_t c);
  static int textWidth(const char *s) { return static_cast<int>(strlen(s)) * 6 - 1; }

  uint16_t *fb;

 private:
  int cx0 = 0, cy0 = 0, cx1 = W - 1, cy1 = H - 1;
};

}  // namespace pix
