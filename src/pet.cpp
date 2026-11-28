// MOCHI's behaviour: needs, menu actions, wandering, saving.
// The drawing lives in pet_art.cpp.
#include "pet.h"

#include <Preferences.h>
#include <math.h>

#include "pet_art.h"
#include "pixel_screen.h"

namespace {

// ---------------------------------------------------------------------------
// Things that are fun to change
// ---------------------------------------------------------------------------
// How fast each need goes down, in milliseconds per point (100 points total).
constexpr uint32_t FOOD_DROP_MS = 12000;         // empty after about 20 minutes
constexpr uint32_t FUN_DROP_MS = 9000;           // empty after about 15 minutes
constexpr uint32_t ENERGY_DROP_MS = 15000;       // empty after about 25 minutes
constexpr uint32_t ENERGY_SLEEP_GAIN_MS = 1500;  // full again in ~2.5 minutes

constexpr int FEED_AMOUNT = 25;
constexpr int PLAY_FUN = 20;
constexpr int PLAY_ENERGY_COST = 8;
constexpr int PLAY_FOOD_COST = 4;
constexpr int TOO_TIRED_TO_PLAY = 15;

constexpr float WALK_SPEED = 14.0f;  // pixels per second while hopping around

constexpr uint32_t FRAME_MS = 40;       // about 25 frames per second
constexpr uint32_t ACTION_MS = 1600;    // how long eating/playing lasts
constexpr uint32_t MESSAGE_MS = 2200;   // how long a speech bubble stays
constexpr uint32_t LABEL_MS = 1800;     // how long a menu name shows in the top bar
constexpr uint32_t SAVE_EVERY_MS = 60000;

// ---------------------------------------------------------------------------
// State
// ---------------------------------------------------------------------------
struct Need {
  int value;
  uint32_t lastChange;
};

Arduino_GFX *lcd = nullptr;
uint16_t *picture = nullptr;  // 160x85 pixel-art picture
Preferences petPrefs;

Need food = {80, 0};
Need fun = {80, 0};
Need energy = {80, 0};
bool sleeping = false;
Room room = Room::Bedroom;
uint32_t roomChangedAt = 0;  // for the Starry Night "paint-in" effect
int selected = MENU_FEED;
char name[8] = "MOCHI";
int careSpeed = 1;  // 0 relaxed, 1 normal, 2 busy
bool wifiOnline = false;

// Care speed stretches or shrinks how long each need takes to drop.
uint32_t careInterval(uint32_t normalMs) {
  static const uint8_t SCALE[3] = {4, 2, 1};  // relaxed x2, normal x1, busy x0.5
  return normalMs * SCALE[careSpeed] / 2;
}

PetAction action = PetAction::None;
uint32_t actionStartedAt = 0;
char message[24] = "";
uint32_t messageAt = 0;
const char *label = nullptr;
uint32_t labelAt = 0;

float mochiX = 80;
float targetX = 80;
float hopPhase = 0;
uint32_t nextWanderAt = 0;

uint32_t lastFrameAt = 0;
uint32_t lastUpdateAt = 0;
uint32_t lastSaveAt = 0;
bool needsSave = false;

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------
void say(const char *text) {
  strncpy(message, text, sizeof(message) - 1);
  message[sizeof(message) - 1] = '\0';
  messageAt = millis();
}

void showLabel(const char *text) {
  label = text;
  labelAt = millis();
}

void changeNeed(Need &need, int amount) {
  need.value = constrain(need.value + amount, 0, 100);
  needsSave = true;
}

// Moves a need up or down by one point every `stepMs` milliseconds.
void tickNeed(Need &need, uint32_t stepMs, int direction, uint32_t now) {
  while (now - need.lastChange >= stepMs) {
    need.lastChange += stepMs;
    if ((direction < 0 && need.value > 0) || (direction > 0 && need.value < 100)) {
      need.value += direction;
      needsSave = true;
    }
  }
}

void saveNow() {
  petPrefs.begin("pet", false);
  petPrefs.putUChar("food", food.value);
  petPrefs.putUChar("fun", fun.value);
  petPrefs.putUChar("energy", energy.value);
  petPrefs.putBool("asleep", sleeping);
  petPrefs.putUChar("room", static_cast<uint8_t>(room));
  petPrefs.putString("name", name);
  petPrefs.putUChar("care", careSpeed);
  petPrefs.end();
  needsSave = false;
  lastSaveAt = millis();
}

void loadSaved() {
  petPrefs.begin("pet", false);
  food.value = petPrefs.getUChar("food", 80);
  fun.value = petPrefs.getUChar("fun", 80);
  energy.value = petPrefs.getUChar("energy", 80);
  sleeping = petPrefs.getBool("asleep", false);
  const uint8_t savedRoom = petPrefs.getUChar("room", 0);
  room = savedRoom < ROOM_COUNT ? static_cast<Room>(savedRoom) : Room::Bedroom;
  if (petPrefs.isKey("name")) petPrefs.getString("name", name, sizeof(name));
  if (!name[0]) strcpy(name, "MOCHI");
  careSpeed = constrain(petPrefs.getUChar("care", 1), 0, 2);
  petPrefs.end();
}

void startAction(PetAction next) {
  action = next;
  actionStartedAt = millis();
}

PetRequest doSelected() {
  if (action != PetAction::None) return PetRequest::None;  // let the animation finish

  switch (selected) {
    case MENU_FEED:
      if (sleeping) { say("SHH... ZZZ"); break; }
      if (food.value >= 95) { say("I'M FULL!"); break; }
      changeNeed(food, FEED_AMOUNT);
      startAction(PetAction::Eating);
      say("YUM YUM!");
      break;
    case MENU_PLAY:
      if (sleeping) { say("SHH... ZZZ"); break; }
      if (energy.value < TOO_TIRED_TO_PLAY) { say("TOO TIRED..."); break; }
      changeNeed(fun, PLAY_FUN);
      changeNeed(energy, -PLAY_ENERGY_COST);
      changeNeed(food, -PLAY_FOOD_COST);
      startAction(PetAction::Playing);
      say("WHEEE!");
      break;
    case MENU_SLEEP:
      sleeping = !sleeping;
      energy.lastChange = millis();
      needsSave = true;
      say(sleeping ? "GOOD NIGHT!" : "GOOD MORNING!");
      break;
    case MENU_GAME:
      return PetRequest::ShowGame;
    case MENU_ROOM:
      room = static_cast<Room>((static_cast<int>(room) + 1) % ROOM_COUNT);
      roomChangedAt = millis();
      needsSave = true;
      showLabel(roomName(room));
      say("NEW ROOM!");
      break;
    case MENU_WIFI:
      return PetRequest::ShowWifi;
  }
  return PetRequest::None;
}

// MOCHI hops to a new spot every few seconds.
void wander(uint32_t now, float dt) {
  const bool canWalk = !sleeping && action == PetAction::None;
  if (canWalk && now >= nextWanderAt) {
    targetX = random(40, 121);
    nextWanderAt = now + random(4000, 10000);
  }
  const float dx = targetX - mochiX;
  const bool moving = canWalk && fabsf(dx) > 0.5f;
  if (moving) mochiX += (dx > 0 ? 1 : -1) * fminf(fabsf(dx), WALK_SPEED * dt);
  // Finish the current hop before standing still.
  const float before = hopPhase;
  if (moving || hopPhase != floorf(hopPhase)) hopPhase += dt * 3.0f;
  if (!moving && floorf(hopPhase) > floorf(before)) hopPhase = floorf(hopPhase);
}

}  // namespace

// ---------------------------------------------------------------------------
// Public functions
// ---------------------------------------------------------------------------
bool petBegin(Arduino_GFX *display) {
  lcd = display;
  picture = static_cast<uint16_t *>(malloc(pix::W * pix::H * sizeof(uint16_t)));
  if (!picture) return false;
  loadSaved();
  const uint32_t now = millis();
  food.lastChange = fun.lastChange = energy.lastChange = now;
  lastSaveAt = lastUpdateAt = now;
  nextWanderAt = now + 3000;
  return true;
}

void petShow() {
  lastFrameAt = 0;  // draw straight away
}

PetRequest petUpdate(bool visible, bool leftPressed, bool rightPressed) {
  if (!picture) return PetRequest::None;
  const uint32_t now = millis();
  const float dt = fminf(0.1f, (now - lastUpdateAt) / 1000.0f);
  lastUpdateAt = now;

  // Needs go down over time; sleeping refills energy instead.
  tickNeed(food, careInterval(FOOD_DROP_MS), -1, now);
  tickNeed(fun, careInterval(FUN_DROP_MS), -1, now);
  if (sleeping) {
    tickNeed(energy, ENERGY_SLEEP_GAIN_MS, +1, now);
    if (energy.value >= 100) {
      sleeping = false;
      energy.lastChange = now;
      say("GOOD MORNING!");
    }
  } else {
    tickNeed(energy, careInterval(ENERGY_DROP_MS), -1, now);
  }

  if (action != PetAction::None && now - actionStartedAt >= ACTION_MS) action = PetAction::None;

  // Save to flash at most once a minute so MOCHI remembers after power-off.
  if (needsSave && now - lastSaveAt >= SAVE_EVERY_MS) saveNow();

  if (!visible) return PetRequest::None;

  wander(now, dt);

  PetRequest request = PetRequest::None;
  if (leftPressed) {
    selected = (selected + 1) % MENU_COUNT;
    showLabel(menuName(selected, sleeping));
  }
  if (rightPressed) request = doSelected();

  if (leftPressed || rightPressed || now - lastFrameAt >= FRAME_MS) {
    lastFrameAt = now;
    PetView view;
    view.timeMs = now;
    view.room = room;
    view.roomAgeMs = now - roomChangedAt;
    view.sleeping = sleeping;
    view.action = action;
    view.actionAgeMs = now - actionStartedAt;
    view.food = food.value;
    view.fun = fun.value;
    view.energy = energy.value;
    view.mochiX = mochiX;
    view.lift = fabsf(sinf(hopPhase * PI)) * 3.0f;
    view.selected = selected;
    view.name = name;
    view.wifiOnline = wifiOnline;
    view.label = (label && now - labelAt < LABEL_MS) ? label : nullptr;
    view.message = (message[0] && now - messageAt < MESSAGE_MS) ? message : nullptr;
    pix::Canvas canvas(picture);
    drawPetScreen(canvas, view);
    showPixelPicture(lcd, picture);
  }
  return request;
}

// ---------------------------------------------------------------------------
// Settings from the phone settings page
// ---------------------------------------------------------------------------
const char *petName() { return name; }

void petSetName(const char *newName) {
  // Keep plain letters, numbers and symbols the pixel font can show.
  size_t n = 0;
  for (const char *p = newName; *p && n < sizeof(name) - 1; ++p) {
    if (*p >= 32 && *p <= 126) name[n++] = *p;
  }
  name[n] = '\0';
  if (n == 0) strcpy(name, "MOCHI");
  saveNow();
}

int petRoom() { return static_cast<int>(room); }

void petSetRoom(int newRoom) {
  if (newRoom < 0 || newRoom >= ROOM_COUNT) return;
  if (static_cast<Room>(newRoom) != room) roomChangedAt = millis();
  room = static_cast<Room>(newRoom);
  saveNow();
}

int petRoomCount() { return ROOM_COUNT; }

const char *petRoomName(int r) { return roomName(static_cast<Room>(r)); }

int petCareSpeed() { return careSpeed; }

void petSetCareSpeed(int speed) {
  careSpeed = constrain(speed, 0, 2);
  saveNow();
}

void petSetWifiOnline(bool online) { wifiOnline = online; }
