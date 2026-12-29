// The web app at http://flightdisplay.local (or the device IP), plus the small
// JSON API it uses. The page itself lives in webapp.h.
//
//   GET  /                 the app
//   GET  /api/state        device info, settings, planes in range
//   GET  /api/recent       planes that flew over and have left, newest first
//   POST /api/settings     JSON with any subset of the settings keys
//   POST /api/pin          {"hex":"c05f2a","secs":60}  show one plane now
//   GET  /api/frame        what's on the LEDs: 128x64 RGB565, little-endian
//   GET  /api/logos        ["AC","WS",...] logos stored on the device
//   GET  /api/logo?code=AC 32x32 RGB565 logo
//   POST /api/logo         {"code":"AC","data":"<4096 hex chars>"}
//   POST /api/logo/delete  {"code":"AC"}     POST /api/logos/clear
//   GET  /api/logo/candidates?code=AC  each source's version, to pick from
//   POST /api/logos/prefetch           download common airlines in background
//   GET  /api/update       {"latest":"2.2","available":true}  asks GitHub
//   POST /api/update       install the latest release, then restart
//   POST /api/restart      POST /api/resetwifi
//   GET  /status           same as /api/state

#include "web.h"

#include <ArduinoJson.h>
#include <FS.h>
#include <LittleFS.h>
#include <WebServer.h>
#include <WiFi.h>
#include <WiFiManager.h>

#include "config.h"
#include "display.h"
#include "flightaware.h"
#include "follow.h"
#include "logos.h"
#include "ota.h"
#include "recent.h"
#include "settings.h"
#include "types.h"
#include "webapp.h"

static WebServer server(80);
static bool refreshRequested = false;

static void sendJson(JsonDocument& doc, int code = 200) {
  String out;
  serializeJson(doc, out);
  server.sendHeader("Cache-Control", "no-store");
  server.send(code, "application/json", out);
}

static void sendError(int code, const char* msg) {
  JsonDocument doc;
  doc["error"] = msg;
  sendJson(doc, code);
}

static bool readBody(JsonDocument& doc) {
  if (!server.hasArg("plain")) return false;
  return !deserializeJson(doc, server.arg("plain"));
}

// ---------------------------------------------------------------------------
// Settings <-> JSON
// ---------------------------------------------------------------------------

static void settingsToJson(JsonObject o) {
  const Settings& s = settings;
  o["lat"] = serialized(String(s.lat, 5));
  o["lon"] = serialized(String(s.lon, 5));
  o["radiusKm"] = s.radiusKm;
  o["minAltFt"] = s.minAltFt;
  o["maxAltFt"] = s.maxAltFt;
  o["kindMask"] = s.kindMask;
  o["hideNoRoute"] = s.hideNoRoute;
  o["follow"] = s.follow;
  o["recentMin"] = s.recentMin;
  o["maxPlanes"] = s.maxPlanes;
  o["secondsPerPlane"] = s.secondsPerPlane;
  o["animate"] = s.animate;
  o["theme"] = s.theme;
  o["metrics"] = s.metrics;
  o["logoUrl"] = s.logoUrl;
  o["altUnit"] = s.altUnit;
  o["speedUnit"] = s.speedUnit;
  o["vrUnit"] = s.vrUnit;
  o["distUnit"] = s.distUnit;
  o["brightDayPct"] = s.brightDayPct;
  o["brightNightPct"] = s.brightNightPct;
  o["nightStartHour"] = s.nightStartHour;
  o["nightEndHour"] = s.nightEndHour;
  o["nightMode"] = s.nightMode;
  o["screenOn"] = s.screenOn;
  o["tz"] = s.tz;
  o["clock24h"] = s.clock24h;
}

// Copy a key from JSON into a setting if present. Works for numbers, bools
// and Strings.
template <typename T>
static void take(JsonObject in, const char* key, T& field) {
  if (!in[key].isNull()) field = in[key].as<T>();
}

static void handleSettings() {
  JsonDocument doc;
  if (!readBody(doc)) return sendError(400, "expected JSON");
  JsonObject in = doc.as<JsonObject>();
  Settings& s = settings;
  String oldLogoUrl = s.logoUrl, oldTz = s.tz;

  take(in, "lat", s.lat);
  take(in, "lon", s.lon);
  take(in, "radiusKm", s.radiusKm);
  take(in, "minAltFt", s.minAltFt);
  take(in, "maxAltFt", s.maxAltFt);
  take(in, "kindMask", s.kindMask);
  take(in, "hideNoRoute", s.hideNoRoute);
  take(in, "follow", s.follow);
  take(in, "faKey", s.faKey);
  take(in, "recentMin", s.recentMin);
  take(in, "maxPlanes", s.maxPlanes);
  take(in, "secondsPerPlane", s.secondsPerPlane);
  take(in, "animate", s.animate);
  take(in, "theme", s.theme);
  take(in, "metrics", s.metrics);
  take(in, "logoUrl", s.logoUrl);
  take(in, "altUnit", s.altUnit);
  take(in, "speedUnit", s.speedUnit);
  take(in, "vrUnit", s.vrUnit);
  take(in, "distUnit", s.distUnit);
  take(in, "brightDayPct", s.brightDayPct);
  take(in, "brightNightPct", s.brightNightPct);
  take(in, "nightStartHour", s.nightStartHour);
  take(in, "nightEndHour", s.nightEndHour);
  take(in, "nightMode", s.nightMode);
  take(in, "screenOn", s.screenOn);
  take(in, "tz", s.tz);
  take(in, "clock24h", s.clock24h);

  settingsSanitize(s);
  settingsSave();

  if (s.tz != oldTz) {
    setenv("TZ", s.tz.c_str(), 1);
    tzset();
  }
  if (s.logoUrl != oldLogoUrl) logoForgetFailures();
  refreshRequested = true;

  JsonDocument out;
  settingsToJson(out["settings"].to<JsonObject>());
  sendJson(out);
}

// ---------------------------------------------------------------------------
// State
// ---------------------------------------------------------------------------

static void planeToJson(const Aircraft& a, const Route* r, JsonObject o) {
  o["hex"] = a.hex;
  o["cs"] = a.callsign;
  o["reg"] = a.reg;
  o["type"] = a.type;
  o["typeName"] = typeName(a.type);
  o["cls"] = className((AircraftClass)a.cls);
  o["alt"] = a.altFt;
  o["spd"] = a.speedKt;
  o["vr"] = a.vrFpm;
  o["trk"] = a.trackDeg;
  o["lat"] = serialized(String(a.lat, 4));
  o["lon"] = serialized(String(a.lon, 4));
  o["dist"] = serialized(String(a.distKm, 2));
  o["dir"] = compassPoint(a.bearingDeg);
  if (r) {
    JsonObject ro = o["route"].to<JsonObject>();
    ro["known"] = r->known;
    if (r->airlineIcao.length()) {  // known even for some flights with no route
      ro["airline"] = r->airline;
      ro["iata"] = r->airlineIata;
      ro["icao"] = r->airlineIcao;
      ro["fn"] = r->flightNumber;
      o["logo"] = logoHas(r->airlineIata, r->airlineIcao)
                      ? (r->airlineIata.length() ? r->airlineIata : r->airlineIcao)
                      : String("");
    }
    if (r->known) {
      ro["from"] = r->originCode;
      ro["fromCity"] = r->originCity;
      ro["to"] = r->destCode;
      ro["toCity"] = r->destCity;
    }
  }
}

static void handleState() {
  JsonDocument doc;
  JsonObject dev = doc["device"].to<JsonObject>();
  dev["name"] = MDNS_NAME;
  dev["version"] = FIRMWARE_VERSION;
  dev["updateError"] = gOtaError;
  dev["ip"] = WiFi.localIP().toString();
  dev["ssid"] = WiFi.SSID();
  dev["rssi"] = WiFi.RSSI();
  dev["uptimeS"] = millis() / 1000;
  dev["lastFetchSAgo"] = gLastFetchMs ? (long)((millis() - gLastFetchMs) / 1000) : -1;
  dev["fetchFails"] = gFetchFails;
  dev["freeHeap"] = ESP.getFreeHeap();
  dev["freePsram"] = ESP.getFreePsram();
  dev["fsUsedKb"] = (unsigned)(LittleFS.usedBytes() / 1024);
  dev["fsTotalKb"] = (unsigned)(LittleFS.totalBytes() / 1024);
  struct tm t;
  if (getLocalTime(&t, 0)) {
    char b[24];
    strftime(b, sizeof(b), "%Y-%m-%d %H:%M", &t);
    dev["localTime"] = b;
  }

  int qDone, qTotal, qGot;
  bool qRunning;
  logoPrefetchStatus(qDone, qTotal, qGot, qRunning);
  JsonObject lq = doc["logoDownload"].to<JsonObject>();
  lq["running"] = qRunning;
  lq["done"] = qDone;
  lq["total"] = qTotal;
  lq["got"] = qGot;

  doc["showing"] = gShowingHex;
  doc["sleeping"] = gSleeping;
  doc["filteredOut"] = gFilteredOut;
  doc["pinned"] = millis() < gPinUntil ? gPinHex : String("");

  settingsToJson(doc["settings"].to<JsonObject>());

  JsonArray arr = doc["planes"].to<JsonArray>();
  for (const Aircraft& a : gPlanes) {
    Route r;
    bool looked = peekRoute(a.callsign, r, &a);
    planeToJson(a, looked ? &r : nullptr, arr.add<JsonObject>());
  }

  static const char* followNames[] = {"", "waiting", "flying", "lost", "landed", "enroute"};
  JsonObject fo = doc["follow"].to<JsonObject>();
  fo["flight"] = settings.follow;
  fo["status"] = followNames[followStatus()];
  if (const Aircraft* a = followPlane()) {
    planeToJson(*a, &followRoute(), fo["plane"].to<JsonObject>());
    fo["toGoKm"] = a->toGoKm;
    fo["etaMin"] = a->etaMin;
    fo["lostMin"] = a->lostMin;
  } else if (const FaInfo* f = faFlight()) {  // not in the air yet
    fo["departs"] = f->out;
    fo["lateMin"] = f->schedOut ? (int)((f->out - f->schedOut) / 60) : 0;
    fo["cancelled"] = f->cancelled;
    fo["fromCity"] = f->fromCity;
    fo["toCity"] = f->toCity;
  }

  // Not the key itself: anyone on the Wi-Fi can read this.
  JsonObject fa = doc["flightaware"].to<JsonObject>();
  fa["hasKey"] = settings.faKey.length() > 0;
  fa["used"] = faUsed();
  fa["limit"] = FA_MONTHLY_LIMIT;
  fa["error"] = gFaError;
  sendJson(doc);
}

static void handleRecent() {
  JsonDocument doc;
  JsonArray arr = doc.to<JsonArray>();
  for (const RecentPlane* p : recentGone()) {
    JsonObject o = arr.add<JsonObject>();
    planeToJson(p->a, p->routeLooked ? &p->route : nullptr, o);
    o["agoS"] = (millis() - p->lastSeenMs) / 1000;
  }
  sendJson(doc);
}

// ---------------------------------------------------------------------------
// Actions
// ---------------------------------------------------------------------------

static void handlePin() {
  JsonDocument doc;
  if (!readBody(doc)) return sendError(400, "expected JSON");
  String hex = doc["hex"] | "";
  int secs = constrain((int)(doc["secs"] | 60), 5, 600);
  gPinHex = hex;
  gPinUntil = hex.length() ? millis() + secs * 1000UL : 0;
  gRedraw = true;
  JsonDocument out;
  out["ok"] = true;
  sendJson(out);
}

static void handleFrame() {
  const uint16_t* buf = displayFrame();
  if (!buf) return sendError(503, "display not ready");
  server.sendHeader("Cache-Control", "no-store");
  server.send_P(200, "application/octet-stream", (const char*)buf, SCREEN_W * SCREEN_H * 2);
}

static void handleLogoList() {
  JsonDocument doc;
  JsonArray arr = doc.to<JsonArray>();
  for (const String& c : logoList()) arr.add(c);
  sendJson(doc);
}

static void handleLogoGet() {
  String p = logoPath(server.arg("code"));
  File f = LittleFS.open(p, "r");
  if (!f || f.size() != LOGO_BYTES) {
    if (f) f.close();
    return sendError(404, "no logo");
  }
  static uint8_t buf[LOGO_BYTES];
  f.read(buf, LOGO_BYTES);
  f.close();
  server.sendHeader("Cache-Control", "no-cache");
  server.send_P(200, "application/octet-stream", (const char*)buf, LOGO_BYTES);
}

static int hexVal(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}

static void handleLogoPut() {
  JsonDocument doc;
  if (!readBody(doc)) return sendError(400, "expected JSON");
  String code = doc["code"] | "";
  const char* data = doc["data"] | "";
  if (code.isEmpty() || strlen(data) != LOGO_BYTES * 2) return sendError(400, "need code and 4096 hex chars");
  static uint8_t buf[LOGO_BYTES];
  for (int i = 0; i < LOGO_BYTES; i++) {
    int hi = hexVal(data[i * 2]), lo = hexVal(data[i * 2 + 1]);
    if (hi < 0 || lo < 0) return sendError(400, "bad hex");
    buf[i] = (uint8_t)(hi << 4 | lo);
  }
  if (!logoSave(code, (const uint16_t*)buf)) return sendError(500, "couldn't save");
  gRedraw = true;
  JsonDocument out;
  out["ok"] = true;
  sendJson(out);
}

static void handleLogoDelete() {
  JsonDocument doc;
  if (!readBody(doc)) return sendError(400, "expected JSON");
  logoDelete(doc["code"] | "");
  gRedraw = true;
  JsonDocument out;
  out["ok"] = true;
  sendJson(out);
}

static void handleLogoClear() {
  logoDeleteAll();
  gRedraw = true;
  JsonDocument out;
  out["ok"] = true;
  sendJson(out);
}

static void toHex(const uint16_t* px, String& out) {
  static const char* H = "0123456789abcdef";
  const uint8_t* b = (const uint8_t*)px;
  out.reserve(LOGO_BYTES * 2);
  for (int i = 0; i < LOGO_BYTES; i++) {
    out += H[b[i] >> 4];
    out += H[b[i] & 15];
  }
}

// Downloads every source's version of one airline's logo so the app can show
// them side by side. Takes a few seconds (one download per source).
static void handleLogoCandidates() {
  String code = server.arg("code");
  code.trim();
  code.toUpperCase();
  if (code.isEmpty() || code.length() > 3) return sendError(400, "need ?code=");
  JsonDocument doc;
  doc["code"] = code;
  JsonArray arr = doc["sources"].to<JsonArray>();
  static uint16_t px[LOGO_SIZE * LOGO_SIZE];
  for (int i = 0; i < logoSourceCount(); i++) {
    // 2-letter codes are IATA; 3-letter ones ICAO.
    LogoResult r = code.length() == 2 ? logoFetchFrom(i, code, "", px) : logoFetchFrom(i, "", code, px);
    if (r == LOGO_NONE) continue;
    JsonObject o = arr.add<JsonObject>();
    o["name"] = logoSourceName(i);
    o["badge"] = r == LOGO_BADGE;
    String hex;
    toHex(px, hex);
    o["data"] = hex;
  }
  sendJson(doc);
}

static void handlePrefetch() {
  logoPrefetchStart();
  JsonDocument out;
  out["ok"] = true;
  sendJson(out);
}

static void handleUpdateCheck() {
  String latest;
  if (!otaLatest(latest)) return sendError(502, "Couldn't check GitHub for updates");
  JsonDocument out;
  out["latest"] = latest;
  out["available"] = latest != FIRMWARE_VERSION;
  sendJson(out);
}

static void handleUpdateInstall() {
  otaRequest();
  JsonDocument out;
  out["ok"] = true;
  sendJson(out);
}

static void handleRestart() {
  server.send(200, "application/json", "{\"ok\":true}");
  delay(500);
  ESP.restart();
}

static void handleResetWifi() {
  server.send(200, "application/json", "{\"ok\":true}");
  delay(500);
  drawMessage("Wi-Fi reset", "restarting...");
  WiFiManager wm;
  wm.resetSettings();
  delay(500);
  ESP.restart();
}

static void handleApp() {
  server.sendHeader("Cache-Control", "no-cache");
  server.send_P(200, "text/html", WEBAPP_HTML);
}

void webBegin() {
  server.on("/", HTTP_GET, handleApp);
  server.on("/api/state", HTTP_GET, handleState);
  server.on("/status", HTTP_GET, handleState);
  server.on("/api/recent", HTTP_GET, handleRecent);
  server.on("/api/settings", HTTP_POST, handleSettings);
  server.on("/api/pin", HTTP_POST, handlePin);
  server.on("/api/frame", HTTP_GET, handleFrame);
  server.on("/api/logos", HTTP_GET, handleLogoList);
  server.on("/api/logo", HTTP_GET, handleLogoGet);
  server.on("/api/logo", HTTP_POST, handleLogoPut);
  server.on("/api/logo/delete", HTTP_POST, handleLogoDelete);
  server.on("/api/logos/clear", HTTP_POST, handleLogoClear);
  server.on("/api/logo/candidates", HTTP_GET, handleLogoCandidates);
  server.on("/api/logos/prefetch", HTTP_POST, handlePrefetch);
  server.on("/api/update", HTTP_GET, handleUpdateCheck);
  server.on("/api/update", HTTP_POST, handleUpdateInstall);
  server.on("/api/restart", HTTP_POST, handleRestart);
  server.on("/api/resetwifi", HTTP_POST, handleResetWifi);
  server.onNotFound([] { server.send(404, "text/plain", "Not found"); });
  server.begin();
}

void webLoop() { server.handleClient(); }

bool webConsumeRefresh() {
  bool r = refreshRequested;
  refreshRequested = false;
  return r;
}
