#pragma once
// The parts of following a flight that need no hardware, so they can be
// checked on a PC: see test/follow_logic_test.cpp.
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

struct FlightId {
  std::string airline;  // "AC" or "ACA"; empty if it isn't an airline flight number
  std::string number;   // "27", without leading zeros
  std::string suffix;   // "" or letters, as in "ACA5KE"
};

// Splits "AC27" or "ACA027". Anything else (a private plane's registration)
// comes back with no airline.
inline FlightId splitFlight(const std::string& id) {
  for (size_t n : {3, 2}) {
    if (id.size() <= n) continue;
    int letters = 0;
    for (size_t i = 0; i < n; i++) letters += isalpha((unsigned char)id[i]) ? 1 : 0;
    if (n == 3 ? letters < 3 : letters < 1) continue;  // 2-character codes can be "F8"
    size_t e = n;
    while (e < id.size() && isdigit((unsigned char)id[e])) e++;
    size_t digits = e - n, rest = id.size() - e;
    bool tail = true;
    for (size_t i = e; i < id.size(); i++) tail = tail && isalpha((unsigned char)id[i]);
    if (digits < 1 || digits > 4 || rest > 2 || !tail) continue;
    FlightId f;
    f.airline = id.substr(0, n);
    f.number = id.substr(n, digits);
    while (f.number.size() > 1 && f.number[0] == '0') f.number.erase(0, 1);
    f.suffix = id.substr(e);
    return f;
  }
  return FlightId();
}

// The flight number as FlightAware writes it: "ACA027" -> "ACA27".
inline std::string flightNumberOf(const std::string& callsign) {
  FlightId f = splitFlight(callsign);
  return f.airline.empty() ? callsign : f.airline + f.number + f.suffix;
}

// Airlines whose 2-letter code adsbdb doesn't have, or lists a defunct or
// smaller airline under first: LX gave SWU, so no Swiss flight was ever found.
// "" if adsbdb's answer is right.
inline std::string currentAirline(const std::string& iata) {
  static const char* const codes[][2] = {
      {"F8", "FLE"}, {"LX", "SWR"}, {"QF", "QFA"}, {"AZ", "ITY"}, {"W6", "WZZ"}, {"PC", "PGT"}, {"DY", "NOZ"},
      {"X3", "TUI"}, {"JU", "ASL"}, {"WK", "EDW"}, {"TO", "TVF"}, {"BF", "FBU"}, {"SY", "SCX"}, {"XP", "VXP"},
      {"MS", "MSR"}, {"SA", "SAA"}, {"MH", "MAS"}, {"VJ", "VJC"}, {"JX", "SJX"}, {"3U", "CSC"}, {"HO", "DKH"},
      {"9C", "CQH"}, {"MM", "APJ"}, {"7C", "JJA"}, {"TW", "TWB"}, {"VA", "VOZ"}, {"NZ", "ANZ"}, {"G3", "GLO"},
      {"AD", "AZU"}};
  for (auto& c : codes)
    if (iata == c[0]) return c[1];
  return "";
}

// Every way a plane may send this flight number, comma separated: Air Canada
// 27 flies as "ACA027", others don't pad.
inline std::string callsignList(const std::string& airlineIcao, const FlightId& f) {
  std::string out, num = f.number;
  for (;;) {
    if (!out.empty()) out += ",";
    out += airlineIcao + num + f.suffix;
    if (num.size() >= 4) return out;
    num = num.size() < 3 ? std::string(3 - num.size(), '0') + num : "0" + num;
  }
}

// The same, plus the partner airlines that fly some ticket numbers under
// their own callsign: AC8339 is "JZA339" (Jazz), AC1864 "ROU1864" (Rouge),
// WS3408 "WEN3408" (WestJet Encore), AC7690 "PVL7690" (PAL). adsbdb also has
// old codes for PAL (SPR) and Canadian North (MPE), which now use PVL and AKT.
inline std::string allCallsigns(const std::string& airlineIcao, const FlightId& f) {
  std::string out = callsignList(airlineIcao, f);
  int n = atoi(f.number.c_str());
  FlightId p = f;
  const char* partner = nullptr;
  if (airlineIcao == "ACA" && n >= 8000 && n < 9000) {
    partner = "JZA";
    p.number = std::to_string(n - 8000);
  } else if (airlineIcao == "ACA" && n >= 7000 && n < 8000) partner = "JZA";
  else if (airlineIcao == "ACA" && n >= 1000 && n < 3000) partner = "ROU";
  else if (airlineIcao == "WJA" && n >= 3000 && n < 4000) partner = "WEN";
  else if (airlineIcao == "SPR") partner = "PVL";
  else if (airlineIcao == "MPE") partner = "AKT";
  if (partner) out += "," + callsignList(partner, p);
  if (airlineIcao == "ACA" && n >= 7000 && n < 8000) out += "," + callsignList("PVL", p);  // Jazz or PAL
  return out;
}

// Airlines sometimes add a letter to the ticket number: AF328 flies as
// "AFR328X". Every such callsign, comma separated. The letter can also mean an
// unrelated flight ("AFR62N" isn't AF62), so check the route of what's found.
// shortcut: not for partner airlines' callsigns, add if a Jazz flight needs it.
inline std::string letterCallsigns(const std::string& airlineIcao, const FlightId& f) {
  std::string out;
  if (!f.suffix.empty()) return out;
  for (char c = 'A'; c <= 'Z'; c++) out += (out.empty() ? "" : ",") + airlineIcao + f.number + c;
  return out;
}

// ---- FlightAware, the backup for flights no receiver hears -----------------

// Names FlightAware may know the flight by, best first, comma separated. It
// lists Jazz under Air Canada's numbers: JZA625 is ACA8625.
inline std::string flightAwareIdents(const std::string& airlineIcao, const FlightId& f) {
  const std::string rest = f.number + f.suffix, own = airlineIcao + rest;
  const int n = atoi(f.number.c_str());
  if (airlineIcao == "SPR") return "PVL" + rest;
  if (airlineIcao == "MPE") return "AKT" + rest;
  if (airlineIcao == "JZA" && n < 1000) return own + ",ACA" + std::to_string(n + 8000) + f.suffix;
  if (airlineIcao == "ACA" && n >= 7000 && n < 8000) return own + ",JZA" + rest + ",PVL" + rest;
  if (airlineIcao == "ACA" && n >= 8000 && n < 9000) return own + ",JZA" + rest;
  if (airlineIcao == "ACA" && n >= 1000 && n < 3000) return own + ",ROU" + rest;
  if (airlineIcao == "WJA" && n >= 3000 && n < 4000) return own + ",WEN" + rest;
  return own;
}

// "2026-12-28T19:02:10Z" -> seconds since 1970, 0 if it isn't a time.
inline int64_t isoToEpoch(const char* s) {
  int y, mo, d, h, mi, sec;
  if (sscanf(s, "%4d-%2d-%2dT%2d:%2d:%2d", &y, &mo, &d, &h, &mi, &sec) != 6) return 0;
  if (mo <= 2) y--, mo += 12;  // years starting in March put the leap day last
  int64_t days = 365LL * y + y / 4 - y / 100 + y / 400 + (153 * (mo - 3) + 2) / 5 + d - 719469;
  return days * 86400 + h * 3600 + mi * 60 + sec;
}

// Times are seconds since 1970, 0 if unknown.
struct FaFlight {
  std::string id;   // FlightAware's own, one per flight per day
  std::string atc;  // radio callsign, if it isn't the usual one
  int64_t schedOut = 0, out = 0;  // leaves the gate: planned, expected
  int64_t off = 0;                // took off
  int64_t on = 0;                 // expected to touch down
  int64_t landed = 0;             // touched down
  bool cancelled = false, diverted = false;

  // An hour late with no news: FlightAware has lost it too.
  bool flying(int64_t now) const { return off && !landed && !cancelled && now < on + 3600; }
};

// Flight numbers repeat every day. Which one is being followed: the one in the
// air, else the next to leave. tracking: it has already been in the air, so
// one that just landed counts, and one that hasn't left doesn't. id: the one
// picked before, "" if none. -1 if none fits.
inline int pickFlight(const std::vector<FaFlight>& all, int64_t now, const std::string& id, bool tracking) {
  int flying = -1, landed = -1, next = -1;
  for (int i = 0; i < (int)all.size(); i++) {
    const FaFlight& f = all[i];
    if (f.diverted) continue;  // listed again with where it's going now
    if (tracking && f.id == id && (f.flying(now) || f.landed)) return i;
    if (f.flying(now)) {
      if (flying < 0 || f.off > all[flying].off) flying = i;
    } else if (f.landed) {
      if (f.landed > now - 3600 && (landed < 0 || f.landed > all[landed].landed)) landed = i;
    } else if (!f.off && f.out > now - (f.cancelled ? 0 : 3 * 3600)) {
      if (next < 0 || f.out < all[next].out) next = i;
    }
  }
  return flying >= 0 ? flying : tracking ? landed : next;
}

// Minutes until it's worth paying for another check. f: nullptr if none fits.
inline int checkAgainMin(const FaFlight* f, int64_t now) {
  if (!f || f->cancelled) return 60;
  if (f->off) return 5;
  return f->out - now > 3 * 3600 ? 60 : 10;
}

// Route data is sometimes wrong. Far from the destination, the plane has to
// be flying roughly towards it for the countdown to mean anything.
inline bool headedThere(int trackDeg, float bearingToDest, float km) {
  if (km < 200 || trackDeg < 0) return true;
  int off = abs(trackDeg - (int)bearingToDest) % 360;
  return (off > 180 ? 360 - off : off) <= 75;
}

// Whether a plane can be flying this route, from where it is: route data is by
// flight number, and airlines reuse those. Distances to the two airports and
// between them, in km.
inline bool routeFits(float fromKm, float toKm, float totalKm, int altFt, int vrFpm, int trackDeg,
                      float bearingToDest) {
  if (fromKm + toKm - totalKm > 100 + 0.1f * totalKm) return false;  // too far off the direct path
  if (altFt < 6000 && fromKm > 100 && toKm > 100) return false;  // that low, it's near an airport
  // Going down it's near its destination, going up near its origin. DAL2260 is
  // Austin-Las Vegas-Austin: this tells the flight home from the flight out.
  if (altFt < 12000 && vrFpm < -500 && toKm > 100) return false;
  if (altFt < 12000 && vrFpm > 500 && fromKm > 100) return false;
  return fromKm < 100 || headedThere(trackDeg, bearingToDest, toKm);
}

// Planes rarely climb this high for a short hop, so the route is worth a second
// opinion: TSC761 at 34,000 ft was San Salvador-Montreal, not Toronto-Montreal.
inline bool routeDoubtful(float totalKm, int altFt) { return totalKm < 700 && altFt > 30000; }

// Rough minutes until landing. A jet still climbing will speed up, so assume
// cruise speed for it. The last stretch is flown slower: add up to 8 minutes.
inline int etaMinutes(float km, int speedKt, bool climbingJet) {
  if (climbingJet && speedKt < 400) speedKt = 400;
  if (km < 0 || speedKt < 50) return -1;
  float approach = km < 100 ? km / 100 * 8 : 8;
  return (int)(km / (speedKt * 1.852f) * 60 + approach + 0.5f);
}

// Many airports have no receiver near the runway, so a plane that vanishes
// low and close to its destination has landed.
inline bool landedUnseen(float destKm, int altFt, int lostMin) {
  return destKm >= 0 && destKm < 60 && altFt < 12000 && lostMin >= 5;
}

// What a followed flight is doing, as two lines: "Flying over" / "Sudbury".
struct Doing {
  std::string what, where;
};

// Open water and empty land, where no city is close.
inline std::string remoteArea(float lat, float lon) {
  if (lat > 66) return "the Arctic";
  if (lat > 10 && lat < 60 && lon > -52 && lon < -10) return "the Atlantic Ocean";
  if (lat > 10 && lat < 55 && (lon < -130 || lon > 150)) return "the Pacific Ocean";
  return "a remote area";
}

// city/cityKm: the nearest one. from/to: cities of the route, "" if unknown.
// toGoKm: -1 if unknown.
inline Doing describeFlight(int altFt, int vrFpm, int toGoKm, bool lost, bool landed, const std::string& city,
                            float cityKm, const std::string& area, const std::string& from, const std::string& to) {
  const bool close = cityKm <= 150;
  const std::string here = close ? city : area, dest = to.empty() ? here : to;
  if (landed) return {"Landed in", dest};
  if (lost) return {close ? "Last seen near" : "Last seen over", here};
  const bool arriving = toGoKm >= 0 && toGoKm < 60 && altFt < 12000;
  if (vrFpm <= 300) {
    if (arriving && toGoKm <= 15 && altFt < 4000) return {"Touching down in", dest};
    if (arriving || (toGoKm < 0 && altFt < 10000 && vrFpm < -300)) return {"Landing soon in", dest};
    if (toGoKm >= 0 && toGoKm < 250 && vrFpm < -300) return {"Descending into", dest};
  } else if (altFt < 10000 && !arriving) {
    return {"Departing", from.empty() ? here : from};
  }
  return {close && cityKm > 30 ? "Flying near" : "Flying over", here};
}

// Out of range for so long that it must be over. Allows for oceans, where
// nobody receives the plane for hours.
inline bool lostForGood(int etaMinAtLoss, int lostMin) {
  return lostMin > (etaMinAtLoss >= 0 ? etaMinAtLoss + 60 : 120);
}
