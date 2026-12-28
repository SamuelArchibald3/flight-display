#pragma once
#include <Arduino.h>

#include "follow_logic.h"

// FlightAware's AeroAPI: backup for a followed flight that no receiver hears.
// Needs the owner's key (settings.faKey). Checks cost money past a free
// monthly amount, so they are few, counted, and stop at a limit.

// Half a cent each, $5 a month free: this stays under it.
static const int FA_MONTHLY_LIMIT = 900;

struct FaInfo : FaFlight {
  String ident, reg, type, operatorIata, operatorIcao;
  String fromCode, fromCity, toCode, toCity;
  int distKm = 0;  // planned, 0 if unknown
};

extern String gFaError;  // for the web app, "" if fine
int faUsed();            // checks made this month

void faReset();  // another flight
// Asks about the first of idents (comma separated) that it knows. Call often;
// it limits its own requests. tracking: the flight has already been in the air.
void faPoll(const String& idents, bool tracking);
const FaInfo* faFlight();  // nullptr until known
