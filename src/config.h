#pragma once

// Raise this for each release: pushing a new number to GitHub builds and
// publishes it (.github/workflows/release.yml), and displays can install it.
#define FIRMWARE_VERSION "2.1"
#define OTA_REPO "SamuelArchibald3/flight-display"

// ---------------------------------------------------------------------------
// Wiring: ESP32-S3 GPIO -> HUB75 input connector on panel 1.
// These pins avoid the S3's strapping pins (0, 3, 45, 46), the USB pins
// (19, 20), the UART pins (43, 44) and the octal PSRAM pins (33-37).
// Change them here if your board labels differ; see README for the
// connector pinout.
// ---------------------------------------------------------------------------
#define PIN_R1 4
#define PIN_G1 5
#define PIN_B1 6
#define PIN_R2 7
#define PIN_G2 15
#define PIN_B2 16
#define PIN_A 9
#define PIN_B 10
#define PIN_C 11
#define PIN_D 12
#define PIN_E 13  // needed for 64-row (1/32 scan) panels
#define PIN_LAT 14
#define PIN_OE 17
#define PIN_CLK 21

// Panel layout: two 64x64 panels side by side = 128x64. Panel 1 (the
// one wired to the ESP32) is on the RIGHT seen from the front.
#define PANEL_W 64
#define PANEL_H 64
#define PANEL_CHAIN 2
#define SCREEN_W (PANEL_W * PANEL_CHAIN)
#define SCREEN_H PANEL_H

// Some Waveshare panels use an FM6126A driver chip that needs an init
// sequence. If the panels stay black or show garbage, set this to 1.
#define USE_FM6126A_DRIVER 0

// If pixels look shifted by one or text is smeared, try toggling this.
#define PANEL_CLKPHASE false

// ---------------------------------------------------------------------------
// Network
// ---------------------------------------------------------------------------
#define SETUP_AP_NAME "FlightDisplay-Setup"
#define MDNS_NAME "flightdisplay"  // settings page at http://flightdisplay.local
#define HTTP_USER_AGENT "FlightDisplay/1.0 (ESP32 hobby project)"

// How often to ask adsb.lol for planes nearby. 10-15 s is polite and plenty
// for planes passing overhead.
#define POLL_INTERVAL_MS 12000

// After this many failed fetches in a row, show the clock with "offline".
#define MAX_FAILS_BEFORE_OFFLINE 3
