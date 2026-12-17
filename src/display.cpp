#include "display.h"

#include <Adafruit_GFX.h>
#include <Fonts/TomThumb.h>

#include "config.h"
#include "logos.h"
#include "settings.h"
#include "types.h"

// Every frame is drawn into this off-screen 128x64 buffer first, then copied
// to the LEDs (or the simulator's LCD). The web app reads the same buffer for
// its live preview, so the preview is exactly what's on the wall.
static GFXcanvas16* fb = nullptr;
static Adafruit_GFX* d = nullptr;

#ifdef SIMULATOR
// Wokwi has no HUB75 panels: show the frame scaled 2x on a virtual ILI9341.
#include <Adafruit_ILI9341.h>
#include <SPI.h>
#define SIM_TFT_CS 10
#define SIM_TFT_DC 9
#define SIM_TFT_RST 8
#define SIM_TFT_MOSI 11
#define SIM_TFT_SCK 12
#define SIM_TFT_MISO 13
static Adafruit_ILI9341* tft = nullptr;
static uint8_t simBrightPct = 100;
#else
#include <ESP32-HUB75-MatrixPanel-I2S-DMA.h>
static MatrixPanel_I2S_DMA* panel = nullptr;
#endif

static uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
  return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

// ---------------------------------------------------------------------------
// Themes
// ---------------------------------------------------------------------------

struct Palette {
  uint16_t top;      // airline name / flight number
  uint16_t route;    // big airport codes
  uint16_t arrow;
  uint16_t type;     // aircraft type
  uint16_t label;    // small labels, registration
  uint16_t value;    // metric values
  uint16_t divider;
  uint16_t dotOff;
  uint16_t clock;
  uint16_t date;
};
static Palette P;
static uint16_t C_RED, C_BLACK;

static void loadPalette(uint8_t theme) {
  switch (theme) {
    case 1:  // amber, like an airport departures board
      P = {rgb565(255, 170, 0), rgb565(255, 176, 20), rgb565(200, 120, 0),
           rgb565(230, 150, 0), rgb565(130, 80, 0),   rgb565(255, 170, 0), rgb565(60, 36, 0),
           rgb565(70, 42, 0),   rgb565(255, 176, 20), rgb565(190, 120, 0)};
      break;
    case 2:  // colour
      P = {rgb565(255, 160, 0),   rgb565(255, 255, 255), rgb565(255, 160, 0),
           rgb565(110, 230, 110), rgb565(110, 110, 110), rgb565(220, 220, 220), rgb565(40, 40, 40),
           rgb565(55, 55, 55),    rgb565(255, 255, 255), rgb565(255, 160, 0)};
      break;
    default:  // white, the FlightWall look
      P = {rgb565(255, 255, 255), rgb565(255, 255, 255), rgb565(150, 150, 150),
           rgb565(210, 210, 210), rgb565(105, 105, 105), rgb565(255, 255, 255), rgb565(38, 38, 38),
           rgb565(55, 55, 55),    rgb565(255, 255, 255), rgb565(170, 170, 170)};
  }
}

// ---------------------------------------------------------------------------
// Text helpers. gY shifts everything vertically, for the slide transition.
//   size 1 / 2 / 3: built-in 5x7 font, 6 px per character (x size)
//   tiny: TomThumb 3x5 font, 4 px per character
// ---------------------------------------------------------------------------

static int gY = 0;

static int textW(const String& s, uint8_t size) {
  return s.length() ? (int)s.length() * 6 * size - size : 0;
}
static int tinyW(const String& s) { return s.length() ? (int)s.length() * 4 - 1 : 0; }

static String fitText(const String& s, int maxPx, uint8_t size) {
  int maxChars = (maxPx + size) / (6 * size);
  if ((int)s.length() <= maxChars) return s;
  return s.substring(0, max(0, maxChars));
}
static void text(int x, int y, const String& s, uint16_t color, uint8_t size = 1) {
  d->setFont(nullptr);
  d->setTextSize(size);
  d->setTextColor(color);
  d->setCursor(x, y + gY);
  d->print(s);
}
static void textRight(int rightX, int y, const String& s, uint16_t color, uint8_t size = 1) {
  text(rightX - textW(s, size), y, s, color, size);
}
static void textCenterIn(int x0, int w, int y, const String& s, uint16_t color, uint8_t size = 1) {
  String f = fitText(s, w, size);
  text(x0 + (w - textW(f, size)) / 2, y, f, color, size);
}
static void textCenter(int y, const String& s, uint16_t color, uint8_t size = 1) {
  textCenterIn(0, SCREEN_W, y, s, color, size);
}

// y is the top of the capital letters (TomThumb draws from its baseline).
static void tiny(int x, int y, const String& s, uint16_t color) {
  d->setFont(&TomThumb);
  d->setTextSize(1);
  d->setTextColor(color);
  d->setCursor(x, y + 5 + gY);
  d->print(s);
  d->setFont(nullptr);
}

static void hline(int x, int y, int w, uint16_t c) { d->drawFastHLine(x, y + gY, w, c); }

// A small top-down plane, pointing up, centred on (cx, cy). ~15x15 px.
static void drawPlaneIcon(int cx, int cy, uint16_t c) {
  cy += gY;
  d->fillRect(cx - 1, cy - 7, 3, 14, c);                     // fuselage
  d->fillTriangle(cx, cy - 3, cx - 7, cy + 2, cx + 7, cy + 2, c);  // wings
  d->fillTriangle(cx, cy + 4, cx - 3, cy + 7, cx + 3, cy + 7, c);  // tail
}

// ---------------------------------------------------------------------------
// Frame output
// ---------------------------------------------------------------------------

static void beginFrame() { fb->fillScreen(0); }

#ifdef SIMULATOR
static uint16_t dimPixel(uint16_t c, uint8_t pct) {
  uint16_t r = ((c >> 11) & 0x1F) * pct / 100;
  uint16_t g = ((c >> 5) & 0x3F) * pct / 100;
  uint16_t b = (c & 0x1F) * pct / 100;
  return (r << 11) | (g << 5) | b;
}

// Copy the frame to the LCD at 2x, centred on the 320x240 screen. Brightness
// is applied here so night dimming is visible in the simulator too.
static void endFrame() {
  const int S = 2, W = SCREEN_W * S, H = SCREEN_H * S;
  const int x0 = (320 - W) / 2, y0 = (240 - H) / 2;
  static uint16_t line[SCREEN_W * 2];
  const uint16_t* src = fb->getBuffer();
  tft->startWrite();
  tft->setAddrWindow(x0, y0, W, H);
  for (int y = 0; y < SCREEN_H; y++) {
    for (int x = 0; x < SCREEN_W; x++) {
      uint16_t c = dimPixel(src[y * SCREEN_W + x], simBrightPct);
      line[x * 2] = line[x * 2 + 1] = c;
    }
    for (int r = 0; r < S; r++) tft->writePixels(line, W);
  }
  tft->endWrite();
}
#else
// Every pixel is written, so the back buffer doesn't need clearing first.
static void endFrame() {
  panel->drawRGBBitmap(0, 0, fb->getBuffer(), SCREEN_W, SCREEN_H);
  panel->flipDMABuffer();
}
#endif

const uint16_t* displayFrame() { return fb ? fb->getBuffer() : nullptr; }

// ---------------------------------------------------------------------------

bool displayBegin() {
  fb = new GFXcanvas16(SCREEN_W, SCREEN_H);
  if (!fb || !fb->getBuffer()) return false;
  d = fb;
  d->setTextWrap(false);

#ifdef SIMULATOR
  SPI.begin(SIM_TFT_SCK, SIM_TFT_MISO, SIM_TFT_MOSI, SIM_TFT_CS);
  tft = new Adafruit_ILI9341(SIM_TFT_CS, SIM_TFT_DC, SIM_TFT_RST);
  tft->begin(40000000);
  tft->setRotation(1);  // landscape, 320x240
  tft->fillScreen(ILI9341_BLACK);
  tft->drawRect((320 - SCREEN_W * 2) / 2 - 2, (240 - SCREEN_H * 2) / 2 - 2, SCREEN_W * 2 + 4,
                SCREEN_H * 2 + 4, rgb565(50, 50, 50));
#else
  HUB75_I2S_CFG::i2s_pins pins = {PIN_R1, PIN_G1, PIN_B1, PIN_R2, PIN_G2,
                                  PIN_B2, PIN_A,  PIN_B,  PIN_C,  PIN_D,
                                  PIN_E,  PIN_LAT, PIN_OE, PIN_CLK};
  HUB75_I2S_CFG cfg(PANEL_W, PANEL_H, PANEL_CHAIN, pins);
  cfg.double_buff = true;  // draw off-screen, then swap: no flicker on redraw
  cfg.clkphase = PANEL_CLKPHASE;
#if USE_FM6126A_DRIVER
  cfg.driver = HUB75_I2S_CFG::FM6126A;
#endif

  panel = new MatrixPanel_I2S_DMA(cfg);
  if (!panel->begin()) return false;
#endif

  C_RED = rgb565(200, 40, 40);
  C_BLACK = 0;
  loadPalette(settings.theme);
  displaySetBrightnessPct(settings.brightDayPct);
  return true;
}

void displaySetBrightnessPct(uint8_t pct) {
  pct = min(pct, (uint8_t)100);
#ifdef SIMULATOR
  // On the LCD, scale so 50% (the default) looks like full brightness;
  // lower settings visibly dim.
  simBrightPct = min(100, pct * 2);
#else
  if (panel) panel->setBrightness8((uint8_t)((pct * 255) / 100));
#endif
}

// ---------------------------------------------------------------------------
// Flight frame (128 x 64)
//
//   +--------+  AC455                              y=0
//   |  logo  |  YOW ------------> YYZ  (big)       y=9
//   +--------+  A320neo              C-FGKZ        y=25
//   --- . . . ----------------------------------   y=34  (page dots)
//   ALT 23000ft                      SPD 410kt     y=39
//   VR +1280fpm                    DST 25km NW     y=51
//   ============================================   y=62  (followed flight's progress)
// ---------------------------------------------------------------------------

static const int COL_X = 38;              // right column x
static const int COL_END = SCREEN_W - 2;  // the frame's mask sits right at the edge
static const int COL_W = COL_END - COL_X;

static String fmtInt(long v) { return String(v); }

static String flightNo(const Aircraft& a, const Route& r) {
  if (r.known && r.flightNumber.length()) return r.flightNumber;
  return a.callsign.length() ? a.callsign : a.reg;
}

struct Metric {
  String tag, value, unit;  // "SPD", "410", "kt"
  String dir;               // "NW", after a distance
};

static String fmtMinutes(int m) {
  if (m < 60) return String(m) + "m";
  char b[12];
  snprintf(b, sizeof(b), m < 600 ? "%dh%02dm" : "%dh%02d", m / 60, m % 60);  // 5 characters fit
  return b;
}

static bool metricFor(const String& key, const Aircraft& a, Metric& m) {
  const Settings& s = settings;
  if (key == "alt") {
    m = {"ALT", fmtInt(s.altUnit ? lroundf(a.altFt * 0.3048f) : a.altFt), s.altUnit ? "m" : "ft", ""};
  } else if (key == "spd") {
    static const float k[] = {1.0f, 1.852f, 1.15078f};
    static const char* unit[] = {"kt", "kmh", "mph"};
    m = {"SPD", fmtInt(lroundf(a.speedKt * k[s.speedUnit])), unit[s.speedUnit], ""};
  } else if (key == "trk" || key == "hdg") {
    bool trk = key == "trk";
    int deg = trk ? a.trackDeg : a.headingDeg;
    char b[6];
    snprintf(b, sizeof(b), "%03d", deg);
    m = {trk ? "TRK" : "HDG", deg < 0 ? "--" : b, deg < 0 ? "" : "deg", ""};
  } else if (key == "vr") {
    m = {"VR", "", s.vrUnit ? "m/s" : "fpm", ""};
    if (s.vrUnit) {
      float ms = a.vrFpm * 0.00508f;
      char b[8];
      snprintf(b, sizeof(b), fabsf(ms) < 0.3f ? "0" : "%+.1f", ms);
      m.value = b;
    } else {
      long v = lroundf(a.vrFpm / 10.0f) * 10;
      m.value = labs(v) < 64 ? String("0") : String(v > 0 ? "+" : "") + String(v);
    }
  } else if (key == "dist") {
    float v = s.distUnit ? a.distKm * 0.621371f : a.distKm;
    m = {"DST", v < 10 ? String(v, 1) : fmtInt(lroundf(v)), s.distUnit ? "mi" : "km", compassPoint(a.bearingDeg)};
  } else if (key == "togo") {
    m = {"LEFT", fmtInt(s.distUnit ? lroundf(a.toGoKm * 0.621371f) : a.toGoKm), s.distUnit ? "mi" : "km", ""};
  } else if (key == "eta") {
    m = {"ETA", fmtMinutes(a.etaMin), "", ""};
  } else if (key == "seen") {
    m = {"SEEN", fmtMinutes(a.lostMin), "", ""};
  } else {
    return false;
  }
  return true;
}

// Muted colour for an airline badge, picked from its code so it's stable.
static uint16_t badgeColour(const String& code) {
  static const uint8_t cols[][3] = {{180, 30, 40}, {20, 80, 170}, {0, 120, 90},  {140, 60, 160},
                                    {200, 100, 0}, {0, 110, 140}, {90, 90, 100}, {160, 40, 90}};
  uint32_t h = 0;
  for (char c : code) h = h * 31 + (uint8_t)c;
  const uint8_t* c = cols[h % 8];
  return rgb565(c[0], c[1], c[2]);
}

static void drawLogo(const Route& r, const Aircraft& a, int x, int y) {
  const uint16_t* px = logoGet(r.airlineIata, r.airlineIcao, false);
  if (px) {
    d->drawRGBBitmap(x, y + gY, px, LOGO_SIZE, LOGO_SIZE);
    return;
  }
  String code = r.airlineIata.length() ? r.airlineIata : r.airlineIcao;
  if (code.isEmpty() && !r.known && a.callsign.length() >= 4 &&
      isalpha((unsigned char)a.callsign[0]) && isalpha((unsigned char)a.callsign[1]) &&
      isalpha((unsigned char)a.callsign[2]) && isdigit((unsigned char)a.callsign[3])) {
    code = a.callsign.substring(0, 3);  // airline ICAO prefix, e.g. "ACA"
  }
  if (code.length()) {
    d->fillRoundRect(x, y + gY, LOGO_SIZE, LOGO_SIZE, 5, badgeColour(code));
    uint8_t size = code.length() <= 2 ? 2 : 1;
    int ty = size == 2 ? 10 : 13;
    textCenterIn(x, LOGO_SIZE, y + ty, code, rgb565(255, 255, 255), size);
  } else {
    d->drawRoundRect(x, y + gY, LOGO_SIZE, LOGO_SIZE, 5, P.divider);
    drawPlaneIcon(x + LOGO_SIZE / 2, y + LOGO_SIZE / 2, P.label);
  }
}

static const char* classLabel(AircraftClass c) {
  static const char* names[] = {"Airliner", "Private/charter", "Light aircraft", "Helicopter", "Aircraft"};
  return c < CLS_COUNT ? names[c] : "Aircraft";
}

static String flightId(const Aircraft& a) {
  String id = a.callsign.length() ? a.callsign : (a.reg.length() ? a.reg : a.hex);
  id.toUpperCase();
  return id;
}

// Airline name or flight number; for an unknown route, the kind of aircraft.
static String topLine(const Aircraft& a, const Route& r) {
  if (!r.known) return classLabel((AircraftClass)a.cls);
  return settings.showFlightNumber || r.airline.isEmpty() ? flightNo(a, r) : r.airline;
}

static String typeLine(const Aircraft& a) {
  String tn = typeName(a.type);
  return tn.length() ? tn : String(className((AircraftClass)a.cls));
}

// Two pixels thick, at y and y+1, with the tip at x2.
static void arrow(int x1, int x2, int y, int head) {
  hline(x1, y, x2 - x1 - 3, P.arrow);
  hline(x1, y + 1, x2 - x1 - 3, P.arrow);
  for (int tip = y; tip <= y + 1; tip++)
    d->fillTriangle(x2, tip + gY, x2 - head, y - head + gY, x2 - head, y + 1 + head + gY, P.arrow);
}

// The numbers to show (up to 4), in order.
static int pickMetrics(const Aircraft& a, Metric ms[4]) {
  // The followed flight counts down to landing. With no signal, its altitude
  // and speed are out of date, so leave them out.
  String keys = settings.metrics;
  if (a.lostMin) keys = a.etaMin >= 0 ? "seen,togo,eta" : "seen";
  else if (a.etaMin >= 0) keys = "alt,spd,togo,eta";
  keys += ",";
  int n = 0, start = 0;
  while (n < 4) {
    int comma = keys.indexOf(',', start);
    if (comma < 0) break;
    String k = keys.substring(start, comma);
    k.trim();
    start = comma + 1;
    if (k.length() && metricFor(k, a, ms[n])) n++;
  }
  return n;
}

// Right-aligned on the same line as left, smaller if it has to be. False if
// there's no room at all.
static bool beside(const String& left, int y, const String& s, uint16_t c) {
  const int room = COL_W - textW(left, 1) - 4;
  if (textW(s, 1) <= room) textRight(COL_END, y, s, c);
  else if (tinyW(s) <= room) tiny(COL_END - tinyW(s), y + 2, s, c);
  else return false;
  return true;
}

// A top line too long to fit scrolls by: topScroll pixels so far.
static int topScroll = 0;
static uint32_t topNextMs = 0;
static const int TOP_GAP = 24;  // between the end of the name and its next pass

static void drawTopLine(const String& top) {
  const int w = textW(top, 1);
  if (w <= COL_W || gY != 0) {  // mid-slide: just cut it off
    text(COL_X, 0, fitText(top, COL_W, 1), P.top);
    return;
  }
  // GFX can't clip, so keep the logo's part of these rows and put it back.
  static uint16_t keep[COL_X * 8];
  uint16_t* buf = fb->getBuffer();
  for (int y = 0; y < 8; y++) memcpy(keep + y * COL_X, buf + y * SCREEN_W, COL_X * 2);
  d->fillRect(COL_X, 0, SCREEN_W - COL_X, 8, C_BLACK);
  text(COL_X - topScroll, 0, top, P.top);
  text(COL_X - topScroll + w + TOP_GAP, 0, top, P.top);
  for (int y = 0; y < 8; y++) memcpy(buf + y * SCREEN_W, keep + y * COL_X, COL_X * 2);
  d->fillRect(COL_END, 0, SCREEN_W - COL_END, 8, C_BLACK);
}

// Logo, with the flight, its route and the aircraft beside it.
static void drawHeader(const Aircraft& a, const Route& r) {
  drawLogo(r, a, 2, 0);
  String id = flightId(a), top = topLine(a, r);
  drawTopLine(top);
  const String &o = r.originCode, &dst = r.destCode;
  if (r.known && textW(o, 2) + textW(dst, 2) + 16 <= COL_W) {
    text(COL_X, 9, o, P.route, 2);
    textRight(COL_END, 9, dst, P.route, 2);
    arrow(COL_X + textW(o, 2) + 4, COL_END - textW(dst, 2) - 4, 15, 4);
  } else {
    // ICAO codes (CYOW) don't fit at double size.
    String line = r.known ? o + " > " + dst : id;
    uint8_t size = textW(line, 2) <= COL_W ? 2 : 1;
    text(COL_X, size == 2 ? 9 : 13, fitText(line, COL_W, size), P.route, size);
  }

  // With the airline's name on top, the flight number goes wherever there's
  // room. Otherwise the registration goes next to the aircraft type.
  String type = fitText(typeLine(a), COL_W, 1), extra = r.known || a.reg != id ? a.reg : String("");
  text(COL_X, 25, type, P.type);
  String num = flightNo(a, r);
  if (r.known && top != num && !beside(top, 0, num, P.top)) extra = num;
  beside(type, 25, extra, P.label);
}

// "Flying over" / "Boulder, Colorado", in place of a followed flight's numbers.
static void drawDoing(const Aircraft& a) {
  text(2, 39, a.doing, P.value);
  text(2, 51, fitText(a.where, COL_END - 2, 1), P.value);
}

// How far along a followed flight is: green for the part flown, white for the
// rest. One row up from the edge, clear of the frame.
static void drawProgress(const Aircraft& a) {
  if (a.progress < 0) return;
  const int done = lroundf(a.progress * SCREEN_W);
  hline(0, 62, done, rgb565(0, 255, 0));
  hline(done, 62, SCREEN_W - done, rgb565(255, 255, 255));
}

static int metricW(const Metric& m) {
  return textW(m.tag, 1) + 3 + textW(m.value + m.unit, 1) + (m.dir.length() ? 3 + textW(m.dir, 1) : 0);
}
static void drawMetric(const Metric& m, int x, int y) {
  text(x, y, m.tag, P.label);
  x += textW(m.tag, 1) + 3;
  text(x, y, m.value + m.unit, P.value);
  text(x + textW(m.value + m.unit, 1) + 3, y, m.dir, P.value);
}

static void drawFlightBody(const Aircraft& a, const Route& r, int index, int total, int more) {
  drawHeader(a, r);
  drawProgress(a);

  // ---- Divider with page dots ---------------------------------------------
  hline(0, 34, SCREEN_W, P.divider);
  if (total > 1) {
    const int dw = 4, gap = 2;
    int w = total * dw + (total - 1) * gap;
    int x = (COL_X - 3 - w) / 2;
    for (int i = 0; i < total; i++) {
      d->fillRect(x + i * (dw + gap), 33 + gY, dw, 3, i == index ? P.top : P.dotOff);
    }
    if (more > 0) {
      String m = "+" + String(more);
      d->fillRect(x + w + 2, 33 + gY, tinyW(m) + 2, 3, C_BLACK);
      tiny(x + w + 3, 32, m, P.label);
    }
  }

  if (a.doing.length() && (index == 1 || a.landed)) return drawDoing(a);

  // ---- Numbers, two to a line, one at each edge ----------------------------
  Metric ms[4];
  int n = pickMetrics(a, ms);
  for (int i = 0; i < n; i += 2) {
    const int y = n > 2 ? 39 + i * 6 : 45;
    if (i + 1 == n) {
      drawMetric(ms[i], 2, y);
      break;
    }
    const int room = COL_END - 2 - 3;
    Metric &m1 = ms[i], &m2 = ms[i + 1];
    // Only a distance under 10 can be too wide next to a climb rate: "6.2km NW".
    for (Metric* m : {&m1, &m2})
      if (m->dir.length() && metricW(m1) + metricW(m2) > room) m->value = fmtInt(lroundf(m->value.toFloat()));
    drawMetric(m1, 2, y);
    drawMetric(m2, COL_END - metricW(m2), y);
  }
}

// What's currently on screen, for the slide transition.
static bool lastWasFlight = false;
static Aircraft lastA;
static Route lastR;
static int lastIdx = 0, lastTotal = 0, lastMore = 0;

void drawFlight(const Aircraft& a, const Route& r, int index, int total, int more) {
  loadPalette(settings.theme);
  // Fetch the logo now (may take a second the first time) so the animation
  // below doesn't stall halfway.
  logoGet(r.airlineIata, r.airlineIcao, true);
  static String lastTop;
  String top = topLine(a, r);
  if (top != lastTop) {  // a new name starts from the beginning, after a pause
    lastTop = top;
    topScroll = 0;
    topNextMs = millis() + 1500;
  }

  bool slide = settings.animate && lastWasFlight && lastA.hex != a.hex;
  if (slide) {
    const int STEPS = 8, STEP_PX = SCREEN_H / STEPS;
    for (int k = 1; k < STEPS; k++) {
      beginFrame();
      gY = -k * STEP_PX;
      drawFlightBody(lastA, lastR, lastIdx, lastTotal, lastMore);
      gY = SCREEN_H - k * STEP_PX;
      drawFlightBody(a, r, index, total, more);
      gY = 0;
      endFrame();
      delay(12);
    }
  }
  beginFrame();
  gY = 0;
  drawFlightBody(a, r, index, total, more);
  endFrame();

  lastWasFlight = true;
  lastA = a;
  lastR = r;
  lastIdx = index;
  lastTotal = total;
  lastMore = more;
}

// ---------------------------------------------------------------------------
// Clock frame, shown when the sky is quiet
// ---------------------------------------------------------------------------

void displayTick() {
  if (!lastWasFlight || millis() < topNextMs) return;
  String top = topLine(lastA, lastR);
  const int w = textW(top, 1);
  if (w <= COL_W) return;
  topScroll = (topScroll + 1) % (w + TOP_GAP);
  topNextMs = millis() + (topScroll == 0 ? 1500 : 40);  // pause each time it's back at the start
  drawTopLine(top);
  endFrame();
}

void drawClock(const struct tm& t, bool offline, int planesFiltered) {
  loadPalette(settings.theme);
  lastWasFlight = false;
  beginFrame();

  int hour = t.tm_hour;
  String suffix;
  if (!settings.clock24h) {
    suffix = hour < 12 ? "AM" : "PM";
    hour = hour % 12;
    if (hour == 0) hour = 12;
  }
  char buf[8];
  snprintf(buf, sizeof(buf), settings.clock24h ? "%02d:%02d" : "%d:%02d", hour, t.tm_min);
  String time = buf;

  int w = textW(time, 3);
  int x = (SCREEN_W - w - (suffix.length() ? 14 : 0)) / 2;
  text(x, 6, time, P.clock, 3);
  if (suffix.length()) text(x + w + 3, 6, suffix, P.label);

  char date[24];
  strftime(date, sizeof(date), "%A %b ", &t);
  textCenter(34, String(date) + String(t.tm_mday), P.date);

  hline(0, 46, SCREEN_W, P.divider);
  if (offline) {
    textCenter(52, "offline", C_RED);
  } else {
    String msg = planesFiltered > 0 ? String(planesFiltered) + " nearby, filtered out"
                                    : String("no planes nearby");
    int tw = tinyW(msg) + 12;
    int x0 = (SCREEN_W - tw) / 2;
    // little plane in front of the message
    d->drawFastVLine(x0 + 4, 51, 8, P.label);
    d->fillTriangle(x0 + 4, 53, x0, 56, x0 + 8, 56, P.label);
    d->drawFastHLine(x0 + 2, 59, 5, P.label);
    tiny(x0 + 12, 53, msg, P.label);
  }

  endFrame();
}

void drawBlank() {
  lastWasFlight = false;
  beginFrame();
  endFrame();
}

// ---------------------------------------------------------------------------

void drawMessage(const char* l1, const char* l2, const char* l3, const char* l4) {
  if (!d) return;
  loadPalette(settings.theme);
  lastWasFlight = false;
  beginFrame();
  textCenter(6, l1, rgb565(255, 170, 0));
  textCenter(20, l2, rgb565(255, 255, 255));
  textCenter(34, l3, rgb565(255, 255, 255));
  textCenter(48, l4, rgb565(90, 180, 255));
  endFrame();
}
