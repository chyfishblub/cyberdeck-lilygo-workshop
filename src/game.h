// Water Ring Toss: a pixel-art take on the classic handheld water game.
//
// Hold LEFT or RIGHT to pump a water jet. Rings shoot up, tumble and slowly
// sink. Land every ring on the two pegs to win. Hold both buttons for two
// seconds to go back to MOCHI.
//
// The game draws on a small 160x85 picture and shows every pixel as a 2x2
// block on the 320x170 LCD. That is what gives it the chunky pixel-art look.
#pragma once

#include <Arduino.h>
#include <Arduino_GFX_Library.h>

enum class GameResult { Playing, Exit };

// Call once in setup(), after the display has started.
// Returns false if there was not enough memory for the game's picture.
bool gameBegin(Arduino_GFX *display);

// Starts a fresh round.
void gameStart();

// Call every time around loop() while the game is showing.
// `...Held` is true while a button is held down; `...Pressed` is true for
// exactly one loop per press.
GameResult gameUpdate(bool leftHeld, bool rightHeld, bool leftPressed, bool rightPressed);

// Settings that the phone settings page can change. Each one is saved.
int gameDifficulty();  // 0 = easy, 1 = normal, 2 = hard
void gameSetDifficulty(int level);
uint32_t gameBestTimeMs();  // 0 = no best time yet
void gameResetBestTime();
