// Flight display: shows the planes flying over the house on a 128x64 LED
// matrix, FlightWall-style, with a clock when the sky is quiet. A web app at
// http://flightdisplay.local (same Wi-Fi) shows what's overhead and changes
// every setting.
//
// Flow: Wi-Fi (setup portal on first boot) -> NTP time -> every 12 s fetch
// planes within the radius -> look up routes ahead of time (cached) -> cycle
// through the closest few -> clock (or blank) if nothing is nearby.

#include <Arduino.h>
#include <ESPmDNS.h>
#include <WiFi.h>
#include <WiFiManager.h>
#include <time.h>

#include "config.h"
#include "display.h"
#include "flights.h"
#include "follow.h"
#include "logos.h"
#include "ota.h"
#include "recent.h"
#include "settings.h"
#include "web.h"

// Shared with web.cpp
std::vector<Aircraft> gPlanes;  // everything in range that passed the filters
int gFilteredOut = 0;           // in range but removed by filters
int gFetchFails = 0;
uint32_t gLastFetchMs = 0;
String gShowingHex;             // plane on the display right now ("" = clock)
bool gSleeping = false;         // night mode "off": screen dark
String gPinHex;                 // plane picked in the web app
uint32_t gPinUntil = 0;
bool gRedraw = false;           // web app asks for an immediate redraw

static const uint32_t BRIGHTNESS_CHECK_MS = 30000;
static const int ROUTE_PREFETCH = 10;      // look up routes for the closest N
static const int ROUTE_FETCH_PER_POLL = 3; // at most this many network lookups per poll

static std::vector<int> showIdx;  // indexes into gPlanes that may be displayed
static uint32_t lastPoll = 0, lastRotate = 0, lastBrightnessCheck = 0;
static int rotIdx = 0;
static int followPage = 0;        // followed flight: 0 its numbers, 1 what it's doing
static uint32_t lastFollowFlip = 0;
static int lastMinuteDrawn = -1;

static bool isNight(int hour) {
  int s = settings.nightStartHour, e = settings.nightEndHour;
  if (s == e) return false;
  return s < e ? (hour >= s && hour < e) : (hour >= s || hour < e);
}

static void render(bool force);

// This board's printed antenna can be thrown off by the frame and wires, and
// then full transmit power may work worse than low. Start low, and swap each
// time the connection drops, so it settles on whichever one holds.
static void wifiSetup() {
  WiFi.setSleep(false);  // dozing between beacons drops a weak connection
  WiFi.onEvent([](arduino_event_id_t event, arduino_event_info_t info) {
    static bool low = true;
    if (event == ARDUINO_EVENT_WIFI_STA_DISCONNECTED) {
      // our own disconnects (part of every retry) say nothing about the signal
      if (info.wifi_sta_disconnected.reason == WIFI_REASON_ASSOC_LEAVE) return;
      low = !low;
      Serial.printf("Wi-Fi lost (reason %d), trying %s power\n",
                    info.wifi_sta_disconnected.reason, low ? "low" : "full");
    } else if (event == ARDUINO_EVENT_WIFI_AP_START) {
      low = true;
    } else if (event != ARDUINO_EVENT_WIFI_STA_START) {
      return;
    }
    WiFi.setTxPower(low ? WIFI_POWER_8_5dBm : WIFI_POWER_19_5dBm);
  });
}

static void applyBrightness() {
  struct tm t;
  bool night = getLocalTime(&t, 0) && isNight(t.tm_hour);
  bool sleep = !settings.screenOn || (night && settings.nightMode == 1);
  if (!settings.screenOn) {  // these would be out of date once it's back on
    gPlanes.clear();
    showIdx.clear();
    gFetchFails = 0;
  }
  if (sleep != gSleeping) {
    gSleeping = sleep;
    if (sleep) {
      drawBlank();
      gShowingHex = "";
    } else {
      render(true);
    }
  }
  displaySetBrightnessPct(sleep ? 0 : (night ? settings.brightNightPct : settings.brightDayPct));
}

// Look up routes for the closest planes before they're shown, a few per poll,
// so the web app list has them and "hide unknown routes" can work.
static void prefetchRoutes() {
  int fetched = 0;
  for (size_t i = 0; i < gPlanes.size() && (int)i < ROUTE_PREFETCH; i++)
    if (findMissingType(gPlanes[i])) break;  // one new lookup per poll
  for (size_t i = 0; i < gPlanes.size() && (int)i < ROUTE_PREFETCH; i++) {
    Route r;
    if (peekRoute(gPlanes[i].callsign, r, &gPlanes[i])) continue;
    if (fetched >= ROUTE_FETCH_PER_POLL) break;
    lookupRoute(gPlanes[i].callsign, &gPlanes[i]);
    fetched++;
  }
}

static void buildShowList() {
  showIdx.clear();
  for (size_t i = 0; i < gPlanes.size(); i++) {
    if (settings.hideNoRoute) {
      Route r;
      if (!peekRoute(gPlanes[i].callsign, r, &gPlanes[i]) || !r.known) continue;
    }
    showIdx.push_back((int)i);
  }
}

static void poll() {
  std::vector<Aircraft> fresh;
  int filtered = 0;
  if (fetchNearby(fresh, &filtered)) {
    gPlanes.swap(fresh);
    gFilteredOut = filtered;
    gFetchFails = 0;
    gLastFetchMs = millis();
    Serial.printf("[planes] %u in range (%d filtered out)\n", (unsigned)gPlanes.size(), filtered);
    for (size_t i = 0; i < gPlanes.size() && i < 5; i++) {
      const Aircraft& a = gPlanes[i];
      Serial.printf("  %-8s %-5s %6d ft %4d kt %5.1f km %s\n", a.callsign.c_str(), a.type.c_str(),
                    a.altFt, a.speedKt, a.distKm, compassPoint(a.bearingDeg));
    }
    prefetchRoutes();
    recentPoll(gPlanes);
  } else {
    gFetchFails++;
    // Keep showing the last planes for a little while; then fall back to the clock.
    if (gFetchFails >= MAX_FAILS_BEFORE_OFFLINE) gPlanes.clear();
  }
  buildShowList();
  followPoll();
}

static int findPlane(const String& hex) {
  if (hex.isEmpty()) return -1;
  for (size_t i = 0; i < gPlanes.size(); i++)
    if (gPlanes[i].hex == hex) return (int)i;
  return -1;
}

static void render(bool force) {
  if (gSleeping) return;

  // A plane picked in the web app stays on screen for a while.
  int pinned = millis() < gPinUntil ? findPlane(gPinHex) : -1;
  if (pinned >= 0) {
    const Aircraft& a = gPlanes[pinned];
    drawFlight(a, lookupRoute(a.callsign, &a), 0, 1, 0);
    gShowingHex = a.hex;
    lastMinuteDrawn = -1;
    return;
  }

  // The followed flight stays on screen until it lands.
  if (const Aircraft* a = followPlane()) {
    if (!force && gShowingHex == a->hex) return;  // redrawn after every poll
    drawFlight(*a, followRoute(), followPage, 1, 0);
    gShowingHex = a->hex;
    lastMinuteDrawn = -1;
    return;
  }

  if (!showIdx.empty()) {
    int n = min((int)showIdx.size(), (int)settings.maxPlanes);
    int more = (int)showIdx.size() - n;
    int idx = rotIdx % n;
    const Aircraft& a = gPlanes[showIdx[idx]];
    drawFlight(a, lookupRoute(a.callsign, &a), idx, n, more);
    gShowingHex = a.hex;
    lastMinuteDrawn = -1;  // redraw the clock as soon as planes leave
    return;
  }

  gShowingHex = "";
  struct tm t;
  if (getLocalTime(&t, 0)) {
    if (force || t.tm_min != lastMinuteDrawn) {
      drawClock(t, gFetchFails >= MAX_FAILS_BEFORE_OFFLINE, gFilteredOut);
      lastMinuteDrawn = t.tm_min;
    }
  } else if (force) {
    drawMessage("Flight Display", "waiting for", "time sync...");
  }
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("\nFlight Display starting");

  settingsLoad();
  logosBegin();
  if (!displayBegin()) Serial.println("Display init failed (check pins / PSRAM settings)");
  drawMessage("Flight Display", "starting...");

  wifiSetup();
  WiFi.mode(WIFI_STA);
#ifdef SIMULATOR
  // Wokwi's virtual access point; there's no phone to run the setup portal.
  drawMessage("Simulator", "joining", "Wokwi-GUEST...");
  WiFi.begin("Wokwi-GUEST", "", 6);
  while (WiFi.status() != WL_CONNECTED) delay(100);
#else
  WiFiManager wm;
  wm.setConnectTimeout(20);
  // After a power cut the router can take longer to start than the display:
  // with nobody using the setup page, restart and try the saved Wi-Fi again.
  wm.setConfigPortalTimeout(180);
  wm.setAPCallback([](WiFiManager*) {
    Serial.println("Wi-Fi setup portal open: " SETUP_AP_NAME);
    drawMessage("Wi-Fi setup", "On your phone join:", SETUP_AP_NAME, "then pick home Wi-Fi");
  });
  if (!wm.autoConnect(SETUP_AP_NAME)) {
    drawMessage("Wi-Fi failed", "restarting...");
    delay(3000);
    ESP.restart();
  }
#endif
  WiFi.setAutoReconnect(true);
  Serial.printf("Connected to %s, IP %s\n", WiFi.SSID().c_str(), WiFi.localIP().toString().c_str());

  configTzTime(settings.tz.c_str(), "pool.ntp.org", "time.google.com");

  if (MDNS.begin(MDNS_NAME)) MDNS.addService("http", "tcp", 80);
  webBegin();
  otaConfirmBoot();

  String ip = WiFi.localIP().toString();
  drawMessage("Connected!", ip.c_str(), "open the app at:", MDNS_NAME ".local");
  delay(5000);

  applyBrightness();
  lastPoll = millis() - POLL_INTERVAL_MS;  // fetch straight away
}

void loop() {
  webLoop();
  otaLoop();    // installs an update if the web app asked for one
  logosLoop();  // background "Download common airlines", if running
  registryLoop();  // the daily list of Canadian airliners
  uint32_t now = millis();

  bool refresh = webConsumeRefresh();  // settings were saved
  if (refresh) applyBrightness();

  int count = min((int)showIdx.size(), (int)settings.maxPlanes);

  if (settings.screenOn && (refresh || now - lastPoll >= POLL_INTERVAL_MS)) {
    lastPoll = now;
    poll();
    // Keep showing the same plane across polls instead of jumping back to
    // the first one, so every plane gets its turn.
    count = min((int)showIdx.size(), (int)settings.maxPlanes);
    bool stillHere = false;
    for (int i = 0; i < count; i++) {
      if (gPlanes[showIdx[i]].hex == gShowingHex) {
        rotIdx = i;
        stillHere = true;
      }
    }
    if (!stillHere) {
      rotIdx = 0;
      lastRotate = millis();
    }
    render(true);
  } else if (gRedraw) {
    gRedraw = false;
    render(true);
  } else if (millis() < gPinUntil && findPlane(gPinHex) >= 0) {
    // pinned: nothing to rotate
  } else if (followPlane()) {
    if (now - lastFollowFlip >= settings.secondsPerPlane * 1000UL) {
      lastFollowFlip = now;
      followPage = !followPage;
      render(true);
    }
  } else if (count > 1 && now - lastRotate >= settings.secondsPerPlane * 1000UL) {
    lastRotate = now;
    rotIdx = (rotIdx + 1) % count;
    render(true);
  } else if (gPinUntil && now >= gPinUntil) {
    gPinUntil = 0;  // pin just expired: back to cycling
    gPinHex = "";
    render(true);
  } else if (showIdx.empty()) {
    render(false);  // clock: only redraws when the minute changes
  }

  if (!gSleeping) displayTick();

  // The Wi-Fi library reconnects by itself, but gives up on some errors.
  static uint32_t wifiOkMs = 0;
  if (WiFi.status() == WL_CONNECTED) {
    wifiOkMs = millis();
  } else if (millis() - wifiOkMs >= 30000) {
    wifiOkMs = millis();
    WiFi.reconnect();
  }

  if (now - lastBrightnessCheck >= BRIGHTNESS_CHECK_MS) {
    lastBrightnessCheck = now;
    applyBrightness();
  }

  delay(5);
}
