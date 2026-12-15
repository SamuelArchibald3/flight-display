#pragma once
// The parts of following a flight that need no hardware, so they can be
// checked on a PC: see test/follow_logic_test.cpp.
#include <cctype>
#include <cstdlib>
#include <string>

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
// WS3408 "WEN3408" (WestJet Encore).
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
  if (partner) out += "," + callsignList(partner, p);
  return out;
}

// Route data is sometimes wrong. Far from the destination, the plane has to
// be flying roughly towards it for the countdown to mean anything.
inline bool headedThere(int trackDeg, float bearingToDest, float km) {
  if (km < 200 || trackDeg < 0) return true;
  int off = abs(trackDeg - (int)bearingToDest) % 360;
  return (off > 180 ? 360 - off : off) <= 75;
}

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

// Out of range for so long that it must be over. Allows for oceans, where
// nobody receives the plane for hours.
inline bool lostForGood(int etaMinAtLoss, int lostMin) {
  return lostMin > (etaMinAtLoss >= 0 ? etaMinAtLoss + 60 : 120);
}
