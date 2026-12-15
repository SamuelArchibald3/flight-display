#pragma once
// What kind of flight it is. Each one is exactly one kind. No Arduino code, so it
// can be checked on a PC: see test/flight_kind_test.cpp.
#include <cctype>
#include <string>

// Bit positions in settings.kindMask. Saved on the device, so don't renumber.
enum FlightKind : unsigned char {
  KIND_PASSENGER = 0,
  KIND_CARGO = 1,
  KIND_PRIVATE = 2,   // private and business jets, and anything that fits nowhere else
  KIND_MILITARY = 3,  // including helicopters
  KIND_LIGHT = 4,     // small propeller planes
  KIND_HELI = 5
};

template <size_t N>
inline bool startsWithAny(const std::string& s, const char* const (&list)[N]) {
  for (const char* p : list)
    if (s.compare(0, std::string(p).size(), p) == 0) return true;
  return false;
}

// Airlines that only carry freight, by callsign. Freighters flown by
// passenger airlines (Korean, Qatar...) can't be told apart.
inline bool isCargoAirline(const std::string& callsign) {
  static const char* const codes[] = {
      "FDX", "UPS", "CJT", "MAL", "KFA", "GTI", "PAC", "CKS", "ABX", "ATN", "CSB", "WGN", "AJT", "NAC",
      "KYE", "PCM", "CFS", "MTN", "WIG", "AMF", "USC", "CLX", "ICV", "MPH", "BCS", "BOX", "DHK", "DHL",
      "GEC", "TAY", "ABR", "SWN", "NPT", "NCA", "CKK", "CAO", "CSS", "CYZ", "AHK"};
  return startsWithAny(callsign, codes);
}

// Aircraft that airlines fly, by ICAO type code. Business jets also use
// airline-style callsigns (NetJets is "EJA123"), so the callsign isn't enough.
inline bool isAirlineType(const std::string& type) {
  static const char* const types[] = {
      "A19N", "A20N", "A21N", "A30", "A31", "A32", "A33", "A34", "A35", "A38", "B37", "B38", "B39", "B3X",
      "B46", "B7", "BCS", "CRJ", "DC9", "DC1", "E11", "E12", "E13", "E14", "E17", "E19", "E29", "E45X", "E7",
      "DH8", "DHC7", "AT4", "AT7", "SF34", "SB20", "MD", "J328", "D328", "F70", "F100", "RJ", "B190", "SW4"};
  return type.empty() || startsWithAny(type, types);
}

inline FlightKind flightKind(const std::string& callsign, const std::string& type, bool military,
                             bool heli = false, bool light = false) {
  if (military) return KIND_MILITARY;
  if (heli) return KIND_HELI;
  const FlightKind priv = light ? KIND_LIGHT : KIND_PRIVATE;
  // An airliner that hasn't sent its callsign yet.
  if (callsign.empty() && !type.empty() && isAirlineType(type)) return KIND_PASSENGER;
  bool airline = callsign.size() > 3 && isdigit((unsigned char)callsign[3]);
  for (int i = 0; airline && i < 3; i++) airline = isalpha((unsigned char)callsign[i]) != 0;
  if (!airline) return priv;
  if (isCargoAirline(callsign)) return KIND_CARGO;
  return isAirlineType(type) ? KIND_PASSENGER : priv;
}

// Up to 2.3 there were two filters: aircraft class (airliner, small jet, light,
// helicopter, other) and kind (the first four above). A flight had to pass both.
inline unsigned char mergeOldFilters(unsigned char classes, unsigned char kinds) {
  unsigned char m = kinds & (1 << KIND_MILITARY);
  if ((kinds & (1 << KIND_PASSENGER)) && (classes & 0x03)) m |= 1 << KIND_PASSENGER;
  if ((kinds & (1 << KIND_CARGO)) && (classes & 0x07)) m |= 1 << KIND_CARGO;
  if (kinds & (1 << KIND_PRIVATE)) {
    if (classes & 0x12) m |= 1 << KIND_PRIVATE;
    if (classes & 0x04) m |= 1 << KIND_LIGHT;
    if (classes & 0x08) m |= 1 << KIND_HELI;
  }
  return m ? m : 0x3F;
}
