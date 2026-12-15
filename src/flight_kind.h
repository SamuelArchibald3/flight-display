#pragma once
// Who is flying: airline, cargo, private or military. No Arduino code, so it
// can be checked on a PC: see test/flight_kind_test.cpp.
#include <cctype>
#include <string>

// Bit positions in settings.kindMask.
enum FlightKind : unsigned char {
  KIND_PASSENGER = 0,
  KIND_CARGO = 1,
  KIND_PRIVATE = 2,  // also business jets, flying schools, medical, police
  KIND_MILITARY = 3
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

inline FlightKind flightKind(const std::string& callsign, const std::string& type, bool military) {
  if (military) return KIND_MILITARY;
  // An airliner that hasn't sent its callsign yet.
  if (callsign.empty() && !type.empty() && isAirlineType(type)) return KIND_PASSENGER;
  bool airline = callsign.size() > 3 && isdigit((unsigned char)callsign[3]);
  for (int i = 0; airline && i < 3; i++) airline = isalpha((unsigned char)callsign[i]) != 0;
  if (!airline) return KIND_PRIVATE;
  if (isCargoAirline(callsign)) return KIND_CARGO;
  return isAirlineType(type) ? KIND_PASSENGER : KIND_PRIVATE;
}
