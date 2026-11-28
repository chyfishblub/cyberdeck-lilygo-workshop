#include "pixel_screen.h"

void showPixelPicture(Arduino_GFX *lcd, const uint16_t *picture) {
  static uint16_t rows[pix::W * 2 * 2];  // two LCD rows
  for (int y = 0; y < pix::H; ++y) {
    const uint16_t *src = picture + y * pix::W;
    for (int x = 0; x < pix::W; ++x) {
      rows[2 * x] = src[x];
      rows[2 * x + 1] = src[x];
    }
    memcpy(rows + pix::W * 2, rows, pix::W * 2 * sizeof(uint16_t));
    lcd->draw16bitRGBBitmap(0, y * 2, rows, pix::W * 2, 2);
  }
}
