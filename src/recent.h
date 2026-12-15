#pragma once
#include <vector>

#include "flights.h"

struct RecentPlane {
  Aircraft a;  // as it was when closest to the house
  Route route;
  bool routeLooked = false;  // the lookup finished, even if it found nothing
  bool here = true;          // in range at the last poll
  uint32_t lastSeenMs = 0;
};

// Call after each successful fetch with the planes in range.
void recentPoll(const std::vector<Aircraft>& planes);

// Planes that were in range and have left, most recent first. Kept in memory,
// so a restart clears the list.
std::vector<const RecentPlane*> recentGone();
