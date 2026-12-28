#pragma once
#include "flights.h"

// Follows one flight (settings.follow, e.g. "AC455") wherever it is.
enum FollowStatus : uint8_t {
  FOLLOW_OFF = 0,
  FOLLOW_WAITING = 1,  // not in the air, or not found
  FOLLOW_FLYING = 2,
  FOLLOW_LOST = 3,     // no receiver hears it (mid-ocean): position is estimated
  FOLLOW_LANDED = 4,   // stops following by itself after a while
  FOLLOW_ENROUTE = 5,  // not heard yet, but FlightAware says it's in the air
};

void followPoll();  // call often; it limits its own requests
FollowStatus followStatus();
const Aircraft* followPlane();  // nullptr while waiting
const Route& followRoute();
