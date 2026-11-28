// Puts a 160x85 pixel-art picture on the 320x170 LCD, each pixel as a 2x2 block.
#pragma once

#include <Arduino_GFX_Library.h>

#include "pixel_art.h"

void showPixelPicture(Arduino_GFX *lcd, const uint16_t *picture);
