#include "follow.h"

#include "cities.h"
#include "follow_logic.h"

static const uint32_t FOLLOW_POLL_MS = 30000;
static const int LOST_AFTER_MIN = 2;
static const uint32_t LANDED_SHOW_MS = 30UL * 60 * 1000;

static String target;     // settings.follow that the rest is about
static String callsigns;  // what to ask for, "" until looked up
static Route route;
static Aircraft plane;
static FollowStatus status = FOLLOW_OFF;
static uint32_t lastPollMs = 0, lastSeenMs = 0, landedMs = 0;
static float destKm = -1;  // from the last position heard
static int etaAtSeen = -1;

FollowStatus followStatus() { return status; }
const Route& followRoute() { return route; }
const Aircraft* followPlane() { return status >= FOLLOW_FLYING ? &plane : nullptr; }

static void start() {
  target = settings.follow;
  callsigns = "";
  route = Route();
  plane = Aircraft();
  status = target.length() ? FOLLOW_WAITING : FOLLOW_OFF;
  lastPollMs = millis() - FOLLOW_POLL_MS;
}

static void stop() {
  settings.follow = "";
  settingsSave();
  start();
}

// Flight number -> radio callsigns. False if the lookup site didn't answer.
static bool resolve() {
  FlightId f = splitFlight(target.c_str());
  String icao = f.airline.c_str();
  if (icao == "F8") icao = "FLE";  // Flair; adsbdb has a defunct airline here
  else if (icao.length() == 2 && !airlineIcao(f.airline.c_str(), icao)) return false;
  // No airline: a private plane, which sends its registration.
  callsigns = icao.isEmpty() ? target : String(allCallsigns(icao.c_str(), f).c_str());
  Serial.printf("[follow] %s: asking for %s\n", target.c_str(), callsigns.c_str());
  return true;
}

// By the callsign the plane really uses, without zero padding. Cached, so
// this only goes to the network until it gets an answer.
static void findRoute() {
  FlightId f = splitFlight(plane.callsign.c_str());
  String cs = f.airline.empty() ? plane.callsign : String((f.airline + f.number + f.suffix).c_str());
  route = lookupRoute(cs);
  // Show the ticket number that was typed in, not the partner airline's.
  if (splitFlight(target.c_str()).airline.length() == 2) route.flightNumber = target;
}

void followPoll() {
  if (settings.follow != target) start();
  if (status == FOLLOW_OFF) return;
  uint32_t now = millis();
  if (now - lastPollMs < FOLLOW_POLL_MS) return;
  lastPollMs = now;
  if (callsigns.isEmpty() && !resolve()) return;

  std::vector<Aircraft> found;
  fetchCallsigns(callsigns, found);
  const Aircraft* best = nullptr;
  for (const Aircraft& a : found) {
    // Once it's on screen stay with that plane; before that, only one in the air.
    if (status == FOLLOW_WAITING ? !a.onGround : a.hex == plane.hex) best = &a;
  }
  now = millis();

  if (best) {
    plane = *best;
    lastSeenMs = now;
    findRoute();
    destKm = -1;
    if (route.known && route.hasDestPos) {
      float km = distanceKm(plane.lat, plane.lon, route.destLat, route.destLon);
      if (headedThere(plane.trackDeg, bearingTo(plane.lat, plane.lon, route.destLat, route.destLon), km)) destKm = km;
    }
    bool jet = plane.cls == CLS_AIRLINER || plane.cls == CLS_SMALL;
    etaAtSeen = etaMinutes(destKm, plane.speedKt, jet && plane.vrFpm > 500);
  } else if (status == FOLLOW_WAITING) {
    return;
  }

  int lostMin = (int)((now - lastSeenMs) / 60000);
  bool lost = lostMin >= LOST_AFTER_MIN;
  FollowStatus was = status;
  if (plane.onGround || landedUnseen(destKm, plane.altFt, lostMin)) status = FOLLOW_LANDED;
  else status = lost ? FOLLOW_LOST : FOLLOW_FLYING;

  if (status == FOLLOW_LANDED) {
    if (was != FOLLOW_LANDED) landedMs = now;
    if (now - landedMs > LANDED_SHOW_MS) return stop();
  } else if (lostForGood(etaAtSeen, lostMin)) {
    return stop();
  }

  plane.landed = status == FOLLOW_LANDED;
  plane.lostMin = lost ? lostMin : 0;
  plane.etaMin = etaAtSeen < 0 ? -1 : max(0, etaAtSeen - lostMin);
  plane.toGoKm = destKm < 0 ? -1 : max(0, (int)(destKm - plane.speedKt * 1.852f * lostMin / 60));

  plane.progress = -1;
  if (plane.landed) {
    plane.progress = 1;
  } else if (plane.toGoKm >= 0 && route.hasOriginPos) {
    float total = distanceKm(route.originLat, route.originLon, route.destLat, route.destLon);
    if (total > 1) plane.progress = constrain(1 - plane.toGoKm / total, 0.0f, 1.0f);
  }

  float cityKm = 1e6;
  String city = nearestCity(plane.lat, plane.lon, cityKm);
  const String& from = route.originCity.length() ? route.originCity : route.originCode;
  const String& to = route.destCity.length() ? route.destCity : route.destCode;
  Doing doing = describeFlight(plane.altFt, plane.vrFpm, plane.toGoKm, lost, plane.landed, city.c_str(), cityKm,
                               remoteArea(plane.lat, plane.lon), from.c_str(), to.c_str());
  plane.doing = doing.what.c_str();
  plane.where = doing.where.c_str();

  Serial.printf("[follow] %s status %d, %d km to go, %d min\n", plane.callsign.c_str(), status,
                plane.toGoKm, plane.etaMin);
}
