#pragma once
#include <Arduino.h>

// Size of aircraft, from its ADS-B category or type.
enum AircraftClass : uint8_t {
  CLS_AIRLINER = 0,  // large jets and turboprops (ADS-B category A3-A5)
  CLS_SMALL = 1,     // regional / business jets (A2)
  CLS_LIGHT = 2,     // light aircraft, small props (A1)
  CLS_HELI = 3,      // helicopters (A7)
  CLS_OTHER = 4,     // gliders, balloons, drones, unknown
  CLS_COUNT = 5
};

struct Settings {
  // ---- Area ---------------------------------------------------------------
  // Where the display lives. Defaults to Ottawa; change in the web app.
  float lat = 45.4215f;
  float lon = -75.6972f;
  float radiusKm = 10.0f;  // only show planes within this distance

  // ---- Filters ------------------------------------------------------------
  int minAltFt = 0;       // ignore planes below this (e.g. helicopters)
  int maxAltFt = 45000;   // ignore planes above this
  int minSpeedKt = 0;
  int maxSpeedKt = 1000;
  uint8_t kindMask = 0x3F;   // which FlightKind bits to show (all by default)
  bool hideNoRoute = false;  // skip planes whose route can't be found

  // ---- Follow one flight --------------------------------------------------
  // Flight number ("AC455") to keep on screen wherever it is. "" = off.
  String follow = "";

  // ---- Recently overhead --------------------------------------------------
  uint16_t recentMin = 60;  // how far back the app's list goes

  // ---- Display layout -----------------------------------------------------
  uint8_t maxPlanes = 3;         // cycle through the closest N planes (1-5)
  uint8_t secondsPerPlane = 6;   // how long each plane stays on screen
  bool showFlightNumber = false; // top line: flight number instead of airline name
  bool showLogos = true;         // airline logo on the left
  bool animate = true;           // slide between planes
  bool idleClock = true;         // clock when the sky is quiet (else blank)
  uint8_t theme = 0;             // 0 white (FlightWall look), 1 amber, 2 colour
  // Up to 4 metrics along the bottom, comma separated, in order.
  // Any of: alt, spd, trk, vr, dist
  String metrics = "alt,spd,vr,dist";
  // Optional extra logo source, tried before the built-in ones (see
  // logos.cpp). {IATA} / {ICAO} are replaced by the airline code.
  String logoUrl = "";

  // ---- Units --------------------------------------------------------------
  uint8_t altUnit = 0;    // 0 ft, 1 m
  uint8_t speedUnit = 0;  // 0 kt, 1 km/h, 2 mph
  uint8_t vrUnit = 0;     // 0 ft/min, 1 m/s
  uint8_t distUnit = 0;   // 0 km, 1 mi

  // ---- Brightness & sleep ---------------------------------------------------
  uint8_t brightDayPct = 50;  // 1-100; keep <= ~60 on a 6A supply
  uint8_t brightNightPct = 10;
  uint8_t nightStartHour = 22;  // night from 22:00...
  uint8_t nightEndHour = 7;     // ...until 07:00
  // Off: dark, and not asking for planes. Never saved, so unplugging the display
  // and plugging it back in always turns it on.
  bool screenOn = true;
  uint8_t nightMode = 0;        // 0 dim to night brightness, 1 screen off

  // ---- Clock ----------------------------------------------------------------
  // POSIX TZ string. Eastern time (Ottawa/Toronto) by default.
  String tz = "EST5EDT,M3.2.0,M11.1.0";
  bool clock24h = false;
};

extern Settings settings;

void settingsLoad();
void settingsSave();
void settingsSanitize(Settings& s);  // clamp everything into valid ranges
