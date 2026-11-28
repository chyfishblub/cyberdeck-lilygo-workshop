#include <Arduino.h>
#include <Arduino_GFX_Library.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <WebServer.h>
#include <WiFi.h>

#include "game.h"
#include "pet.h"

// Verified LILYGO T-Display-S3 standard non-touch pin mapping.
constexpr int LCD_POWER = 15;
constexpr int LCD_BACKLIGHT = 38;
constexpr int LEFT_BUTTON = 0;
constexpr int RIGHT_BUTTON = 14;
constexpr uint32_t HELLO_DURATION_MS = 3000;
constexpr uint32_t CONNECT_TIMEOUT_MS = 15000;
constexpr uint8_t AP_CHANNEL = 6;
constexpr uint8_t AP_MAX_CLIENTS = 4;
constexpr uint32_t CONNECTED_SCREEN_MS = 4000;  // then the pet comes back
constexpr uint32_t DEBOUNCE_MS = 30;

// Wi-Fi: up to 3 saved networks, tried in order. If none is reachable,
// the board keeps trying in the background every RETRY_EVERY_MS.
constexpr int MAX_NETWORKS = 3;
constexpr uint32_t RETRY_EVERY_MS = 20000;
constexpr uint32_t RETRY_AFTER_DROP_MS = 3000;
const char *const MDNS_NAME = "mochi";  // settings page at http://mochi.local

Arduino_DataBus *bus = new Arduino_ESP32PAR8Q(
    7, 6, 8, 9, 39, 40, 41, 42, 45, 46, 47, 48);
Arduino_GFX *display = new Arduino_ST7789(
    bus, 5, 0, true, 170, 320, 35, 0, 35, 0);

Preferences preferences;
DNSServer dnsServer;
WebServer webServer(80);

String setupSsid;
const char *setupPassword = "cyberdeck";
String netSsid[MAX_NETWORKS];
String netPassword[MAX_NETWORKS];
bool networkStarted = false;
bool connectionPending = false;
bool connectedScreenDrawn = false;
bool wasConnected = false;
bool attemptVisible = false;  // show "Connecting..." on the screen for this try
int attemptSlot = 0;
int nextSlot = 0;
uint32_t connectStartedAt = 0;
uint32_t nextRetryAt = 0;

// Which screen is showing right now.
enum class Screen { Hello, Wifi, Pet, Game };
Screen currentScreen = Screen::Hello;
bool petReady = false;
bool gameReady = false;
const char *wifiMessage = nullptr;  // extra line on the Wi-Fi Setup screen
uint32_t returnToPetAt = 0;         // 0 = stay on the Wi-Fi screen

// A physical button with debouncing. The buttons are active-low:
// they read LOW while pressed. pressed() is true once per press.
struct Button {
  int pin;
  bool stableDown = false;
  bool lastReading = false;
  uint32_t lastChangeAt = 0;

  explicit Button(int buttonPin) : pin(buttonPin) {}

  bool pressed() {
    const bool reading = digitalRead(pin) == LOW;
    const uint32_t now = millis();
    if (reading != lastReading) {
      lastReading = reading;
      lastChangeAt = now;
    }
    if (now - lastChangeAt >= DEBOUNCE_MS && reading != stableDown) {
      stableDown = reading;
      return stableDown;
    }
    return false;
  }

  // True while the button is held down (after debouncing).
  bool held() const { return stableDown; }
};

Button leftButton(LEFT_BUTTON);
Button rightButton(RIGHT_BUTTON);

// ---------------------------------------------------------------------------
// Screens
// ---------------------------------------------------------------------------
void drawCenteredText(const char *text, uint8_t size, int centerY, uint16_t color) {
  display->setTextSize(size);
  display->setTextColor(color);
  const int width = strlen(text) * 6 * size;
  const int height = 8 * size;
  display->setCursor((display->width() - width) / 2, centerY - height / 2);
  display->print(text);
}

void drawHelloScreen() {
  display->fillScreen(BLACK);
  drawCenteredText("HELLO WORLD!", 4, 61, WHITE);
  drawCenteredText("MY FIRST LILYGO", 2, 112,
                   display->color565(255, 105, 180));
}

void drawSetupScreen(const char *message = nullptr) {
  display->fillScreen(BLACK);
  drawCenteredText("Wi-Fi Setup", 3, 20, WHITE);
  drawCenteredText("Connect to:", 1, 51, WHITE);
  drawCenteredText(setupSsid.c_str(), 2, 72,
                   display->color565(255, 105, 180));
  drawCenteredText("Password: cyberdeck", 1, 102, WHITE);
  drawCenteredText("Then open 192.168.4.1", 1, 132, WHITE);
  if (message) drawCenteredText(message, 1, 157, display->color565(255, 216, 92));
}

void drawConnectedScreen() {
  display->fillScreen(BLACK);
  drawCenteredText("Wi-Fi Connected", 3, 28,
                   display->color565(130, 235, 160));
  drawCenteredText(WiFi.SSID().c_str(), 2, 66, WHITE);
  drawCenteredText("Device IP:", 1, 95, WHITE);
  drawCenteredText(WiFi.localIP().toString().c_str(), 2, 117,
                   display->color565(255, 105, 180));
  drawCenteredText("Phone settings: http://mochi.local", 1, 150,
                   display->color565(255, 216, 92));
}

// Shows the Wi-Fi screen: "Wi-Fi Connected" when online, otherwise "Wi-Fi Setup".
void showWifiScreen(const char *message = nullptr) {
  currentScreen = Screen::Wifi;
  wifiMessage = message;
  returnToPetAt = 0;
  if (WiFi.status() == WL_CONNECTED) {
    connectedScreenDrawn = true;
    drawConnectedScreen();
  } else {
    drawSetupScreen(wifiMessage);
  }
}

void showPetScreen() {
  if (!petReady) return;
  currentScreen = Screen::Pet;
  petShow();
}

// ---------------------------------------------------------------------------
// Saved Wi-Fi networks (kept in the ESP32's flash, never printed)
// ---------------------------------------------------------------------------
// Network 1 uses the original "ssid"/"password" keys, so a network saved by
// the starter firmware keeps working.
String ssidKey(int slot) { return slot == 0 ? String("ssid") : "ssid" + String(slot); }
String passwordKey(int slot) { return slot == 0 ? String("password") : "pass" + String(slot); }

int networkCount() {
  int count = 0;
  while (count < MAX_NETWORKS && !netSsid[count].isEmpty()) ++count;
  return count;
}

void loadNetworks() {
  preferences.begin("workshop-wifi", false);
  for (int i = 0; i < MAX_NETWORKS; ++i) {
    // isKey() first: reading a missing key prints a harmless error to Serial.
    const String s = ssidKey(i), p = passwordKey(i);
    netSsid[i] = preferences.isKey(s.c_str()) ? preferences.getString(s.c_str(), "") : "";
    netPassword[i] = preferences.isKey(p.c_str()) ? preferences.getString(p.c_str(), "") : "";
  }
  preferences.end();
}

void saveNetworks() {
  preferences.begin("workshop-wifi", false);
  for (int i = 0; i < MAX_NETWORKS; ++i) {
    preferences.putString(ssidKey(i).c_str(), netSsid[i]);
    preferences.putString(passwordKey(i).c_str(), netPassword[i]);
  }
  preferences.end();
}

// Adds a network, or updates its password if it is already saved.
// Returns its slot. When the list is full, the last network is replaced.
int rememberNetwork(const String &ssid, const String &password) {
  int slot = 0;
  while (slot < MAX_NETWORKS && !netSsid[slot].isEmpty() && netSsid[slot] != ssid) ++slot;
  if (slot == MAX_NETWORKS) slot = MAX_NETWORKS - 1;
  netSsid[slot] = ssid;
  netPassword[slot] = password;
  saveNetworks();
  return slot;
}

void forgetNetwork(int slot) {
  if (slot < 0 || slot >= MAX_NETWORKS) return;
  const bool wasCurrent = WiFi.status() == WL_CONNECTED && WiFi.SSID() == netSsid[slot];
  for (int i = slot; i < MAX_NETWORKS - 1; ++i) {
    netSsid[i] = netSsid[i + 1];
    netPassword[i] = netPassword[i + 1];
  }
  netSsid[MAX_NETWORKS - 1] = "";
  netPassword[MAX_NETWORKS - 1] = "";
  saveNetworks();
  nextSlot = 0;
  if (wasCurrent) WiFi.disconnect(false, false);
}

// ---------------------------------------------------------------------------
// Connecting
// ---------------------------------------------------------------------------
void startMdns() {
  MDNS.end();
  if (MDNS.begin(MDNS_NAME)) {
    MDNS.addService("http", "tcp", 80);
    Serial.println(F("[wifi] settings page: http://mochi.local"));
  }
}

void tryNetwork(int slot, bool visible) {
  if (slot < 0 || slot >= networkCount()) return;
  WiFi.disconnect(false, false);
  delay(50);
  WiFi.begin(netSsid[slot].c_str(), netPassword[slot].c_str());
  connectionPending = true;
  attemptSlot = slot;
  attemptVisible = visible;
  connectedScreenDrawn = false;
  connectStartedAt = millis();
  if (visible) showWifiScreen("Connecting...");
  Serial.print(F("[wifi] connecting to saved network: "));
  Serial.println(netSsid[slot]);
}

// Runs every loop: finishes connection attempts, notices dropped
// connections, and keeps retrying saved networks in the background.
void updateWifi() {
  const uint32_t now = millis();
  const bool connected = WiFi.status() == WL_CONNECTED;
  const int count = networkCount();

  if (connectionPending) {
    if (connected) {
      connectionPending = false;
      wasConnected = true;
      nextSlot = attemptSlot;  // try this one first next time
      petSetWifiOnline(true);
      startMdns();
      Serial.print(F("[wifi] connected; IP: "));
      Serial.println(WiFi.localIP());
      if (attemptVisible || currentScreen == Screen::Wifi) {
        showWifiScreen();
        returnToPetAt = now + CONNECTED_SCREEN_MS;
      }
    } else if (now - connectStartedAt >= CONNECT_TIMEOUT_MS) {
      connectionPending = false;
      WiFi.disconnect(false, false);
      Serial.println(F("[wifi] connection timed out; setup AP remains available"));
      nextSlot = count ? (attemptSlot + 1) % count : 0;
      if (attemptVisible && attemptSlot + 1 < count) {
        tryNetwork(attemptSlot + 1, true);  // try the next saved network
      } else {
        if (attemptVisible) showWifiScreen("Not found yet - will keep trying");
        nextRetryAt = now + RETRY_EVERY_MS;
      }
    }
    return;
  }

  if (connected) {
    if (!wasConnected) {  // connected without a pending attempt
      wasConnected = true;
      petSetWifiOnline(true);
      startMdns();
    }
    if (!connectedScreenDrawn && currentScreen == Screen::Wifi) {
      connectedScreenDrawn = true;
      drawConnectedScreen();
    }
    return;
  }

  if (wasConnected) {
    wasConnected = false;
    petSetWifiOnline(false);
    nextRetryAt = now + RETRY_AFTER_DROP_MS;
    Serial.println(F("[wifi] connection lost; will keep trying"));
    if (currentScreen == Screen::Wifi) showWifiScreen("Connection lost - retrying");
  }

  // Keep trying in the background, but not while a phone is using the
  // setup hotspot: trying to connect would interrupt that phone.
  if (count == 0 || WiFi.softAPgetStationNum() > 0) return;
  if ((int32_t)(now - nextRetryAt) >= 0) tryNetwork(nextSlot % count, false);
}

// ---------------------------------------------------------------------------
// Settings page for your phone
// ---------------------------------------------------------------------------
String escapeHtml(const String &value) {
  String escaped;
  escaped.reserve(value.length() + 8);
  for (size_t i = 0; i < value.length(); ++i) {
    switch (value[i]) {
      case '&': escaped += F("&amp;"); break;
      case '<': escaped += F("&lt;"); break;
      case '>': escaped += F("&gt;"); break;
      case '"': escaped += F("&quot;"); break;
      case '\'': escaped += F("&#39;"); break;
      default: escaped += value[i];
    }
  }
  return escaped;
}

void addOption(String &page, int value, const char *label, int selected) {
  page += F("<option value=\"");
  page += value;
  page += value == selected ? F("\" selected>") : F("\">");
  page += label;
  page += F("</option>");
}

String setupPage() {
  const bool connected = WiFi.status() == WL_CONNECTED;
  String page;
  page.reserve(7000);
  page += F(R"HTML(<!doctype html><html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>LILYGO Settings</title><style>
:root{--ink:#292135;--pink:#ff76a8;--green:#b8ed9f;--cream:#fff7df;--blue:#dceaff}
*{box-sizing:border-box}body{margin:0;background:var(--cream);color:var(--ink);font:16px/1.5 system-ui,sans-serif;padding:16px}
main{max-width:560px;margin:2vh auto}
section{background:white;border:3px solid var(--ink);padding:20px;box-shadow:6px 6px 0 var(--ink);margin:0 0 22px}
h1{font-size:32px;line-height:1.05;margin:4px 0 16px}h2{font-size:21px;margin:0 0 10px}
label{display:grid;gap:6px;font-weight:800;margin:14px 0}
input,select{font:inherit;padding:11px;border:2px solid var(--ink);width:100%;background:white;color:var(--ink)}
button{font:inherit;font-weight:900;padding:11px 16px;border:2px solid var(--ink);background:var(--pink);box-shadow:3px 3px 0 var(--ink);cursor:pointer;color:var(--ink)}
button.small{padding:5px 11px;font-size:14px;background:white;box-shadow:2px 2px 0 var(--ink)}
.status{padding:12px 14px;border:2px solid var(--ink);background:var(--green);margin:0 0 14px}
.status.off{background:var(--blue)}
ul{list-style:none;padding:0;margin:0}li{display:flex;justify-content:space-between;align-items:center;gap:10px;padding:9px 0;border-bottom:2px dashed #e3dccb}
li form{margin:0}.check{display:flex;gap:10px;align-items:center;font-weight:600}.check input{width:auto}
.hint{color:#6d6576;font-size:14px;margin:8px 0 0}code{font-weight:800}</style></head><body><main>
<h1>My First LILYGO</h1>)HTML");

  if (webServer.hasArg("saved")) page += F("<div class=\"status\"><b>Saved!</b> Your LILYGO is using the new settings.</div>");

  // Wi-Fi status and saved networks.
  page += F("<section><h2>Wi-Fi</h2>");
  if (connected) {
    page += F("<div class=\"status\"><b>Connected</b> to ");
    page += escapeHtml(WiFi.SSID());
    page += F("<br>Open this page at <code>http://mochi.local</code> or <code>http://");
    page += WiFi.localIP().toString();
    page += F("</code></div>");
  } else if (connectionPending) {
    page += F("<div class=\"status off\">Trying to connect… Refresh this page in a few seconds.</div>");
  } else {
    page += F("<div class=\"status off\">Not connected yet. The LILYGO keeps trying your saved networks every 20 seconds.</div>");
  }
  const int count = networkCount();
  if (count > 0) {
    page += F("<p class=\"hint\">Saved networks, tried in this order:</p><ul>");
    for (int i = 0; i < count; ++i) {
      page += F("<li><span>");
      page += i + 1;
      page += F(". ");
      page += escapeHtml(netSsid[i]);
      page += F("</span><form method=\"post\" action=\"/forget\"><input type=\"hidden\" name=\"slot\" value=\"");
      page += i;
      page += F("\"><button class=\"small\" type=\"submit\">Forget</button></form></li>");
    }
    page += F("</ul>");
  }
  page += F(R"HTML(<form method="post" action="/save">
<label>Add a Wi-Fi or hotspot name<input name="ssid" maxlength="32" required autocomplete="off"></label>
<label>Password<input name="password" type="password" maxlength="63" autocomplete="new-password"></label>
<button type="submit">Save and connect</button></form>
<p class="hint">Save up to 3 networks, for example your phone hotspot and home Wi-Fi. Passwords are saved only on this ESP32. They are never printed to Serial logs or shown on this page.</p></section>)HTML");

  // MOCHI and ring toss settings.
  page += F("<form method=\"post\" action=\"/settings\"><section><h2>MOCHI</h2>");
  page += F("<label>Name (up to 7 letters)<input name=\"name\" maxlength=\"7\" required value=\"");
  page += escapeHtml(petName());
  page += F("\"></label><label>Room<select name=\"room\">");
  for (int i = 0; i < petRoomCount(); ++i) addOption(page, i, petRoomName(i), petRoom());
  page += F("</select></label><label>How fast MOCHI gets hungry, bored and tired<select name=\"care\">");
  addOption(page, 0, "Relaxed (half as fast)", petCareSpeed());
  addOption(page, 1, "Normal", petCareSpeed());
  addOption(page, 2, "Busy (twice as fast)", petCareSpeed());
  page += F("</select></label></section><section><h2>Ring toss</h2><label>Difficulty<select name=\"level\">");
  addOption(page, 0, "Easy", gameDifficulty());
  addOption(page, 1, "Normal", gameDifficulty());
  addOption(page, 2, "Hard (like the real toy)", gameDifficulty());
  page += F("</select></label><label class=\"check\"><input type=\"checkbox\" name=\"resetBest\" value=\"1\">Reset best time");
  const uint32_t best = gameBestTimeMs();
  if (best) {
    char buf[24];
    snprintf(buf, sizeof(buf), " (now %lu:%02lu)", (unsigned long)(best / 60000), (unsigned long)((best / 1000) % 60));
    page += buf;
  }
  page += F("</label></section><button type=\"submit\">Save settings</button></form>");
  page += F("<p class=\"hint\">Anyone on the same Wi-Fi can open this page, so keep your hotspot password private.</p></main></body></html>");
  return page;
}

void redirectHome(bool saved) {
  webServer.sendHeader("Location", saved ? "/?saved=1" : "/", true);
  webServer.send(303, "text/plain", "OK");
}

void configureWebServer() {
  webServer.on("/", HTTP_GET, []() { webServer.send(200, "text/html", setupPage()); });
  webServer.on("/health", HTTP_GET, []() { webServer.send(200, "text/plain", "OK"); });
  webServer.on("/save", HTTP_POST, []() {
    const String ssid = webServer.arg("ssid");
    const String password = webServer.arg("password");
    if (ssid.isEmpty() || ssid.length() > 32 || password.length() > 63) {
      webServer.send(400, "text/plain", "Invalid network details");
      return;
    }
    const int slot = rememberNetwork(ssid, password);
    redirectHome(false);
    tryNetwork(slot, true);
  });
  webServer.on("/forget", HTTP_POST, []() {
    forgetNetwork(webServer.arg("slot").toInt());
    redirectHome(false);
  });
  webServer.on("/settings", HTTP_POST, []() {
    const String name = webServer.arg("name");
    const int room = webServer.arg("room").toInt();
    const int care = webServer.arg("care").toInt();
    const int level = webServer.arg("level").toInt();
    if (name.isEmpty() || name.length() > 7 || room < 0 || room >= petRoomCount() || care < 0 ||
        care > 2 || level < 0 || level > 2) {
      webServer.send(400, "text/plain", "Invalid settings");
      return;
    }
    petSetName(name.c_str());
    petSetRoom(room);
    petSetCareSpeed(care);
    gameSetDifficulty(level);
    if (webServer.hasArg("resetBest")) gameResetBestTime();
    redirectHome(true);
  });
  webServer.onNotFound([]() {
    // Phones joining the setup hotspot are sent to the setup page.
    const bool viaSetupHotspot = webServer.client().localIP() == WiFi.softAPIP();
    webServer.sendHeader("Location", viaSetupHotspot ? "http://192.168.4.1/" : "/", true);
    webServer.send(302, "text/plain", "Open setup page");
  });
  webServer.begin();
}

void startNetwork() {
  const uint64_t chipId = ESP.getEfuseMac();
  char suffix[7];
  snprintf(suffix, sizeof(suffix), "%06X", static_cast<uint32_t>(chipId & 0xFFFFFF));
  setupSsid = "LILYGO-SETUP-" + String(suffix);

  loadNetworks();

  WiFi.persistent(false);
  WiFi.setAutoReconnect(false);
  WiFi.mode(WIFI_AP_STA);
  const bool apStarted = WiFi.softAP(setupSsid.c_str(), setupPassword,
                                     AP_CHANNEL, false, AP_MAX_CLIENTS);
  dnsServer.start(53, "*", WiFi.softAPIP());
  configureWebServer();
  networkStarted = true;

  Serial.print(F("[setup] access point: "));
  Serial.println(setupSsid);
  Serial.print(F("[setup] AP started: "));
  Serial.println(apStarted ? F("yes") : F("no"));
  Serial.print(F("[setup] page: http://"));
  Serial.println(WiFi.softAPIP());
  Serial.print(F("[wifi] saved networks: "));
  Serial.println(networkCount());
  showWifiScreen();
  if (networkCount() > 0) tryNetwork(0, true);
}

void setup() {
  Serial.begin(115200);
  pinMode(LCD_POWER, OUTPUT);
  digitalWrite(LCD_POWER, HIGH);
  pinMode(LCD_BACKLIGHT, OUTPUT);
  digitalWrite(LCD_BACKLIGHT, HIGH);
  pinMode(LEFT_BUTTON, INPUT_PULLUP);
  pinMode(RIGHT_BUTTON, INPUT_PULLUP);
  display->begin();
  display->setRotation(1);
  display->setTextWrap(false);
  drawHelloScreen();
  Serial.println(F("[boot] HELLO WORLD screen ready"));

  // Reserve the pet's drawing memory now, before Wi-Fi starts using memory.
  petReady = petBegin(display);
  Serial.println(petReady ? F("[pet] ready") : F("[pet] not enough memory; pet disabled"));
  gameReady = gameBegin(display);
  Serial.println(gameReady ? F("[game] ready") : F("[game] not enough memory; game disabled"));
  Serial.print(F("[boot] free memory: "));
  Serial.println(ESP.getFreeHeap());
}

void loop() {
  if (!networkStarted && millis() >= HELLO_DURATION_MS) startNetwork();
  if (!networkStarted) return;

  dnsServer.processNextRequest();
  webServer.handleClient();
  updateWifi();

  const bool leftPressed = leftButton.pressed();
  const bool rightPressed = rightButton.pressed();

  if (currentScreen == Screen::Wifi) {
    // Any button (or a few seconds after connecting) goes to the pet.
    const bool timeUp = returnToPetAt != 0 && (int32_t)(millis() - returnToPetAt) >= 0;
    if (leftPressed || rightPressed || timeUp) showPetScreen();
  }

  const bool petVisible = currentScreen == Screen::Pet;
  const PetRequest request = petUpdate(petVisible, petVisible && leftPressed,
                                       petVisible && rightPressed);
  if (request == PetRequest::ShowWifi) {
    showWifiScreen(connectionPending ? "Connecting..." : "Press a button to go back");
  } else if (request == PetRequest::ShowGame && gameReady) {
    currentScreen = Screen::Game;
    gameStart();
  }

  if (currentScreen == Screen::Game &&
      gameUpdate(leftButton.held(), rightButton.held(), leftPressed, rightPressed) ==
          GameResult::Exit) {
    showPetScreen();
  }

  delay(2);
}
