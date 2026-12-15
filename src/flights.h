#pragma once
#include <Arduino.h>

#include <vector>

#include "settings.h"

struct Aircraft {
  String hex;       // ICAO 24-bit transponder address, e.g. "c05f2a"
  String callsign;  // e.g. "ACA123" (may be empty)
  String reg;       // registration, e.g. "C-FGKZ" (may be empty)
  String type;      // ICAO type code, e.g. "A320" (may be empty)
  String category;  // ADS-B emitter category, e.g. "A3" (may be empty)
  AircraftClass cls = CLS_OTHER;
  int altFt = 0;
  int speedKt = 0;
  int vrFpm = 0;       // vertical rate, ft/min (+ climbing)
  int trackDeg = -1;   // direction of travel, -1 if unknown
  float lat = 0, lon = 0;
  float distKm = 0;
  float bearingDeg = 0;  // direction from home to the plane
};

struct Route {
  bool known = false;
  String airline;      // "Air Canada"
  String airlineIata;  // "AC" (may be empty)
  String airlineIcao;  // "ACA" (may be empty)
  String flightNumber; // airline-style number, "AC345" (may be empty)
  String originCode;   // IATA if available, otherwise ICAO: "YOW"
  String originCity;   // "Ottawa"
  String destCode;
  String destCity;
};

// Fetch planes around settings.lat/lon, filtered by radius, altitude, speed
// and aircraft class, sorted closest first. filteredOut (optional) gets the
// number of planes inside the radius that the filters removed. Returns false
// on a network or parse error.
bool fetchNearby(std::vector<Aircraft>& out, int* filteredOut = nullptr);

// Look up origin/destination for a callsign. Results (including "unknown")
// are cached, so calling this every poll is cheap.
Route lookupRoute(const String& callsign);

// Cache only: true (and fills r) if the route for this callsign is already
// known or known-to-be-unknown. Never touches the network.
bool peekRoute(const String& callsign, Route& r);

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
