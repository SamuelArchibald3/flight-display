#include "flights.h"

#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>

#include <algorithm>
#include <cmath>

#include "config.h"
#include "types.h"

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

static float toRad(float d) { return d * (float)M_PI / 180.0f; }

float distanceKm(float lat1, float lon1, float lat2, float lon2) {
  const float R = 6371.0f;
  float dLat = toRad(lat2 - lat1);
  float dLon = toRad(lon2 - lon1);
  float a = sinf(dLat / 2) * sinf(dLat / 2) +
            cosf(toRad(lat1)) * cosf(toRad(lat2)) * sinf(dLon / 2) * sinf(dLon / 2);
  return 2 * R * atan2f(sqrtf(a), sqrtf(1 - a));
}

float bearingTo(float lat1, float lon1, float lat2, float lon2) {
  float y = sinf(toRad(lon2 - lon1)) * cosf(toRad(lat2));
  float x = cosf(toRad(lat1)) * sinf(toRad(lat2)) -
            sinf(toRad(lat1)) * cosf(toRad(lat2)) * cosf(toRad(lon2 - lon1));
  float b = atan2f(y, x) * 180.0f / (float)M_PI;
  return fmodf(b + 360.0f, 360.0f);
}

const char* className(AircraftClass c) {
  static const char* names[] = {"airliner", "small", "light", "heli", "other"};
  return c < CLS_COUNT ? names[c] : "other";
}

// ADS-B emitter category first; fall back to the type table for planes that
// don't send one (common with MLAT positions).
static AircraftClass classify(const String& category, const String& type) {
  if (category == "A3" || category == "A4" || category == "A5") return CLS_AIRLINER;
  if (category == "A2") return CLS_SMALL;
  if (category == "A1") return CLS_LIGHT;
  if (category == "A7") return CLS_HELI;
  if (const TypeInfo* t = lookupType(type)) return t->cls;
  return CLS_OTHER;
}

const char* compassPoint(float b) {
  static const char* pts[] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
  return pts[((int)((b + 22.5f) / 45.0f)) % 8];
}

String asciiFold(const String& s) {
  // Latin-1 supplement U+00C0..U+00FF (UTF-8 lead byte 0xC3) -> ASCII.
  static const char* fold =
      "AAAAAAACEEEEIIIIDNOOOOOxOUUUUYTs"
      "aaaaaaaceeeeiiiidnooooo/ouuuuyty";
  String out;
  out.reserve(s.length());
  for (size_t i = 0; i < s.length(); i++) {
    uint8_t c = (uint8_t)s[i];
    if (c < 0x80) {
      out += (char)c;
    } else if (c == 0xC3 && i + 1 < s.length()) {
      uint8_t n = (uint8_t)s[i + 1];
      if (n >= 0x80 && n <= 0xBF) out += fold[n - 0x80];
      i++;
    } else {
      // Skip the rest of any other multi-byte sequence.
      while (i + 1 < s.length() && ((uint8_t)s[i + 1] & 0xC0) == 0x80) i++;
    }
  }
  return out;
}

// GET a URL over HTTPS and parse the JSON body. Returns the HTTP status code,
// or a negative number on connection/parse failure.
static int httpGetJson(const String& url, JsonDocument& doc, JsonDocument* filter) {
  WiFiClientSecure client;
  // We only read public flight data, so skip certificate pinning: it keeps
  // the firmware working when these sites rotate certificates.
  client.setInsecure();

  HTTPClient http;
  // HTTP/1.1 (adsb.lol rejects 1.0 with "426 Upgrade Required"). Responses
  // may be chunked, so read the whole body with getString(), which decodes
  // chunking, then parse it.
  http.setTimeout(8000);
  http.setConnectTimeout(6000);
  if (!http.begin(client, url)) return -1;
  http.setUserAgent(HTTP_USER_AGENT);
  http.addHeader("Accept", "application/json");

  int code = http.GET();
  if (code == 200) {
    String body = http.getString();
    DeserializationError err =
        filter ? deserializeJson(doc, body, DeserializationOption::Filter(*filter))
               : deserializeJson(doc, body);
    if (err) {
      Serial.printf("[http] JSON error %s for %s\n", err.c_str(), url.c_str());
      code = -2;
    }
  }
  http.end();
  return code;
}

int httpGetBytes(const String& url, uint8_t** data, size_t* len, size_t maxLen,
                 bool followRedirects) {
  *data = nullptr;
  *len = 0;
  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  http.setTimeout(8000);
  http.setConnectTimeout(6000);
  http.setFollowRedirects(followRedirects ? HTTPC_STRICT_FOLLOW_REDIRECTS : HTTPC_DISABLE_FOLLOW_REDIRECTS);
  if (!http.begin(client, url)) return -1;
  http.setUserAgent(HTTP_USER_AGENT);
  int code = http.GET();
  if (code == 200) {
    // Read into a growing PSRAM buffer: works with and without Content-Length.
    size_t cap = http.getSize() > 0 ? (size_t)http.getSize() : 8192;
    if (cap > maxLen) cap = maxLen;
    uint8_t* buf = (uint8_t*)bigMalloc(cap);
    size_t n = 0;
    WiFiClient* stream = http.getStreamPtr();
    uint32_t deadline = millis() + 8000;
    while (buf && (http.connected() || stream->available()) && millis() < deadline) {
      int avail = stream->available();
      if (avail <= 0) { delay(2); continue; }
      if (n + avail > cap) {
        if (cap >= maxLen) { free(buf); buf = nullptr; code = -3; break; }  // too big
        size_t ncap = min(maxLen, max(cap * 2, n + (size_t)avail));
        uint8_t* nb = (uint8_t*)bigRealloc(buf, ncap);
        if (!nb) { free(buf); buf = nullptr; break; }
        buf = nb;
        cap = ncap;
      }
      n += stream->readBytes(buf + n, min((size_t)avail, cap - n));
      if (http.getSize() > 0 && n >= (size_t)http.getSize()) break;
    }
    if (buf && n > 0) {
      *data = buf;
      *len = n;
    } else {
      if (buf) free(buf);
      if (code == 200) code = -2;
    }
  }
  http.end();
  return code;
}

// ---------------------------------------------------------------------------
// Planes nearby. adsb.fi and adsb.lol are free, need no key and answer in the
// same format. adsb.lol allows only 500 requests a day, so it is the backup.
// ---------------------------------------------------------------------------

static int fetchAircraft(const String& fiPath, const String& lolPath, JsonDocument& doc) {
  JsonDocument filter;
  JsonObject f = filter["ac"].add<JsonObject>();
  for (const char* key : {"hex", "flight", "r", "t", "alt_baro", "alt_geom", "gs", "track", "true_heading",
                          "baro_rate", "geom_rate", "category", "dbFlags", "lat", "lon"})
    f[key] = true;

  // adsb.fi allows one request a second.
  static uint32_t lastMs = 0;
  uint32_t since = millis() - lastMs;
  if (lastMs && since < 1100) delay(1100 - since);
  int code = httpGetJson("https://opendata.adsb.fi/api/" + fiPath, doc, &filter);
  lastMs = millis();
  if (code == 200) return code;
  Serial.printf("[planes] adsb.fi failed: %d\n", code);
  code = httpGetJson("https://api.adsb.lol/v2/" + lolPath, doc, &filter);
  if (code != 200) Serial.printf("[planes] adsb.lol failed: %d\n", code);
  return code;
}

// False if the plane has no position or altitude.
static bool parseAircraft(JsonObject ac, Aircraft& a) {
  if (!ac["lat"].is<float>() || !ac["lon"].is<float>()) return false;
  // alt_baro is the string "ground" for planes on the ground.
  if (ac["alt_baro"].is<int>()) a.altFt = ac["alt_baro"].as<int>();
  else if (ac["alt_baro"].is<const char*>()) a.onGround = true;
  else if (ac["alt_geom"].is<int>()) a.altFt = ac["alt_geom"].as<int>();
  else return false;

  a.lat = ac["lat"];
  a.lon = ac["lon"];
  a.distKm = distanceKm(settings.lat, settings.lon, a.lat, a.lon);
  a.bearingDeg = bearingTo(settings.lat, settings.lon, a.lat, a.lon);
  a.speedKt = (int)(ac["gs"] | 0.0f);
  a.hex = ac["hex"] | "";
  a.callsign = ac["flight"] | "";
  a.callsign.trim();
  a.reg = ac["r"] | "";
  a.type = ac["t"] | "";
  a.category = ac["category"] | "";
  a.cls = classify(a.category, a.type);
  a.kind = flightKind(a.callsign.c_str(), a.type.c_str(), (ac["dbFlags"] | 0) & 1,  // bit 0: military
                      a.cls == CLS_HELI, a.cls == CLS_LIGHT);
  if (ac["baro_rate"].is<int>()) a.vrFpm = ac["baro_rate"].as<int>();
  else if (ac["geom_rate"].is<int>()) a.vrFpm = ac["geom_rate"].as<int>();
  if (ac["true_heading"].is<float>()) a.headingDeg = (int)lroundf(ac["true_heading"].as<float>()) % 360;
  if (ac["track"].is<float>()) a.trackDeg = (int)lroundf(ac["track"].as<float>()) % 360;
  else a.trackDeg = a.headingDeg;
  return true;
}

bool fetchNearby(std::vector<Aircraft>& out, int* filteredOut) {
  out.clear();
  int rejected = 0;

  // API radius is in nautical miles; ask a bit wider than needed, then
  // filter precisely by distance ourselves.
  int radiusNm = (int)ceilf(settings.radiusKm / 1.852f) + 1;
  radiusNm = constrain(radiusNm, 1, 250);
  JsonDocument doc;
  String lat(settings.lat, 4), lon(settings.lon, 4), nm(radiusNm);
  if (fetchAircraft("v3/lat/" + lat + "/lon/" + lon + "/dist/" + nm,
                    "point/" + lat + "/" + lon + "/" + nm, doc) != 200)
    return false;

  for (JsonObject ac : doc["ac"].as<JsonArray>()) {
    Aircraft a;
    if (!parseAircraft(ac, a) || a.onGround || a.distKm > settings.radiusKm) continue;
    // From here on, a skipped plane is in the area but filtered out.
    if (a.altFt < settings.minAltFt || a.altFt > settings.maxAltFt ||
        !(settings.kindMask & (1 << a.kind))) {
      rejected++;
      continue;
    }
    out.push_back(a);
  }

  if (filteredOut) *filteredOut = rejected;
  std::sort(out.begin(), out.end(),
            [](const Aircraft& a, const Aircraft& b) { return a.distKm < b.distKm; });
  return true;
}

bool fetchCallsigns(const String& callsigns, std::vector<Aircraft>& out) {
  out.clear();
  JsonDocument doc;
  if (fetchAircraft("v2/callsign/" + callsigns, "callsign/" + callsigns, doc) != 200) return false;
  for (JsonObject ac : doc["ac"].as<JsonArray>()) {
    Aircraft a;
    if (parseAircraft(ac, a)) out.push_back(a);
  }
  return true;
}

bool airlineIcao(const String& iata, String& icao) {
  JsonDocument doc;
  int code = httpGetJson("https://api.adsbdb.com/v0/airline/" + iata, doc, nullptr);
  icao = code == 200 ? doc["response"][0]["icao"] | "" : "";
  return code == 200 || code == 404;
}

// ---------------------------------------------------------------------------
// Routes (adsbdb.com), with a small cache
// ---------------------------------------------------------------------------

struct CacheEntry {
  String callsign;
  Route route;
  uint32_t fetchedAt = 0;
  uint32_t lastUsed = 0;
};

static const int CACHE_SIZE = 32;
static const uint32_t KNOWN_TTL_MS = 12UL * 60 * 60 * 1000;   // 12 h
static const uint32_t UNKNOWN_TTL_MS = 2UL * 60 * 60 * 1000;  // 2 h
static CacheEntry cache[CACHE_SIZE];

static CacheEntry* cacheFind(const String& cs) {
  uint32_t now = millis();
  for (auto& e : cache) {
    if (e.callsign != cs) continue;
    uint32_t ttl = e.route.known ? KNOWN_TTL_MS : UNKNOWN_TTL_MS;
    if (now - e.fetchedAt > ttl) return nullptr;
    e.lastUsed = now;
    return &e;
  }
  return nullptr;
}

static void cachePut(const String& cs, const Route& r) {
  CacheEntry* slot = &cache[0];
  for (auto& e : cache) {
    if (e.callsign == cs) { slot = &e; break; }
    if (e.lastUsed < slot->lastUsed) slot = &e;  // least recently used
  }
  slot->callsign = cs;
  slot->route = r;
  slot->fetchedAt = slot->lastUsed = millis();
}

static String airportCode(JsonObject ap) {
  String c = ap["iata_code"] | "";
  if (c.length() == 0) c = ap["icao_code"] | "";
  return c;
}

bool peekRoute(const String& callsign, Route& r) {
  if (CacheEntry* e = cacheFind(callsign)) {
    r = e->route;
    return true;
  }
  return false;
}

Route lookupRoute(const String& callsign) {
  Route r;
  if (callsign.length() < 3) return r;  // nothing useful to look up

  if (CacheEntry* e = cacheFind(callsign)) return e->route;

  JsonDocument doc;
  int code = httpGetJson("https://api.adsbdb.com/v0/callsign/" + callsign, doc, nullptr);

  if (code == 200) {
    JsonObject fr = doc["response"]["flightroute"];
    if (!fr.isNull()) {
      r.known = true;
      r.airline = asciiFold(fr["airline"]["name"] | "");
      r.airlineIata = fr["airline"]["iata"] | "";
      r.airlineIcao = fr["airline"]["icao"] | "";
      r.flightNumber = fr["callsign_iata"] | "";
      // Airlines adsbdb has the wrong name or 2-letter code for, mostly because
      // the 3-letter code used to belong to someone else. No 2-letter code
      // here means the logo sites have another airline's logo under it.
      static const char* fixes[][3] = {
          {"ROU", "AC", "Air Canada Rouge"}, {"WEN", "WS", "WestJet Encore"},
          {"FLE", "F8", "Flair Airlines"},   {"PVL", "PB", "PAL Airlines"},
          {"AKT", "5T", "Canadian North"},   {"TOR", "", "FlyGTA"},
          {"VXP", "XP", "Avelo Airlines"},   {"BMA", "", "BermudAir"},
          {"GXA", "", "GlobalX"},          {"JTL", "", "Jet Linx"},
          {"EAI", "EA", "Emerald Airlines"}, {"MAC", "3O", "Air Arabia Maroc"},
          {"DJT", "B0", "La Compagnie"},     {"CXI", "XR", "Corendon Airlines Europe"},
          {"SWU", "BQ", "SkyAlps"},          {"RPA", "YX", "Republic Airways"},
          {"ENY", "MQ", "Envoy Air"},        {"JIA", "OH", "PSA Airlines"},
          {"PDT", "PT", "Piedmont Airlines"}, {"LOG", "LM", "Loganair"}};
      for (auto& x : fixes) {
        if (r.airlineIcao != x[0]) continue;
        r.airlineIata = x[1];
        r.airline = x[2];
        r.flightNumber = String(x[1][0] ? x[1] : x[0]) + callsign.substring(3);
      }
      r.originCode = airportCode(fr["origin"]);
      r.originCity = asciiFold(fr["origin"]["municipality"] | "");
      r.destCode = airportCode(fr["destination"]);
      r.destCity = asciiFold(fr["destination"]["municipality"] | "");
      r.hasDestPos = fr["destination"]["latitude"].is<float>() && fr["destination"]["longitude"].is<float>();
      r.destLat = fr["destination"]["latitude"] | 0.0f;
      r.destLon = fr["destination"]["longitude"] | 0.0f;
      r.hasOriginPos = fr["origin"]["latitude"].is<float>() && fr["origin"]["longitude"].is<float>();
      r.originLat = fr["origin"]["latitude"] | 0.0f;
      r.originLon = fr["origin"]["longitude"] | 0.0f;
      if (r.originCode.isEmpty() || r.destCode.isEmpty()) r.known = false;
    }
    cachePut(callsign, r);
  } else if (code == 404) {
    // adsbdb answers 404 "unknown callsign" for private flights etc.
    cachePut(callsign, r);
  } else {
    // Rate limit or network trouble: don't cache, try again next poll.
    Serial.printf("[route] lookup failed for %s: %d\n", callsign.c_str(), code);
  }
  return r;
}
