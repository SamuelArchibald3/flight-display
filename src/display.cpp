#include "display.h"

#include <Adafruit_GFX.h>
#include <Fonts/TomThumb.h>

#include "config.h"
#include "logos.h"
#include "metric_line.h"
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
static String fitTiny(const String& s, int maxPx) {
  int maxChars = (maxPx + 1) / 4;
  return (int)s.length() <= maxChars ? s : s.substring(0, max(0, maxChars));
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
static void tinyCenterIn(int x0, int w, int y, const String& s, uint16_t color) {
  String f = fitTiny(s, w);
  tiny(x0 + (w - tinyW(f)) / 2, y, f, color);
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
//   +--------+  Air Canada                         y=1
//   |  logo  |  YOW ------------> YYZ  (big)       y=14
//   +--------+
//     AC455     A320neo              C-FGKZ        y=34
//   --- . . . ----------------------------------   y=43  (page dots)
//      ALT       SPD       VR       DST            y=47
//     23000     410kt     +1280   6km NW          y=56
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
  String value;     // detailed layout, followed by its unit in the tiny font
  String unit;      // speeds and distances only; the others don't fit
  String dir;       // "NW", after a distance
  MetricText text;  // name, plus the value with its unit for the FlightWall layout
};

// 850, 4.1k, 23k
static std::string thousands(long v) {
  char b[12];
  if (v < 1000) snprintf(b, sizeof(b), "%ld", v);
  else if (v < 9950) snprintf(b, sizeof(b), "%.1fk", v / 1000.0f);
  else snprintf(b, sizeof(b), "%ldk", (v + 500) / 1000);
  return b;
}

static String fmtMinutes(int m) {
  if (m < 60) return String(m) + "m";
  char b[12];
  snprintf(b, sizeof(b), m < 600 ? "%dh%02dm" : "%dh%02d", m / 60, m % 60);  // 5 characters fit
  return b;
}

static bool metricFor(const String& key, const Aircraft& a, Metric& m) {
  const Settings& s = settings;
  if (key == "alt") {
    long v = s.altUnit ? lroundf(a.altFt * 0.3048f) : a.altFt;
    m.value = fmtInt(v);
    m.text = {"Alt", thousands(v), s.altUnit ? "m" : "ft", ""};
  } else if (key == "spd") {
    static const float k[] = {1.0f, 1.852f, 1.15078f};
    m.value = fmtInt(lroundf(a.speedKt * k[s.speedUnit]));
    static const char* unit[] = {"kt", "kmh", "mph"};
    m.unit = unit[s.speedUnit];
    m.text = {"Spd", m.value.c_str(), m.unit.c_str(), ""};
  } else if (key == "trk") {
    char b[6];
    snprintf(b, sizeof(b), "%03d", a.trackDeg);
    m.value = a.trackDeg < 0 ? String("--") : String(b);
    m.text = {"Trk", m.value.c_str(), a.trackDeg < 0 ? "" : "deg", ""};
  } else if (key == "vr") {
    if (s.vrUnit) {
      float ms = a.vrFpm * 0.00508f;
      char b[8];
      snprintf(b, sizeof(b), fabsf(ms) < 0.3f ? "0" : "%+.1f", ms);
      m.value = b;
    } else {
      long v = lroundf(a.vrFpm / 10.0f) * 10;
      m.value = labs(v) < 64 ? String("0") : String(v > 0 ? "+" : "") + String(v);
    }
    m.text = {"Vr", m.value.c_str(), s.vrUnit ? "m/s" : "fpm", ""};
  } else if (key == "dist") {
    float v = s.distUnit ? a.distKm * 0.621371f : a.distKm;
    String num = v < 10 ? String(v, 1) : String((int)lroundf(v));
    m.value = v < 1 ? num : String((int)lroundf(v));  // no room for "6.2"
    m.unit = s.distUnit ? "mi" : "km";
    m.dir = compassPoint(a.bearingDeg);
    m.text = {"Dst", num.c_str(), m.unit.c_str(), std::string(" ") + m.dir.c_str()};
  } else if (key == "togo") {
    m.value = fmtInt(s.distUnit ? lroundf(a.toGoKm * 0.621371f) : a.toGoKm);
    m.unit = s.distUnit ? "mi" : "km";
    m.text = {"Left", m.value.c_str(), m.unit.c_str(), ""};
  } else if (key == "eta") {
    m.value = fmtMinutes(a.etaMin);
    m.text = {"ETA", m.value.c_str(), "", ""};
  } else if (key == "seen") {
    m.value = fmtMinutes(a.lostMin);
    m.text = {"Seen", m.value.c_str(), "", " ago"};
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
  const uint16_t* px =
      settings.showLogos ? logoGet(r.airlineIata, r.airlineIcao, false) : nullptr;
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

// Logo with the flight number under it; airline, big route and aircraft type
// beside it. 41 px tall, y is the top.
static void drawHeader(const Aircraft& a, const Route& r, int y) {
  // Known route: airline name (or flight number) on top, the other one under
  // the logo. Unknown route (private planes etc.): what kind of aircraft on
  // top, callsign big, registration under the logo if it's different.
  String id = flightId(a), under;
  if (!r.known) under = a.reg != id ? a.reg : String("");
  else if (settings.showFlightNumber) under = r.airlineIata.length() ? r.airlineIata : r.airlineIcao;
  else under = flightNo(a, r);

  drawLogo(r, a, 2, y);
  if (textW(under, 1) <= COL_X - 2) textCenterIn(0, COL_X - 2, y + 34, under, P.top, 1);
  else tinyCenterIn(0, COL_X - 2, y + 35, under, P.top);

  text(COL_X, y + 1, fitText(topLine(a, r), COL_W, 1), P.top);
  const String &o = r.originCode, &dst = r.destCode;
  if (r.known && textW(o, 2) + textW(dst, 2) + 16 <= COL_W) {
    text(COL_X, y + 14, o, P.route, 2);
    textRight(COL_END, y + 14, dst, P.route, 2);
    arrow(COL_X + textW(o, 2) + 4, COL_END - textW(dst, 2) - 4, y + 20, 4);
  } else {
    // ICAO codes (CYOW) don't fit at double size.
    String line = r.known ? o + " > " + dst : id;
    uint8_t size = textW(line, 2) <= COL_W ? 2 : 1;
    text(COL_X, y + (size == 2 ? 14 : 17), fitText(line, COL_W, size), P.route, size);
  }
  text(COL_X, y + 34, fitText(typeLine(a), COL_W, 1), P.type);
}

// "Flying over" / "Boulder, Colorado", in place of a followed flight's numbers.
static bool showDoing(const Aircraft& a, int index) { return a.doing.length() && (index == 1 || a.landed); }
static void drawDoing(const Aircraft& a, int y1, int y2) {
  text(2, y1, a.doing, P.value);
  text(2, y2, fitText(a.where, COL_END - 2, 1), P.value);
}

// How far along a followed flight is: green for the part flown, white for the
// rest. One row up from the edge, clear of the frame.
static void drawProgress(const Aircraft& a) {
  if (a.progress < 0) return;
  const int done = lroundf(a.progress * SCREEN_W);
  hline(0, 62, done, rgb565(0, 255, 0));
  hline(done, 62, SCREEN_W - done, rgb565(255, 255, 255));
}

static void drawDetailed(const Aircraft& a, const Route& r, int index, int total, int more) {
  drawHeader(a, r, 0);
  if (r.known && a.reg.length() && textW(typeLine(a), 1) + 6 + textW(a.reg, 1) <= COL_W)
    textRight(COL_END, 34, a.reg, P.label);

  // ---- Divider with page dots ---------------------------------------------
  hline(0, 43, SCREEN_W, P.divider);
  if (total > 1) {
    const int dw = 4, gap = 2;
    int w = total * dw + (total - 1) * gap;
    int x = (COL_X - 3 - w) / 2;
    for (int i = 0; i < total; i++) {
      d->fillRect(x + i * (dw + gap), 42 + gY, dw, 3, i == index ? P.top : P.dotOff);
    }
    if (more > 0) {
      String m = "+" + String(more);
      d->fillRect(x + w + 2, 42 + gY, tinyW(m) + 2, 3, C_BLACK);
      tiny(x + w + 3, 41, m, P.label);
    }
  }

  // ---- Metrics --------------------------------------------------------------
  const bool bar = a.progress >= 0;  // make room for it
  const int labelY = bar ? 46 : 47, valueY = bar ? 54 : 56;
  if (showDoing(a, index)) return drawDoing(a, labelY, valueY);
  Metric ms[4];
  int n = pickMetrics(a, ms);
  // Each as wide as it needs, with equal gaps between them.
  int valueW[4], colW[4], spare = SCREEN_W;
  for (int i = 0; i < n; i++) {
    valueW[i] = textW(ms[i].value, 1);
    if (ms[i].unit.length()) valueW[i] += 1 + tinyW(ms[i].unit);
    if (ms[i].dir.length()) valueW[i] += 2 + textW(ms[i].dir, 1);
    colW[i] = max(valueW[i], textW(ms[i].text.tag.c_str(), 1));
    spare -= colW[i];
  }
  for (int i = 0, used = 0; i < n; i++) {
    int x0 = used + max(0, spare) * (2 * i + 1) / (2 * n);
    used += colW[i];
    String label = ms[i].text.tag.c_str();
    label.toUpperCase();
    textCenterIn(x0, colW[i], labelY, label, P.label);
    int x = x0 + (colW[i] - valueW[i]) / 2;
    text(x, valueY, ms[i].value, P.value);
    if (ms[i].unit.length()) tiny(x + textW(ms[i].value, 1) + 1, valueY + 2, ms[i].unit, P.value);
    if (ms[i].dir.length()) textRight(x + valueW[i], valueY, ms[i].dir, P.value);
  }
}

// Like the FlightWall Mini: everything in the 5x7 font, no tiny labels.
//
//   +--------+  Air Canada                         y=5
//   |  logo  |  YOW-YYZ                            y=16
//   +--------+  A320neo                            y=27
//   Alt:7.9kft                        Spd:298kt    y=41
//   Vr:-1280fpm                        Dst:25km    y=53
static void drawFlightWall(const Aircraft& a, const Route& r, int index) {
  const int x = 39, w = SCREEN_W - x;
  drawLogo(r, a, 3, 3);
  text(x, 5, fitText(topLine(a, r), w, 1), P.top);
  text(x, 16, fitText(r.known ? r.originCode + "-" + r.destCode : flightId(a), w, 1), P.route);
  text(x, 27, fitText(typeLine(a), w, 1), P.type);
  if (showDoing(a, index)) return drawDoing(a, 41, 52);
  Metric ms[4];
  int n = pickMetrics(a, ms);
  for (int i = 0; i < n; i += 2) {
    MetricText pair[2] = {ms[i].text, i + 1 < n ? ms[i + 1].text : MetricText()};
    std::string line = metricLine(pair, min(2, n - i), 21);
    int y = n > 2 ? 41 + i * 6 : 47;
    size_t comma = line.find(',');
    if (comma == std::string::npos) {
      textCenter(y, line.c_str(), P.value);
    } else {  // one at each edge, so the line fills the screen
      text(2, y, line.substr(0, comma).c_str(), P.value);
      textRight(COL_END, y, line.substr(comma + 1).c_str(), P.value);
    }
  }
}

// The header on its own, centred: no numbers.
static void drawSimple(const Aircraft& a, const Route& r) {
  drawHeader(a, r, 11);
  if (a.landed) textRight(COL_END, 2, "LANDED", P.label);
}

static void drawFlightBody(const Aircraft& a, const Route& r, int index, int total, int more) {
  drawProgress(a);
  switch (settings.layout) {
    case 1: return drawFlightWall(a, r, index);
    case 2: return drawSimple(a, r);
    default: drawDetailed(a, r, index, total, more);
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
  if (settings.showLogos) logoGet(r.airlineIata, r.airlineIcao, true);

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
    d->fillRect(x0 + 3, 51, 2, 8, P.label);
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
