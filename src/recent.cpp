#include "recent.h"

#include <algorithm>

static const size_t MAX_RECENT = 150;

static std::vector<RecentPlane> seen;

static RecentPlane* findSeen(const Aircraft& a) {
  for (RecentPlane& p : seen) {
    // The same plane back as another flight is a new entry. Its callsign often
    // arrives a little after its position.
    if (p.a.hex == a.hex &&
        (p.a.callsign == a.callsign || p.a.callsign.isEmpty() || a.callsign.isEmpty()))
      return &p;
  }
  return nullptr;
}

void recentPoll(const std::vector<Aircraft>& planes) {
  // Distances are from the house, so start over if it moves.
  static float lat = settings.lat, lon = settings.lon;
  if (lat != settings.lat || lon != settings.lon) seen.clear();
  lat = settings.lat;
  lon = settings.lon;

  // All at once: growing it later needs a second, bigger block, and a restart
  // follows when memory is too broken up to have one.
  seen.reserve(MAX_RECENT);

  uint32_t now = millis();
  for (RecentPlane& p : seen) p.here = false;
  for (const Aircraft& a : planes) {
    RecentPlane* p = findSeen(a);
    if (!p) {
      if (seen.size() >= MAX_RECENT)
        seen.erase(std::min_element(seen.begin(), seen.end(), [now](const RecentPlane& x, const RecentPlane& y) {
          return now - x.lastSeenMs > now - y.lastSeenMs;
        }));
      seen.emplace_back();
      p = &seen.back();
      p->a = a;
    }
    String callsign = a.callsign.length() ? a.callsign : p->a.callsign;
    if (a.distKm < p->a.distKm) p->a = a;
    if (p->a.callsign != callsign) {
      p->a.callsign = callsign;
      p->a.kind = a.kind;
    }
    p->here = true;
    p->lastSeenMs = now;
    if (!p->routeLooked) p->routeLooked = peekRoute(callsign, p->route, &a);
  }
}

std::vector<const RecentPlane*> recentGone() {
  uint32_t now = millis();
  std::vector<const RecentPlane*> out;
  for (const RecentPlane& p : seen) {
    if (!p.here && now - p.lastSeenMs <= settings.recentMin * 60000UL && (settings.kindMask & (1 << p.a.kind)))
      out.push_back(&p);
  }
  std::sort(out.begin(), out.end(), [now](const RecentPlane* x, const RecentPlane* y) {
    return now - x->lastSeenMs < now - y->lastSeenMs;
  });
  return out;
}
