// g++ -std=c++11 test/flight_kind_test.cpp -o kind_test && ./kind_test
#undef NDEBUG
#include "../src/flight_kind.h"

#include <cassert>
#include <cstdio>

int main() {
  assert(flightKind("ACA455", "A20N", false) == KIND_PASSENGER);
  assert(flightKind("JZA339", "DH8D", false) == KIND_PASSENGER);
  assert(flightKind("RYR12KE", "", false) == KIND_PASSENGER);
  assert(flightKind("CJT590", "B763", false) == KIND_CARGO);
  assert(flightKind("PCM7712", "C208", false) == KIND_CARGO);
  assert(flightKind("EJA123", "C68A", false) == KIND_PRIVATE);  // NetJets
  assert(flightKind("JCB1", "A139", false) == KIND_PRIVATE);    // helicopter, not an Airbus
  assert(flightKind("VSB12", "B350", false) == KIND_PRIVATE);   // King Air, not a Boeing
  assert(flightKind("CFGKZ", "C172", false) == KIND_PRIVATE);
  assert(flightKind("", "", false) == KIND_PRIVATE);
  assert(flightKind("", "A20N", false) == KIND_PASSENGER);
  assert(flightKind("RCH4112", "C17", true) == KIND_MILITARY);
  assert(flightKind("CFGKZ", "C172", false, false, true) == KIND_LIGHT);
  assert(flightKind("PCM7712", "C208", false, false, true) == KIND_CARGO);  // light, but cargo
  assert(flightKind("JCB1", "", false, true) == KIND_HELI);
  assert(flightKind("", "H60", true, true) == KIND_MILITARY);

  assert(mergeOldFilters(0x1F, 0x0F) == 0x3F);  // everything on stays everything on
  assert(mergeOldFilters(0x1B, 0x0F) == 0x2F);  // light aircraft off
  assert(mergeOldFilters(0x1F, 0x03) == 0x03);  // airlines and cargo only
  assert(mergeOldFilters(0x08, 0x01) == 0x3F);  // showed nothing: start over
  puts("flight_kind: ok");
}
