// Virtual pet for the LILYGO T-Display-S3 Cyber Deck.
//
// The pet draws each frame on an off-screen "canvas" (a picture kept in
// memory) and then copies the finished picture to the LCD in one go. That
// stops the screen from flickering while the pet animates.
#pragma once

#include <Arduino.h>
#include <Arduino_GFX_Library.h>

// What the pet screen asks the main program to do next.
enum class PetRequest { None, ShowWifi };

// Call once in setup(), after the display has started.
// Returns false if there was not enough memory for the pet's canvas.
bool petBegin(Arduino_GFX *display);

// Call when the pet screen becomes the visible screen.
void petShow();

// Call every time around loop(). Food, fun and energy keep changing even
// while another screen is showing; the pet only draws when `visible` is true.
// `leftPressed` / `rightPressed` are true for exactly one loop per press.
PetRequest petUpdate(bool visible, bool leftPressed, bool rightPressed);
