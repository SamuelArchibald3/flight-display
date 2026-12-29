#include "follow.h"

#include <time.h>

#include "cities.h"
#include "flightaware.h"
#include "follow_logic.h"
#include "types.h"

static const uint32_t FOLLOW_POLL_MS = 30000;
static const int LOST_AFTER_MIN = 2;
static const uint32_t LANDED_SHOW_MS = 30UL * 60 * 1000;

static String target;     // settings.follow that the rest is about
static String callsigns;  // what to ask for, "" until looked up
static String faIdents;   // and what FlightAware calls it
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
  faReset();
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
  if (icao.length() == 2) {
    icao = currentAirline(f.airline).c_str();
    if (icao.isEmpty() && !airlineIcao(f.airline.c_str(), icao)) return false;
  }
  // No airline: a private plane, which sends its registration.
  callsigns = icao.isEmpty() ? target : String(allCallsigns(icao.c_str(), f).c_str());
  if (icao.length() && f.suffix.empty()) callsigns += "," + String(letterCallsigns(icao.c_str(), f).c_str());
  faIdents = icao.isEmpty() ? target : String(flightAwareIdents(icao.c_str(), f).c_str());
  Serial.printf("[follow] %s: asking for %s\n", target.c_str(), callsigns.c_str());
  return true;
}

// The plane's callsign has a letter that the flight number doesn't.
static bool letterAdded(const Aircraft& a) {
  return splitFlight(a.callsign.c_str()).suffix != splitFlight(target.c_str()).suffix;
}

static Route ticketRoute() { return lookupRoute(callsigns.substring(0, callsigns.indexOf(','))); }

static bool sameRouteAsTicket(const Aircraft& a) {
  const FaInfo* f = faFlight();
  if (f && f->off && a.callsign == f->atc.c_str()) return true;
  Route ticket = lookupRoute(callsigns.substring(0, callsigns.indexOf(',')), &a);
  Route r = lookupRoute(a.callsign, &a);
  return ticket.known && r.known && ticket.originCode == r.originCode && ticket.destCode == r.destCode;
}

// By the callsign the plane really uses, without zero padding. Cached, so
// this only goes to the network until it gets an answer.
static void findRoute() {
  Route r = lookupRoute(flightNumberOf(plane.callsign.c_str()).c_str(), &plane);
  // A long detour can stop a route from fitting: Abu Dhabi-Manchester around
  // Iran. It fitted before, so keep it.
  if (r.known || !route.known) route = r;
  if (!letterAdded(plane)) return;
  // Show AF328 as AFR328, not the AFR328X that it's flying as.
  FlightId f = splitFlight(plane.callsign.c_str());
  const FaInfo* fa = faFlight();
  route.flightNumber = fa && plane.callsign == fa->atc.c_str() ? fa->ident : String((f.airline + f.number).c_str());
}

// No receiver hears the flight: go by what FlightAware last said. False if
// that isn't that it's flying or has landed.
static bool useFlightAware() {
  const FaInfo* f = faFlight();
  if (!f) return false;
  // Listen for the callsign it really uses.
  if (f->atc.size() && ("," + callsigns + ",").indexOf("," + String(f->atc.c_str()) + ",") < 0)
    callsigns += "," + String(f->atc.c_str());
  if (!f->landed && !f->flying(time(nullptr))) return false;

  if (status == FOLLOW_WAITING || status == FOLLOW_ENROUTE) {
    plane = Aircraft();
    plane.estimated = true;
    plane.callsign = f->atc.size() ? String(f->atc.c_str()) : f->ident;
    plane.reg = f->reg;
    plane.type = f->type;
    const TypeInfo* t = lookupType(f->type);
    plane.cls = t ? t->cls : CLS_AIRLINER;
    destKm = -1;
    etaAtSeen = -1;
    lastSeenMs = millis();

    route = ticketRoute();
    if (!route.known) {
      route.airlineIata = f->operatorIata;
      route.airlineIcao = f->operatorIcao;
    }
    route.flightNumber = f->ident;
    if (f->fromCode.length() && f->toCode.length()) {
      route.known = true;
      route.originCode = f->fromCode;
      route.originCity = f->fromCity;
      route.destCode = f->toCode;
      route.destCity = f->toCity;
    }
  }
  if (f->landed) plane.onGround = true;
  return true;
}

void followPoll() {
  if (settings.follow != target) start();
  if (status == FOLLOW_OFF) return;
  uint32_t now = millis();
  if (now - lastPollMs < FOLLOW_POLL_MS) return;
  lastPollMs = now;
  if (callsigns.isEmpty() && !resolve()) return;

  std::vector<Aircraft> found;
  bool answered = fetchCallsigns(callsigns, found);
  const Aircraft* best = nullptr;
  for (const Aircraft& a : found) {
    // Once it's on screen stay with that plane; before that, only one in the air.
    if (status != FOLLOW_WAITING && status != FOLLOW_ENROUTE) {
      if (a.hex == plane.hex) best = &a;
    } else if (!a.onGround) {
      if (!letterAdded(a)) best = &a;
      else if (!best && sameRouteAsTicket(a)) best = &a;
    }
  }

  bool viaFa = false;
  if (!best && status != FOLLOW_LANDED &&
      (status != FOLLOW_FLYING || millis() - lastSeenMs >= LOST_AFTER_MIN * 60000UL)) {
    if (answered) faPoll(faIdents, status != FOLLOW_WAITING);
    viaFa = useFlightAware();
  }
  now = millis();

  if (best) {
    const int speedKt = plane.hex == best->hex ? plane.speedKt : 0;
    plane = *best;
    // Often missing at the edge of a receiver's range. Without it there's no
    // arrival time, and the flight was given up halfway across the ocean.
    if (!plane.speedKt && plane.altFt > 10000) plane.speedKt = speedKt;
    findMissingType(plane);
    lastSeenMs = now;
    findRoute();
    destKm = -1;
    if (route.known && route.hasDestPos) {
      float km = distanceKm(plane.lat, plane.lon, route.destLat, route.destLon);
      if (headedThere(plane.trackDeg, bearingTo(plane.lat, plane.lon, route.destLat, route.destLon), km)) destKm = km;
    }
    bool jet = plane.cls == CLS_AIRLINER || plane.cls == CLS_SMALL;
    etaAtSeen = etaMinutes(destKm, plane.speedKt, jet && plane.vrFpm > 500);
  } else if (status == FOLLOW_WAITING && !viaFa) {
    return;
  }

  int lostMin = (int)((now - lastSeenMs) / 60000);
  bool lost = lostMin >= LOST_AFTER_MIN;
  FollowStatus was = status;
  if (plane.onGround || (!viaFa && landedUnseen(destKm, plane.altFt, lostMin))) status = FOLLOW_LANDED;
  else if (plane.estimated) status = FOLLOW_ENROUTE;
  else status = lost ? FOLLOW_LOST : FOLLOW_FLYING;

  if (status == FOLLOW_LANDED) {
    if (was != FOLLOW_LANDED) landedMs = now;
    if (now - landedMs > LANDED_SHOW_MS) return stop();
  } else if (!viaFa && (plane.estimated || lostForGood(etaAtSeen, lostMin))) {
    return stop();
  }

  plane.landed = status == FOLLOW_LANDED;
  plane.lostMin = lost ? lostMin : 0;
  plane.etaMin = etaAtSeen < 0 ? -1 : max(0, etaAtSeen - lostMin);
  plane.toGoKm = destKm < 0 ? -1 : max(0, (int)(destKm - plane.speedKt * 1.852f * lostMin / 60));

  float faDone = -1;
  if (viaFa && !plane.landed) {
    const FaInfo* f = faFlight();
    int64_t t = time(nullptr);
    faDone = f->on > f->off ? constrain((float)(t - f->off) / (float)(f->on - f->off), 0.0f, 1.0f) : 1;
    plane.etaMin = max(0, (int)((f->on - t) / 60));
    if (f->distKm) plane.toGoKm = f->distKm * (1 - faDone);
  }

  plane.progress = -1;
  if (plane.landed) {
    plane.progress = 1;
  } else if (faDone >= 0) {
    plane.progress = faDone;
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
  if (status == FOLLOW_ENROUTE) doing = {"En route to", to.c_str()};
  plane.doing = doing.what.c_str();
  plane.where = doing.where.c_str();

  Serial.printf("[follow] %s status %d, %d km to go, %d min\n", plane.callsign.c_str(), status,
                plane.toGoKm, plane.etaMin);
}
