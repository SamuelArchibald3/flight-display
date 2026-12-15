#include "cities.h"

#include "flights.h"

// Put in the firmware by board_build.embed_files; see tools/make_cities.py.
extern const uint8_t citiesStart[] asm("_binary_assets_cities_bin_start");
extern const uint8_t citiesEnd[] asm("_binary_assets_cities_bin_end");

String nearestCity(float lat, float lon, float& km) {
  const uint8_t* best = nullptr;
  float bestD = 0, bestLat = 0, bestLon = 0;
  const float shrink = cosf(lat * (float)M_PI / 180);  // a degree east is shorter than one north
  for (const uint8_t* p = citiesStart; p + 5 <= citiesEnd; p += 5 + p[4]) {
    int16_t c[2];
    memcpy(c, p, 4);
    float cLat = c[0] / 100.0f, cLon = c[1] / 100.0f;
    float dy = cLat - lat, dx = fabsf(cLon - lon);
    if (dx > 180) dx = 360 - dx;
    dx *= shrink;
    float d = dx * dx + dy * dy;
    if (best && d >= bestD) continue;
    best = p;
    bestD = d;
    bestLat = cLat;
    bestLon = cLon;
  }
  if (!best) return "";
  km = distanceKm(lat, lon, bestLat, bestLon);
  String name;
  name.concat((const char*)best + 5, best[4]);
  return name;
}
