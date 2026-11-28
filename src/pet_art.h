// Pixel-art drawings for MOCHI: the pet, its rooms, the top bar and the
// icon menu. Everything is drawn on a 160x85 picture (see pixel_art.h).
//
// No Arduino code lives here, so the same drawings can be previewed on a
// laptop. pet.cpp decides what MOCHI is doing; this file only draws it.
#pragma once

#include <stdint.h>

#include "pixel_art.h"

// The backgrounds MOCHI can live in. Change rooms with the ROOM menu item.
enum class Room : uint8_t { Bedroom, CloudIsland, UnderSea, Garden, StarryNight };
constexpr int ROOM_COUNT = 5;

enum class PetAction : uint8_t { None, Eating, Playing };

enum PetMenuItem { MENU_FEED, MENU_PLAY, MENU_SLEEP, MENU_GAME, MENU_ROOM, MENU_WIFI, MENU_COUNT };

// Everything needed to draw one frame.
struct PetView {
  uint32_t timeMs = 0;
  Room room = Room::Bedroom;
  uint32_t roomAgeMs = 60000;  // time since MOCHI entered this room
  bool sleeping = false;
  PetAction action = PetAction::None;
  uint32_t actionAgeMs = 0;
  int food = 80, fun = 80, energy = 80;  // 0..100
  float mochiX = 80;                     // centre of MOCHI, 0..159
  float lift = 0;                        // pixels above the ground (hopping)
  int selected = MENU_FEED;              // highlighted menu icon
  const char *name = "MOCHI";            // up to 7 letters
  bool wifiOnline = true;                // grey Wi-Fi icon when false
  const char *label = nullptr;           // shown in the top bar instead of the mood
  const char *message = nullptr;         // speech bubble text, or nullptr
};

const char *roomName(Room room);
const char *menuName(int item, bool sleeping);

void drawPetScreen(pix::Canvas &c, const PetView &v);
