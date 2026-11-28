#include "game.h"

#include <Preferences.h>
#include <math.h>

#include "pixel_screen.h"

namespace {

// ---------------------------------------------------------------------------
// Things that are fun to change
// ---------------------------------------------------------------------------
constexpr int RING_COUNT = 6;
constexpr float SINK_PULL = 30.0f;        // how hard rings sink
constexpr float WATER_DRAG = 2.2f;        // higher = the water feels thicker
constexpr float JET_POWER = 430.0f;       // how hard each water jet pushes
constexpr float JET_REACH = 72.0f;        // how far up a jet reaches
constexpr float JET_LEAN = 0.45f;         // how much the jets aim at the middle
// How forgiving the pegs are for each difficulty: easy, normal, hard.
// Tolerance: bigger = easier to land a ring. Magnet: pull toward a peg tip (0 = no help).
constexpr float CATCH_TOLERANCE_BY_LEVEL[3] = {5.0f, 4.0f, 3.0f};
constexpr float PEG_MAGNET_BY_LEVEL[3] = {9.0f, 6.0f, 0.0f};
int difficulty = 1;
float CATCH_TOLERANCE = CATCH_TOLERANCE_BY_LEVEL[1];
float PEG_MAGNET = PEG_MAGNET_BY_LEVEL[1];
constexpr uint32_t QUIT_HOLD_MS = 2000;   // hold both buttons this long to quit

// ---------------------------------------------------------------------------
// Pixel-art picture: 160 x 85. Each pixel becomes a 2x2 block on the LCD.
// ---------------------------------------------------------------------------
constexpr int W = 160;
constexpr int H = 85;
constexpr uint32_t FRAME_MS = 33;  // about 30 frames per second

// The inside of the water tank.
constexpr int TX0 = 3, TX1 = 156, TY0 = 13, TY1 = 81;
constexpr int JET_Y = 76;
constexpr int JET_X[2] = {24, 135};
constexpr int PEG_X[2] = {60, 99};
constexpr int PEG_TIP_Y = 40;
constexpr float RING_R = 5.0f;
constexpr int MAX_BUBBLES = 48;

constexpr uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) {
  return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

// Cozy pixel palette.
constexpr uint16_t C_INK = rgb(41, 33, 53);
constexpr uint16_t C_CREAM = rgb(255, 247, 223);
constexpr uint16_t C_WHITE = rgb(255, 255, 255);
constexpr uint16_t C_FRAME = rgb(124, 214, 80);
constexpr uint16_t C_FRAME_LIGHT = rgb(186, 240, 132);
constexpr uint16_t C_FRAME_DARK = rgb(64, 140, 52);
constexpr uint16_t C_WATER[4] = {rgb(130, 220, 232), rgb(88, 190, 220),
                                 rgb(60, 150, 204), rgb(44, 112, 178)};
constexpr uint16_t C_SURFACE = rgb(200, 245, 250);
constexpr uint16_t C_BUBBLE = rgb(220, 248, 255);
constexpr uint16_t C_SAND = rgb(240, 212, 150);
constexpr uint16_t C_SAND_LIGHT = rgb(252, 232, 180);
constexpr uint16_t C_SAND_DARK = rgb(206, 170, 108);
constexpr uint16_t C_WEED = rgb(70, 186, 96);
constexpr uint16_t C_WEED_DARK = rgb(36, 128, 72);
constexpr uint16_t C_PEG = rgb(255, 120, 150);
constexpr uint16_t C_PEG_LIGHT = rgb(255, 190, 205);
constexpr uint16_t C_PEG_DARK = rgb(170, 50, 90);
constexpr uint16_t C_NOZZLE = rgb(200, 200, 214);
constexpr uint16_t C_NOZZLE_DARK = rgb(110, 110, 130);

// ---------------------------------------------------------------------------
// Pixel sprites. Each letter is one pixel; '.' is see-through.
// ---------------------------------------------------------------------------
struct Pal {
  char key;
  uint16_t color;
};

const char *const FISH[] = {
    "...dOOOd....",
    ".dOOWOOOOd.d",
    "dOkOWOOOOOdd",
    "dOOOWOOOOOOd",
    ".dOOWOOOOd.d",
    "...dOOOd....",
};
const Pal FISH_PAL[] = {{'d', rgb(190, 80, 40)}, {'O', rgb(255, 150, 60)},
                        {'W', C_WHITE}, {'k', C_INK}};

const char *const CRAB[] = {
    "rr.......rr",
    "rr.RRRRR.rr",
    ".rRRkRkRRr.",
    "..RRRpRRR..",
    "..RRRRRRR..",
    ".r.r...r.r.",
};
const Pal CRAB_PAL[] = {{'R', rgb(240, 96, 80)}, {'r', rgb(190, 60, 60)},
                        {'k', C_INK}, {'p', rgb(120, 40, 60)}};
const Pal CRAB_BLINK_PAL[] = {{'R', rgb(240, 96, 80)}, {'r', rgb(190, 60, 60)},
                              {'k', rgb(240, 96, 80)}, {'p', rgb(120, 40, 60)}};

const char *const STARFISH[] = {"..y..", "yyyyy", ".yyy.", ".y.y.", "y...y"};
const Pal STAR_PAL[] = {{'y', rgb(255, 190, 90)}};

const char *const NOZZLE[] = {
    "..dddd..",
    ".dLWLLd.",
    ".dLLLLd.",
    "dLWLLLLd",
    "dLLLLLLd",
    "dddddddd",
};
const Pal NOZZLE_PAL[] = {{'d', C_NOZZLE_DARK}, {'L', C_NOZZLE}, {'W', C_WHITE}};

struct Weed {
  int x;
  int height;
  float phase;
};
const Weed WEEDS[] = {{8, 18, 0.0f},   {12, 12, 1.1f},  {45, 13, 2.0f},
                      {116, 15, 0.6f}, {148, 20, 1.7f}, {152, 11, 2.6f}};

// ---------------------------------------------------------------------------
// Game state
// ---------------------------------------------------------------------------
struct RingColors {
  uint16_t base, light, dark, outline;
};

struct Ring {
  float x, y, vx, vy;
  float spin;      // how far it has tumbled
  float ry;        // how tall it looks (5 = facing you, 2 = lying flat)
  int peg;         // -1 = floating, 0 or 1 = on that peg
  uint32_t order;  // when it landed, for stacking
  RingColors color;
};

struct Bubble {
  float x, y, vx, vy;
  uint8_t size;
  bool alive;
};

enum class State { Playing, Won };

Arduino_GFX *lcd = nullptr;
Arduino_Canvas *canvas = nullptr;
uint16_t *fb = nullptr;               // the 160x85 picture
Preferences prefs;

Ring rings[RING_COUNT];
Bubble bubbles[MAX_BUBBLES];
State state = State::Playing;
float jetPower[2] = {0, 0};
float bubbleCredit[2] = {0, 0};
float fishX = TX1;
uint32_t gameStartedAt = 0;
uint32_t playStartedAt = 0;   // 0 = waiting for the first pump
uint32_t finishedMs = 0;
uint32_t wonAt = 0;
uint32_t settledSince = 0;
uint32_t bothHeldSince = 0;
uint32_t lastFrameAt = 0;
uint32_t nextAmbientBubbleAt = 0;
uint32_t landCounter = 0;
uint32_t bestMs = 0;
bool newBest = false;
bool waitForRelease = false;  // ignore the press that opened the game

// ---------------------------------------------------------------------------
// Small helpers
// ---------------------------------------------------------------------------
float randf(float lo, float hi) { return lo + (hi - lo) * (random(0, 10001) / 10000.0f); }

RingColors makeRingColors(uint8_t r, uint8_t g, uint8_t b) {
  auto scale = [](uint8_t v, float f) { return static_cast<uint8_t>(v * f); };
  auto lift = [](uint8_t v) { return static_cast<uint8_t>(v + (255 - v) / 2); };
  return {rgb(r, g, b), rgb(lift(r), lift(g), lift(b)),
          rgb(scale(r, 0.7f), scale(g, 0.7f), scale(b, 0.7f)),
          rgb(scale(r, 0.38f), scale(g, 0.38f), scale(b, 0.38f))};
}

// 4x4 ordered dither pattern: mixes two colours in a pixel-art checker.
const uint8_t BAYER[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5};
inline float bayer(int x, int y) { return (BAYER[(y & 3) * 4 + (x & 3)] + 0.5f) / 16.0f; }

inline void pixel(int x, int y, uint16_t c) {
  if (x >= 0 && x < W && y >= 0 && y < H) fb[y * W + x] = c;
}

inline void tankPixel(int x, int y, uint16_t c) {
  if (x >= TX0 && x <= TX1 && y >= TY0 && y <= TY1) fb[y * W + x] = c;
}

uint32_t hash(int x, int y) {
  uint32_t h = static_cast<uint32_t>(x) * 73856093u ^ static_cast<uint32_t>(y) * 19349663u;
  h ^= h >> 13;
  return h * 0x5bd1e995u;
}

// The tank floor slopes down toward each jet, so sunken rings slide back.
int floorY(float x) {
  const float d = fminf(fabsf(x - JET_X[0]), fabsf(x - JET_X[1]));
  return 78 - static_cast<int>(fminf(d, 40.0f) * 0.15f);
}

int nearestJet(float x) { return fabsf(x - JET_X[0]) < fabsf(x - JET_X[1]) ? 0 : 1; }

// Where a ring on a peg rests: on top of the rings that landed before it.
float stackY(const Ring &r) {
  int below = 0;
  for (const Ring &o : rings) {
    if (&o != &r && o.peg == r.peg && o.order < r.order) ++below;
  }
  return floorY(PEG_X[r.peg]) - 1 - below * 2.5f;
}

void spawnBubble(float x, float y, float vx, float vy, uint8_t size) {
  for (Bubble &b : bubbles) {
    if (!b.alive) {
      b = {x, y, vx, vy, size, true};
      return;
    }
  }
}

void formatTime(uint32_t ms, char *out, size_t n) {
  const uint32_t s = ms / 1000;
  snprintf(out, n, "%lu:%02lu", static_cast<unsigned long>(s / 60),
           static_cast<unsigned long>(s % 60));
}

void text(const char *s, int x, int y, uint16_t c) {
  canvas->setTextSize(1);
  canvas->setTextColor(c);
  canvas->setCursor(x, y);
  canvas->print(s);
}

void textCentered(const char *s, int cx, int y, uint16_t c, uint8_t size = 1) {
  canvas->setTextSize(size);
  canvas->setTextColor(c);
  canvas->setCursor(cx - static_cast<int>(strlen(s)) * 3 * size, y);
  canvas->print(s);
}

void panel(int x, int y, int w, int h) {
  canvas->fillRect(x + 2, y + 2, w, h, C_INK);  // pixel drop shadow
  canvas->fillRect(x, y, w, h, C_CREAM);
  canvas->drawRect(x, y, w, h, C_INK);
}

// ---------------------------------------------------------------------------
// Physics
// ---------------------------------------------------------------------------
void win(uint32_t now) {
  state = State::Won;
  wonAt = now;
  finishedMs = playStartedAt ? now - playStartedAt : 0;
  newBest = bestMs == 0 || finishedMs < bestMs;
  if (newBest) {
    bestMs = finishedMs;
    prefs.begin("ringtoss", false);
    prefs.putULong("best", bestMs);
    prefs.end();
  }
  for (int i = 0; i < 24; ++i) {
    spawnBubble(randf(TX0 + 5, TX1 - 5), randf(55, 76), 0, -randf(20, 60), random(1, 4));
  }
}

void step(float dt, bool leftHeld, bool rightHeld, uint32_t now) {
  const bool held[2] = {leftHeld, rightHeld};
  for (int j = 0; j < 2; ++j) {
    jetPower[j] += ((held[j] ? 1.0f : 0.0f) - jetPower[j]) * fminf(1.0f, dt * 10.0f);
  }
  if (state == State::Playing && playStartedAt == 0 && (leftHeld || rightHeld)) {
    playStartedAt = now;
  }

  const float drag = expf(-WATER_DRAG * dt);
  for (Ring &r : rings) {
    // Forces: sinking, plus each water jet that reaches this ring.
    float ax = 0;
    float ay = SINK_PULL;
    float stir = 0;
    for (int j = 0; j < 2; ++j) {
      if (jetPower[j] < 0.01f) continue;
      const float dir = j == 0 ? 1.0f : -1.0f;  // jets lean toward the middle
      float h = JET_Y - r.y;                    // height above the nozzle
      if (h < -4 || h > JET_REACH) continue;
      if (h < 0) h = 0;
      const float axis = JET_X[j] + dir * h * JET_LEAN;
      const float halfWidth = 7.0f + h * 0.28f;
      const float dx = r.x - axis;
      if (fabsf(dx) > halfWidth) continue;
      const float f =
          (1.0f - h / JET_REACH) * (1.0f - 0.6f * fabsf(dx) / halfWidth) * jetPower[j];
      ay -= JET_POWER * f;
      ax += dir * JET_POWER * 0.3f * f;               // aimed jet
      ax += (dx >= 0 ? 1.0f : -1.0f) * 80.0f * f;     // spray spreads out
      ax += randf(-1, 1) * 160.0f * f;                // bubbly wobble
      stir += f;
    }
    // A gentle pull that guides rings drifting just above a peg onto its tip.
    if (r.peg < 0 && r.y < PEG_TIP_Y && PEG_TIP_Y - r.y < 20) {
      for (int p = 0; p < 2; ++p) {
        const float dx = r.x - PEG_X[p];
        if (fabsf(dx) < 10.0f) ax -= dx * PEG_MAGNET;
      }
    }
    r.vx = (r.vx + ax * dt) * drag;
    r.vy = (r.vy + ay * dt) * drag;
    const float prevY = r.y;

    if (r.peg >= 0) {
      // On a peg: it can only slide up and down the peg.
      r.vx = 0;
      r.x += (PEG_X[r.peg] - r.x) * fminf(1.0f, dt * 12.0f);
      r.y += r.vy * dt;
      const float rest = stackY(r);
      if (r.y >= rest) {
        r.y = rest;
        if (r.vy > 0) r.vy = 0;
      }
      r.ry += (2.0f - r.ry) * fminf(1.0f, dt * 8.0f);
      if (r.y < PEG_TIP_Y - 3) r.peg = -1;  // pushed off the top
      continue;
    }

    r.x += r.vx * dt;
    r.y += r.vy * dt;

    // Tank walls and water surface.
    if (r.x < TX0 + RING_R) {
      r.x = TX0 + RING_R;
      r.vx = fabsf(r.vx) * 0.4f;
    }
    if (r.x > TX1 - RING_R) {
      r.x = TX1 - RING_R;
      r.vx = -fabsf(r.vx) * 0.4f;
    }
    if (r.y < TY0 + 3) {
      r.y = TY0 + 3;
      if (r.vy < 0) r.vy = 0;
    }

    // Floor: rings rest on the sand and slide toward the nearest jet.
    bool onFloor = false;
    const float rest = floorY(r.x) - 2.0f;
    if (r.y >= rest) {
      r.y = rest;
      if (r.vy > 0) r.vy = 0;
      onFloor = true;
      const float toJet = JET_X[nearestJet(r.x)] - r.x;
      if (fabsf(toJet) > 1.5f) r.vx += (toJet > 0 ? 1.0f : -1.0f) * 70.0f * dt;
    }

    // Pegs: a sinking ring whose hole reaches the tip lands on the peg;
    // anything else touching the peg bumps off its side.
    if (!onFloor) {
      for (int p = 0; p < 2; ++p) {
        const float dx = r.x - PEG_X[p];
        const bool atTip = r.y >= PEG_TIP_Y - 3 && r.y <= PEG_TIP_Y + 4;
        if (atTip && r.y >= prevY && fabsf(dx) <= CATCH_TOLERANCE) {
          r.peg = p;
          r.order = ++landCounter;
          r.vy *= 0.4f;
          break;
        }
        // Near the sand, rings slide past behind the peg's base instead,
        // so they can always roll back to a jet.
        const bool nearSand = r.y > floorY(PEG_X[p]) - 6;
        if (r.y > PEG_TIP_Y - 2 && !nearSand && fabsf(dx) < RING_R + 1.5f) {
          const float side = dx >= 0 ? 1.0f : -1.0f;
          r.x = PEG_X[p] + side * (RING_R + 1.5f);
          r.vx = side * fabsf(r.vx) * 0.3f;
        }
      }
    }

    // Tumbling: floating rings flip around, resting rings lie flat.
    r.spin += (r.vx * 0.1f + r.vy * 0.04f + stir * 6.0f) * dt;
    const float targetRy = onFloor ? 2.0f : 1.0f + 4.0f * fabsf(cosf(r.spin));
    r.ry += (targetRy - r.ry) * fminf(1.0f, dt * 10.0f);
  }

  // Floating rings gently push each other apart.
  for (int i = 0; i < RING_COUNT; ++i) {
    for (int j = i + 1; j < RING_COUNT; ++j) {
      Ring &a = rings[i];
      Ring &b = rings[j];
      if (a.peg >= 0 || b.peg >= 0) continue;
      const float dx = b.x - a.x;
      const float dy = b.y - a.y;
      const float d2 = dx * dx + dy * dy;
      if (d2 >= 49.0f) continue;
      if (d2 < 0.0001f) {
        a.x -= 0.5f;
        b.x += 0.5f;
        continue;
      }
      const float d = sqrtf(d2);
      const float push = (7.0f - d) * 0.5f;
      a.x -= dx / d * push;
      a.y -= dy / d * push;
      b.x += dx / d * push;
      b.y += dy / d * push;
    }
  }

  // Bubbles from the jets, plus a few lazy ones from the seaweed.
  for (int j = 0; j < 2; ++j) {
    bubbleCredit[j] += dt * 70.0f * jetPower[j];
    const float dir = j == 0 ? 1.0f : -1.0f;
    while (bubbleCredit[j] >= 1.0f) {
      bubbleCredit[j] -= 1.0f;
      spawnBubble(JET_X[j] - 0.5f + randf(-2, 2), JET_Y - 1, dir * randf(8, 30),
                  -randf(45, 90), random(1, 4));
    }
  }
  if (now >= nextAmbientBubbleAt) {
    const Weed &w = WEEDS[random(0, sizeof(WEEDS) / sizeof(WEEDS[0]))];
    spawnBubble(w.x, floorY(w.x) - w.height, 0, -randf(12, 22), random(1, 3));
    nextAmbientBubbleAt = now + random(500, 1400);
  }
  const float t = now / 1000.0f;
  for (Bubble &b : bubbles) {
    if (!b.alive) continue;
    b.x += (b.vx + sinf(t * 6.0f + b.y * 0.3f) * 6.0f) * dt;
    b.vx *= expf(-1.5f * dt);
    b.y += b.vy * dt;
    if (b.y < TY0 + 2 || b.x < TX0 || b.x > TX1) b.alive = false;
  }

  fishX -= 9.0f * dt;
  if (fishX < TX0 - 14) fishX = TX1 + 2;

  // Win when every ring has settled on a peg.
  if (state == State::Playing) {
    bool allHome = true;
    for (const Ring &r : rings) {
      if (r.peg < 0 || fabsf(r.y - stackY(r)) > 1.5f) {
        allHome = false;
        break;
      }
    }
    if (!allHome) {
      settledSince = 0;
    } else if (settledSince == 0) {
      settledSince = now;
    } else if (now - settledSince > 700) {
      win(now);
    }
  }
}

// ---------------------------------------------------------------------------
// Drawing
// ---------------------------------------------------------------------------
void drawSprite(const char *const *rows, int h, int x, int y, const Pal *pal, int palCount) {
  for (int r = 0; r < h; ++r) {
    for (int c = 0; rows[r][c]; ++c) {
      const char k = rows[r][c];
      if (k == '.') continue;
      for (int i = 0; i < palCount; ++i) {
        if (pal[i].key == k) {
          tankPixel(x + c, y + r, pal[i].color);
          break;
        }
      }
    }
  }
}

// Draws a ring as a pixel ellipse with a hole, outline, shine and shadow.
// half: 0 = whole ring, -1 = back half only, +1 = front half only.
void drawRingShape(float cxf, float cyf, float ryf, const RingColors &col, int half,
                   bool insideTank) {
  const int cx = static_cast<int>(lroundf(cxf));
  const int cy = static_cast<int>(lroundf(cyf));
  const float rx = RING_R;
  const float ry = fmaxf(1.0f, ryf);
  const float ox = rx + 0.5f, oy = ry + 0.5f;  // ring edge
  const float lx = rx + 1.5f, ly = ry + 1.5f;  // dark outline
  const float ix = rx - 1.5f, iy = ry - 1.5f;  // hole
  const int maxX = static_cast<int>(ceilf(lx));
  const int maxY = static_cast<int>(ceilf(ly));
  for (int dy = -maxY; dy <= maxY; ++dy) {
    if ((half < 0 && dy >= 0) || (half > 0 && dy < 0)) continue;
    for (int dx = -maxX; dx <= maxX; ++dx) {
      const float line = (dx * dx) / (lx * lx) + (dy * dy) / (ly * ly);
      if (line > 1.0f) continue;
      if (iy > 0.25f && (dx * dx) / (ix * ix) + (dy * dy) / (iy * iy) < 1.0f) continue;
      const float outer = (dx * dx) / (ox * ox) + (dy * dy) / (oy * oy);
      uint16_t c;
      if (outer > 1.0f) {
        c = col.outline;
      } else if (dy < 0 && dx <= 0 && outer > 0.45f) {
        c = col.light;
      } else if (dy > 0 && outer > 0.55f) {
        c = col.dark;
      } else {
        c = col.base;
      }
      if (insideTank) {
        tankPixel(cx + dx, cy + dy, c);
      } else {
        pixel(cx + dx, cy + dy, c);
      }
    }
  }
}

void drawRing(const Ring &r, int half) { drawRingShape(r.x, r.y, r.ry, r.color, half, true); }

void drawPeg(int p) {
  const int x = PEG_X[p];
  const int base = floorY(x);
  // Rounded tip.
  tankPixel(x - 1, PEG_TIP_Y - 3, C_PEG_DARK);
  tankPixel(x, PEG_TIP_Y - 3, C_PEG_DARK);
  tankPixel(x - 2, PEG_TIP_Y - 2, C_PEG_DARK);
  tankPixel(x - 1, PEG_TIP_Y - 2, C_PEG_LIGHT);
  tankPixel(x, PEG_TIP_Y - 2, C_PEG);
  tankPixel(x + 1, PEG_TIP_Y - 2, C_PEG_DARK);
  // Stick, with a shiny left side.
  for (int y = PEG_TIP_Y - 1; y < base; ++y) {
    tankPixel(x - 2, y, C_PEG_DARK);
    tankPixel(x - 1, y, C_PEG_LIGHT);
    tankPixel(x, y, C_PEG);
    tankPixel(x + 1, y, C_PEG_DARK);
  }
  // Base plate.
  for (int i = -3; i <= 2; ++i) tankPixel(x + i, base - 1, C_PEG);
  for (int i = -4; i <= 3; ++i) tankPixel(x + i, base, C_PEG_DARK);
}

void drawTank(float t, uint32_t now) {
  canvas->fillScreen(C_FRAME);

  // Water: four blues blended with a dither pattern, plus soft light rays.
  const int rayShift = static_cast<int>(t * 3.0f);
  for (int y = TY0; y <= TY1; ++y) {
    const float depth = fminf(2.999f, (y - TY0) * 3.0f / (72 - TY0));
    const float rayStrength = y < TY0 + 36 ? 1.0f - (y - TY0) / 36.0f : 0.0f;
    uint16_t *row = fb + y * W;
    for (int x = TX0; x <= TX1; ++x) {
      float v = depth;
      if (rayStrength > 0 && ((x + (y - TY0) / 2 + rayShift) % 46) < 7) v -= rayStrength;
      if (v < 0) v = 0;
      const int band = static_cast<int>(v);
      const float frac = v - band;
      row[x] = (band < 3 && frac > bayer(x, y)) ? C_WATER[band + 1] : C_WATER[band];
    }
  }

  // Rippling surface line.
  for (int x = TX0; x <= TX1; ++x) {
    fb[TY0 * W + x] = C_SURFACE;
    if (sinf(x * 0.4f + t * 2.5f) > 0.2f) fb[(TY0 + 1) * W + x] = C_SURFACE;
  }

  // A fish swimming past in the background.
  drawSprite(FISH, 6, static_cast<int>(fishX), 26 + static_cast<int>(lroundf(sinf(t * 0.9f) * 2)),
             FISH_PAL, 4);

  // Sand with little speckles.
  for (int x = TX0; x <= TX1; ++x) {
    const int fy = floorY(x);
    for (int y = fy; y <= TY1; ++y) {
      uint16_t c = C_SAND;
      if (y == fy) {
        c = C_SAND_LIGHT;
      } else if (hash(x, y) % 9 == 0) {
        c = C_SAND_DARK;
      }
      fb[y * W + x] = c;
    }
  }

  // Swaying seaweed.
  for (const Weed &w : WEEDS) {
    const int base = floorY(w.x);
    for (int k = 0; k <= w.height; ++k) {
      const float sway = sinf(t * 1.7f + w.phase + k * 0.28f) * (k / static_cast<float>(w.height)) * 2.2f;
      const int x = w.x + static_cast<int>(lroundf(sway));
      const int y = base - k;
      tankPixel(x, y, C_WEED_DARK);
      tankPixel(x + 1, y, C_WEED);
      if (k % 4 == 2) tankPixel(x + ((k / 4) % 2 ? 2 : -1), y, C_WEED);
    }
  }

  drawSprite(STARFISH, 5, 104, floorY(106) - 4, STAR_PAL, 1);

  // A little crab that wanders and blinks.
  const int crabX = 80 + static_cast<int>(lroundf(sinf(t * 0.5f) * 5)) - 5;
  const bool blink = (now % 4000) < 150;
  drawSprite(CRAB, 6, crabX, floorY(80) - 6, blink ? CRAB_BLINK_PAL : CRAB_PAL, 4);
}

void drawPlayfield() {
  // Rings on a peg wrap around it: back half, then the peg, then the front half.
  for (const Ring &r : rings) if (r.peg >= 0) drawRing(r, -1);
  drawPeg(0);
  drawPeg(1);
  for (const Ring &r : rings) if (r.peg >= 0) drawRing(r, +1);
  for (const Ring &r : rings) if (r.peg < 0) drawRing(r, 0);

  for (int j = 0; j < 2; ++j) {
    drawSprite(NOZZLE, 6, JET_X[j] - 4, JET_Y, NOZZLE_PAL, 3);
    if (jetPower[j] > 0.3f) {
      tankPixel(JET_X[j] - 1, JET_Y - 1, C_WHITE);
      tankPixel(JET_X[j], JET_Y - 1, C_WHITE);
      tankPixel(JET_X[j] - 1 + random(0, 2), JET_Y - 2, C_BUBBLE);
    }
  }

  for (const Bubble &b : bubbles) {
    if (!b.alive) continue;
    const int x = static_cast<int>(b.x);
    const int y = static_cast<int>(b.y);
    if (b.size == 1) {
      tankPixel(x, y, C_BUBBLE);
    } else if (b.size == 2) {
      tankPixel(x, y, C_WHITE);
      tankPixel(x + 1, y, C_BUBBLE);
      tankPixel(x, y + 1, C_BUBBLE);
    } else {
      tankPixel(x + 1, y, C_BUBBLE);
      tankPixel(x, y + 1, C_BUBBLE);
      tankPixel(x + 2, y + 1, C_BUBBLE);
      tankPixel(x + 1, y + 2, C_BUBBLE);
      tankPixel(x, y, C_WHITE);
    }
  }
}

void drawFrameAndHud(uint32_t now) {
  // Plastic toy frame around the tank.
  canvas->drawRect(TX0 - 1, TY0 - 1, TX1 - TX0 + 3, TY1 - TY0 + 3, C_FRAME_DARK);
  canvas->drawFastHLine(0, 11, W, C_FRAME_LIGHT);
  canvas->drawFastVLine(0, 11, H - 11, C_FRAME_LIGHT);

  // Top bar: rings landed, title, time.
  canvas->fillRect(0, 0, W, 10, C_CREAM);
  canvas->drawFastHLine(0, 10, W, C_INK);

  int landed = 0;
  for (const Ring &r : rings) if (r.peg >= 0) ++landed;
  static const RingColors ICON = makeRingColors(255, 124, 182);
  drawRingShape(6, 5, 2, ICON, 0, false);
  char buf[16];
  snprintf(buf, sizeof(buf), "%d/%d", landed, RING_COUNT);
  text(buf, 14, 2, C_INK);

  const uint32_t elapsed =
      state == State::Won ? finishedMs : (playStartedAt ? now - playStartedAt : 0);
  formatTime(elapsed, buf, sizeof(buf));
  text(buf, W - 3 - static_cast<int>(strlen(buf)) * 6, 2, C_INK);

  if (bothHeldSince && now - bothHeldSince > 400) {
    text("QUIT", 50, 2, C_PEG_DARK);
    canvas->drawRect(76, 2, 34, 7, C_INK);
    const float progress = fminf(1.0f, (now - bothHeldSince) / static_cast<float>(QUIT_HOLD_MS));
    canvas->fillRect(78, 4, static_cast<int>(30 * progress), 3, C_PEG);
  } else {
    textCentered("RING TOSS", 80, 2, C_PEG_DARK);
  }
}

void drawOverlays(uint32_t now) {
  char buf[24];
  char timeBuf[12];
  if (state == State::Playing && playStartedAt == 0) {
    panel(24, 22, 112, 34);
    textCentered("HOLD LEFT/RIGHT", 80, 26, C_INK);
    textCentered("TO PUMP WATER!", 80, 35, C_INK);
    textCentered("BOTH 2s = QUIT", 80, 46, C_PEG_DARK);
  } else if (state == State::Won) {
    panel(20, 18, 120, 56);
    textCentered("YOU WIN!", 80, 22, C_PEG_DARK, 2);
    formatTime(finishedMs, timeBuf, sizeof(timeBuf));
    snprintf(buf, sizeof(buf), "TIME %s", timeBuf);
    textCentered(buf, 80, 41, C_INK);
    if (newBest) {
      textCentered("NEW BEST!", 80, 51, C_PEG_DARK);
    } else {
      formatTime(bestMs, timeBuf, sizeof(timeBuf));
      snprintf(buf, sizeof(buf), "BEST %s", timeBuf);
      textCentered(buf, 80, 51, C_INK);
    }
    if (now - wonAt > 1000) textCentered("L:AGAIN  R:EXIT", 80, 63, C_INK);
  }
}

// Copies the 160x85 picture to the LCD, each pixel as a 2x2 block.
void present() { showPixelPicture(lcd, fb); }

}  // namespace

// ---------------------------------------------------------------------------
// Public functions
// ---------------------------------------------------------------------------
bool gameBegin(Arduino_GFX *display) {
  lcd = display;
  canvas = new Arduino_Canvas(W, H, nullptr);
  if (!canvas->begin(GFX_SKIP_OUTPUT_BEGIN)) {
    delete canvas;
    canvas = nullptr;
    return false;
  }
  fb = canvas->getFramebuffer();
  canvas->setTextWrap(false);
  // Opened read-write so the storage area is created the first time
  // (opening a missing area read-only prints a harmless error).
  prefs.begin("ringtoss", false);
  bestMs = prefs.getULong("best", 0);
  const int savedLevel = prefs.getUChar("level", 1);
  prefs.end();
  difficulty = savedLevel <= 2 ? savedLevel : 1;
  CATCH_TOLERANCE = CATCH_TOLERANCE_BY_LEVEL[difficulty];
  PEG_MAGNET = PEG_MAGNET_BY_LEVEL[difficulty];
  return true;
}

int gameDifficulty() { return difficulty; }

void gameSetDifficulty(int level) {
  if (level < 0 || level > 2) return;
  difficulty = level;
  CATCH_TOLERANCE = CATCH_TOLERANCE_BY_LEVEL[level];
  PEG_MAGNET = PEG_MAGNET_BY_LEVEL[level];
  prefs.begin("ringtoss", false);
  prefs.putUChar("level", level);
  prefs.end();
}

uint32_t gameBestTimeMs() { return bestMs; }

void gameResetBestTime() {
  bestMs = 0;
  prefs.begin("ringtoss", false);
  prefs.putULong("best", 0);
  prefs.end();
}

void gameStart() {
  static const uint8_t COLORS[RING_COUNT][3] = {{236, 72, 84},   {255, 204, 64},
                                                {104, 206, 92},  {84, 136, 244},
                                                {255, 124, 182}, {164, 104, 232}};
  static const float START_X[RING_COUNT] = {12, 23, 35, 124, 136, 147};
  for (int i = 0; i < RING_COUNT; ++i) {
    Ring &r = rings[i];
    r.x = START_X[i];
    r.y = floorY(r.x) - 2.0f;
    r.vx = r.vy = 0;
    r.spin = randf(0, 6.28f);
    r.ry = 2;
    r.peg = -1;
    r.order = 0;
    r.color = makeRingColors(COLORS[i][0], COLORS[i][1], COLORS[i][2]);
  }
  for (Bubble &b : bubbles) b.alive = false;
  state = State::Playing;
  jetPower[0] = jetPower[1] = 0;
  bubbleCredit[0] = bubbleCredit[1] = 0;
  playStartedAt = finishedMs = settledSince = bothHeldSince = lastFrameAt = 0;
  landCounter = 0;
  newBest = false;
  waitForRelease = true;
  gameStartedAt = millis();
  nextAmbientBubbleAt = gameStartedAt + 500;
}

GameResult gameUpdate(bool leftHeld, bool rightHeld, bool leftPressed, bool rightPressed) {
  if (!canvas) return GameResult::Exit;
  const uint32_t now = millis();

  if (waitForRelease) {
    if (leftHeld || rightHeld) {
      leftHeld = rightHeld = leftPressed = rightPressed = false;
    } else {
      waitForRelease = false;
    }
  }

  // Hold both buttons to go back to MOCHI.
  if (leftHeld && rightHeld) {
    if (bothHeldSince == 0) {
      bothHeldSince = now;
    } else if (now - bothHeldSince >= QUIT_HOLD_MS) {
      bothHeldSince = 0;
      return GameResult::Exit;
    }
  } else {
    bothHeldSince = 0;
  }

  if (state == State::Won && now - wonAt > 1000) {
    if (leftPressed) {
      gameStart();
      return GameResult::Playing;
    }
    if (rightPressed) return GameResult::Exit;
  }

  if (lastFrameAt != 0 && now - lastFrameAt < FRAME_MS) return GameResult::Playing;
  const float dt = lastFrameAt ? fminf(0.05f, (now - lastFrameAt) / 1000.0f) : FRAME_MS / 1000.0f;
  lastFrameAt = now;

  const bool pumping = state == State::Playing;
  step(dt, pumping && leftHeld, pumping && rightHeld, now);
  drawTank(now / 1000.0f, now);
  drawPlayfield();
  drawFrameAndHud(now);
  drawOverlays(now);
  present();
  return GameResult::Playing;
}
