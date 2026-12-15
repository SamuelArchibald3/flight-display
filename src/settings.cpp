#include "settings.h"

#include "flight_kind.h"

#include <Preferences.h>

Settings settings;

static Preferences prefs;

void settingsSanitize(Settings& s) {
  s.lat = constrain(s.lat, -90.0f, 90.0f);
  s.lon = constrain(s.lon, -180.0f, 180.0f);
  s.radiusKm = constrain(s.radiusKm, 1.0f, 100.0f);
  s.minAltFt = constrain(s.minAltFt, 0, 60000);
  s.maxAltFt = constrain(s.maxAltFt, 0, 60000);
  s.minSpeedKt = constrain(s.minSpeedKt, 0, 1000);
  s.maxSpeedKt = constrain(s.maxSpeedKt, 0, 1000);
  s.kindMask &= 0x3F;
  s.recentMin = constrain(s.recentMin, (uint16_t)15, (uint16_t)720);
  s.maxPlanes = constrain(s.maxPlanes, (uint8_t)1, (uint8_t)5);
  s.secondsPerPlane = constrain(s.secondsPerPlane, (uint8_t)3, (uint8_t)60);
  s.layout = min(s.layout, (uint8_t)2);
  s.theme = min(s.theme, (uint8_t)2);
  s.altUnit = min(s.altUnit, (uint8_t)1);
  s.speedUnit = min(s.speedUnit, (uint8_t)2);
  s.vrUnit = min(s.vrUnit, (uint8_t)1);
  s.distUnit = min(s.distUnit, (uint8_t)1);
  s.brightDayPct = constrain(s.brightDayPct, (uint8_t)1, (uint8_t)100);
  s.brightNightPct = constrain(s.brightNightPct, (uint8_t)1, (uint8_t)100);
  s.nightStartHour = min(s.nightStartHour, (uint8_t)23);
  s.nightEndHour = min(s.nightEndHour, (uint8_t)23);
  s.nightMode = min(s.nightMode, (uint8_t)1);
  String follow;  // goes into URLs: letters and digits only
  for (char c : s.follow)
    if (isalnum((unsigned char)c) && follow.length() < 8) follow += (char)toupper((unsigned char)c);
  s.follow = follow;
  if (s.metrics.length() > 40) s.metrics = s.metrics.substring(0, 40);
  if (s.logoUrl.length() > 200) s.logoUrl = s.logoUrl.substring(0, 200);
  if (s.tz.length() == 0) s.tz = Settings().tz;
}

void settingsLoad() {
  Settings d;  // defaults
  // Read-write, so the namespace is created on first boot instead of logging
  // "nvs_open failed: NOT_FOUND".
  prefs.begin("flightdisp", false);
  if (!prefs.isKey("lat")) {
    // First boot: store the defaults so later reads don't log NOT_FOUND.
    prefs.end();
    settings = d;
    settingsSave();
    return;
  }
  Settings& s = settings;
  s.lat = prefs.getFloat("lat", d.lat);
  s.lon = prefs.getFloat("lon", d.lon);
  s.radiusKm = prefs.getFloat("radius", d.radiusKm);
  s.minAltFt = prefs.getInt("minalt", d.minAltFt);
  s.maxAltFt = prefs.getInt("maxalt", d.maxAltFt);
  s.minSpeedKt = prefs.getInt("minspd", d.minSpeedKt);
  s.maxSpeedKt = prefs.getInt("maxspd", d.maxSpeedKt);
  s.kindMask = prefs.getUChar("kinds", d.kindMask);
  if (prefs.isKey("cats")) s.kindMask = mergeOldFilters(prefs.getUChar("cats", 0x1F), s.kindMask);
  s.hideNoRoute = prefs.getBool("hidenr", d.hideNoRoute);

  s.recentMin = prefs.getUShort("recent", d.recentMin);
  if (prefs.isKey("follow")) s.follow = prefs.getString("follow", d.follow);

  s.maxPlanes = prefs.getUChar("maxpl", d.maxPlanes);
  s.secondsPerPlane = prefs.getUChar("secs", d.secondsPerPlane);
  s.showFlightNumber = prefs.getBool("fltno", d.showFlightNumber);
  s.showLogos = prefs.getBool("logos", d.showLogos);
  s.animate = prefs.getBool("anim", d.animate);
  s.idleClock = prefs.getBool("idleclk", d.idleClock);
  s.layout = prefs.getUChar("layout", d.layout);
  s.theme = prefs.getUChar("theme", d.theme);
  s.metrics = prefs.getString("metrics", d.metrics);
  s.logoUrl = prefs.getString("logourl", d.logoUrl);
  // Earlier versions stored their built-in source here; the built-in sources
  // now live in logos.cpp, so clear those.
  if (s.logoUrl.startsWith("https://pics.avs.io/")) s.logoUrl = "";

  // Older firmware had a single "metric" switch for altitude + speed.
  bool oldMetric = prefs.getBool("metric", false);
  s.altUnit = prefs.getUChar("ualt", oldMetric ? 1 : d.altUnit);
  s.speedUnit = prefs.getUChar("uspd", oldMetric ? 1 : d.speedUnit);
  s.vrUnit = prefs.getUChar("uvr", d.vrUnit);
  s.distUnit = prefs.getUChar("udist", d.distUnit);

  s.brightDayPct = prefs.getUChar("bday", d.brightDayPct);
  s.brightNightPct = prefs.getUChar("bnight", d.brightNightPct);
  s.nightStartHour = prefs.getUChar("nstart", d.nightStartHour);
  s.nightEndHour = prefs.getUChar("nend", d.nightEndHour);
  s.nightMode = prefs.getUChar("nmode", d.nightMode);
  s.tz = prefs.getString("tz", d.tz);
  s.clock24h = prefs.getBool("c24", d.clock24h);
  prefs.end();
  settingsSanitize(s);
}

void settingsSave() {
  const Settings& s = settings;
  prefs.begin("flightdisp", false);
  prefs.putFloat("lat", s.lat);
  prefs.putFloat("lon", s.lon);
  prefs.putFloat("radius", s.radiusKm);
  prefs.putInt("minalt", s.minAltFt);
  prefs.putInt("maxalt", s.maxAltFt);
  prefs.putInt("minspd", s.minSpeedKt);
  prefs.putInt("maxspd", s.maxSpeedKt);
  prefs.putUChar("kinds", s.kindMask);
  if (prefs.isKey("cats")) prefs.remove("cats");  // merged into "kinds" when loaded
  prefs.putBool("hidenr", s.hideNoRoute);

  prefs.putString("follow", s.follow);
  prefs.putUShort("recent", s.recentMin);

  prefs.putUChar("maxpl", s.maxPlanes);
  prefs.putUChar("secs", s.secondsPerPlane);
  prefs.putBool("fltno", s.showFlightNumber);
  prefs.putBool("logos", s.showLogos);
  prefs.putBool("anim", s.animate);
  prefs.putBool("idleclk", s.idleClock);
  prefs.putUChar("layout", s.layout);
  prefs.putUChar("theme", s.theme);
  prefs.putString("metrics", s.metrics);
  prefs.putString("logourl", s.logoUrl);

  prefs.putUChar("ualt", s.altUnit);
  prefs.putUChar("uspd", s.speedUnit);
  prefs.putUChar("uvr", s.vrUnit);
  prefs.putUChar("udist", s.distUnit);

  prefs.putUChar("bday", s.brightDayPct);
  prefs.putUChar("bnight", s.brightNightPct);
  prefs.putUChar("nstart", s.nightStartHour);
  prefs.putUChar("nend", s.nightEndHour);
  prefs.putUChar("nmode", s.nightMode);
  prefs.putString("tz", s.tz);
  prefs.putBool("c24", s.clock24h);
  prefs.end();
}
