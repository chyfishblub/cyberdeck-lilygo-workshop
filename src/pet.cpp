#include "pet.h"

#include <Preferences.h>
#include <math.h>

// ---------------------------------------------------------------------------
// Things that are fun to change
// ---------------------------------------------------------------------------
static const char *PET_NAME = "MOCHI";

// How fast each need goes down, in milliseconds per point (100 points total).
constexpr uint32_t FOOD_DROP_MS = 12000;    // empty after about 20 minutes
constexpr uint32_t FUN_DROP_MS = 9000;      // empty after about 15 minutes
constexpr uint32_t ENERGY_DROP_MS = 15000;  // empty after about 25 minutes
constexpr uint32_t ENERGY_SLEEP_GAIN_MS = 1500;  // full again in ~2.5 minutes

constexpr int FEED_AMOUNT = 25;
constexpr int PLAY_FUN = 20;
constexpr int PLAY_ENERGY_COST = 8;
constexpr int PLAY_FOOD_COST = 4;
constexpr int TOO_TIRED_TO_PLAY = 15;

// ---------------------------------------------------------------------------
// Screen layout (320 x 170 landscape)
// ---------------------------------------------------------------------------
constexpr int SCREEN_W = 320;
constexpr int SCREEN_H = 170;
constexpr int SCENE_W = 206;   // left part: the pet
constexpr int MENU_Y = 144;    // bottom strip: the menu
constexpr int FRAME_MS = 40;   // about 25 frames per second

constexpr uint32_t ACTION_MS = 1600;   // how long eating/playing animations last
constexpr uint32_t MESSAGE_MS = 2200;  // how long a speech message stays
constexpr uint32_t SAVE_EVERY_MS = 60000;

constexpr uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) {
  return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

constexpr uint16_t PET_INK = rgb(41, 33, 53);
constexpr uint16_t PET_NIGHT = rgb(24, 20, 44);
constexpr uint16_t PET_SKY = rgb(255, 247, 223);
constexpr uint16_t PET_GROUND = rgb(184, 237, 159);
constexpr uint16_t PET_GROUND_NIGHT = rgb(70, 92, 84);
constexpr uint16_t PET_PINK = rgb(255, 118, 168);
constexpr uint16_t PET_BODY = rgb(150, 214, 255);
constexpr uint16_t PET_BODY_SHADE = rgb(110, 176, 230);
constexpr uint16_t PET_CHEEK = rgb(255, 160, 190);
constexpr uint16_t PET_WHITE = rgb(255, 255, 255);
constexpr uint16_t PET_YELLOW = rgb(255, 216, 92);
constexpr uint16_t PET_ORANGE = rgb(255, 150, 70);
constexpr uint16_t PET_RED = rgb(240, 80, 90);
constexpr uint16_t PET_GREY = rgb(120, 112, 130);

// ---------------------------------------------------------------------------
// Pet state
// ---------------------------------------------------------------------------
enum class Action { None, Eating, Playing };
enum MenuItem { MENU_FEED, MENU_PLAY, MENU_SLEEP, MENU_WIFI, MENU_COUNT };

struct Need {
  int value;
  uint32_t lastChange;
};

static Arduino_Canvas *canvas = nullptr;
static Preferences petPrefs;

static Need food = {80, 0};
static Need fun = {80, 0};
static Need energy = {80, 0};
static bool sleeping = false;
static int selected = MENU_FEED;

static Action action = Action::None;
static uint32_t actionStartedAt = 0;
static char message[32] = "";
static uint32_t messageAt = 0;

static uint32_t lastFrameAt = 0;
static uint32_t lastSaveAt = 0;
static bool needsSave = false;

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------
static void say(const char *text) {
  strncpy(message, text, sizeof(message) - 1);
  message[sizeof(message) - 1] = '\0';
  messageAt = millis();
}

static void changeNeed(Need &need, int amount) {
  need.value = constrain(need.value + amount, 0, 100);
  needsSave = true;
}

// Moves a need up or down by one point every `stepMs` milliseconds.
static void tickNeed(Need &need, uint32_t stepMs, int direction, uint32_t now) {
  while (now - need.lastChange >= stepMs) {
    need.lastChange += stepMs;
    if ((direction < 0 && need.value > 0) || (direction > 0 && need.value < 100)) {
      need.value += direction;
      needsSave = true;
    }
  }
}

static void saveNow() {
  petPrefs.begin("pet", false);
  petPrefs.putUChar("food", food.value);
  petPrefs.putUChar("fun", fun.value);
  petPrefs.putUChar("energy", energy.value);
  petPrefs.putBool("asleep", sleeping);
  petPrefs.end();
  needsSave = false;
  lastSaveAt = millis();
}

static void loadSaved() {
  petPrefs.begin("pet", true);
  food.value = petPrefs.getUChar("food", 80);
  fun.value = petPrefs.getUChar("fun", 80);
  energy.value = petPrefs.getUChar("energy", 80);
  sleeping = petPrefs.getBool("asleep", false);
  petPrefs.end();
}

static void textAt(const char *text, int x, int y, uint8_t size, uint16_t color) {
  canvas->setTextSize(size);
  canvas->setTextColor(color);
  canvas->setCursor(x, y);
  canvas->print(text);
}

static void textCentered(const char *text, int centerX, int y, uint8_t size, uint16_t color) {
  const int width = strlen(text) * 6 * size;
  textAt(text, centerX - width / 2, y, size, color);
}

// A thick curved line: positive `bend` curves down (smile), negative up (frown).
static void drawCurve(int cx, int cy, int halfWidth, int bend, int thickness, uint16_t color) {
  for (int i = -halfWidth; i <= halfWidth; ++i) {
    const float t = static_cast<float>(i) / halfWidth;
    const int y = cy + static_cast<int>(bend * (1.0f - t * t));
    canvas->fillCircle(cx + i, y, thickness, color);
  }
}

static void drawHeart(int x, int y, int size, uint16_t color) {
  canvas->fillCircle(x - size / 2, y, size / 2 + 1, color);
  canvas->fillCircle(x + size / 2, y, size / 2 + 1, color);
  canvas->fillTriangle(x - size - 1, y + 1, x + size + 1, y + 1, x, y + size + 3, color);
}

// ---------------------------------------------------------------------------
// Drawing
// ---------------------------------------------------------------------------
static const char *moodText() {
  if (sleeping) return "is sleeping";
  if (food.value < 25) return "is hungry!";
  if (energy.value < 25) return "is sleepy...";
  if (fun.value < 25) return "is bored";
  if (food.value > 60 && fun.value > 60 && energy.value > 60) return "is happy!";
  return "is okay";
}

static void drawScene(uint32_t now) {
  const uint16_t sky = sleeping ? PET_NIGHT : PET_SKY;
  canvas->fillRect(0, 0, SCENE_W, MENU_Y, sky);
  canvas->fillRect(0, 118, SCENE_W, MENU_Y - 118, sleeping ? PET_GROUND_NIGHT : PET_GROUND);

  if (sleeping) {
    // A few twinkling stars and a moon.
    for (int i = 0; i < 7; ++i) {
      const int sx = 14 + i * 29;
      const int sy = 26 + (i * 37) % 50;
      if (((now / 400) + i) % 3 != 0) canvas->fillCircle(sx, sy, 1, PET_YELLOW);
    }
    canvas->fillCircle(176, 34, 13, PET_YELLOW);
    canvas->fillCircle(183, 29, 12, PET_NIGHT);
  }

  // Name and mood at the top-left.
  char line[32];
  snprintf(line, sizeof(line), "%s %s", PET_NAME, moodText());
  textAt(line, 8, 7, 1, sleeping ? PET_WHITE : PET_INK);
}

static void drawPet(uint32_t now) {
  const bool sad = !sleeping && (food.value < 25 || fun.value < 25 || energy.value < 25);
  const uint32_t actionAge = now - actionStartedAt;

  // Gentle bounce while awake, slow breathing while asleep, jumps while playing.
  int cx = 102;
  int cy = 84;
  int squash = 0;
  if (action == Action::Playing) {
    const float phase = (actionAge % 533) / 533.0f;  // three hops
    cy -= static_cast<int>(sinf(phase * PI) * 22);
  } else if (sleeping) {
    squash = static_cast<int>(sinf(now / 900.0f) * 2);
  } else {
    cy += static_cast<int>(sinf(now / 260.0f) * (sad ? 1 : 3));
  }

  // Shadow, body, belly.
  canvas->fillEllipse(102, 124, 38, 6, sleeping ? rgb(50, 66, 62) : rgb(150, 205, 130));
  canvas->fillEllipse(cx, cy, 46 + squash, 38 - squash, PET_BODY);
  canvas->fillEllipse(cx + 4, cy + 12, 30, 20, PET_BODY_SHADE);
  canvas->fillEllipse(cx + 2, cy + 10, 28, 18, PET_BODY);
  // Little ears.
  canvas->fillTriangle(cx - 34, cy - 22, cx - 18, cy - 36, cx - 14, cy - 18, PET_BODY);
  canvas->fillTriangle(cx + 34, cy - 22, cx + 18, cy - 36, cx + 14, cy - 18, PET_BODY);
  canvas->fillTriangle(cx - 28, cy - 24, cx - 20, cy - 31, cx - 18, cy - 22, PET_PINK);
  canvas->fillTriangle(cx + 28, cy - 24, cx + 20, cy - 31, cx + 18, cy - 22, PET_PINK);

  // Cheeks.
  canvas->fillEllipse(cx - 27, cy + 6, 7, 4, PET_CHEEK);
  canvas->fillEllipse(cx + 27, cy + 6, 7, 4, PET_CHEEK);

  // Eyes: closed when sleeping or blinking, happy arcs while playing.
  const bool blinking = (now % 3600) < 140;
  const int eyeY = cy - 6;
  for (int side = -1; side <= 1; side += 2) {
    const int ex = cx + side * 16;
    if (sleeping || blinking) {
      drawCurve(ex, eyeY, 6, 2, 1, PET_INK);
    } else if (action == Action::Playing) {
      drawCurve(ex, eyeY + 2, 6, -4, 1, PET_INK);
    } else {
      canvas->fillEllipse(ex, eyeY, 6, 8, PET_INK);
      canvas->fillCircle(ex + 2, eyeY - 3, 2, PET_WHITE);
      if (sad) canvas->drawLine(ex - 7, eyeY - 12 - side * 2, ex + 7, eyeY - 12 + side * 2, PET_INK);
    }
  }

  // Mouth.
  const int mouthY = cy + 12;
  if (action == Action::Eating) {
    const bool open = (actionAge / 200) % 2 == 0;
    canvas->fillEllipse(cx, mouthY + 2, 7, open ? 6 : 2, PET_INK);
  } else if (sleeping) {
    canvas->fillCircle(cx, mouthY + 1, 2, PET_INK);
  } else if (sad) {
    drawCurve(cx, mouthY + 4, 7, -4, 1, PET_INK);
  } else {
    drawCurve(cx, mouthY, 8, 5, 1, PET_INK);
  }

  // Extras for each action.
  if (action == Action::Eating) {
    // A cookie that gets smaller with every bite.
    const int bites = actionAge / 400;
    const int r = max(2, 9 - bites * 2);
    canvas->fillCircle(cx + 40, mouthY + 4, r, PET_ORANGE);
    if (r > 4) canvas->fillCircle(cx + 38, mouthY + 2, 1, PET_INK);
  } else if (action == Action::Playing) {
    for (int i = 0; i < 3; ++i) {
      const int rise = (actionAge / 25 + i * 18) % 54;
      drawHeart(cx - 50 + i * 50, cy - 30 - rise, 5, PET_PINK);
    }
  } else if (sleeping) {
    const int drift = (now / 60) % 40;
    textAt("z", cx + 44, cy - 24 - drift / 2, 2, PET_WHITE);
    textAt("Z", cx + 56, cy - 40 - drift / 2, 2, PET_WHITE);
  }

  // Speech bubble for short messages.
  if (message[0] != '\0' && now - messageAt < MESSAGE_MS) {
    const int w = strlen(message) * 6 + 12;
    const int bx = constrain(102 - w / 2, 4, SCENE_W - w - 4);
    canvas->fillRoundRect(bx, 20, w, 17, 6, PET_WHITE);
    canvas->drawRoundRect(bx, 20, w, 17, 6, PET_INK);
    textAt(message, bx + 6, 25, 1, PET_INK);
  }
}

static void drawBar(const char *label, int value, int y) {
  const int x = SCENE_W + 10;
  const int w = SCREEN_W - x - 10;
  textAt(label, x, y, 1, PET_WHITE);
  char number[5];
  snprintf(number, sizeof(number), "%d", value);
  textAt(number, SCREEN_W - 10 - strlen(number) * 6, y, 1, PET_GREY);
  canvas->drawRect(x, y + 11, w, 10, PET_WHITE);
  const uint16_t color = value < 25 ? PET_RED : (value < 55 ? PET_YELLOW : PET_GROUND);
  canvas->fillRect(x + 2, y + 13, (w - 4) * value / 100, 6, color);
}

static void drawStats() {
  canvas->fillRect(SCENE_W, 0, SCREEN_W - SCENE_W, MENU_Y, PET_INK);
  drawBar("FOOD", food.value, 12);
  drawBar("FUN", fun.value, 46);
  drawBar("ENERGY", energy.value, 80);
  textAt("LEFT: choose", SCENE_W + 10, 112, 1, PET_GREY);
  textAt("RIGHT: do it", SCENE_W + 10, 125, 1, PET_GREY);
}

static void drawMenu() {
  static const char *labels[MENU_COUNT] = {"FEED", "PLAY", "SLEEP", "WI-FI"};
  const int itemW = SCREEN_W / MENU_COUNT;
  canvas->fillRect(0, MENU_Y, SCREEN_W, SCREEN_H - MENU_Y, PET_INK);
  for (int i = 0; i < MENU_COUNT; ++i) {
    const char *label = (i == MENU_SLEEP && sleeping) ? "WAKE" : labels[i];
    const int x = i * itemW;
    if (i == selected) {
      canvas->fillRoundRect(x + 4, MENU_Y + 3, itemW - 8, SCREEN_H - MENU_Y - 6, 5, PET_PINK);
      textCentered(label, x + itemW / 2, MENU_Y + 6, 2, PET_INK);
    } else {
      textCentered(label, x + itemW / 2, MENU_Y + 6, 2, PET_WHITE);
    }
  }
}

static void drawFrame(uint32_t now) {
  drawScene(now);
  drawPet(now);
  drawStats();
  drawMenu();
  canvas->flush();
}

// ---------------------------------------------------------------------------
// Actions
// ---------------------------------------------------------------------------
static void startAction(Action next) {
  action = next;
  actionStartedAt = millis();
}

static PetRequest doSelected() {
  if (action != Action::None) return PetRequest::None;  // let the animation finish

  switch (selected) {
    case MENU_FEED:
      if (sleeping) { say("Shh... zzz"); break; }
      if (food.value >= 95) { say("I'm full!"); break; }
      changeNeed(food, FEED_AMOUNT);
      startAction(Action::Eating);
      say("Yum yum!");
      break;
    case MENU_PLAY:
      if (sleeping) { say("Shh... zzz"); break; }
      if (energy.value < TOO_TIRED_TO_PLAY) { say("Too tired..."); break; }
      changeNeed(fun, PLAY_FUN);
      changeNeed(energy, -PLAY_ENERGY_COST);
      changeNeed(food, -PLAY_FOOD_COST);
      startAction(Action::Playing);
      say("Wheee!");
      break;
    case MENU_SLEEP:
      sleeping = !sleeping;
      energy.lastChange = millis();
      needsSave = true;
      say(sleeping ? "Good night!" : "Good morning!");
      break;
    case MENU_WIFI:
      return PetRequest::ShowWifi;
  }
  return PetRequest::None;
}

// ---------------------------------------------------------------------------
// Public functions
// ---------------------------------------------------------------------------
bool petBegin(Arduino_GFX *display) {
  canvas = new Arduino_Canvas(SCREEN_W, SCREEN_H, display);
  // GFX_SKIP_OUTPUT_BEGIN: the LCD is already started; only set up the canvas memory.
  if (!canvas->begin(GFX_SKIP_OUTPUT_BEGIN)) {
    delete canvas;
    canvas = nullptr;
    return false;
  }
  canvas->setTextWrap(false);
  loadSaved();
  const uint32_t now = millis();
  food.lastChange = fun.lastChange = energy.lastChange = now;
  lastSaveAt = now;
  return true;
}

void petShow() {
  lastFrameAt = 0;  // draw straight away
}

PetRequest petUpdate(bool visible, bool leftPressed, bool rightPressed) {
  if (!canvas) return PetRequest::None;
  const uint32_t now = millis();

  // Needs go down over time; sleeping refills energy instead.
  tickNeed(food, FOOD_DROP_MS, -1, now);
  tickNeed(fun, FUN_DROP_MS, -1, now);
  if (sleeping) {
    tickNeed(energy, ENERGY_SLEEP_GAIN_MS, +1, now);
    if (energy.value >= 100) {
      sleeping = false;
      energy.lastChange = now;
      say("Good morning!");
    }
  } else {
    tickNeed(energy, ENERGY_DROP_MS, -1, now);
  }

  if (action != Action::None && now - actionStartedAt >= ACTION_MS) action = Action::None;

  // Save to flash at most once a minute so the pet remembers after power-off.
  if (needsSave && now - lastSaveAt >= SAVE_EVERY_MS) saveNow();

  if (!visible) return PetRequest::None;

  PetRequest request = PetRequest::None;
  if (leftPressed) selected = (selected + 1) % MENU_COUNT;
  if (rightPressed) request = doSelected();

  if (leftPressed || rightPressed || now - lastFrameAt >= FRAME_MS) {
    lastFrameAt = now;
    drawFrame(now);
  }
  return request;
}
