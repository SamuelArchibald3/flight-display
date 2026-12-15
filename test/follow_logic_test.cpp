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
  assert(callsignList("ACA", splitFlight("AC1123")) == "ACA1123");
  assert(callsignList("ACA", splitFlight("AC455")) == "ACA455,ACA0455");
  f = splitFlight("F8801");
  assert(f.airline == "F8" && f.number == "801");
  f = splitFlight("ACA5KE");
  assert(f.airline == "ACA" && f.number == "5" && f.suffix == "KE");
  assert(splitFlight("CFGKZ").airline == "");
  assert(splitFlight("N172SPX").airline == "");
  assert(splitFlight("AC").airline == "" && splitFlight("").airline == "");

  assert(allCallsigns("ACA", splitFlight("AC8339")) == "ACA8339,JZA339,JZA0339");
  assert(allCallsigns("ACA", splitFlight("AC8020")) == "ACA8020,JZA20,JZA020,JZA0020");
  assert(allCallsigns("ACA", splitFlight("AC1864")) == "ACA1864,ROU1864");
  assert(allCallsigns("WJA", splitFlight("WS3408")) == "WJA3408,WEN3408");
  assert(allCallsigns("ACA", splitFlight("AC455")) == "ACA455,ACA0455");

  assert(headedThere(350, 10, 5000) && headedThere(10, 350, 5000));
  assert(!headedThere(90, 270, 5000) && headedThere(90, 270, 50) && headedThere(-1, 270, 5000));

  assert(etaMinutes(926, 500, false) == 68);               // 1 h + approach
  assert(etaMinutes(926, 250, true) == etaMinutes(926, 400, false));
  assert(etaMinutes(0, 140, false) == 0);
  assert(etaMinutes(-1, 450, false) == -1 && etaMinutes(500, 0, false) == -1);

  assert(landedUnseen(8, 1500, 5) && !landedUnseen(8, 1500, 2));
  assert(!landedUnseen(3000, 37000, 90) && !landedUnseen(-1, 1500, 30));
  assert(!lostForGood(300, 350) && lostForGood(300, 361));  // ocean crossing
  assert(!lostForGood(-1, 120) && lostForGood(-1, 121));
  puts("follow_logic: ok");
}
