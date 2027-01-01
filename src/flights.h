#pragma once
#include <Arduino.h>

#include <vector>

#include "flight_kind.h"
#include "settings.h"

struct Aircraft {
  String hex;       // ICAO 24-bit transponder address, e.g. "c05f2a"
  String callsign;  // e.g. "ACA123" (may be empty)
  String reg;       // registration, e.g. "C-FGKZ" (may be empty)
  String type;      // ICAO type code, e.g. "A320" (may be empty)
  String category;  // ADS-B emitter category, e.g. "A3" (may be empty)
  AircraftClass cls = CLS_OTHER;
  FlightKind kind = KIND_PRIVATE;
  int altFt = 0;
  int speedKt = 0;
  int vrFpm = 0;       // vertical rate, ft/min (+ climbing)
  int trackDeg = -1;   // direction of travel, -1 if unknown
  int headingDeg = -1; // where the nose points (wind makes it differ), -1 if unknown
  float lat = 0, lon = 0;
  float distKm = 0;
  float bearingDeg = 0;  // direction from home to the plane
  bool onGround = false;

  // Only set on the followed flight (follow.cpp).
  int toGoKm = -1;  // to its destination, -1 if unknown
  int etaMin = -1;  // minutes until landing, -1 if unknown
  int lostMin = 0;  // minutes since anyone received it
  bool landed = false;
  bool estimated = false;  // no position: only FlightAware knows of it
  float progress = -1;   // 0 at the origin to 1 at the destination, -1 if unknown
  String doing, where;   // "Flying over", "Sudbury"
};

struct Route {
  bool known = false;
  String airline;      // "Air Canada"
  String airlineIata;  // "AC" (may be empty)
  String airlineIcao;  // "ACA" (may be empty)
  String flightNumber; // as FlightAware writes it, "ACA345" (may be empty)
  String originCode;   // IATA if available, otherwise ICAO: "YOW"
  String originCity;   // "Ottawa"
  String destCode;
  String destCity;
  bool hasDestPos = false;
  float destLat = 0, destLon = 0;
  bool hasOriginPos = false;
  float originLat = 0, originLon = 0;
};

// Fetch planes around settings.lat/lon, filtered by radius, altitude, speed,
// and kind of flight, sorted closest first. filteredOut (optional) gets the
// number of planes inside the radius that the filters removed. Returns false
// on a network or parse error.
bool fetchNearby(std::vector<Aircraft>& out, int* filteredOut = nullptr);

// Fetch planes by callsign (comma separated), wherever they are. Unfiltered,
// and includes planes on the ground. Returns false on a network or parse error.
bool fetchCallsigns(const String& callsigns, std::vector<Aircraft>& out);

// "AC" -> "ACA", or "" if nobody uses that code. Returns false if the lookup failed.
bool airlineIcao(const String& iata, String& icao);

float distanceKm(float lat1, float lon1, float lat2, float lon2);
float bearingTo(float lat1, float lon1, float lat2, float lon2);

// Look up origin/destination for a callsign. Results (including "unknown")
// are cached, so calling this every poll is cheap. With a plane, a route that
// it can't be flying from where it is comes back as unknown, with the airline.
Route lookupRoute(const String& callsign, const Aircraft* plane = nullptr);

// Cache only: true (and fills r) if the route for this callsign is already
// known or known-to-be-unknown. Never touches the network.
bool peekRoute(const String& callsign, Route& r, const Aircraft* plane = nullptr);

// Fills in a type that the feed didn't have. Remembered, so calling this every
// poll is cheap. True if it had to go to the network.
bool findMissingType(Aircraft& a);

// Downloads the types of Canadian airliners once a day. They replace the feed's,
// which can be wrong for months after a registration is reused.
void registryLoop();

// Compass point ("N", "NE", ...) for a bearing in degrees.
const char* compassPoint(float bearingDeg);

// Short name of an aircraft class: "airliner", "small", ...
const char* className(AircraftClass c);

// Replace accented UTF-8 letters with plain ASCII (Montréal -> Montreal) and
// drop anything else the built-in LED font can't draw.
String asciiFold(const String& s);

// Large buffers go in PSRAM when the board has it (the simulator doesn't).
inline void* bigMalloc(size_t n) { return psramFound() ? ps_malloc(n) : malloc(n); }
inline void* bigRealloc(void* p, size_t n) { return psramFound() ? ps_realloc(p, n) : realloc(p, n); }

// GET a URL over HTTPS into a byte buffer allocated with bigMalloc (caller
// frees with free()). Returns the HTTP status or a negative number on failure.
// With followRedirects false, a redirect comes back as its 3xx status (some
// logo sites redirect unknown airlines to a placeholder image).
int httpGetBytes(const String& url, uint8_t** data, size_t* len, size_t maxLen,
                 bool followRedirects = true);
