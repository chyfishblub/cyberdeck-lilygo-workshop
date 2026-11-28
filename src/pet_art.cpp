#include "pet_art.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

using pix::Canvas;
using pix::Pal;
using pix::rgb;

namespace {

constexpr float kPi = 3.14159265f;

// ---------------------------------------------------------------------------
// Layout of the 160x85 picture
// ---------------------------------------------------------------------------
constexpr int SCENE_Y0 = 10;  // rows 0-9: top bar
constexpr int SCENE_Y1 = 66;  // rows 10-66: the room
constexpr int BAR_Y = 67;     // rows 67-84: icon menu

// ---------------------------------------------------------------------------
// Palette: soft blues like a pixel sticker sheet
// ---------------------------------------------------------------------------
constexpr uint16_t NAVY = rgb(40, 48, 110);
constexpr uint16_t NAVY_DARK = rgb(28, 32, 78);
constexpr uint16_t NIGHT = rgb(16, 18, 50);
constexpr uint16_t WHITE = rgb(255, 255, 255);
constexpr uint16_t CREAM = rgb(255, 247, 232);
constexpr uint16_t BLUE = rgb(86, 128, 226);
constexpr uint16_t BLUE_MID = rgb(130, 170, 245);
constexpr uint16_t BLUE_LIGHT = rgb(184, 208, 250);
constexpr uint16_t BLUE_PALE = rgb(220, 234, 255);
constexpr uint16_t PINK = rgb(255, 140, 180);
constexpr uint16_t PINK_DARK = rgb(214, 86, 140);
constexpr uint16_t PINK_LIGHT = rgb(255, 204, 222);
constexpr uint16_t YELLOW = rgb(255, 214, 92);
constexpr uint16_t YELLOW_LIGHT = rgb(255, 240, 170);
constexpr uint16_t ORANGE = rgb(255, 150, 70);
constexpr uint16_t GREEN = rgb(104, 196, 112);
constexpr uint16_t GREEN_DARK = rgb(52, 132, 88);
constexpr uint16_t GREEN_LIGHT = rgb(156, 222, 150);
constexpr uint16_t WOOD = rgb(214, 160, 112);
constexpr uint16_t WOOD_DARK = rgb(170, 116, 82);
constexpr uint16_t WOOD_LIGHT = rgb(232, 186, 138);
constexpr uint16_t SAND = rgb(244, 218, 160);
constexpr uint16_t SAND_DARK = rgb(214, 180, 118);

// MOCHI's body: outline, two shades, main colour, shine.
constexpr uint16_t MOCHI_OUT = rgb(40, 48, 110);
constexpr uint16_t MOCHI_S2 = rgb(150, 172, 232);
constexpr uint16_t MOCHI_S1 = rgb(196, 212, 250);
constexpr uint16_t MOCHI_BASE = rgb(238, 244, 255);

// ---------------------------------------------------------------------------
// Sprites: one letter per pixel, '.' is see-through
// ---------------------------------------------------------------------------
const Pal ICON_PAL[] = {{'o', NAVY},       {'W', WHITE},       {'n', rgb(40, 70, 60)},
                        {'P', PINK},       {'B', BLUE},        {'Y', YELLOW},
                        {'G', GREEN},      {'R', rgb(240, 84, 96)}, {'L', BLUE_LIGHT},
                        {'g', GREEN_DARK}, {'b', BLUE_MID},    {'k', NAVY}};
constexpr int ICON_PAL_N = sizeof(ICON_PAL) / sizeof(ICON_PAL[0]);

const char *const ONIGIRI[] = {"...ooo...", "..oWWWo..", ".oWWWWWo.", ".oWWWWWo.",
                               "oWWWWWWWo", "oWWnnnWWo", "oWWnnnWWo", ".ooooooo."};
const char *const BALL[] = {"..ooooo..", ".oPPWBBo.", "oPPPWBBBo", "oPPWWWBBo", "oWWWWWWWo",
                            "oYYWWWGGo", "oYYYWGGGo", ".oYYWGGo.", "..ooooo.."};
const char *const MOON_ICON[] = {"..oooo...", ".oYYYYo..", "oYYYoo..Y", "oYYo.....", "oYYo.....",
                                 "oYYo.....", "oYYYoo...", ".oYYYYo..", "..oooo..."};
const char *const SUN_ICON[] = {"....Y....", ".Y.....Y.", "...ooo...", "..oYYYo..", "Y.oYYYo.Y",
                                "..oYYYo..", "...ooo...", ".Y.....Y.", "....Y...."};
const char *const GAMEPAD[] = {"..ooooooo..", ".oBBBBBBBo.", "oBBWBBBBRBo", "oBWWWBBRBRo",
                               "oBBWBBBBRBo", "oBBBoooBBBo", ".ooo...ooo."};
const char *const PICTURE[] = {"ooooooooooo", "oWWWWWWWWWo", "oWLLLLLLYWo",
                               "oWLLLLLLLWo", "oWLLGLLLLWo", "oWLGGGLGLWo",
                               "oWGGGGGGGWo", "oWWWWWWWWWo", "ooooooooooo"};
const char *const WIFI_ICON[] = {"...BBBBB...", ".BB.....BB.", "B..BBBBB..B", "..B.....B..",
                                 "....BBB....", "...B...B...", ".....B.....", "....BBB...."};

const char *const APPLE[] = {"..g..", ".RRR.", "RRRRR", "RRRRR", ".RRR."};
const char *const STAR[] = {"..Y..", "YYYYY", ".YYY.", ".Y.Y.", "Y...Y"};
const char *const BOLT[] = {"..YY.", ".YY..", "YYYYY", "..YY.", ".YY.."};
const char *const HEART[] = {"PP.PP", "PPPPP", ".PPP.", "..P.."};

const char *const BOW[] = {"pP...Pp", "pPP.PPp", "pPPkPPp", "pPP.PPp", "pP...Pp"};
const Pal BOW_PAL[] = {{'p', PINK_DARK}, {'P', PINK}, {'k', rgb(170, 60, 110)}};

const char *const MILK[] = {"..ooo..", ".oBBBo.", "oBBBBBo", "ooooooo", "oWWWWWo",
                            "oWWbWWo", "oWbBbWo", "oWbBbWo", "oWWWWWo", "ooooooo"};
const char *const PLANT[] = {"....g....", ".g.gGg.g.", "gGggGggGg", ".gGgGgGg.", "..ggGgg..",
                             ".ooooooo.", ".oPPPPPo.", "..oPPPo..", "..ooooo.."};
const char *const GOLDFISH[] = {".OOO.O", "OkOOOO", ".OOO.O"};
const Pal GOLDFISH_PAL[] = {{'O', ORANGE}, {'k', NAVY}};

const char *const TANG[] = {"....BBBB....", "Y..BBbbBBB..", "YYBBbBBBkBB.",
                            "YYBBbbBBBBBB", "Y..BBbBBBB..", "....BBBB...."};
const Pal TANG_PAL[] = {{'B', BLUE}, {'b', NAVY}, {'Y', YELLOW}, {'k', NAVY}};
const char *const SMALL_FISH[] = {".OOO..O", "OkOOOOO", "OOOOOOO", ".OOO..O"};
const Pal SMALL_FISH_PAL[] = {{'O', rgb(255, 170, 90)}, {'k', NAVY}};
const char *const CORAL[] = {"..C...C....", "..C.C.C.C..", "C.CC..CC.C.", "CC.C.C.CCC.",
                             ".CCC.CCC.C.", "..CCCCC.CC.", "...CCCCCC..", "....CCCC...",
                             "....cccc..."};
const Pal CORAL_PAL[] = {{'C', rgb(255, 128, 160)}, {'c', rgb(200, 80, 120)}};
const char *const JELLY[] = {"..JJJ..", ".JwJJJ.", "JJJJJJJ", "jjjjjjj",
                             ".j.j.j.", ".j.j.j.", "j..j..j", ".j...j."};
const Pal JELLY_PAL[] = {{'J', rgb(255, 180, 230)}, {'j', rgb(230, 120, 200)}, {'w', WHITE}};
const char *const STARFISH[] = {"..y..", "yyyyy", ".yyy.", ".y.y.", "y...y"};
const Pal STARFISH_PAL[] = {{'y', rgb(255, 170, 90)}};
const char *const SHELL[] = {".WWW.", "WwWwW", "WwWwW", ".WWW."};
const Pal SHELL_PAL[] = {{'W', rgb(255, 220, 230)}, {'w', rgb(240, 160, 190)}};

const char *const BUTTERFLY_OPEN[] = {"BB...BB", "BbB.BbB", ".BBkBB.", ".bB.Bb.", "..B.B.."};
const char *const BUTTERFLY_SHUT[] = {"..B.B..", "..BkB..", "...k...", "..b.b..", "......."};
const Pal BUTTERFLY_PAL[] = {{'B', BLUE}, {'b', BLUE_LIGHT}, {'k', NAVY}};

const char *const BIRD_UP[] = {"o...o", ".ooo."};
const char *const BIRD_DOWN[] = {".....", "ooooo"};
const Pal BIRD_PAL[] = {{'o', NAVY}};

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------
uint32_t hash32(uint32_t x) {
  x ^= x >> 16;
  x *= 0x7feb352dU;
  x ^= x >> 15;
  x *= 0x846ca68bU;
  x ^= x >> 16;
  return x;
}

float wrap(float value, float range) {
  const float r = fmodf(value, range);
  return r < 0 ? r + range : r;
}

// Vertical colour blend from y0 to y1 using a pixel dither pattern.
void gradient(Canvas &c, int y0, int y1, const uint16_t *colors, int n) {
  for (int y = y0; y <= y1; ++y) {
    float v = (y - y0) / static_cast<float>(y1 - y0) * (n - 1);
    int band = static_cast<int>(v);
    if (band >= n - 1) band = n - 2;
    const float frac = v - band;
    for (int x = 0; x < pix::W; ++x) {
      c.put(x, y, frac > pix::bayer(x, y) ? colors[band + 1] : colors[band]);
    }
  }
}

void disc(Canvas &c, int cx, int cy, float r, uint16_t color) {
  const int ir = static_cast<int>(ceilf(r));
  for (int dy = -ir; dy <= ir; ++dy)
    for (int dx = -ir; dx <= ir; ++dx)
      if (dx * dx + dy * dy <= r * r) c.put(cx + dx, cy + dy, color);
}

void stars(Canvas &c, int x0, int y0, int x1, int y1, int count, float t, uint32_t seed) {
  for (int i = 0; i < count; ++i) {
    const uint32_t h = hash32(i * 7919u + seed);
    const int x = x0 + static_cast<int>(h % (x1 - x0 + 1));
    const int y = y0 + static_cast<int>((h >> 8) % (y1 - y0 + 1));
    const float glow = sinf(t * 2.0f + ((h >> 16) & 255) / 40.0f);
    if (glow < -0.3f) continue;
    c.put(x, y, glow > 0.6f ? WHITE : BLUE_LIGHT);
    if (glow > 0.9f && (h & 3) == 0) {  // a little sparkle
      c.put(x - 1, y, BLUE_LIGHT);
      c.put(x + 1, y, BLUE_LIGHT);
      c.put(x, y - 1, BLUE_LIGHT);
      c.put(x, y + 1, BLUE_LIGHT);
    }
  }
}

void moon(Canvas &c, int cx, int cy, int r) {
  for (int dy = -r - 3; dy <= r + 3; ++dy)
    for (int dx = -r - 3; dx <= r + 3; ++dx) {
      const int d2 = dx * dx + dy * dy;
      if (d2 <= (r + 3) * (r + 3) && d2 > r * r) c.tint(cx + dx, cy + dy, BLUE_LIGHT, 0.12f);
    }
  for (int dy = -r; dy <= r; ++dy)
    for (int dx = -r; dx <= r; ++dx) {
      const bool inMoon = dx * dx + dy * dy <= r * r;
      const int bx = dx - 3, by = dy + 2;
      const bool inBite = bx * bx + by * by <= (r - 1) * (r - 1);
      if (inMoon && !inBite) c.put(cx + dx, cy + dy, dx < -r / 2 ? YELLOW : YELLOW_LIGHT);
    }
}

void sun(Canvas &c, int cx, int cy, int r, float t) {
  for (int i = 0; i < 8; ++i) {
    const float a = i * kPi / 4 + t * 0.4f;
    const float len = r + 2 + (static_cast<int>(t * 3 + i) % 2);
    c.put(cx + static_cast<int>(lroundf(cosf(a) * len)), cy + static_cast<int>(lroundf(sinf(a) * len)),
          YELLOW);
  }
  disc(c, cx, cy, r, YELLOW);
  disc(c, cx - 1, cy - 1, r - 2, YELLOW_LIGHT);
}

// A puffy pixel cloud, w pixels wide, with its flat bottom at row y.
void cloud(Canvas &c, int x, int y, int w, uint16_t top, uint16_t shade) {
  const float r1 = w * 0.22f, r2 = w * 0.3f;
  const float cx1 = x + w * 0.27f, cx2 = x + w * 0.52f, cx3 = x + w * 0.76f;
  const float cy1 = y - r1 + 1, cy2 = y - r2 + 0.5f;
  for (int py = y - static_cast<int>(r2 * 2) - 1; py <= y; ++py)
    for (int px = x; px < x + w; ++px) {
      const float a = (px - cx1) * (px - cx1) + (py - cy1) * (py - cy1);
      const float b = (px - cx2) * (px - cx2) + (py - cy2) * (py - cy2);
      const float d = (px - cx3) * (px - cx3) + (py - cy1) * (py - cy1);
      if (a <= r1 * r1 || b <= r2 * r2 || d <= r1 * r1) c.put(px, py, py >= y - 1 ? shade : top);
    }
}

void nightTint(Canvas &c) { c.tintRect(0, SCENE_Y0, pix::W, SCENE_Y1 - SCENE_Y0 + 1, NIGHT, 0.55f); }

// ---------------------------------------------------------------------------
// Rooms. Each one draws its background and returns the ground row for MOCHI.
// ---------------------------------------------------------------------------
void windowSky(Canvas &c, bool night, float t) {
  c.clip(15, 17, 38, 33);
  static const uint16_t DAY[] = {rgb(150, 198, 255), rgb(206, 230, 255)};
  static const uint16_t DARK[] = {rgb(26, 32, 84), rgb(58, 70, 140)};
  for (int y = 17; y <= 33; ++y) {
    const float v = (y - 17) / 16.0f;
    for (int x = 15; x <= 38; ++x) c.put(x, y, v > pix::bayer(x, y) ? (night ? DARK[1] : DAY[1]) : (night ? DARK[0] : DAY[0]));
  }
  if (night) {
    stars(c, 15, 17, 38, 33, 10, t, 11);
    moon(c, 33, 22, 3);
  } else {
    cloud(c, 15 + static_cast<int>(wrap(t * 2.0f, 40)) - 14, 23, 14, WHITE, BLUE_PALE);
    cloud(c, 15 + static_cast<int>(wrap(t * 2.0f + 22, 40)) - 14, 31, 11, WHITE, BLUE_PALE);
  }
  c.clip(0, SCENE_Y0, pix::W - 1, SCENE_Y1);
}

int drawBedroom(Canvas &c, const PetView &v, float t) {
  // Wallpaper with little diamonds.
  for (int y = SCENE_Y0; y <= 40; ++y)
    for (int x = 0; x < pix::W; ++x) {
      const int gx = (x + ((y / 10) % 2) * 6) % 12, gy = y % 10;
      const bool diamond = (gx == 6 && (gy == 3 || gy == 5)) || (gy == 4 && (gx == 5 || gx == 7));
      c.put(x, y, diamond ? BLUE_LIGHT : rgb(214, 230, 255));
    }
  c.hline(0, SCENE_Y0, pix::W, BLUE_LIGHT);
  // Panelling under the wallpaper.
  for (int y = 41; y <= 47; ++y)
    for (int x = 0; x < pix::W; ++x) c.put(x, y, x % 16 == 0 ? BLUE_LIGHT : rgb(240, 246, 255));
  c.hline(0, 41, pix::W, WHITE);
  c.hline(0, 47, pix::W, rgb(160, 182, 236));
  // Wooden floor.
  for (int y = 48; y <= SCENE_Y1; ++y) {
    const int row = (y - 48) / 4;
    for (int x = 0; x < pix::W; ++x) {
      uint16_t col = WOOD;
      if ((y - 48) % 4 == 3 || (x + row * 23) % 32 == 0) col = WOOD_DARK;
      else if ((y - 48) % 4 == 0) col = WOOD_LIGHT;
      c.put(x, y, col);
    }
  }
  c.hline(0, 48, pix::W, WOOD_DARK);
  // Round rug.
  for (int y = 56; y <= SCENE_Y1; ++y)
    for (int x = 30; x <= 130; ++x) {
      const float e = (x - 80) * (x - 80) / (46.0f * 46.0f) + (y - 61) * (y - 61) / (5.5f * 5.5f);
      if (e > 1) continue;
      c.put(x, y, e > 0.7f ? PINK : (e > 0.45f && e < 0.55f ? WHITE : PINK_LIGHT));
    }

  // Window with curtains.
  c.frame(12, 14, 30, 23, NAVY);
  c.fill(13, 15, 28, 21, WHITE);
  windowSky(c, false, t);
  c.fill(26, 17, 2, 17, WHITE);
  c.hline(15, 25, 24, WHITE);
  c.fill(10, 37, 34, 2, WHITE);
  c.hline(10, 39, 34, rgb(160, 182, 236));
  c.hline(5, 12, 44, WOOD_DARK);
  for (int y = 12; y <= 40; ++y) {
    const int sway = static_cast<int>(lroundf(sinf(y * 0.5f) * 0.6f));
    for (int i = 0; i < 6; ++i) {
      const uint16_t col = i % 2 ? PINK : PINK_LIGHT;
      c.put(7 + i + sway, y, col);
      c.put(41 + i - sway, y, col);
    }
  }

  // Framed heart picture.
  c.frame(64, 17, 15, 12, NAVY);
  c.fill(65, 18, 13, 10, CREAM);
  static const Pal HEART_BLUE[] = {{'P', BLUE}};
  c.sprite(HEART, 4, 69, 21, HEART_BLUE, 1);

  // Shelf with a fishbowl, milk and a plant.
  c.fill(104, 33, 50, 2, WOOD);
  c.hline(104, 33, 50, WOOD_LIGHT);
  c.hline(104, 35, 50, NAVY);
  c.fill(108, 36, 2, 2, WOOD_DARK);
  c.fill(148, 36, 2, 2, WOOD_DARK);
  for (int dy = -7; dy <= 7; ++dy)
    for (int dx = -7; dx <= 7; ++dx) {
      const int d2 = dx * dx + dy * dy;
      if (d2 > 49 || dy > 5 || dy < -6) continue;
      uint16_t col = d2 > 36 ? BLUE_LIGHT : (dy >= -2 ? BLUE_MID : rgb(232, 242, 255));
      if (dy >= -2 && d2 <= 36 && dx < -3 && dy < 1) col = BLUE_LIGHT;
      c.put(118 + dx, 27 + dy, col);
    }
  c.hline(113, 21, 11, WHITE);
  c.hline(112, 32, 13, SAND);
  const float fishSwim = sinf(t * 1.1f);
  c.sprite(GOLDFISH, 3, 115 + static_cast<int>(lroundf(fishSwim * 3)), 27, GOLDFISH_PAL, 2,
           cosf(t * 1.1f) > 0);
  c.sprite(MILK, 10, 129, 23, ICON_PAL, ICON_PAL_N);
  c.sprite(PLANT, 9, 140, 24, ICON_PAL, ICON_PAL_N);

  if (v.sleeping) {
    nightTint(c);
    windowSky(c, true, t);
    disc(c, 118, 27, 1, YELLOW_LIGHT);  // the fishbowl glows a little
  }
  return 61;
}

int drawCloudIsland(Canvas &c, const PetView &v, float t) {
  static const uint16_t SKY[] = {rgb(120, 172, 245), rgb(160, 200, 252), rgb(205, 226, 255),
                                 rgb(236, 244, 255)};
  gradient(c, SCENE_Y0, SCENE_Y1, SKY, 4);

  if (!v.sleeping) {
    // Rainbow behind the big cloud.
    static const uint16_t BANDS[] = {PINK, YELLOW, GREEN_LIGHT, BLUE_MID};
    for (int y = 30; y <= 60; ++y)
      for (int x = 0; x <= 70; ++x) {
        const float d = sqrtf((x - 34.0f) * (x - 34.0f) + (y - 64.0f) * (y - 64.0f));
        const int band = static_cast<int>(28.5f - d) / 2;
        if (d <= 28.5f && band >= 0 && band < 4) c.put(x, y, BANDS[band]);
      }
    sun(c, 136, 22, 6, t);
    for (int i = 0; i < 2; ++i) {
      const int bx = static_cast<int>(wrap(t * 9.0f + i * 90, 200)) - 20;
      const int by = 22 + i * 7 + static_cast<int>(lroundf(sinf(t * 2 + i) * 1.5f));
      c.sprite(static_cast<int>(t * 4 + i) % 2 ? BIRD_UP : BIRD_DOWN, 2, bx, by, BIRD_PAL, 1);
    }
  }
  // Little clouds drifting by.
  static const int CLOUD_Y[] = {20, 30, 38, 26};
  static const int CLOUD_W[] = {16, 12, 20, 10};
  for (int i = 0; i < 4; ++i) {
    const int x = static_cast<int>(wrap(t * (2.0f + i * 0.7f) + i * 47, 200)) - 22;
    cloud(c, x, CLOUD_Y[i], CLOUD_W[i], WHITE, BLUE_PALE);
  }
  // The big fluffy cloud MOCHI sits on.
  for (int y = 50; y <= SCENE_Y1; ++y)
    for (int x = 0; x < pix::W; ++x) {
      bool inside = y >= 61;
      for (int k = 0; k < 13 && !inside; ++k) {
        const float cx = -4 + k * 13.5f, cy = 61, r = (k % 2) ? 9.0f : 7.0f;
        if ((x - cx) * (x - cx) + (y - cy) * (y - cy) <= r * r) inside = true;
      }
      if (!inside) continue;
      uint16_t col = WHITE;
      if (y >= 64) col = rgb(196, 214, 250);
      else if (y >= 62) col = (y == 62 && pix::bayer(x, y) < 0.5f) ? WHITE : BLUE_PALE;
      c.put(x, y, col);
    }

  if (v.sleeping) {
    nightTint(c);
    stars(c, 0, SCENE_Y0 + 1, pix::W - 1, 48, 40, t, 3);
    moon(c, 136, 22, 6);
  }
  return 60;
}

int drawUnderSea(Canvas &c, const PetView &v, float t) {
  static const uint16_t WATER[] = {rgb(124, 214, 238), rgb(84, 180, 226), rgb(58, 140, 206),
                                   rgb(42, 104, 178)};
  gradient(c, SCENE_Y0, SCENE_Y1, WATER, 4);
  // Light rays from the surface.
  const int shift = static_cast<int>(t * 3.0f);
  for (int y = SCENE_Y0 + 2; y < SCENE_Y0 + 34; ++y) {
    const float strength = 1.0f - (y - SCENE_Y0) / 34.0f;
    for (int x = 0; x < pix::W; ++x)
      if ((x + (y - SCENE_Y0) / 2 + shift) % 40 < 6 && pix::bayer(x, y) < strength * 0.6f)
        c.put(x, y, rgb(170, 232, 245));
  }
  for (int x = 0; x < pix::W; ++x) {
    c.put(x, SCENE_Y0, rgb(210, 246, 252));
    if (sinf(x * 0.4f + t * 2.5f) > 0.2f) c.put(x, SCENE_Y0 + 1, rgb(210, 246, 252));
  }
  // Fish in the background.
  c.sprite(TANG, 6, static_cast<int>(wrap(t * 12.0f, 200)) - 20, 24 + static_cast<int>(lroundf(sinf(t) * 2)),
           TANG_PAL, 4, true);
  c.sprite(SMALL_FISH, 4, 170 - static_cast<int>(wrap(t * 8.0f + 60, 200)), 38, SMALL_FISH_PAL, 2);
  // Sandy floor.
  for (int x = 0; x < pix::W; ++x) {
    const int top = 59 + static_cast<int>(lroundf(sinf(x * 0.08f) * 1.5f));
    for (int y = top; y <= SCENE_Y1; ++y)
      c.put(x, y, y == top ? rgb(252, 234, 186) : (hash32(x * 131 + y) % 9 == 0 ? SAND_DARK : SAND));
  }
  // Seaweed, coral, a rock and some shells.
  static const int WEED_X[] = {8, 14, 146, 152};
  static const int WEED_H[] = {22, 16, 24, 14};
  for (int i = 0; i < 4; ++i)
    for (int k = 0; k <= WEED_H[i]; ++k) {
      const float sway = sinf(t * 1.7f + i + k * 0.28f) * (k / static_cast<float>(WEED_H[i])) * 2.2f;
      const int x = WEED_X[i] + static_cast<int>(lroundf(sway));
      c.put(x, 60 - k, GREEN_DARK);
      c.put(x + 1, 60 - k, GREEN);
      if (k % 4 == 2) c.put(x + ((k / 4) % 2 ? 2 : -1), 60 - k, GREEN);
    }
  c.sprite(CORAL, 9, 118, 51, CORAL_PAL, 2);
  for (int y = 54; y <= 60; ++y)
    for (int x = 24; x <= 42; ++x) {
      const float e = (x - 33) * (x - 33) / 81.0f + (y - 60) * (y - 60) / 36.0f;
      if (e <= 1) c.put(x, y, e > 0.6f || x > 36 ? rgb(96, 120, 170) : rgb(130, 156, 200));
    }
  c.sprite(STARFISH, 5, 60, 59, STARFISH_PAL, 1);
  c.sprite(SHELL, 4, 100, 60, SHELL_PAL, 2);
  // Bubbles drifting up.
  for (int i = 0; i < 10; ++i) {
    const uint32_t h = hash32(i * 977u + 5);
    const float speed = 8.0f + (h % 4) * 3.0f;
    const int y = 60 - static_cast<int>(wrap(t * speed + i * 17, 50));
    const int x = 10 + static_cast<int>(h % 140) + static_cast<int>(lroundf(sinf(t * 3 + i) * 1.2f));
    c.put(x, y, rgb(222, 248, 255));
    if (h & 1) {
      c.put(x + 1, y, rgb(222, 248, 255));
      c.put(x, y - 1, WHITE);
    }
  }

  if (v.sleeping) {
    c.tintRect(0, SCENE_Y0, pix::W, SCENE_Y1 - SCENE_Y0 + 1, NIGHT, 0.62f);
    for (int i = 0; i < 2; ++i) {
      const int jx = i == 0 ? 34 : 116;
      const int jy = 22 + i * 6 + static_cast<int>(lroundf(sinf(t * 1.3f + i * 2) * 3));
      c.tintRect(jx - 2, jy - 2, 11, 12, rgb(255, 160, 220), 0.12f);
      c.sprite(JELLY, 8, jx, jy, JELLY_PAL, 3);
    }
    stars(c, 0, SCENE_Y0 + 2, pix::W - 1, 56, 14, t * 0.7f, 21);  // glowing plankton
  }
  return 61;
}

int drawGarden(Canvas &c, const PetView &v, float t) {
  static const uint16_t SKY[] = {rgb(140, 196, 250), rgb(184, 220, 252), rgb(226, 240, 255)};
  gradient(c, SCENE_Y0, 44, SKY, 3);
  if (!v.sleeping) {
    sun(c, 22, 21, 6, t);
    cloud(c, static_cast<int>(wrap(t * 2.5f + 40, 200)) - 20, 26, 18, WHITE, BLUE_PALE);
    cloud(c, static_cast<int>(wrap(t * 1.8f + 130, 200)) - 20, 19, 13, WHITE, BLUE_PALE);
  }
  // Rolling hills, far and near.
  for (int x = 0; x < pix::W; ++x) {
    const int far = 34 + static_cast<int>(sinf(x * 0.05f + 1) * 4 + sinf(x * 0.11f) * 2);
    const int near = 42 + static_cast<int>(sinf(x * 0.07f + 3) * 3);
    for (int y = far; y <= 52; ++y) c.put(x, y, y < near ? GREEN_LIGHT : GREEN);
    if (far > SCENE_Y0) c.put(x, far, rgb(186, 236, 176));
  }
  // White picket fence.
  for (int x = 0; x < pix::W; ++x) {
    const int post = x % 8;
    if (post < 2) {
      for (int y = 41; y <= 51; ++y) c.put(x, y, post == 0 ? WHITE : rgb(206, 216, 240));
    }
    if (post == 0) c.put(x, 40, WHITE);
    c.put(x, 44, post == 7 ? rgb(206, 216, 240) : WHITE);
    c.put(x, 48, post == 7 ? rgb(206, 216, 240) : WHITE);
  }
  // Grass.
  for (int y = 52; y <= SCENE_Y1; ++y)
    for (int x = 0; x < pix::W; ++x) {
      uint16_t col = (pix::bayer(x, y) < 0.25f) ? rgb(88, 176, 98) : rgb(104, 192, 110);
      if (y == 52) col = rgb(132, 210, 128);
      c.put(x, y, col);
    }
  // Blueberry bush.
  for (int y = 36; y <= 58; ++y)
    for (int x = 124; x <= 158; ++x) {
      const float a = (x - 134) * (x - 134) + (y - 48) * (y - 48);
      const float b = (x - 147) * (x - 147) + (y - 45) * (y - 45);
      const float d = (x - 152) * (x - 152) + (y - 53) * (y - 53);
      if (a > 100 && b > 110 && d > 49) continue;
      c.put(x, y, (y < 44 && pix::bayer(x, y) < 0.6f) ? rgb(84, 168, 104) : GREEN_DARK);
    }
  static const int BERRY[][2] = {{130, 44}, {137, 49}, {143, 41}, {149, 47}, {133, 53}, {153, 52}, {146, 54}};
  for (const auto &b : BERRY) {
    c.fill(b[0], b[1], 2, 2, rgb(70, 96, 216));
    c.put(b[0], b[1], BLUE_LIGHT);
  }
  // Swaying flowers.
  static const int FLOWER[][2] = {{8, 58}, {22, 63}, {44, 56}, {58, 64}, {104, 57}, {116, 63}, {140, 61}, {152, 64}};
  static const uint16_t PETAL[] = {BLUE_MID, PINK, WHITE, YELLOW};
  for (int i = 0; i < 8; ++i) {
    const int sway = sinf(t * 2 + i) > 0.3f ? 1 : 0;
    const int x = FLOWER[i][0] + sway, y = FLOWER[i][1];
    c.put(FLOWER[i][0], y + 2, GREEN_DARK);
    c.put(FLOWER[i][0], y + 3, GREEN_DARK);
    const uint16_t p = PETAL[i % 4];
    c.put(x - 1, y, p);
    c.put(x + 1, y, p);
    c.put(x, y - 1, p);
    c.put(x, y + 1, p);
    c.put(x, y, i % 4 == 3 ? ORANGE : YELLOW);
  }

  if (v.sleeping) {
    nightTint(c);
    stars(c, 0, SCENE_Y0 + 1, pix::W - 1, 32, 30, t, 9);
    moon(c, 22, 21, 6);
    for (int i = 0; i < 7; ++i) {  // fireflies
      const int fx = static_cast<int>(wrap(30 + i * 23 + sinf(t * 0.7f + i) * 12, 160));
      const int fy = 40 + static_cast<int>(sinf(t * 1.1f + i * 1.7f) * 8) + i % 3 * 4;
      if (sinf(t * 3 + i * 2.1f) > -0.2f) {
        c.tintRect(fx - 1, fy - 1, 3, 3, YELLOW, 0.3f);
        c.put(fx, fy, YELLOW_LIGHT);
      }
    }
  } else {
    const bool open = static_cast<int>(t * 8) % 2 == 0;
    const int bx = 64 + static_cast<int>(sinf(t * 0.7f) * 40);
    const int by = 26 + static_cast<int>(sinf(t * 1.3f) * 6);
    c.sprite(open ? BUTTERFLY_OPEN : BUTTERFLY_SHUT, 5, bx, by, BUTTERFLY_PAL, 3);
  }
  return 61;
}

// ---------------------------------------------------------------------------
// Starry Night: an impressionist room painted with little brush strokes,
// after Van Gogh's painting. The swirling sky is worked out once and kept,
// so each frame only has to copy it.
// ---------------------------------------------------------------------------
namespace starry {

constexpr int SKY_ROWS = SCENE_Y1 - SCENE_Y0 + 1;

// Sky colours, darkest to lightest, plus two accent dabs.
const uint16_t SKY[6] = {rgb(18, 26, 74),   rgb(32, 52, 126),   rgb(50, 82, 172),
                         rgb(84, 124, 210), rgb(146, 180, 230), rgb(206, 222, 236)};
constexpr uint16_t TEAL_DAB = rgb(112, 182, 190);
constexpr uint16_t CREAM_DAB = rgb(232, 226, 156);
constexpr uint8_t TEAL_CODE = 254;
constexpr uint8_t CREAM_CODE = 255;

// Per pixel: brightness (0-250), or an accent dab code.
uint8_t level[SKY_ROWS][pix::W];
bool ready = false;

struct Swirl {
  float x, y, r, spin;
};
// The big spiral in the middle and the smaller one curling the other way.
const Swirl SWIRLS[] = {{74, 27, 13, 1}, {100, 35, 8, -1}};

uint32_t cellHash(float a, float b) {
  return hash32(static_cast<uint32_t>(static_cast<int>(floorf(a)) * 73856093) ^
                static_cast<uint32_t>(static_cast<int>(floorf(b)) * 19349663));
}

void prepareSky() {
  for (int row = 0; row < SKY_ROWS; ++row) {
    const int y = SCENE_Y0 + row;
    for (int x = 0; x < pix::W; ++x) {
      // Brush direction: the sky flows left to right in gentle waves...
      float fx = 1.0f, fy = 0.25f * sinf(x * 0.05f + 1.0f);
      float value = 0.32f + 0.08f * sinf(x * 0.045f + y * 0.12f);
      // ...with a pale river of light running up toward the moon...
      const float river = 33.0f - x * 0.09f + 3.0f * sinf(x * 0.08f);
      value += 0.34f * expf(-(y - river) * (y - river) / 18.0f);
      // ...and curling around the swirls.
      for (const Swirl &s : SWIRLS) {
        const float dx = x - s.x, dy = y - s.y;
        const float d = sqrtf(dx * dx + dy * dy) + 0.01f;
        const float w = expf(-(d / s.r) * (d / s.r));
        if (w < 0.02f) continue;
        fx += -dy / d * s.spin * w * 3.0f;
        fy += dx / d * s.spin * w * 3.0f;
        const float angle = atan2f(dy, dx);
        value += w * (0.12f + 0.45f * sinf(d * 0.8f - angle * s.spin));
      }
      // Short strokes laid along the brush direction.
      const float a = atan2f(fy, fx);
      const float along = x * cosf(a) + y * sinf(a);
      const float across = -x * sinf(a) + y * cosf(a);
      const uint32_t h = cellHash(along / 3.5f, across / 1.3f);
      value += ((h & 255) / 255.0f - 0.5f) * 0.22f;

      uint8_t code = static_cast<uint8_t>(fminf(fmaxf(value, 0.0f), 1.0f) * 250.0f);
      if ((h >> 8) % 41 == 0) code = TEAL_CODE;
      else if ((h >> 8) % 53 == 0 && value > 0.45f) code = CREAM_CODE;
      level[row][x] = code;
    }
  }
  ready = true;
}

// A star with a glowing, swirling halo of dabs: a bright yellow middle, a
// broken ring of yellow-green, then a pale blue ring, fading into the sky.
void halo(Canvas &c, int cx, int cy, float r, float t, uint16_t core, uint16_t inner, uint16_t outer) {
  const int ir = static_cast<int>(ceilf(r)) + 2;
  for (int dy = -ir; dy <= ir; ++dy)
    for (int dx = -ir; dx <= ir; ++dx) {
      const float d = sqrtf(static_cast<float>(dx * dx + dy * dy));
      if (d > r + 1.5f) continue;
      const int seg = static_cast<int>((atan2f(static_cast<float>(dy), static_cast<float>(dx)) + kPi) * 1.8f + d * 0.9f + t);
      if (d <= 0.5f) c.put(cx + dx, cy + dy, rgb(255, 252, 220));
      else if (d <= 1.6f) c.put(cx + dx, cy + dy, core);
      else if (d <= r - 1.3f) { if (seg % 3 != 0) c.put(cx + dx, cy + dy, d < 2.6f ? core : inner); }
      else if (d <= r) { if (seg % 2 == 0) c.put(cx + dx, cy + dy, outer); }
      else c.tint(cx + dx, cy + dy, outer, 0.3f);
    }
}

int horizon(int x) {
  return 44 + static_cast<int>(lroundf(3.0f * sinf(x * 0.045f + 2.0f) + 2.0f * sinf(x * 0.11f)));
}

struct House {
  int x, w, h;
};
const House HOUSES[] = {{40, 7, 5}, {49, 9, 6}, {60, 6, 4}, {69, 8, 5},  {86, 7, 6},
                        {95, 10, 5}, {108, 6, 6}, {124, 8, 5}, {134, 9, 6}, {146, 7, 4}};

}  // namespace starry

int drawStarryNight(Canvas &c, const PetView &v, float t) {
  using namespace starry;
  if (!ready) prepareSky();

  // The painted sky (it stays still, like a real painting).
  for (int row = 0; row < SKY_ROWS; ++row) {
    const int y = SCENE_Y0 + row;
    for (int x = 0; x < pix::W; ++x) {
      const uint8_t code = level[row][x];
      if (code == TEAL_CODE) { c.put(x, y, TEAL_DAB); continue; }
      if (code == CREAM_CODE) { c.put(x, y, CREAM_DAB); continue; }
      c.put(x, y, SKY[static_cast<int>(code / 250.0f * 5.0f + 0.5f)]);
    }
  }

  // Stars and the crescent moon, each in a pulsing halo.
  static const int STARS[][3] = {{30, 17, 5}, {50, 13, 4}, {54, 30, 4}, {33, 33, 4},
                                 {118, 16, 5}, {100, 24, 4}, {8, 38, 3}, {72, 13, 3}};
  const float glow = v.sleeping ? 0.7f : 1.0f;
  for (int i = 0; i < 8; ++i) {
    const float r = (STARS[i][2] + 0.6f * sinf(t * 1.3f + i * 1.7f)) * glow;
    halo(c, STARS[i][0], STARS[i][1], r, t * 0.8f + i, rgb(255, 228, 100), rgb(206, 226, 140),
         rgb(178, 208, 236));
  }
  halo(c, 142, 21, 9.5f + 0.5f * sinf(t * 0.9f), t * 0.5f, rgb(250, 232, 140), rgb(214, 228, 130),
       rgb(190, 222, 190));
  for (int dy = -5; dy <= 5; ++dy)  // crescent
    for (int dx = -5; dx <= 5; ++dx) {
      const bool inMoon = dx * dx + dy * dy <= 25;
      const int bx = dx + 2, by = dy - 2;
      if (inMoon && bx * bx + by * by > 16) c.put(142 + dx, 21 + dy, dx > 1 ? rgb(255, 214, 90) : rgb(244, 176, 54));
    }

  // Rolling blue hills.
  for (int x = 0; x < pix::W; ++x) {
    const int top = horizon(x);
    for (int y = top; y <= 56; ++y) {
      uint16_t col;
      if (y == top) col = rgb(110, 150, 214);
      else if ((y - top) % 4 == 2) col = rgb(34, 46, 108);
      else {
        const uint32_t h = starry::cellHash(x / 4.0f + y * 0.6f, y / 1.5f);
        col = h % 3 == 0 ? rgb(70, 104, 190) : (h % 3 == 1 ? rgb(56, 86, 170) : rgb(44, 66, 146));
      }
      c.put(x, y, col);
    }
  }

  // The sleepy village with glowing windows, and the church spire.
  for (int k = 0; k < 10; ++k) {
    const House &hs = HOUSES[k];
    const int base = 56;
    const int top = base - hs.h;
    c.fill(hs.x, top, hs.w, hs.h + 1, k % 2 ? rgb(64, 92, 140) : rgb(80, 104, 150));
    for (int i = 0; i < hs.w + 2; ++i) {  // sloped roof
      c.put(hs.x - 1 + i, top - 1, rgb(44, 70, 104));
      if (i > 1 && i < hs.w) c.put(hs.x - 1 + i, top - 2, rgb(96, 136, 170));
    }
    const uint32_t h = hash32(k * 31u + 7);
    const bool lit = !v.sleeping || h % 3 == 0;
    c.vline(hs.x, top, hs.h + 1, rgb(110, 140, 186));  // moonlit wall edge
    if (lit && sinf(t * 0.7f + k * 2.3f) > -0.85f) {
      c.tintRect(hs.x + 1, top + 1, 3, 3, rgb(255, 210, 90), 0.35f);
      c.put(hs.x + 2, top + 2, rgb(255, 224, 96));
      if (hs.w > 7) c.put(hs.x + hs.w - 3, top + 2, rgb(255, 224, 96));
    }
  }
  c.fill(116, 47, 6, 10, rgb(70, 96, 146));
  for (int y = 33; y < 47; ++y) {  // spire
    c.put(118, y, rgb(40, 62, 110));
    if (y > 38) c.put(119, y, rgb(120, 156, 200));
  }

  // Dark brushy field in the front.
  for (int x = 0; x < pix::W; ++x) {
    const int top = 57 + static_cast<int>(lroundf(sinf(x * 0.21f) * 1.0f));
    for (int y = top; y <= SCENE_Y1; ++y) {
      const uint32_t h = starry::cellHash((x + y * 0.8f) / 3.0f, y / 1.4f);
      static const uint16_t FIELD[] = {rgb(26, 50, 58), rgb(38, 74, 68), rgb(22, 40, 52), rgb(58, 96, 80)};
      c.put(x, y, y == top ? rgb(70, 110, 96) : FIELD[h % 4]);
    }
  }

  // The tall cypress, flickering like a dark flame.
  for (int y = SCENE_Y0 + 1; y <= SCENE_Y1; ++y) {
    const float p = (SCENE_Y1 - y) / static_cast<float>(SCENE_Y1 - SCENE_Y0 - 1);  // 0 base, 1 tip
    const float cx = 14.0f + sinf(p * 3.0f + t * 0.5f) * 2.0f * p;
    const float half = (1.0f + 8.0f * powf(1.0f - p, 0.7f)) * (0.85f + 0.15f * sinf(p * 14.0f + t * 0.8f));
    for (int x = static_cast<int>(cx - half - 1); x <= static_cast<int>(cx + half + 1); ++x) {
      const float off = (x - cx) / half;
      const uint32_t h = starry::cellHash(y / 2.5f + sinf(x * 0.7f) * 1.5f, (x - cx) / 1.3f);
      if (fabsf(off) > 1.0f + ((h & 3) == 0 ? 0.25f : 0.0f)) continue;
      static const uint16_t TREE[] = {rgb(20, 40, 32), rgb(36, 64, 46), rgb(60, 86, 52), rgb(92, 84, 44),
                                      rgb(14, 24, 26)};
      uint16_t col = TREE[h % 5];
      if (off > 0.6f && (h & 1)) col = rgb(70, 104, 74);  // moonlit side
      c.put(x, y, col);
    }
  }

  if (v.sleeping) c.tintRect(0, SCENE_Y0, pix::W, SCENE_Y1 - SCENE_Y0 + 1, NIGHT, 0.3f);
  return 61;
}

// ---------------------------------------------------------------------------
// MOCHI
// ---------------------------------------------------------------------------
struct MochiPose {
  int cx;      // centre column
  int top;     // highest row of the body
  int base;    // lowest row of the body
  int rx;      // half width
  int eyeY;    // top row of the eyes
  int mouthY;  // top row of the mouth
};

enum class Eyes { Open, Blink, Happy, Closed };

void drawEye(Canvas &c, int x, int y, Eyes eyes) {
  switch (eyes) {
    case Eyes::Open:
      c.fill(x, y, 2, 3, NAVY);
      c.put(x, y, WHITE);
      break;
    case Eyes::Blink:
      c.hline(x - 1, y + 2, 4, NAVY);
      break;
    case Eyes::Happy:  // ^
      c.put(x - 1, y + 2, NAVY);
      c.put(x, y + 1, NAVY);
      c.put(x + 1, y + 1, NAVY);
      c.put(x + 2, y + 2, NAVY);
      break;
    case Eyes::Closed:  // sleepy curve
      c.put(x - 1, y + 1, NAVY);
      c.put(x, y + 2, NAVY);
      c.put(x + 1, y + 2, NAVY);
      c.put(x + 2, y + 1, NAVY);
      break;
  }
}

MochiPose drawMochi(Canvas &c, const PetView &v, float t, int ground) {
  const bool sad = !v.sleeping && (v.food < 25 || v.fun < 25 || v.energy < 25);
  const bool happy = !v.sleeping && !sad && v.food > 60 && v.fun > 60 && v.energy > 60;

  // Squash and stretch: positive squash = wider and shorter.
  float lift = v.lift;
  float squash;
  if (v.action == PetAction::Playing) {
    const float phase = wrap(v.actionAgeMs / 420.0f, 1.0f);
    lift = sinf(phase * kPi) * 11.0f;
    squash = (phase < 0.12f || phase > 0.88f) ? 0.9f : -0.5f;
  } else if (v.sleeping) {
    squash = sinf(t * 1.5f) * 0.5f + 0.3f;
  } else {
    squash = sinf(t * 3.0f) * 0.35f + (sad ? 0.6f : 0.0f);
    if (lift > 0.5f) squash = -0.4f;
  }
  const float rx = 15.0f + squash * 1.5f;
  const float ryTop = 13.0f - squash * 1.5f;
  const float ryBot = 5.0f;
  const int cx = static_cast<int>(lroundf(v.mochiX));
  const int base = ground - static_cast<int>(lroundf(lift));
  const int cy = base - 5;

  // Soft shadow on the ground; it shrinks while MOCHI is in the air.
  const float shadow = rx * (1.0f - fminf(lift, 12.0f) / 24.0f);
  for (int dy = -1; dy <= 1; ++dy)
    for (int dx = -static_cast<int>(shadow) - 1; dx <= static_cast<int>(shadow) + 1; ++dx)
      if (dx * dx / (shadow * shadow) + dy * dy / 2.5f <= 1) c.tint(cx + dx, ground + dy + 1, NAVY, 0.3f);

  // Work out the body shape in a small grid.
  constexpr int MW = 37, MH = 26;
  static bool mask[MH][MW];
  const int ox = cx - MW / 2, oy = cy - 16;
  auto inBody = [&](int dx, int dy) {
    const float fy = dy + 0.5f;
    const float ax = fabsf(static_cast<float>(dx)) / rx;
    if (fy < 0) return powf(ax, 2.2f) + powf(-fy / ryTop, 2.2f) <= 1.0f;
    return powf(ax, 4.0f) + (fy / ryBot) * (fy / ryBot) <= 1.0f;
  };
  for (int my = 0; my < MH; ++my)
    for (int mx = 0; mx < MW; ++mx) mask[my][mx] = inBody(ox + mx - cx, oy + my - cy);
  auto at = [&](int mx, int my) { return mx >= 0 && mx < MW && my >= 0 && my < MH && mask[my][mx]; };

  const float nightAmount = v.sleeping ? 0.3f : 0.0f;
  const uint16_t tones[3] = {pix::mix(MOCHI_S2, NIGHT, nightAmount), pix::mix(MOCHI_S1, NIGHT, nightAmount),
                             pix::mix(MOCHI_BASE, NIGHT, nightAmount)};

  // In the Starry Night room MOCHI becomes an impressionist painting too:
  // brush dabs curve around its body. It "paints in" over 1.5 seconds.
  const bool painterly = v.room == Room::StarryNight;
  const float paint = painterly ? fminf(1.0f, v.roomAgeMs / 1500.0f) : 0.0f;
  auto painted = [&](int mx, int my) {
    return paint >= 1.0f || (paint > 0 && (hash32(mx * 977u + my * 131u) & 1023) < paint * 1024);
  };
  // Light, moonlit colours so MOCHI stands out against the dark sky.
  static const uint16_t BRUSH[5] = {rgb(128, 158, 230), rgb(170, 198, 246), rgb(208, 224, 252), rgb(236, 242, 254),
                                    rgb(252, 250, 238)};
  static const uint16_t BRUSH_OUT[3] = {NAVY, rgb(30, 50, 130), rgb(20, 30, 80)};
  const int liveDabs = static_cast<int>(t * 2.0f);  // a few dabs repaint twice a second

  // MOCHI glows softly like moonlight: brightest next to its body and
  // fading smoothly into the night sky.
  if (paint > 0) {
    const float reach = 7.0f;                                     // how far the glow spreads
    const float strength = (v.sleeping ? 0.6f : 0.85f) * paint;   // softer while asleep
    auto inGrown = [&](int dx, int dy, float k) {
      const float fy = dy + 0.5f;
      const float ax = fabsf(static_cast<float>(dx)) / (rx + k);
      if (fy < 0) return powf(ax, 2.2f) + powf(-fy / (ryTop + k), 2.2f) <= 1.0f;
      const float by = fy / (ryBot + k * 0.5f);
      return powf(ax, 4.0f) + by * by <= 1.0f;
    };
    const int ex = static_cast<int>(rx + reach) + 1;
    const int et = static_cast<int>(ryTop + reach) + 1;
    const int eb = static_cast<int>(ryBot + reach * 0.5f) + 1;
    for (int dy = -et; dy <= eb; ++dy)
      for (int dx = -ex; dx <= ex; ++dx) {
        if (inBody(dx, dy)) continue;
        int k = 1;  // how many pixels out from the body this is
        while (k <= reach && !inGrown(dx, dy, static_cast<float>(k))) ++k;
        if (k > reach) continue;
        const float fade = 1.0f - (k - 1) / reach;
        c.tint(cx + dx, cy + dy, rgb(222, 234, 255), strength * fade * fade);
      }
  }

  int top = base;
  for (int my = 0; my < MH; ++my)
    for (int mx = 0; mx < MW; ++mx) {
      const int x = ox + mx, y = oy + my;
      if (!mask[my][mx]) {
        if (at(mx - 1, my) || at(mx + 1, my) || at(mx, my - 1) || at(mx, my + 1)) {
          c.put(x, y, painted(mx, my) ? pix::mix(BRUSH_OUT[hash32(mx * 31u + my * 17u) % 3], NIGHT, nightAmount)
                                      : MOCHI_OUT);
        }
        continue;
      }
      if (y < top) top = y;
      const float nx = (x - cx) / rx;
      const float ny = y < cy ? (y - cy) / ryTop : (y - cy) / ryBot;
      float light = 0.62f - 0.28f * nx - 0.42f * ny - 0.22f * (nx * nx + ny * ny);
      if (!at(mx, my + 1)) light = 0.0f;  // contact shadow on the bottom row
      if (painted(mx, my)) {
        // Strokes run around the body: cells by angle and by distance from the middle.
        const float angle = atan2f(ny, nx);
        const float ring = sqrtf(nx * nx + ny * ny);
        const uint32_t cell = hash32(static_cast<uint32_t>(static_cast<int>((angle + kPi) * 10.0f)) * 92821u +
                                     static_cast<uint32_t>(static_cast<int>(ring * 5.0f)) * 68917u);
        const uint32_t h = hash32(cell + (cell % 6 == 0 ? liveDabs * 977u : 0u));
        const float l = light + ((h & 255) / 255.0f - 0.5f) * 0.4f;
        uint16_t col;
        if (light <= 0.0f) col = BRUSH[0];
        else if ((h >> 8) % 19 == 0) col = rgb(252, 222, 120);  // a fleck of yellow
        else if ((h >> 8) % 37 == 0) col = rgb(150, 214, 220);  // a fleck of teal
        else col = BRUSH[l < 0.08f ? 0 : l < 0.3f ? 1 : l < 0.52f ? 2 : l < 0.76f ? 3 : 4];
        c.put(x, y, pix::mix(col, NIGHT, nightAmount * 0.5f));
        continue;
      }
      // Clean bands of colour, with a thin dithered edge between them.
      const float d = pix::bayer(x, y);
      int i = 0;
      if (light > 0.40f + 0.08f * d) i = 2;
      else if (light > 0.10f + 0.06f * d) i = 1;
      c.put(x, y, tones[i]);
    }
  // Shiny highlight (warm candle light when painted).
  const uint16_t shine = paint > 0.5f ? rgb(255, 242, 170) : WHITE;
  const int sx = cx - static_cast<int>(rx * 0.5f), sy = cy - static_cast<int>(ryTop * 0.62f);
  c.put(sx, sy, shine);
  c.put(sx + 1, sy, shine);
  c.put(sx - 1, sy + 1, shine);
  c.put(sx + 3, sy - 1, shine);

  // While it paints in, little brush flicks dance around MOCHI.
  if (painterly && paint < 1.0f) {
    for (int i = 0; i < 8; ++i) {
      const float a = i * kPi / 4 + paint * 6.0f;
      const int fx = cx + static_cast<int>(cosf(a) * (rx + 4));
      const int fy = cy - 4 + static_cast<int>(sinf(a) * (ryTop + 3));
      const uint16_t col = i % 2 ? rgb(255, 222, 110) : rgb(150, 196, 240);
      c.put(fx, fy, col);
      c.put(fx + 1, fy - (i % 3 == 0 ? 1 : 0), col);
    }
  }

  // Face.
  const int eyeY = cy - 3;
  const int mouthY = eyeY + 4;
  Eyes eyes = Eyes::Open;
  const bool blink = wrap(t, 4.3f) < 0.13f;
  if (v.sleeping) eyes = Eyes::Closed;
  else if (v.action != PetAction::None) eyes = Eyes::Happy;
  else if (happy && wrap(t, 7.0f) > 6.2f) eyes = Eyes::Happy;
  else if (blink) eyes = Eyes::Blink;
  drawEye(c, cx - 6, eyeY, eyes);
  drawEye(c, cx + 5, eyeY, eyes);
  if (sad && eyes == Eyes::Open) {
    c.put(cx - 6, eyeY - 1, NAVY);   // worried eyebrows
    c.put(cx - 5, eyeY - 2, NAVY);
    c.put(cx + 6, eyeY - 1, NAVY);
    c.put(cx + 5, eyeY - 2, NAVY);
    c.put(cx - 6, eyeY + 4 + static_cast<int>(wrap(t * 3, 3)), BLUE_MID);  // a tear
  }
  // Blush (warm orange dabs in the painting).
  const uint16_t blush = paint > 0.5f ? rgb(250, 150, 80) : PINK;
  c.hline(cx - 10, eyeY + 3, 3, blush);
  c.hline(cx + 8, eyeY + 3, 3, blush);

  // Mouth.
  const bool chewOpen = v.action == PetAction::Eating && (v.actionAgeMs / 220) % 2 == 0;
  if (chewOpen || v.action == PetAction::Playing) {
    c.hline(cx - 1, mouthY, 3, NAVY);
    c.put(cx - 2, mouthY + 1, NAVY);
    c.hline(cx - 1, mouthY + 1, 3, PINK_DARK);
    c.put(cx + 2, mouthY + 1, NAVY);
    c.hline(cx - 1, mouthY + 2, 3, NAVY);
  } else if (sad) {
    c.hline(cx - 1, mouthY, 3, NAVY);
    c.put(cx - 2, mouthY + 1, NAVY);
    c.put(cx + 2, mouthY + 1, NAVY);
  } else if (v.sleeping) {
    c.put(cx, mouthY, NAVY);
    c.put(cx - 1, mouthY + 1, NAVY);
    c.put(cx + 1, mouthY + 1, NAVY);
    c.put(cx, mouthY + 2, NAVY);
  } else {  // a little cat mouth
    c.put(cx - 2, mouthY, NAVY);
    c.put(cx, mouthY, NAVY);
    c.put(cx + 2, mouthY, NAVY);
    c.put(cx - 1, mouthY + 1, NAVY);
    c.put(cx + 1, mouthY + 1, NAVY);
  }

  // Bow on top of the head (sunflower yellow in the painting).
  static const Pal SUNFLOWER_BOW_PAL[] = {{'p', rgb(206, 128, 40)}, {'P', rgb(250, 204, 70)}, {'k', rgb(150, 84, 30)}};
  c.sprite(BOW, 5, cx + static_cast<int>(rx * 0.3f), top - 2, paint > 0.5f ? SUNFLOWER_BOW_PAL : BOW_PAL, 3);

  return {cx, top, base, static_cast<int>(rx), eyeY, mouthY};
}

void drawBubble(Canvas &c, const char *msg, int cx, int bottom) {
  const int w = Canvas::textWidth(msg) + 6;
  const int h = 11;
  int x = cx - w / 2;
  if (x < 2) x = 2;
  if (x + w > pix::W - 2) x = pix::W - 2 - w;
  int y = bottom - h - 3;
  if (y < SCENE_Y0 + 1) y = SCENE_Y0 + 1;
  c.fill(x + 1, y, w - 2, h, WHITE);
  c.fill(x, y + 1, w, h - 2, WHITE);
  c.hline(x + 1, y - 1, w - 2, NAVY);
  c.hline(x + 1, y + h, w - 2, NAVY);
  c.vline(x - 1, y + 1, h - 2, NAVY);
  c.vline(x + w, y + 1, h - 2, NAVY);
  c.put(x, y, NAVY);
  c.put(x + w - 1, y, NAVY);
  c.put(x, y + h - 1, NAVY);
  c.put(x + w - 1, y + h - 1, NAVY);
  // Little tail pointing at MOCHI.
  int tx = cx;
  if (tx < x + 3) tx = x + 3;
  if (tx > x + w - 4) tx = x + w - 4;
  c.fill(tx - 1, y + h, 3, 1, WHITE);
  c.put(tx - 2, y + h, NAVY);
  c.put(tx + 2, y + h, NAVY);
  c.put(tx, y + h + 1, WHITE);
  c.put(tx - 1, y + h + 1, NAVY);
  c.put(tx + 1, y + h + 1, NAVY);
  c.put(tx, y + h + 2, NAVY);
  c.text(msg, x + 3, y + 2, NAVY);
}

void drawEffects(Canvas &c, const PetView &v, float t, int ground, const MochiPose &m) {
  if (v.action == PetAction::Eating) {
    const int bites = static_cast<int>(v.actionAgeMs / 350);
    if (bites < 5) c.sprite(ONIGIRI, 8, m.cx + m.rx + 2, m.mouthY - 4, ICON_PAL, ICON_PAL_N, false, bites * 2);
    const int fall = static_cast<int>(v.actionAgeMs / 60) % 7;
    c.put(m.cx + m.rx, m.mouthY + 1 + fall, WHITE);
    c.put(m.cx + m.rx + 3, m.mouthY + 3 + (fall + 3) % 7, WHITE);
  } else if (v.action == PetAction::Playing) {
    const float bounce = fabsf(sinf(v.actionAgeMs / 260.0f));
    const int bx = m.cx > 80 ? m.cx - m.rx - 13 : m.cx + m.rx + 4;
    c.sprite(BALL, 9, bx, ground - 8 - static_cast<int>(bounce * 14), ICON_PAL, ICON_PAL_N);
    for (int i = 0; i < 3; ++i) {
      const int rise = static_cast<int>(v.actionAgeMs / 30 + i * 9) % 26;
      c.sprite(HEART, 4, m.cx - 14 + i * 12, m.top - 4 - rise, ICON_PAL, ICON_PAL_N);
    }
  } else if (v.sleeping) {
    for (int i = 0; i < 3; ++i) {
      const float p = wrap(t * 0.5f + i / 3.0f, 1.0f);
      const int zx = m.cx + m.rx - 2 + static_cast<int>(p * 10);
      const int zy = m.top - 2 - static_cast<int>(p * 20);
      c.text(i == 2 ? "Z" : "z", zx, zy, p > 0.8f ? BLUE_LIGHT : WHITE);
    }
  }
  if (v.message && v.message[0]) drawBubble(c, v.message, m.cx, m.top - 2);
}

// ---------------------------------------------------------------------------
// Top bar and icon menu
// ---------------------------------------------------------------------------
const char *moodWord(const PetView &v) {
  if (v.sleeping) return "ZZZ...";
  if (v.food < 25) return "HUNGRY";
  if (v.energy < 25) return "SLEEPY";
  if (v.fun < 25) return "BORED";
  if (v.food > 60 && v.fun > 60 && v.energy > 60) return "HAPPY";
  return "OKAY";
}

void drawStat(Canvas &c, const char *const *icon, int x, int value) {
  c.sprite(icon, 5, x, 2, ICON_PAL, ICON_PAL_N);
  c.frame(x + 6, 3, 15, 4, rgb(110, 124, 196));
  c.fill(x + 7, 4, 13, 2, NAVY_DARK);
  const uint16_t col = value < 25 ? rgb(255, 110, 120) : (value < 55 ? YELLOW : rgb(130, 226, 140));
  c.fill(x + 7, 4, (13 * value + 50) / 100, 2, col);
}

void drawTopBar(Canvas &c, const PetView &v) {
  c.fill(0, 0, pix::W, SCENE_Y0, NAVY_DARK);
  if (v.label) {
    c.text(v.label, 3, 2, YELLOW_LIGHT);
  } else {
    const char *name = v.name ? v.name : "MOCHI";
    c.text(name, 3, 2, WHITE);
    c.text(moodWord(v), 3 + (static_cast<int>(strlen(name)) + 1) * 6, 2, PINK_LIGHT);
  }
  drawStat(c, APPLE, 91, v.food);
  drawStat(c, STAR, 114, v.fun);
  drawStat(c, BOLT, 137, v.energy);
}

void drawToolbar(Canvas &c, const PetView &v, float t) {
  c.fill(0, BAR_Y, pix::W, pix::H - BAR_Y, rgb(236, 242, 255));
  c.hline(0, BAR_Y, pix::W, NAVY);
  c.hline(0, BAR_Y + 1, pix::W, WHITE);
  struct Icon {
    const char *const *rows;
    int w, h;
  };
  const Icon icons[MENU_COUNT] = {{ONIGIRI, 9, 8},
                                  {BALL, 9, 9},
                                  {v.sleeping ? SUN_ICON : MOON_ICON, 9, 9},
                                  {GAMEPAD, 11, 7},
                                  {PICTURE, 11, 9},
                                  {WIFI_ICON, 11, 8}};
  for (int i = 0; i < MENU_COUNT; ++i) {
    const int x0 = 2 + i * 26;
    int bob = 0;
    if (i == v.selected) {
      c.fill(x0 + 3, BAR_Y + 3, 20, 14, BLUE_LIGHT);
      c.fill(x0 + 2, BAR_Y + 4, 22, 12, BLUE_LIGHT);
      c.hline(x0 + 3, BAR_Y + 2, 20, BLUE);
      c.hline(x0 + 3, BAR_Y + 17, 20, BLUE);
      c.vline(x0 + 1, BAR_Y + 4, 12, BLUE);
      c.vline(x0 + 24, BAR_Y + 4, 12, BLUE);
      c.put(x0 + 2, BAR_Y + 3, BLUE);
      c.put(x0 + 23, BAR_Y + 3, BLUE);
      c.put(x0 + 2, BAR_Y + 16, BLUE);
      c.put(x0 + 23, BAR_Y + 16, BLUE);
      bob = sinf(t * 5) > 0 ? -1 : 0;
    }
    const Icon &ic = icons[i];
    static const Pal OFFLINE_PAL[] = {{'B', rgb(176, 182, 206)}};
    const bool offline = i == MENU_WIFI && !v.wifiOnline;
    c.sprite(ic.rows, ic.h, x0 + 13 - ic.w / 2, BAR_Y + 10 - ic.h / 2 + bob,
             offline ? OFFLINE_PAL : ICON_PAL, offline ? 1 : ICON_PAL_N);
  }
}

}  // namespace

// ---------------------------------------------------------------------------
// Public functions
// ---------------------------------------------------------------------------
const char *roomName(Room room) {
  switch (room) {
    case Room::Bedroom: return "COZY ROOM";
    case Room::CloudIsland: return "CLOUD ISLAND";
    case Room::UnderSea: return "UNDER THE SEA";
    case Room::Garden: return "BERRY GARDEN";
    case Room::StarryNight: return "STARRY NIGHT";
  }
  return "";
}

const char *menuName(int item, bool sleeping) {
  switch (item) {
    case MENU_FEED: return "FEED";
    case MENU_PLAY: return "PLAY";
    case MENU_SLEEP: return sleeping ? "WAKE UP" : "SLEEP";
    case MENU_GAME: return "RING TOSS";
    case MENU_ROOM: return "CHANGE ROOM";
    case MENU_WIFI: return "WI-FI";
  }
  return "";
}

void drawPetScreen(Canvas &c, const PetView &v) {
  const float t = v.timeMs / 1000.0f;
  c.clip(0, SCENE_Y0, pix::W - 1, SCENE_Y1);
  int ground = 61;
  switch (v.room) {
    case Room::Bedroom: ground = drawBedroom(c, v, t); break;
    case Room::CloudIsland: ground = drawCloudIsland(c, v, t); break;
    case Room::UnderSea: ground = drawUnderSea(c, v, t); break;
    case Room::Garden: ground = drawGarden(c, v, t); break;
    case Room::StarryNight: ground = drawStarryNight(c, v, t); break;
  }
  const MochiPose pose = drawMochi(c, v, t, ground);
  drawEffects(c, v, t, ground, pose);
  c.noClip();
  drawTopBar(c, v);
  drawToolbar(c, v, t);
}
