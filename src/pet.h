// MOCHI, the virtual pet for the LILYGO T-Display-S3 Cyber Deck.
//
// MOCHI is drawn as pixel art on a 160x85 picture kept in memory (see
// pet_art.cpp), then copied to the LCD in one go so nothing flickers.
#pragma once

#include <Arduino.h>
#include <Arduino_GFX_Library.h>

// What the pet screen asks the main program to do next.
enum class PetRequest { None, ShowWifi, ShowGame };

// Call once in setup(), after the display has started.
// Returns false if there was not enough memory for the pet's canvas.
bool petBegin(Arduino_GFX *display);

// Call when the pet screen becomes the visible screen.
void petShow();

// Call every time around loop(). Food, fun and energy keep changing even
// while another screen is showing; the pet only draws when `visible` is true.
// `leftPressed` / `rightPressed` are true for exactly one loop per press.
PetRequest petUpdate(bool visible, bool leftPressed, bool rightPressed);

// Settings that the phone settings page can change. Each one is saved.
const char *petName();
void petSetName(const char *name);  // up to 7 letters
int petRoom();
void petSetRoom(int room);
int petRoomCount();
const char *petRoomName(int room);
int petCareSpeed();  // 0 = relaxed, 1 = normal, 2 = busy
void petSetCareSpeed(int speed);

// Greys out the Wi-Fi icon in MOCHI's menu while the board is offline.
void petSetWifiOnline(bool online);
