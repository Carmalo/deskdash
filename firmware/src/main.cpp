#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <ArduinoJson.h>
#include <TFT_eSPI.h>
#include <TJpg_Decoder.h>
#include <time.h>

#include "config.h"
#if __has_include("secrets.h")
#include "secrets.h"
#else
#include "secrets.example.h"
#endif
#include "ui_theme.h"
#include "buddy_sprites.h"

using namespace theme;

#ifndef UI_FONT_BIG
#define UI_FONT_BIG 7
#endif

enum Weather : uint8_t { W_SUN, W_CLOUD, W_RAIN, W_STORM, W_SNOW, W_FOG };

struct Track {
  char id[40] = "";
  char title[100] = "";
  char artist[80] = "";
  char art[200] = "";
  uint32_t durMs = 0;
  uint32_t progMs = 0;
  uint32_t syncMs = 0;
  bool playing = false;
};

TFT_eSPI tft;
TFT_eSprite buddySpr(&tft);
WebServer server(80);
Preferences prefs;

const int BUDDY_PX_W = BUDDY_W * BUDDY_SCALE;
const int BUDDY_PX_H = BUDDY_H * BUDDY_SCALE;
const int BUDDY_X = (480 - BUDDY_PX_W) / 2;
const int BUDDY_Y = 56;
const int LABEL_Y = 218;
const int ART_X = 10, ART_Y = 248;
const int TEXT_X = 90, TEXT_W = 380;
const int BAR_Y = 300, BAR_H = 4;

uint32_t lastUse = 0;       // epoch of last prompt/stop, persisted
uint32_t promptMs = 0;      // millis() of last prompt, 0 if none
bool working = false;

bool awake = true;
uint32_t lastMotion = 0;

float temp = 0;
Weather wx = W_CLOUD;
bool haveWx = false;
uint32_t wxAt = 0;
bool wxDirty = true;

Track now;
bool haveTrack = false;
bool nowDirty = true;
char token[400] = "";
uint32_t tokenExpiry = 0;
uint32_t nextPoll = 0;
int lastBarPx = -1;
int lastSec = -1;
bool spriteOk = false;

char shownTime[8] = "";
char shownDate[16] = "";
int shownMood = -1;
uint8_t frame = 0;
uint32_t frameAt = 0;
bool mdnsUp = false;

bool timeValid() { return time(nullptr) > 1700000000; }

// ---------- text helpers ----------

// The built-in fonts are ASCII only, so fold UTF-8 accents to plain letters.
void asciiFold(const char* in, char* out, size_t cap) {
  static const char* latin = "AAAAAAACEEEEIIIIDNOOOOO*OUUUUYTsaaaaaaaceeeeiiiidnooooo/ouuuuyty";
  size_t n = 0;
  while (*in && n < cap - 1) {
    uint8_t c = *in++;
    if (c < 0x80) {
      out[n++] = c;
    } else if ((c == 0xC3 || c == 0xC2) && *in) {
      uint8_t d = *in++;
      uint8_t cp = ((c & 0x1F) << 6) | (d & 0x3F);
      if (cp >= 0xC0) out[n++] = latin[cp - 0xC0];
    } else {
      while (((uint8_t)*in & 0xC0) == 0x80) in++;
    }
  }
  out[n] = 0;
}

void fitText(const char* s, int font, int maxW, char* out, size_t cap) {
  asciiFold(s, out, cap - 4);
  if (tft.textWidth(out, font) <= maxW) return;
  size_t n = strlen(out);
  while (n > 0) {
    out[--n] = 0;
    strcat(out, "...");
    if (tft.textWidth(out, font) <= maxW) return;
    out[n] = 0;
  }
}

// ---------- mood ----------

Mood currentMood() {
  if (working) return MOOD_HYPED;
  if (lastUse == 0 || !timeValid()) return MOOD_SLEEPY;
  time_t t = time(nullptr);
  long ago = (long)(t - (time_t)lastUse);
  if (ago >= SAD_AFTER_S) return MOOD_SAD;
  tm lt, lu;
  localtime_r(&t, &lt);
  time_t u = lastUse;
  localtime_r(&u, &lu);
  bool today = lt.tm_year == lu.tm_year && lt.tm_yday == lu.tm_yday;
  bool night = lt.tm_hour >= NIGHT_START_H || lt.tm_hour < NIGHT_END_H;
  if (night || !today || ago > SLEEPY_AFTER_S) return MOOD_SLEEPY;
  return MOOD_HAPPY;
}

void markUse() {
  if (!timeValid()) return;
  lastUse = time(nullptr);
  prefs.putUInt("last", lastUse);
}

void handleClaude() {
  String ev = server.arg("event");
  if (ev == "prompt") {
    working = true;
    promptMs = millis();
    markUse();
  } else if (ev == "stop") {
    working = false;
    markUse();
  } else {
    server.send(400, "text/plain", "event must be prompt or stop");
    return;
  }
  server.send(200, "text/plain", "ok");
}

void handleRoot() {
  char buf[120];
  snprintf(buf, sizeof buf, "deskdash mood=%s working=%d last_use=%lu",
           moodLabel(currentMood()), working ? 1 : 0, (unsigned long)lastUse);
  server.send(200, "text/plain", buf);
}

// ---------- drawing ----------

void drawIcon(Weather w, int cx, int cy) {
  auto cloud = [&](uint16_t c, int dy) {
    tft.fillCircle(cx - 9, cy + dy + 4, 8, c);
    tft.fillCircle(cx + 2, cy + dy - 2, 11, c);
    tft.fillCircle(cx + 12, cy + dy + 4, 7, c);
    tft.fillRect(cx - 9, cy + dy + 4, 22, 8, c);
  };
  switch (w) {
    case W_SUN:
      tft.fillCircle(cx, cy, 10, TFT_YELLOW);
      for (int i = 0; i < 8; i++) {
        float a = i * PI / 4;
        tft.drawLine(cx + cosf(a) * 14, cy + sinf(a) * 14,
                     cx + cosf(a) * 20, cy + sinf(a) * 20, TFT_YELLOW);
      }
      break;
    case W_CLOUD:
      cloud(TFT_LIGHTGREY, 0);
      break;
    case W_RAIN:
      cloud(TFT_LIGHTGREY, -6);
      for (int i = 0; i < 3; i++)
        tft.drawLine(cx - 10 + i * 10, cy + 10, cx - 13 + i * 10, cy + 18, TFT_SKYBLUE);
      break;
    case W_STORM:
      cloud(TFT_DARKGREY, -6);
      tft.fillTriangle(cx + 2, cy + 6, cx - 6, cy + 18, cx + 1, cy + 16, TFT_YELLOW);
      tft.fillTriangle(cx + 1, cy + 14, cx + 8, cy + 6, cx - 2, cy + 22, TFT_YELLOW);
      break;
    case W_SNOW:
      cloud(TFT_LIGHTGREY, -6);
      for (int i = 0; i < 3; i++) tft.fillCircle(cx - 10 + i * 10, cy + 15, 2, TFT_WHITE);
      break;
    case W_FOG:
      for (int i = 0; i < 4; i++)
        tft.drawFastHLine(cx - 16 + (i & 1) * 4, cy - 10 + i * 7, 26, TFT_LIGHTGREY);
      break;
  }
}

void drawClock(bool force) {
  tm t;
  if (!getLocalTime(&t, 0)) return;
  char tm_[8], dt[16];
  strftime(tm_, sizeof tm_, "%H:%M", &t);
  strftime(dt, sizeof dt, "%a %d %b", &t);
  for (char* q = dt; *q; q++) *q = tolower(*q);
  if (force || strcmp(tm_, shownTime)) {
    tft.fillRect(0, 0, 190, 56, BG);
    tft.setTextColor(TEXT, BG);
    tft.drawString(tm_, 8, 4, UI_FONT_BIG);
    strcpy(shownTime, tm_);
  }
  if (force || strcmp(dt, shownDate)) {
    tft.fillRect(190, 0, 130, 56, BG);
    tft.setTextColor(MUTED, BG);
    tft.drawString(dt, 196, 14, 2);
    tft.drawString("guimaraes", 196, 32, 2);
    strcpy(shownDate, dt);
  }
}

void drawWeather() {
  tft.fillRect(320, 0, 160, 56, BG);
  if (!haveWx) return;
  drawIcon(wx, 350, 28);
  char b[12];
  snprintf(b, sizeof b, "%.0fc", temp);
  tft.setTextColor(TEXT, BG);
  tft.setTextDatum(TR_DATUM);
  tft.drawString(b, 472, 20, 4);
  tft.setTextDatum(TL_DATUM);
  wxDirty = false;
}

void drawMoodLabel(Mood m) {
  tft.fillRect(0, LABEL_Y, 480, 16, BG);
  tft.setTextColor(ACCENT, BG);
  tft.setTextDatum(TC_DATUM);
  tft.drawString(moodLabel(m), 240, LABEL_Y, 2);
  tft.setTextDatum(TL_DATUM);
}

void drawBuddy() {
  Mood m = currentMood();
  if (m != shownMood) {
    drawMoodLabel(m);
    shownMood = m;
  }
  const uint16_t* px = buddyFrame(m, frame % BUDDY_FRAMES);
  TFT_eSPI* g = spriteOk ? (TFT_eSPI*)&buddySpr : &tft;
  int ox = spriteOk ? 0 : BUDDY_X, oy = spriteOk ? 0 : BUDDY_Y;
  if (spriteOk) buddySpr.fillSprite(BG);
  else tft.fillRect(BUDDY_X, BUDDY_Y, BUDDY_PX_W, BUDDY_PX_H, BG);
  for (int y = 0; y < BUDDY_H; y++)
    for (int x = 0; x < BUDDY_W; x++) {
      uint16_t c = pgm_read_word(&px[y * BUDDY_W + x]);
      if (c != BUDDY_TRANSPARENT)
        g->fillRect(ox + x * BUDDY_SCALE, oy + y * BUDDY_SCALE, BUDDY_SCALE, BUDDY_SCALE, c);
    }
  if (spriteOk) buddySpr.pushSprite(BUDDY_X, BUDDY_Y);
}

bool jpgOut(int16_t x, int16_t y, uint16_t w, uint16_t h, uint16_t* bmp) {
  if (y >= tft.height()) return false;
  tft.pushImage(x, y, w, h, bmp);
  return true;
}

void drawArtPlaceholder() {
  tft.fillRect(ART_X, ART_Y, 64, 64, PANEL);
  tft.drawRoundRect(ART_X, ART_Y, 64, 64, 6, MUTED);
}

void loadArt(const char* url) {
  drawArtPlaceholder();
  if (!*url) return;
  WiFiClientSecure c;
  c.setInsecure();
  HTTPClient http;
  http.setTimeout(6000);
  if (!http.begin(c, url)) return;
  if (http.GET() == 200) {
    int len = http.getSize();
    if (len > 0 && len < 20000) {
      uint8_t* buf = (uint8_t*)malloc(len);
      if (buf) {
        if (http.getStream().readBytes(buf, len) == (size_t)len)
          TJpgDec.drawJpg(ART_X, ART_Y, buf, len);
        free(buf);
      }
    }
  }
  http.end();
}

void drawBar(int px) {
  int w = TEXT_W;
  tft.fillRect(TEXT_X, BAR_Y, w, BAR_H, BG);
  if (px > 0) tft.fillRect(TEXT_X, BAR_Y, px, BAR_H, ACCENT);
}

void drawNowPlaying() {
  tft.fillRect(0, 241, 480, 79, PANEL);
  char b[100];
  if (!haveTrack) {
    drawArtPlaceholder();
    tft.setTextColor(MUTED, PANEL);
    tft.drawString("Nothing playing", TEXT_X, 266, 4);
    lastBarPx = -1;
  } else {
    fitText(now.title, 4, TEXT_W, b, sizeof b);
    tft.setTextColor(TEXT, PANEL);
    tft.drawString(b, TEXT_X, 250, 4);
    fitText(now.artist, 2, TEXT_W - 60, b, sizeof b);
    tft.setTextColor(MUTED, PANEL);
    tft.drawString(b, TEXT_X, 276, 2);
    drawBar(0);
    lastBarPx = 0;
    lastSec = -1;
    loadArt(now.art);
  }
  nowDirty = false;
}

void updateProgress() {
  if (!haveTrack || now.durMs == 0) return;
  uint32_t p = now.progMs + (now.playing ? millis() - now.syncMs : 0);
  if (p > now.durMs) p = now.durMs;
  int sec = p / 1000;
  if (sec != lastSec) {
    char e[12];
    snprintf(e, sizeof e, "%d:%02d", sec / 60, sec % 60);
    tft.setTextColor(MUTED, PANEL);
    tft.setTextPadding(44);
    tft.setTextDatum(TR_DATUM);
    tft.drawString(e, 472, 276, 2);
    tft.setTextDatum(TL_DATUM);
    tft.setTextPadding(0);
    lastSec = sec;
  }
  int px = (uint64_t)p * TEXT_W / now.durMs;
  if (px != lastBarPx) {
    drawBar(px);
    lastBarPx = px;
  }
}

void drawAll() {
  tft.fillScreen(BG);
  tft.drawFastHLine(0, 240, 480, MUTED);
  drawClock(true);
  drawWeather();
  shownMood = -1;
  drawBuddy();
  drawNowPlaying();
}

void setBacklight(bool on) {
  digitalWrite(TFT_BL, on ? HIGH : LOW);
}

// ---------- weather ----------

Weather classify(int code) {
  if (code <= 1) return W_SUN;
  if (code <= 3) return W_CLOUD;
  if (code == 45 || code == 48) return W_FOG;
  if ((code >= 71 && code <= 77) || code == 85 || code == 86) return W_SNOW;
  if (code >= 95) return W_STORM;
  return W_RAIN;
}

bool fetchWeather() {
  WiFiClientSecure c;
  c.setInsecure();
  HTTPClient http;
  http.setTimeout(8000);
  http.begin(c, "https://api.open-meteo.com/v1/forecast?latitude=" WEATHER_LAT
                "&longitude=" WEATHER_LON "&current=temperature_2m,weather_code");
  bool ok = false;
  if (http.GET() == 200) {
    JsonDocument doc;
    if (!deserializeJson(doc, http.getStream())) {
      temp = doc["current"]["temperature_2m"] | 0.0f;
      wx = classify(doc["current"]["weather_code"] | 3);
      haveWx = ok = true;
      wxDirty = true;
    }
  }
  http.end();
  return ok;
}

// ---------- spotify ----------

bool refreshToken() {
  WiFiClientSecure c;
  c.setInsecure();
  HTTPClient http;
  http.setTimeout(8000);
  http.begin(c, "https://accounts.spotify.com/api/token");
  http.setAuthorization(SPOTIFY_CLIENT_ID, SPOTIFY_CLIENT_SECRET);
  http.addHeader("Content-Type", "application/x-www-form-urlencoded");
  bool ok = false;
  if (http.POST("grant_type=refresh_token&refresh_token=" SPOTIFY_REFRESH_TOKEN) == 200) {
    JsonDocument doc;
    if (!deserializeJson(doc, http.getStream())) {
      const char* t = doc["access_token"];
      if (t && strlen(t) < sizeof token) {
        strcpy(token, t);
        tokenExpiry = millis() + ((doc["expires_in"] | 3600) - 60) * 1000UL;
        ok = true;
      }
    }
  }
  http.end();
  return ok;
}

void setIdle() {
  if (haveTrack) {
    haveTrack = false;
    now.id[0] = 0;
    nowDirty = true;
  }
}

void pollSpotify() {
  if (!*token || (int32_t)(millis() - tokenExpiry) >= 0) {
    if (!refreshToken()) {
      nextPoll = millis() + 30000;
      return;
    }
  }
  WiFiClientSecure c;
  c.setInsecure();
  HTTPClient http;
  http.setTimeout(6000);
  http.useHTTP10(true);  // no chunked encoding, so the JSON can be streamed
  http.begin(c, "https://api.spotify.com/v1/me/player/currently-playing");
  http.addHeader("Authorization", String("Bearer ") + token);
  int code = http.GET();
  if (code == 200) {
    JsonDocument filter;
    filter["is_playing"] = true;
    filter["progress_ms"] = true;
    filter["item"]["id"] = true;
    filter["item"]["name"] = true;
    filter["item"]["duration_ms"] = true;
    filter["item"]["artists"][0]["name"] = true;
    filter["item"]["album"]["images"][0]["url"] = true;
    filter["item"]["album"]["images"][0]["height"] = true;
    JsonDocument doc;
    if (!deserializeJson(doc, http.getStream(), DeserializationOption::Filter(filter)) &&
        doc["item"]["id"].is<const char*>()) {
      const char* id = doc["item"]["id"];
      bool changed = strcmp(id, now.id) != 0 || !haveTrack;
      if (changed) {
        strlcpy(now.id, id, sizeof now.id);
        strlcpy(now.title, doc["item"]["name"] | "", sizeof now.title);
        strlcpy(now.artist, doc["item"]["artists"][0]["name"] | "", sizeof now.artist);
        now.art[0] = 0;
        int best = 100000;
        JsonArray imgs = doc["item"]["album"]["images"];
        for (JsonObject im : imgs) {
          int h = im["height"] | 100000;
          if (h < best && im["url"].is<const char*>()) {
            best = h;
            strlcpy(now.art, im["url"], sizeof now.art);
          }
        }
        now.durMs = doc["item"]["duration_ms"] | 0;
        haveTrack = true;
        nowDirty = true;
      }
      now.progMs = doc["progress_ms"] | 0;
      now.playing = doc["is_playing"] | false;
      now.syncMs = millis();
    } else {
      setIdle();
    }
  } else if (code == 204) {
    setIdle();
  } else if (code == 401) {
    token[0] = 0;
  } else if (code == 429) {
    nextPoll = millis() + 30000;
  }
  http.end();
}

// ---------- main ----------

void setup() {
  Serial.begin(115200);
  pinMode(PIN_PIR, INPUT);
  pinMode(TFT_BL, OUTPUT);
  setBacklight(true);

  tft.init();
  tft.setRotation(1);
  tft.fillScreen(BG);
  tft.setTextColor(MUTED, BG);
  tft.drawString("Connecting...", 8, 8, 4);

  TJpgDec.setCallback(jpgOut);
  TJpgDec.setJpgScale(1);
  TJpgDec.setSwapBytes(true);

  buddySpr.setColorDepth(16);
  spriteOk = buddySpr.createSprite(BUDDY_PX_W, BUDDY_PX_H) != nullptr;

  prefs.begin("deskdash", false);
  lastUse = prefs.getUInt("last", 0);

  WiFi.mode(WIFI_STA);
  WiFi.setHostname(HOSTNAME);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  configTzTime(TZ_INFO, NTP_SERVER);

  server.on("/", handleRoot);
  server.on("/claude", handleClaude);
  server.begin();

  lastMotion = millis();
  drawAll();
}

void loop() {
  uint32_t ms = millis();
  bool online = WiFi.status() == WL_CONNECTED;

  if (online && !mdnsUp) {
    mdnsUp = MDNS.begin(HOSTNAME);
    if (mdnsUp) MDNS.addService("http", "tcp", 80);
  }
  server.handleClient();

  if (working && ms - promptMs > HYPED_TIMEOUT_S * 1000UL) working = false;

  if (digitalRead(PIN_PIR)) {
    lastMotion = ms;
    if (!awake) {
      awake = true;
      setBacklight(true);
      drawAll();
    }
  } else if (awake && ms - lastMotion > SCREEN_OFF_MS) {
    awake = false;
    setBacklight(false);
  }

  if (online && (!wxAt || ms - wxAt > WEATHER_REFRESH_MS)) {
    // retry sooner after a failure
    wxAt = fetchWeather() ? ms : ms - WEATHER_REFRESH_MS + 60000;
    if (!wxAt) wxAt = 1;
  }

  if (awake && online && (int32_t)(ms - nextPoll) >= 0) {
    nextPoll = ms + SPOTIFY_POLL_MS;
    pollSpotify();
  }

  if (!awake) {
    delay(20);
    return;
  }

  drawClock(false);
  if (wxDirty) drawWeather();
  if (nowDirty) drawNowPlaying();
  updateProgress();
  if (ms - frameAt >= BUDDY_FRAME_MS) {
    frameAt = ms;
    frame++;
    drawBuddy();
  }
  delay(5);
}
