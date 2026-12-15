#pragma once
#include <Arduino.h>

#include "settings.h"

// Friendly names for common ICAO aircraft type codes ("A20N" -> "A320neo"),
// plus which filter class each belongs to. Unknown codes return nullptr.
struct TypeInfo {
  const char* code;
  const char* name;
  AircraftClass cls;
};

const TypeInfo* lookupType(const String& icaoType);

// Display name for a type code: the friendly name if known, else the code.
String typeName(const String& icaoType);
