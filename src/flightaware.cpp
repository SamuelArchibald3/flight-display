#include "flightaware.h"

#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <WiFiClientSecure.h>
#include <time.h>

#include <vector>

#include "config.h"
#include "flights.h"
#include "settings.h"

String gFaError;

static const uint32_t MINUTE_MS = 60000;

// The key is worth money, so unlike the free sites, check the certificate.
extern const uint8_t caBundle[] asm("_binary_x509_crt_bundle_start");

static FaInfo info;
static bool have = false, asked = false, rejected = false;
static int identAt = 0;
static uint32_t lastMs = 0, waitMs = 0;
static String key;  // the one the state above is about

void faReset() {
  info = FaInfo();
  have = asked = false;
  identAt = 0;
}

const FaInfo* faFlight() { return have && key.length() ? &info : nullptr; }

// ---- Checks made this month, kept across restarts --------------------------

static int thisMonth() {
  time_t now = time(nullptr);
  struct tm t;
  localtime_r(&now, &t);
  return t.tm_year * 12 + t.tm_mon;
}

static int countCheck(bool add) {
  static int month = -1, used = 0;
  Preferences prefs;
  if (month < 0) {
    prefs.begin("flightaware", false);
    month = prefs.getInt("month", 0);
    used = prefs.getInt("used", 0);
    prefs.end();
  }
  if (month != thisMonth()) {
    if (!add) return 0;
    month = thisMonth();
    used = 0;
  }
  if (add) {
    used++;
    prefs.begin("flightaware", false);
    prefs.putInt("month", month);
    prefs.putInt("used", used);
    prefs.end();
  }
  return used;
}

int faUsed() { return countCheck(false); }

// ---- The request -----------------------------------------------------------

static String isoTime(time_t t) {
  struct tm u;
  gmtime_r(&t, &u);
  char b[24];
  strftime(b, sizeof(b), "%Y-%m-%dT%H:%M:%SZ", &u);
  return b;
}

static int64_t when(JsonObject o, const char* a, const char* b = nullptr) {
  int64_t t = isoToEpoch(o[a] | "");
  return t || !b ? t : isoToEpoch(o[b] | "");
}

static FaInfo parseFlight(JsonObject o) {
  FaInfo f;
  f.id = o["fa_flight_id"] | "";
  f.atc = o["atc_ident"] | "";
  f.schedOut = when(o, "scheduled_out", "scheduled_off");
  f.out = when(o, "estimated_out", "estimated_off");
  if (!f.out) f.out = f.schedOut;
  f.off = when(o, "actual_off");
  f.on = when(o, "estimated_on", "scheduled_on");
  f.landed = when(o, "actual_on", "actual_in");
  f.cancelled = o["cancelled"] | false;
  f.diverted = o["diverted"] | false;
  f.ident = o["ident"] | "";
  f.reg = o["registration"] | "";
  f.type = o["aircraft_type"] | "";
  f.operatorIata = o["operator_iata"] | "";
  f.operatorIcao = o["operator_icao"] | "";
  f.fromCode = o["origin"]["code_iata"] | (o["origin"]["code"] | "");
  f.fromCity = asciiFold(o["origin"]["city"] | "");
  f.toCode = o["destination"]["code_iata"] | (o["destination"]["code"] | "");
  f.toCity = asciiFold(o["destination"]["city"] | "");
  f.distKm = lroundf((o["route_distance"] | 0) * 1.609344f);  // miles
  return f;
}

static int request(const String& ident, time_t now, std::vector<FaInfo>& out) {
  WiFiClientSecure client;
  client.setCACertBundle(caBundle);
  HTTPClient http;
  http.setTimeout(8000);
  http.setConnectTimeout(6000);
  // max_pages=1: one page is one paid check.
  String url = "https://aeroapi.flightaware.com/aeroapi/flights/" + ident + "?max_pages=1&start=" +
               isoTime(now - 36 * 3600) + "&end=" + isoTime(now + 47 * 3600);
  if (splitFlight(ident.c_str()).airline.size()) url += "&ident_type=designator";
  if (!http.begin(client, url)) return -1;
  http.setUserAgent(HTTP_USER_AGENT);
  http.addHeader("x-apikey", key);
  int code = http.GET();
  if (code == 200) {
    JsonDocument filter, doc;
    JsonObject f = filter["flights"].add<JsonObject>();
    for (const char* k : {"fa_flight_id", "atc_ident", "scheduled_out", "scheduled_off", "estimated_out",
                          "estimated_off", "actual_off", "estimated_on", "scheduled_on", "actual_on", "actual_in",
                          "cancelled", "diverted", "ident", "registration", "aircraft_type", "operator_iata",
                          "operator_icao", "route_distance"})
      f[k] = true;
    for (const char* end : {"origin", "destination"})
      for (const char* k : {"code", "code_iata", "city"}) f[end][k] = true;
    if (deserializeJson(doc, http.getString(), DeserializationOption::Filter(filter))) code = -2;
    for (JsonObject o : doc["flights"].as<JsonArray>()) out.push_back(parseFlight(o));
  }
  http.end();
  return code;
}

void faPoll(const String& idents, bool tracking) {
  if (key != settings.faKey) {
    key = settings.faKey;
    gFaError = "";
    rejected = false;
    faReset();
  }
  if (key.isEmpty() || rejected) return;
  uint32_t wait = tracking ? min(waitMs, 5 * MINUTE_MS) : waitMs;
  if (asked && millis() - lastMs < wait) return;
  time_t now = time(nullptr);
  if (now < 1700000000) return;  // clock not set yet
  if (faUsed() >= FA_MONTHLY_LIMIT) {
    gFaError = "This month's checks are used up.";
    return;
  }

  // The next of the idents to try.
  int start = 0;
  for (int i = 0; i < identAt; i++) start = idents.indexOf(',', start) + 1;
  int comma = idents.indexOf(',', start);
  String ident = idents.substring(start, comma < 0 ? idents.length() : comma);

  countCheck(true);  // before asking: a reply that gets lost still costs
  std::vector<FaInfo> found;
  int code = request(ident, now, found);
  asked = true;
  lastMs = millis();
  Serial.printf("[flightaware] %s: %d, %u flights, %d checks this month\n", ident.c_str(), code,
                (unsigned)found.size(), faUsed());

  waitMs = 15 * MINUTE_MS;
  if (code == 401 || code == 403) {
    rejected = true;
    gFaError = "FlightAware didn't accept the key.";
    return;
  }
  if (code == 429) {
    gFaError = "FlightAware says that's too many checks for now.";
    return;
  }
  if (code != 200 && code != 404) {
    gFaError = "Couldn't get an answer from FlightAware.";
    return;
  }
  gFaError = "";

  if (found.empty()) {
    bool more = comma >= 0;
    identAt = more ? identAt + 1 : 0;
    waitMs = more ? 0 : 60 * MINUTE_MS;
    return;
  }
  std::vector<FaFlight> flights(found.begin(), found.end());
  int i = pickFlight(flights, now, have ? info.id : std::string(), tracking);
  if (i >= 0) {
    info = found[i];
    have = true;
  } else if (!tracking) {
    have = false;
  }
  waitMs = checkAgainMin(i >= 0 ? &flights[i] : nullptr, now) * MINUTE_MS;
}
