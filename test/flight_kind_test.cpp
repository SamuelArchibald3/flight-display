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

  assert(checkedType("POE797", "DH8D", "A3") == "E295" && checkedType("POE2196", "DH8D", "A2") == "DH8D");
  assert(checkedType("ACA0583", "C550", "A3") == "" && checkedType("EVA004", "DH8C", "A5") == "");
  assert(checkedType("ACA455", "A20N", "A3") == "A20N" && checkedType("EJA101", "GL5T", "A3") == "GL5T");
  assert(checkedType("CCA8317", "AJ27", "A3") == "AJ27" && checkedType("EJA701", "GA7C", "A3") == "GA7C");
  assert(checkedType("CFGKZ", "C172", "A1") == "C172" && checkedType("CFGKZ", "C172", "") == "C172");

  const char planes[] = "c00001 DH8A\nc0140a BCS3\nc05c86 SW4 \n";
  const size_t n = sizeof planes - 1;
  assert(registryType(planes, n, "c00001") == "DH8A" && registryType(planes, n, "c0140a") == "BCS3");
  assert(registryType(planes, n, "c05c86") == "SW4" && registryType(planes, n, "c0140b") == "");
  assert(registryType(planes, n, "a00001") == "" && registryType(planes, n, "") == "");
  assert(registryType(nullptr, 0, "c0140a") == "");

  assert(mergeOldFilters(0x1F, 0x0F) == 0x3F);  // everything on stays everything on
  assert(mergeOldFilters(0x1B, 0x0F) == 0x2F);  // light aircraft off
  assert(mergeOldFilters(0x1F, 0x03) == 0x03);  // airlines and cargo only
  assert(mergeOldFilters(0x08, 0x01) == 0x3F);  // showed nothing: start over
  puts("flight_kind: ok");
}
