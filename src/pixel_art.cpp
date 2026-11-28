#include "pixel_art.h"

// The display library's classic 5x7 font: 5 columns per letter, top row in bit 0.
#include "font/glcdfont.h"

namespace pix {

uint16_t mix(uint16_t a, uint16_t b, float amount) {
  if (amount <= 0) return a;
  if (amount >= 1) return b;
  const int ar = (a >> 11) & 31, ag = (a >> 5) & 63, ab = a & 31;
  const int br = (b >> 11) & 31, bg = (b >> 5) & 63, bb = b & 31;
  const int r = ar + static_cast<int>((br - ar) * amount + 0.5f);
  const int g = ag + static_cast<int>((bg - ag) * amount + 0.5f);
  const int bl = ab + static_cast<int>((bb - ab) * amount + 0.5f);
  return static_cast<uint16_t>((r << 11) | (g << 5) | bl);
}

static const uint8_t BAYER[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5};

float bayer(int x, int y) { return (BAYER[(y & 3) * 4 + (x & 3)] + 0.5f) / 16.0f; }

void Canvas::clip(int x0, int y0, int x1, int y1) {
  cx0 = x0 < 0 ? 0 : x0;
  cy0 = y0 < 0 ? 0 : y0;
  cx1 = x1 >= W ? W - 1 : x1;
  cy1 = y1 >= H ? H - 1 : y1;
}

void Canvas::noClip() {
  cx0 = 0;
  cy0 = 0;
  cx1 = W - 1;
  cy1 = H - 1;
}

void Canvas::put(int x, int y, uint16_t c) {
  if (x < cx0 || x > cx1 || y < cy0 || y > cy1) return;
  fb[y * W + x] = c;
}

uint16_t Canvas::get(int x, int y) const {
  if (x < 0 || x >= W || y < 0 || y >= H) return 0;
  return fb[y * W + x];
}

void Canvas::tint(int x, int y, uint16_t c, float amount) {
  if (x < cx0 || x > cx1 || y < cy0 || y > cy1) return;
  fb[y * W + x] = mix(fb[y * W + x], c, amount);
}

void Canvas::fill(int x, int y, int w, int h, uint16_t c) {
  for (int j = 0; j < h; ++j)
    for (int i = 0; i < w; ++i) put(x + i, y + j, c);
}

void Canvas::tintRect(int x, int y, int w, int h, uint16_t c, float amount) {
  for (int j = 0; j < h; ++j)
    for (int i = 0; i < w; ++i) tint(x + i, y + j, c, amount);
}

void Canvas::hline(int x, int y, int w, uint16_t c) { fill(x, y, w, 1, c); }

void Canvas::vline(int x, int y, int h, uint16_t c) { fill(x, y, 1, h, c); }

void Canvas::frame(int x, int y, int w, int h, uint16_t c) {
  hline(x, y, w, c);
  hline(x, y + h - 1, w, c);
  vline(x, y, h, c);
  vline(x + w - 1, y, h, c);
}

void Canvas::sprite(const char *const *rows, int h, int x, int y, const Pal *pal, int palCount,
                    bool flip, int skipColumns) {
  for (int r = 0; r < h; ++r) {
    const int w = static_cast<int>(strlen(rows[r]));
    for (int col = skipColumns; col < w; ++col) {
      const char k = rows[r][flip ? w - 1 - col : col];
      if (k == '.') continue;
      for (int i = 0; i < palCount; ++i) {
        if (pal[i].key == k) {
          put(x + col, y + r, pal[i].color);
          break;
        }
      }
    }
  }
}

void Canvas::text(const char *s, int x, int y, uint16_t c) {
  for (; *s; ++s, x += 6) {
    const unsigned char ch = static_cast<unsigned char>(*s);
    for (int col = 0; col < 5; ++col) {
      const uint8_t bits = font[ch * 5 + col];
      for (int row = 0; row < 7; ++row) {
        if (bits & (1 << row)) put(x + col, y + row, c);
      }
    }
  }
}

}  // namespace pix
