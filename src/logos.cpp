#include "logos.h"

#include <FS.h>
#include <LittleFS.h>
#include <Adafruit_GFX.h>
#include <PNGdec.h>

#include <new>
#include <vector>

#include "flights.h"  // httpGetBytes, bigMalloc
#include "settings.h"

static bool fsOk = false;

// ---------------------------------------------------------------------------
// RAM cache
// ---------------------------------------------------------------------------

struct RamLogo {
  String code;
  uint16_t* px = nullptr;
  uint32_t lastUsed = 0;
};
static const int RAM_SLOTS = 12;
static RamLogo ram[RAM_SLOTS];

struct Failure {
  String code;
  uint32_t at = 0;
};
static const int FAIL_SLOTS = 24;
static const uint32_t RETRY_FAILED_MS = 6UL * 60 * 60 * 1000;  // 6 h
static Failure fails[FAIL_SLOTS];

static String norm(const String& code) {
  String c = code;
  c.trim();
  c.toUpperCase();
  // Only letters and digits; keeps file names safe.
  String out;
  for (char ch : c)
    if (isalnum((unsigned char)ch)) out += ch;
  return out.substring(0, 4);
}

String logoPath(const String& code) { return "/logos/" + norm(code) + ".bin"; }

static uint16_t* ramFind(const String& code) {
  for (auto& r : ram) {
    if (r.px && r.code == code) {
      r.lastUsed = millis();
      return r.px;
    }
  }
  return nullptr;
}

static uint16_t* ramPut(const String& code, const uint16_t* px) {
  RamLogo* slot = &ram[0];
  for (auto& r : ram) {
    if (r.code == code) { slot = &r; break; }
    if (!r.px) { slot = &r; break; }
    if (r.lastUsed < slot->lastUsed) slot = &r;
  }
  if (!slot->px) slot->px = (uint16_t*)bigMalloc(LOGO_BYTES);
  if (!slot->px) return nullptr;
  memcpy(slot->px, px, LOGO_BYTES);
  slot->code = code;
  slot->lastUsed = millis();
  return slot->px;
}

static void ramDrop(const String& code) {
  for (auto& r : ram)
    if (r.code == code) r.code = "";
}

static bool failedRecently(const String& code) {
  for (auto& f : fails)
    if (f.code == code && millis() - f.at < RETRY_FAILED_MS) return true;
  return false;
}

static void markFailed(const String& code) {
  Failure* slot = &fails[0];
  for (auto& f : fails) {
    if (f.code == code || f.code.isEmpty()) { slot = &f; break; }
    if (f.at < slot->at) slot = &f;
  }
  slot->code = code;
  slot->at = millis();
}

void logoForgetFailures() {
  for (auto& f : fails) f.code = "";
}

// ---------------------------------------------------------------------------
// Flash
// ---------------------------------------------------------------------------

bool logosBegin() {
  // Uses the "spiffs" data partition from the partition table. Formats it on
  // first use.
  fsOk = LittleFS.begin(true);
  if (fsOk && !LittleFS.exists("/logos")) LittleFS.mkdir("/logos");
  // Logos saved by earlier firmware were made without the crop; clear them
  // once so they download again, sharper.
  if (fsOk && !LittleFS.exists("/logos-v4")) {
    logoDeleteAll();
    File f = LittleFS.open("/logos-v4", "w");
    if (f) f.close();
  }
  Serial.printf("[logos] flash %s, %u KB used of %u KB\n", fsOk ? "ok" : "FAILED",
                fsOk ? (unsigned)(LittleFS.usedBytes() / 1024) : 0,
                fsOk ? (unsigned)(LittleFS.totalBytes() / 1024) : 0);
  return fsOk;
}

static bool fileLoad(const String& code, uint16_t* out) {
  if (!fsOk || code.isEmpty()) return false;
  String p = logoPath(code);
  if (!LittleFS.exists(p)) return false;
  File f = LittleFS.open(p, "r");
  if (!f) return false;
  bool ok = f.size() == LOGO_BYTES && f.read((uint8_t*)out, LOGO_BYTES) == LOGO_BYTES;
  f.close();
  return ok;
}

bool logoHas(const String& iata, const String& icao) {
  if (!fsOk) return false;
  String a = norm(iata), b = norm(icao);
  return (a.length() && LittleFS.exists(logoPath(a))) || (b.length() && LittleFS.exists(logoPath(b)));
}

bool logoSave(const String& code, const uint16_t* px) {
  String c = norm(code);
  if (!fsOk || c.isEmpty()) return false;
  File f = LittleFS.open(logoPath(c), "w");
  if (!f) return false;
  bool ok = f.write((const uint8_t*)px, LOGO_BYTES) == LOGO_BYTES;
  f.close();
  ramDrop(c);
  for (auto& fl : fails)
    if (fl.code == c) fl.code = "";
  return ok;
}

bool logoDelete(const String& code) {
  String c = norm(code);
  ramDrop(c);
  return fsOk && LittleFS.remove(logoPath(c));
}

std::vector<String> logoList() {
  std::vector<String> out;
  if (!fsOk) return out;
  File dir = LittleFS.open("/logos");
  if (!dir) return out;
  for (File f = dir.openNextFile(); f; f = dir.openNextFile()) {
    String n = f.name();  // "AC.bin" (or "/logos/AC.bin" on older cores)
    int slash = n.lastIndexOf('/');
    if (slash >= 0) n = n.substring(slash + 1);
    if (n.endsWith(".bin")) out.push_back(n.substring(0, n.length() - 4));
  }
  return out;
}

void logoDeleteAll() {
  for (const String& c : logoList()) logoDelete(c);
  logoForgetFailures();
}

// ---------------------------------------------------------------------------
// PNG download + decode + shrink to 32x32
// ---------------------------------------------------------------------------

static const int MAX_SRC = 640;        // biggest source width or height we decode
static const long MAX_SRC_PIXELS = 50000;  // and total pixels (400x80 = 32000)

struct DecodeCtx {
  uint16_t* full;   // w*h RGB565, transparent areas blended onto black
  uint8_t* alpha;   // w*h opacity 0-255 (from blending onto black vs white)
  int w, h;
};

// PNGDRAW doesn't carry the decoder object, so decodePng() sets this while
// a decode is running (one at a time; everything runs on the main loop).
static PNG* gDecodingPng = nullptr;

static void handleLine(PNGDRAW* p) {
  DecodeCtx* ctx = (DecodeCtx*)p->pUser;
  if (!gDecodingPng || p->y >= ctx->h) return;
  static uint16_t line[MAX_SRC], onWhite[MAX_SRC];
  // Blend transparent areas onto black, like the LEDs. Blending onto white as
  // well tells us how opaque each pixel is (needed for black logos).
  gDecodingPng->getLineAsRGB565(p, line, PNG_RGB565_LITTLE_ENDIAN, 0x00000000);
  gDecodingPng->getLineAsRGB565(p, onWhite, PNG_RGB565_LITTLE_ENDIAN, 0x00FFFFFF);
  memcpy(ctx->full + p->y * ctx->w, line, ctx->w * 2);
  uint8_t* a = ctx->alpha + p->y * ctx->w;
  for (int x = 0; x < ctx->w; x++) {
    int gb = (line[x] >> 5) & 0x3F, gw = (onWhite[x] >> 5) & 0x3F;
    a[x] = (uint8_t)(255 - constrain(gw - gb, 0, 63) * 255 / 63);
  }
}

// PNGdec changed its draw callback from void to int in newer releases. These
// two overloads pick whichever this library version accepts.
static int drawInt(PNGDRAW* p) { handleLine(p); return 1; }
static void drawVoid(PNGDRAW* p) { handleLine(p); }

template <typename P>
static auto pngOpen(P& png, uint8_t* data, int len, int)
    -> decltype(png.openRAM(data, len, drawInt)) {
  return png.openRAM(data, len, drawInt);
}
template <typename P>
static int pngOpen(P& png, uint8_t* data, int len, long) {
  return png.openRAM(data, len, drawVoid);
}

static inline void unpack(uint16_t c, int& r, int& g, int& b) {
  r = (c >> 11) & 0x1F;
  g = (c >> 5) & 0x3F;
  b = c & 0x1F;
}

// Area-average a region of the source (x0,y0,w,h; row stride = stride) into
// a 32x32 box, keeping the aspect ratio and centring it on black.
static void shrink(const uint16_t* src, int stride, int x0, int y0, int w, int h, uint16_t* out) {
  memset(out, 0, LOGO_BYTES);
  float scale = (float)LOGO_SIZE / max(w, h);
  int dw = max(1, (int)lroundf(w * scale)), dh = max(1, (int)lroundf(h * scale));
  int ox = (LOGO_SIZE - dw) / 2, oy = (LOGO_SIZE - dh) / 2;
  for (int y = 0; y < dh; y++) {
    int sy0 = y * h / dh, sy1 = max(sy0 + 1, (y + 1) * h / dh);
    for (int x = 0; x < dw; x++) {
      int sx0 = x * w / dw, sx1 = max(sx0 + 1, (x + 1) * w / dw);
      long rs = 0, gs = 0, bs = 0, n = 0;
      for (int sy = sy0; sy < sy1; sy++)
        for (int sx = sx0; sx < sx1; sx++) {
          int r, g, b;
          unpack(src[(y0 + sy) * stride + x0 + sx], r, g, b);
          rs += r; gs += g; bs += b; n++;
        }
      out[(oy + y) * LOGO_SIZE + ox + x] =
          (uint16_t)(((rs / n) << 11) | ((gs / n) << 5) | (bs / n));
    }
  }
}

// Scale a dim logo up evenly so its brightest colour channel is near full.
// Navy and dark teal brand colours otherwise barely show on LEDs; the hue
// stays the same.
static void brighten(uint16_t* px) {
  float peak = 0;
  for (int i = 0; i < LOGO_SIZE * LOGO_SIZE; i++) {
    int r, g, b;
    unpack(px[i], r, g, b);
    peak = max(peak, max(max(r / 31.0f, g / 63.0f), b / 31.0f));
  }
  if (peak <= 0.05f || peak >= 0.9f) return;
  float gain = min(3.0f, 0.95f / peak);
  for (int i = 0; i < LOGO_SIZE * LOGO_SIZE; i++) {
    int r, g, b;
    unpack(px[i], r, g, b);
    r = min(31, (int)lroundf(r * gain));
    g = min(63, (int)lroundf(g * gain));
    b = min(31, (int)lroundf(b * gain));
    px[i] = (uint16_t)((r << 11) | (g << 5) | b);
  }
}

static bool nearWhite(uint16_t c) {
  int r, g, b;
  unpack(c, r, g, b);
  return r >= 27 && g >= 55 && b >= 27;  // all channels above ~87%
}

// Rough brightness 0..188; below ~12% it won't show on the LEDs.
static bool tooDark(uint16_t c) {
  int r, g, b;
  unpack(c, r, g, b);
  return r * 2 + g + b * 2 < 22;
}

static bool columnLit(const uint16_t* px, int w, int x, int y0, int y1) {
  for (int y = y0; y <= y1; y++)
    if (!tooDark(px[y * w + x])) return true;
  return false;
}

// Rows used by lit pixels in columns x0..x1 (rows y0..y1). False if none.
static bool litRows(const uint16_t* px, int w, int x0, int x1, int y0, int y1, int& a, int& b) {
  a = y1 + 1;
  b = -1;
  for (int y = y0; y <= y1; y++)
    for (int x = x0; x <= x1; x++)
      if (!tooDark(px[y * w + x])) { a = min(a, y); b = max(b, y); break; }
  return b >= 0;
}

// Look for a symbol at one end of a wide logo: a group of columns separated
// from the rest by a gap, roughly square, and clearly taller than the rest
// (a wordmark's first letter is the same height as the others, a symbol
// isn't). Sets the symbol's box and returns true if found.
static bool findSymbol(const uint16_t* px, int w, int minX, int maxX, int minY, int maxY,
                       bool fromRight, int& sx0, int& sx1, int& sy0, int& sy1) {
  int step = fromRight ? -1 : 1, start = fromRight ? maxX : minX, stop = fromRight ? minX : maxX;
  int edge = -1, gap = 0;
  for (int x = start; x != stop + step; x += step) {
    if (columnLit(px, w, x, minY, maxY)) {
      if (gap >= 2) break;  // the next group starts: the symbol ended at edge
      edge = x;
      gap = 0;
    } else if (edge >= 0) {
      gap++;
    }
  }
  if (edge < 0 || edge == stop) return false;  // no gap: one solid block
  int a = min(start, edge), b = max(start, edge);
  int sw = b - a + 1;
  if (sw * 2 >= maxX - minX + 1) return false;  // not a small part of the logo
  int ry0, ry1;
  bool rest = fromRight ? litRows(px, w, minX, a - 1, minY, maxY, ry0, ry1)
                        : litRows(px, w, b + 1, maxX, minY, maxY, ry0, ry1);
  if (!rest || !litRows(px, w, a, b, minY, maxY, sy0, sy1)) return false;
  int sh = sy1 - sy0 + 1, rh = ry1 - ry0 + 1;
  if (sw * 10 < sh * 6 || sw * 10 > sh * 17) return false;  // aspect 0.6-1.7
  if (sh * 4 < rh * 5) return false;                       // >= 1.25x taller
  sx0 = a;
  sx1 = b;
  return true;
}

// Brightness on the same 0..188 scale as tooDark().
static int luma(uint16_t c) {
  int r, g, b;
  unpack(c, r, g, b);
  return r * 2 + g + b * 2;
}
static bool solid(uint16_t c) { return luma(c) >= 44; }  // clearly lit, not an edge

static void rgb888(uint16_t c, float* o) {
  int r, g, b;
  unpack(c, r, g, b);
  o[0] = r * 255.0f / 31; o[1] = g * 255.0f / 63; o[2] = b * 255.0f / 31;
}
static float colourDist(const float* a, const float* b) {
  float dr = a[0] - b[0], dg = a[1] - b[1], db = a[2] - b[2];
  return sqrtf(dr * dr + dg * dg + db * db);
}

// Dark and grey/black (not navy or dark green, which brighten() handles).
static bool neutralDim(uint16_t c) {
  float o[3];
  rgb888(c, o);
  float hi = max(max(o[0], o[1]), o[2]), lo = min(min(o[0], o[1]), o[2]);
  return luma(c) < 60 && hi - lo < 40;
}

// A logo drawn in black or dark grey on a transparent background (Flair) is
// invisible on black LEDs. If almost nothing in it would light up, draw its
// shape in light grey instead, using the opacity for smooth edges.
static void lightenDarkLogo(uint16_t* px, const uint8_t* alpha, int n) {
  long opaque = 0, lit = 0;
  for (int i = 0; i < n; i++) {
    if (alpha[i] < 128) continue;
    opaque++;
    if (!neutralDim(px[i])) lit++;
  }
  // Only for logos with a transparent background (at least 5% see-through),
  // and almost nothing lit (under 10% of the opaque part).
  if (opaque == 0 || (n - opaque) * 20 < n || lit * 10 >= opaque) return;
  for (int i = 0; i < n; i++) {
    if (!neutralDim(px[i])) continue;
    int v = alpha[i] * 230 / 255;  // light grey, scaled by opacity
    px[i] = (uint16_t)(((v >> 3) << 11) | ((v >> 2) << 5) | (v >> 3));
  }
}

// Smallest box around lit pixels inside a region. False if none.
static bool litBox(const uint16_t* px, int w, int x0, int x1, int y0, int y1, int& a, int& b,
                   int& c, int& d) {
  a = x1 + 1; b = -1; c = y1 + 1; d = -1;
  for (int y = y0; y <= y1; y++)
    for (int x = x0; x <= x1; x++)
      if (!tooDark(px[y * w + x])) { a = min(a, x); b = max(b, x); c = min(c, y); d = max(d, y); }
  return b >= 0;
}

static bool avgColour(const uint16_t* px, int w, int x0, int x1, int y0, int y1, float* out) {
  float s[3] = {0, 0, 0}, o[3];
  long n = 0;
  for (int y = y0; y <= y1; y++)
    for (int x = x0; x <= x1; x++) {
      if (!solid(px[y * w + x])) continue;
      rgb888(px[y * w + x], o);
      s[0] += o[0]; s[1] += o[1]; s[2] += o[2]; n++;
    }
  if (!n) return false;
  for (int i = 0; i < 3; i++) out[i] = s[i] / n;
  return true;
}

// Symbol finder by colour, for symbols that touch their words (Air Transat's
// light-blue star swoops under the dark-blue "a"). If one end of the logo is
// clearly a different colour from the other, the symbol is the pixels in that
// half nearer its colour. It must be roughly square and in one piece, which
// pieces of two-colour wordmarks (FedEx, SAS, SkyWest) aren't. Word-coloured
// pixels inside its box are blanked.
static bool findSymbolColour(uint16_t* px, int w, int minX, int maxX, int minY, int maxY,
                             bool fromRight, int& sx0, int& sx1, int& sy0, int& sy1) {
  int bw = maxX - minX + 1;
  float nearC[3], farC[3], o[3];
  bool okNear = fromRight ? avgColour(px, w, maxX - bw * 15 / 100, maxX, minY, maxY, nearC)
                          : avgColour(px, w, minX, minX + bw * 15 / 100, minY, maxY, nearC);
  bool okFar = fromRight ? avgColour(px, w, minX, minX + bw / 4, minY, maxY, farC)
                         : avgColour(px, w, maxX - bw / 4, maxX, minY, maxY, farC);
  if (!okNear || !okFar || colourDist(nearC, farC) < 90) return false;

  int hx0 = fromRight ? minX + bw / 2 : minX, hx1 = fromRight ? maxX : minX + bw / 2;
  int a = hx1 + 1, b = -1, c = maxY + 1, d = -1;
  for (int y = minY; y <= maxY; y++)
    for (int x = hx0; x <= hx1; x++) {
      if (!solid(px[y * w + x])) continue;
      rgb888(px[y * w + x], o);
      if (colourDist(o, nearC) < colourDist(o, farC)) {
        a = min(a, x); b = max(b, x); c = min(c, y); d = max(d, y);
      }
    }
  if (b < 0) return false;
  int sw = b - a + 1, sh = d - c + 1;
  // Roughly square (0.5-1.45 wide per tall): pieces of two-colour wordmarks
  // ("Sky", "SA", "Fed") are wider.
  if (sw * 2 < sh || sw * 20 > sh * 29) return false;
  // And in one piece across: letters ("Ex") have empty columns between them.
  for (int x = a; x <= b; x++) {
    bool any = false;
    for (int y = c; y <= d && !any; y++) {
      uint16_t v = px[y * w + x];
      if (!solid(v)) continue;
      rgb888(v, o);
      any = colourDist(o, nearC) < colourDist(o, farC);
    }
    if (!any) return false;
  }

  for (int y = c; y <= d; y++)
    for (int x = a; x <= b; x++) {
      uint16_t v = px[y * w + x];
      if (tooDark(v)) continue;
      rgb888(v, o);
      if (colourDist(o, farC) <= colourDist(o, nearC)) px[y * w + x] = 0;
    }
  return litBox(px, w, a, b, c, d, sx0, sx1, sy0, sy1);
}

struct Blob {
  int x0, y0, x1, y1;
  long n;
};

// Symbol finder by connected shapes: label every group of touching lit
// pixels. If the tallest group sits at one end of the logo, is roughly square
// and is clearly taller (1.4x) than everything else, that's the symbol, even
// when it overlaps the words (Air Transat's star runs under the "a"). Other
// shapes poking into its box are blanked.
static bool findSymbolBlobs(uint16_t* px, int w, int minX, int maxX, int minY, int maxY,
                            int& sx0, int& sx1, int& sy0, int& sy1) {
  int bw = maxX - minX + 1, bh = maxY - minY + 1, n = bw * bh;
  uint16_t* lab = (uint16_t*)bigMalloc(n * sizeof(uint16_t));
  uint32_t* queue = (uint32_t*)bigMalloc(n * sizeof(uint32_t));
  std::vector<Blob> blobs;
  bool found = false;
  if (lab && queue) {
    memset(lab, 0, n * sizeof(uint16_t));
    // Only clearly lit pixels, so faint edge pixels don't join shapes together.
    auto lit = [&](int i) { return solid(px[(minY + i / bw) * w + minX + i % bw]); };
    for (int i = 0; i < n && blobs.size() < 4000; i++) {
      if (lab[i] || !lit(i)) continue;
      uint16_t id = (uint16_t)(blobs.size() + 1);
      Blob b{bw, bh, -1, -1, 0};
      int head = 0, tail = 0;
      lab[i] = id;
      queue[tail++] = i;
      while (head < tail) {
        int j = queue[head++], x = j % bw, y = j / bw;
        b.x0 = min(b.x0, x); b.x1 = max(b.x1, x); b.y0 = min(b.y0, y); b.y1 = max(b.y1, y); b.n++;
        for (int dy = -1; dy <= 1; dy++)
          for (int dx = -1; dx <= 1; dx++) {
            int nx = x + dx, ny = y + dy;
            if (nx < 0 || ny < 0 || nx >= bw || ny >= bh) continue;
            int k = ny * bw + nx;
            if (!lab[k] && lit(k)) { lab[k] = id; queue[tail++] = k; }
          }
      }
      blobs.push_back(b);
    }
    long minArea = max(4L, (long)n / 2000);
    int t = -1, h1 = 0, h2 = 0;
    for (int i = 0; i < (int)blobs.size(); i++) {
      if (blobs[i].n < minArea) continue;
      int hh = blobs[i].y1 - blobs[i].y0 + 1;
      if (hh > h1) { h2 = h1; h1 = hh; t = i; }
      else if (hh > h2) h2 = hh;
    }
    if (t >= 0 && h2 > 0) {
      const Blob& s = blobs[t];
      int tw = s.x1 - s.x0 + 1, th = s.y1 - s.y0 + 1;
      bool atEnd = s.x0 <= bw / 10 || bw - 1 - s.x1 <= bw / 10;
      if (th * 5 >= h2 * 7 && atEnd && tw * 2 < bw && tw * 2 >= th && tw <= th * 2) {
        // Blank other shapes that stick out of the symbol's box (and the
        // faint edge pixels around them).
        for (int y = s.y0; y <= s.y1; y++)
          for (int x = s.x0; x <= s.x1; x++) {
            uint16_t id = lab[y * bw + x];
            if (!id || id == t + 1) continue;
            const Blob& o = blobs[id - 1];
            if (o.x0 >= s.x0 && o.x1 <= s.x1 && o.y0 >= s.y0 && o.y1 <= s.y1) continue;
            for (int dy = -1; dy <= 1; dy++)
              for (int dx = -1; dx <= 1; dx++) {
                int nx = x + dx, ny = y + dy;
                if (nx < 0 || ny < 0 || nx >= bw || ny >= bh || lab[ny * bw + nx] == t + 1) continue;
                px[(minY + ny) * w + minX + nx] = 0;
              }
          }
        found = litBox(px, w, minX + s.x0, minX + s.x1, minY + s.y0, minY + s.y1, sx0, sx1, sy0, sy1);
      }
    }
  }
  if (lab) free(lab);
  if (queue) free(queue);
  return found;
}

// Make a logo work on black LEDs, in place on the full-size image:
//  1. If the corners are white, it has a solid white background: blacken the
//     white connected to the edges (white inside the logo stays).
//  2. Crop to the pixels that will actually light up.
//  3. Logos are often a symbol next to a wordmark (Air Canada's roundel +
//     "AIR CANADA"). The words are unreadable at 32 px, so keep just the
//     symbol (on either side) and let it fill the box.
//  4. Brighten dim colours.
// Returns false for a wide wordmark with no symbol (WestJet, American...):
// at 32 px that's an unreadable strip, so the caller makes a badge instead,
// in the logo's own colour (*brand).
static bool trimAndShrink(uint16_t* px, int w, int h, uint16_t* out, uint16_t* brand) {
  int corners = nearWhite(px[0]) + nearWhite(px[w - 1]) + nearWhite(px[(h - 1) * w]) +
                nearWhite(px[h * w - 1]);
  if (corners >= 3) {
    // Flood fill from every white edge pixel, 4-connected.
    uint32_t* queue = (uint32_t*)bigMalloc(w * h * sizeof(uint32_t));
    if (queue) {
      int head = 0, tail = 0;
      auto push = [&](int i) {
        if (nearWhite(px[i])) {
          px[i] = 0;
          queue[tail++] = (uint32_t)i;
        }
      };
      for (int x = 0; x < w; x++) { push(x); push((h - 1) * w + x); }
      for (int y = 0; y < h; y++) { push(y * w); push(y * w + w - 1); }
      while (head < tail) {
        int i = queue[head++], x = i % w, y = i / w;
        if (x > 0) push(i - 1);
        if (x < w - 1) push(i + 1);
        if (y > 0) push(i - w);
        if (y < h - 1) push(i + w);
      }
      free(queue);
    }
  }

  int minX = w, minY = h, maxX = -1, maxY = -1;
  long rs = 0, gs = 0, bs = 0, n = 0;
  for (int y = 0; y < h; y++)
    for (int x = 0; x < w; x++)
      if (!tooDark(px[y * w + x])) {
        minX = min(minX, x); maxX = max(maxX, x);
        minY = min(minY, y); maxY = max(maxY, y);
        int r, g, b;
        unpack(px[y * w + x], r, g, b);
        rs += r; gs += g; bs += b; n++;
      }
  if (maxX < 0) {  // nothing visible: show it as is
    shrink(px, w, 0, 0, w, h, out);
    return true;
  }
  if (brand) *brand = (uint16_t)(((rs / n) << 11) | ((gs / n) << 5) | (bs / n));

  int bw = maxX - minX + 1, bh = maxY - minY + 1;
  if (bw > bh * 2) {
    int sx0, sx1, sy0, sy1;
    if (findSymbolColour(px, w, minX, maxX, minY, maxY, false, sx0, sx1, sy0, sy1) ||
        findSymbolColour(px, w, minX, maxX, minY, maxY, true, sx0, sx1, sy0, sy1) ||
        findSymbolBlobs(px, w, minX, maxX, minY, maxY, sx0, sx1, sy0, sy1) ||
        findSymbol(px, w, minX, maxX, minY, maxY, false, sx0, sx1, sy0, sy1) ||
        findSymbol(px, w, minX, maxX, minY, maxY, true, sx0, sx1, sy0, sy1)) {
      minX = sx0; minY = sy0;
      bw = sx1 - sx0 + 1; bh = sy1 - sy0 + 1;
    } else if (bw * 2 > bh * 5) {
      return false;  // wordmark only
    }
  }
  shrink(px, w, minX, minY, bw, bh, out);
  brighten(out);
  return true;
}

// A 32x32 badge: the airline code on a rounded square in the brand colour.
static void makeBadge(const String& code, uint16_t brand, uint16_t* out) {
  int r, g, b;
  unpack(brand, r, g, b);
  // Normalise to a solid mid-bright colour, so pale and dark brands both work.
  float peak = max(max(r / 31.0f, g / 63.0f), b / 31.0f);
  float k = peak > 0.01f ? 0.8f / peak : 0;
  r = min(31, (int)(r * k)); g = min(63, (int)(g * k)); b = min(31, (int)(b * k));
  uint16_t bg = (uint16_t)((r << 11) | (g << 5) | b);
  float luma = 0.299f * r / 31 + 0.587f * g / 63 + 0.114f * b / 31;
  uint16_t fg = luma > 0.6f ? 0x0000 : 0xFFFF;

  GFXcanvas16 c(LOGO_SIZE, LOGO_SIZE);
  if (!c.getBuffer()) { memset(out, 0, LOGO_BYTES); return; }
  c.fillScreen(0);
  c.fillRoundRect(0, 0, LOGO_SIZE, LOGO_SIZE, 5, bg);
  c.setTextWrap(false);
  c.setTextColor(fg);
  uint8_t size = code.length() <= 2 ? 2 : 1;
  int tw = code.length() * 6 * size - size;
  c.setTextSize(size);
  c.setCursor((LOGO_SIZE - tw) / 2, size == 2 ? 9 : 12);
  c.print(code);
  memcpy(out, c.getBuffer(), LOGO_BYTES);
}

static bool decodePng(uint8_t* data, size_t len, uint16_t* out, bool* wordmark, uint16_t* brand) {
  // The PNG decoder object is ~40 KB: keep it off the internal heap, which
  // the LED driver and TLS need.
  void* mem = bigMalloc(sizeof(PNG));
  if (!mem) return false;
  PNG* png = new (mem) PNG();
  bool ok = false;
  if (pngOpen(*png, data, (int)len, 0) == PNG_SUCCESS) {
    int w = png->getWidth(), h = png->getHeight();
    if (w > 0 && h > 0 && w <= MAX_SRC && h <= MAX_SRC && (long)w * h <= MAX_SRC_PIXELS) {
      DecodeCtx ctx{(uint16_t*)bigMalloc(w * h * 2), (uint8_t*)bigMalloc(w * h), w, h};
      if (ctx.full && ctx.alpha) {
        gDecodingPng = png;
        ok = png->decode(&ctx, 0) == PNG_SUCCESS;
        gDecodingPng = nullptr;
        if (ok) {
          lightenDarkLogo(ctx.full, ctx.alpha, w * h);
          *wordmark = !trimAndShrink(ctx.full, w, h, out, brand);
        }
      }
      if (ctx.full) free(ctx.full);
      if (ctx.alpha) free(ctx.alpha);
    } else {
      Serial.printf("[logos] image %dx%d too big\n", w, h);
    }
    png->close();
  }
  png->~PNG();
  free(mem);
  return ok;
}

// Where logos come from, best first. Square ones fit the 32x32 spot best.
struct LogoSource {
  const char* name;
  const char* url;
};
static const LogoSource SOURCES[] = {
    {"square", "https://pics.avs.io/al_square/200/200/{IATA}.png"},
    {"kiwi", "https://images.kiwi.com/airlines/128/{IATA}.png"},
    {"wide", "https://pics.avs.io/400/80/{IATA}.png"},
};
static const int NUM_SOURCES = sizeof(SOURCES) / sizeof(SOURCES[0]);

int logoSourceCount() { return NUM_SOURCES + (settings.logoUrl.length() ? 1 : 0); }

const char* logoSourceName(int i) {
  if (settings.logoUrl.length()) {
    if (i == 0) return "custom";
    i--;
  }
  return i >= 0 && i < NUM_SOURCES ? SOURCES[i].name : "";
}

static String sourceUrl(int i) {
  if (settings.logoUrl.length()) {
    if (i == 0) return settings.logoUrl;
    i--;
  }
  return i >= 0 && i < NUM_SOURCES ? String(SOURCES[i].url) : String("");
}

LogoResult logoFetchFrom(int source, const String& iataIn, const String& icaoIn, uint16_t* out) {
  String iata = norm(iataIn), icao = norm(icaoIn);
  String url = sourceUrl(source);
  if (url.isEmpty()) return LOGO_NONE;
  if (url.indexOf("{IATA}") >= 0) {
    if (iata.isEmpty()) return LOGO_NONE;
    url.replace("{IATA}", iata);
  }
  if (url.indexOf("{ICAO}") >= 0) {
    if (icao.isEmpty()) return LOGO_NONE;
    url.replace("{ICAO}", icao);
  }
  uint8_t* data;
  size_t len;
  // No redirects: Kiwi redirects unknown airlines to a generic plane image.
  int code = httpGetBytes(url, &data, &len, 96 * 1024, false);
  if (code != 200) {
    Serial.printf("[logos] %s -> HTTP %d\n", url.c_str(), code);
    return LOGO_NONE;
  }
  bool wordmark = false;
  uint16_t brand = 0;
  bool ok = decodePng(data, len, out, &wordmark, &brand);
  free(data);
  if (ok && wordmark) makeBadge(iata.length() ? iata : icao, brand, out);
  Serial.printf("[logos] %s %s\n", url.c_str(),
                !ok ? "not a PNG we can read" : wordmark ? "wordmark only: made a badge" : "ok");
  return !ok ? LOGO_NONE : wordmark ? LOGO_BADGE : LOGO_OK;
}

// Try each source in order; take the first real logo. A badge (from a
// wordmark-only logo) is kept only if no source has anything better.
static bool download(const String& iata, const String& icao, uint16_t* out) {
  static uint16_t tmp[LOGO_SIZE * LOGO_SIZE];
  bool haveBadge = false;
  for (int i = 0; i < logoSourceCount(); i++) {
    LogoResult r = logoFetchFrom(i, iata, icao, tmp);
    if (r == LOGO_OK) {
      memcpy(out, tmp, LOGO_BYTES);
      return true;
    }
    if (r == LOGO_BADGE && !haveBadge) {
      memcpy(out, tmp, LOGO_BYTES);
      haveBadge = true;
    }
  }
  return haveBadge;
}

// ---------------------------------------------------------------------------
// Bulk download of common airlines, a few seconds at a time from the main loop
// ---------------------------------------------------------------------------

// Airlines seen over and around Ottawa: Canadian, US, cargo, and the
// transatlantic / polar / southbound carriers.
static const char* const COMMON[] = {
    // Canada
    "AC", "RV", "QK", "WS", "WR", "PD", "TS", "F8", "PB", "5T", "4N", "MO", "8P", "YN", "3H", "9M", "W8",
    // US
    "AA", "UA", "DL", "B6", "WN", "AS", "NK", "F9", "G4", "SY", "MX", "XP", "HA",
    "OO", "YX", "9E", "MQ", "OH", "PT", "ZW", "YV", "G7", "C5", "QX",
    // Cargo
    "FX", "5X", "5Y", "K4", "GB", "PO", "M6", "D0", "QY", "3S", "CV", "KZ", "CK", "NC",
    // Europe
    "BA", "VS", "LH", "LX", "OS", "SN", "EW", "DE", "4Y", "WK", "AF", "KL", "IB", "UX", "EI", "FI",
    "SK", "AY", "DY", "TP", "LO", "AZ", "TK", "JU", "BY", "SS", "LY", "AT",
    // Middle East and Africa
    "EK", "QR", "EY", "SV", "MS", "ET", "RJ",
    // Asia
    "AI", "CX", "JL", "NH", "KE", "OZ", "CI", "BR", "CA", "MU", "CZ", "HU", "SQ", "PR",
    // Latin America and Caribbean
    "AM", "Y4", "CM", "AV", "LA", "BW", "UP", "CU",
};
static const int NUM_COMMON = sizeof(COMMON) / sizeof(COMMON[0]);
static int queuePos = -1;  // -1: not running
static int queueGot = 0;
static uint32_t queueNext = 0;

void logoPrefetchStart() {
  queuePos = 0;
  queueGot = 0;
  queueNext = 0;
}

void logoPrefetchStatus(int& done, int& total, int& got, bool& running) {
  running = queuePos >= 0;
  total = NUM_COMMON;
  done = running ? queuePos : 0;
  got = queueGot;
}

void logosLoop() {
  if (queuePos < 0 || millis() < queueNext || !fsOk) return;
  if (queuePos >= NUM_COMMON) {
    Serial.printf("[logos] common airlines done: %d new\n", queueGot);
    queuePos = -1;
    return;
  }
  String code = COMMON[queuePos++];
  if (!LittleFS.exists(logoPath(code))) {
    static uint16_t px[LOGO_SIZE * LOGO_SIZE];
    if (download(code, "", px) && logoSave(code, px)) queueGot++;
    queueNext = millis() + 300;  // breathe between downloads so the display keeps up
  }
}

// ---------------------------------------------------------------------------

const uint16_t* logoGet(const String& iataIn, const String& icaoIn, bool allowFetch) {
  String iata = norm(iataIn), icao = norm(icaoIn);
  String key = iata.length() ? iata : icao;
  if (key.isEmpty()) return nullptr;

  if (uint16_t* p = ramFind(key)) return p;

  static uint16_t tmp[LOGO_SIZE * LOGO_SIZE];
  // An uploaded logo may be stored under either code.
  if (fileLoad(iata, tmp) || fileLoad(icao, tmp)) return ramPut(key, tmp);

  if (!allowFetch || failedRecently(key)) return nullptr;
  if (download(iata, icao, tmp)) {
    logoSave(key, tmp);
    return ramPut(key, tmp);
  }
  markFailed(key);
  return nullptr;
}
