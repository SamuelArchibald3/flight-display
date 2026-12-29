// g++ -std=c++11 test/follow_logic_test.cpp -o follow_test && ./follow_test
#undef NDEBUG
#include "../src/follow_logic.h"

#include <cassert>
#include <cstdio>

int main() {
  FlightId f = splitFlight("AC27");
  assert(f.airline == "AC" && f.number == "27" && f.suffix == "");
  assert(callsignList("ACA", f) == "ACA27,ACA027,ACA0027");
  f = splitFlight("ACA027");
  assert(f.airline == "ACA" && f.number == "27");
  assert(flightNumberOf("ACA027") == "ACA27" && flightNumberOf("JZA625") == "JZA625");
  assert(flightNumberOf("AFR62N") == "AFR62N" && flightNumberOf("CFGKZ") == "CFGKZ");
  assert(callsignList("ACA", splitFlight("AC1123")) == "ACA1123");
  assert(callsignList("ACA", splitFlight("AC455")) == "ACA455,ACA0455");
  f = splitFlight("F8801");
  assert(f.airline == "F8" && f.number == "801");
  f = splitFlight("ACA5KE");
  assert(f.airline == "ACA" && f.number == "5" && f.suffix == "KE");
  assert(splitFlight("CFGKZ").airline == "");
  assert(splitFlight("N172SPX").airline == "");
  assert(splitFlight("AC").airline == "" && splitFlight("").airline == "");

  assert(currentAirline("LX") == "SWR" && currentAirline("QF") == "QFA" && currentAirline("F8") == "FLE");
  assert(currentAirline("AC") == "" && currentAirline("") == "");

  assert(allCallsigns("ACA", splitFlight("AC8339")) == "ACA8339,JZA339,JZA0339");
  assert(allCallsigns("ACA", splitFlight("AC8020")) == "ACA8020,JZA20,JZA020,JZA0020");
  assert(allCallsigns("ACA", splitFlight("AC1864")) == "ACA1864,ROU1864");
  assert(allCallsigns("WJA", splitFlight("WS3408")) == "WJA3408,WEN3408");
  assert(allCallsigns("ACA", splitFlight("AC455")) == "ACA455,ACA0455");
  assert(allCallsigns("ACA", splitFlight("AC7690")) == "ACA7690,JZA7690,PVL7690");
  assert(allCallsigns("SPR", splitFlight("PB7690")) == "SPR7690,PVL7690");
  assert(allCallsigns("MPE", splitFlight("5T870")) == "MPE870,MPE0870,AKT870,AKT0870");

  std::string letters = letterCallsigns("AFR", splitFlight("AF328"));
  assert(letters.substr(0, 16) == "AFR328A,AFR328B," && letters.size() == 26 * 8 - 1);
  assert(letters.find("AFR328X") != std::string::npos);
  assert(letterCallsigns("AFR", splitFlight("AF328X")) == "");

  assert(flightAwareIdents("ACA", splitFlight("AC871")) == "ACA871");
  assert(flightAwareIdents("JZA", splitFlight("QK625")) == "JZA625,ACA8625");
  assert(flightAwareIdents("ACA", splitFlight("AC1864")) == "ACA1864,ROU1864");
  assert(flightAwareIdents("SPR", splitFlight("PB7690")) == "PVL7690");

  assert(isoToEpoch("1970-01-01T00:00:00Z") == 0 && isoToEpoch("") == 0);
  assert(isoToEpoch("2024-02-29T12:00:00Z") == 1709208000);
  assert(isoToEpoch("2026-12-28T19:02:10Z") == 1798484530);

  {
    const int64_t now = 1000000, h = 3600;
    FaFlight gone, air, next, later;
    gone.id = "gone", gone.out = now - 24 * h, gone.off = now - 23 * h, gone.landed = now - 16 * h;
    air.id = "air", air.out = now - 2 * h, air.off = now - h, air.on = now + 5 * h;
    next.id = "next", next.out = now + 2 * h;
    later.id = "later", later.out = now + 26 * h;
    assert(pickFlight({later, next, air, gone}, now, "", false) == 2);
    assert(pickFlight({later, next, gone}, now, "", false) == 1);
    assert(pickFlight({later, next, gone}, now, "", true) == -1);  // landed long ago
    assert(pickFlight({later, next, gone}, now, "gone", true) == 2);
    assert(pickFlight({}, now, "", false) == -1);
    FaFlight down = air;
    down.landed = now - 600;
    assert(pickFlight({later, down}, now, "", true) == 1 && pickFlight({later, down}, now, "", false) == 0);
    FaFlight old = air;  // took off and was never heard of again
    old.on = now - 2 * h;
    assert(pickFlight({next, old}, now, "", false) == 0);
    FaFlight moved = air;
    air.diverted = true;
    assert(pickFlight({air, moved}, now, "air", true) == 1);
    next.cancelled = true;
    assert(pickFlight({later, next}, now, "", false) == 1);
    assert(checkAgainMin(&moved, now) == 5 && checkAgainMin(&later, now) == 60);
    assert(checkAgainMin(nullptr, now) == 60 && checkAgainMin(&next, now) == 60);
  }

  assert(headedThere(350, 10, 5000) && headedThere(10, 350, 5000));
  assert(!headedThere(90, 270, 5000) && headedThere(90, 270, 50) && headedThere(-1, 270, 5000));

  // Near Ottawa: Newark-Maine and Newark-Charlotte don't pass here, Washington-Ottawa does.
  assert(!routeFits(530, 602, 828, 3725, -900, 238, 80) && !routeFits(560, 1104, 850, 34000, 0, 243, 210));
  assert(routeFits(700, 40, 735, 3725, -900, 330, 340));
  assert(routeFits(20, 2880, 2890, 3000, 2000, 70, 280));     // just took off, still turning
  assert(!routeFits(1500, 1500, 2950, 36000, 0, 90, 270)); // the other way
  assert(!routeFits(1500, 1500, 2950, 1600, 0, 270, 270)); // low, but nowhere near either airport
  assert(!routeFits(1500, 1500, 2950, 10000, -1500, 270, 270)); // coming down, the same
  assert(!routeFits(19, 1740, 1750, 1525, -640, 290, 290));      // landing where it says it left
  assert(routeFits(1740, 19, 1750, 1525, -640, 90, 90));         // the flight home fits
  assert(routeFits(19, 1740, 1750, 1525, 1800, 290, 290));       // leaving: the flight out fits
  assert(!routeFits(1740, 19, 1750, 1525, 1800, 290, 90));       // and the flight home doesn't
  assert(routeFits(150, 150, 290, 10000, 0, 270, 270));          // a short hop, cruising

  assert(routeDoubtful(505, 33950) && !routeDoubtful(505, 24000) && !routeDoubtful(4000, 36000));

  assert(etaMinutes(926, 500, false) == 68);               // 1 h + approach
  assert(etaMinutes(926, 250, true) == etaMinutes(926, 400, false));
  assert(etaMinutes(0, 140, false) == 0);
  assert(etaMinutes(-1, 450, false) == -1 && etaMinutes(500, 0, false) == -1);

  assert(landedUnseen(8, 1500, 5) && !landedUnseen(8, 1500, 2));
  assert(!landedUnseen(3000, 37000, 90) && !landedUnseen(-1, 1500, 30));
  assert(!lostForGood(300, 350) && lostForGood(300, 361));  // ocean crossing
  assert(!lostForGood(-1, 120) && lostForGood(-1, 121));

  auto doing = [](int alt, int vr, int toGo, bool lost, bool landed, float cityKm) {
    Doing d = describeFlight(alt, vr, toGo, lost, landed, "Sudbury", cityKm, "the Atlantic Ocean", "Ottawa", "Calgary");
    return d.what + " " + d.where;
  };
  assert(doing(4000, 2200, 2880, false, false, 10) == "Departing Ottawa");
  assert(doing(3000, 1500, 40, false, false, 10) == "Flying over Sudbury");  // go-around
  assert(doing(37000, 0, 2400, false, false, 10) == "Flying over Sudbury");
  assert(doing(37000, 0, 2400, false, false, 90) == "Flying near Sudbury");
  assert(doing(37000, 0, 2400, false, false, 900) == "Flying over the Atlantic Ocean");
  assert(doing(37000, 0, 2400, true, false, 900) == "Last seen over the Atlantic Ocean");
  assert(doing(30000, -1800, 200, false, false, 10) == "Descending into Calgary");
  assert(doing(30000, -1800, 900, false, false, 10) == "Flying over Sudbury");  // only a lower cruise
  assert(doing(8000, 0, 40, false, false, 10) == "Landing soon in Calgary");
  assert(doing(2500, -700, 9, false, false, 10) == "Touching down in Calgary");
  assert(doing(0, 0, 0, false, true, 10) == "Landed in Calgary");
  Doing d = describeFlight(5000, -900, -1, false, false, "Sudbury", 8, "", "", "");  // unknown route
  assert(d.what == "Landing soon in" && d.where == "Sudbury");
  assert(remoteArea(52, -35) == "the Atlantic Ocean" && remoteArea(40, 170) == "the Pacific Ocean");
  assert(remoteArea(57, -70) == "a remote area" && remoteArea(80, -70) == "the Arctic");
  puts("follow_logic: ok");
}
