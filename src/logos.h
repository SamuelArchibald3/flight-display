#pragma once
#include <Arduino.h>

#include <vector>

// Airline logos, 32x32 RGB565, shown on the left of the flight screen.
//
// Where they come from, in order:
//   1. a RAM cache of recently shown logos
//   2. flash (LittleFS /logos/<CODE>.bin): logos fetched earlier, uploaded or
//      picked in the web app, or bulk-downloaded with "Download common airlines"
//   3. the internet: the sources in logos.cpp (square logos first), decoded
//      from PNG on the board, then saved to flash
// If none of those work, the display draws a coloured badge with the code.

#define LOGO_SIZE 32
#define LOGO_BYTES (LOGO_SIZE * LOGO_SIZE * 2)

bool logosBegin();

// Returns the logo for an airline, or nullptr. With allowFetch, a missing
// logo is downloaded (blocking, ~1 s); failures are remembered for a while.
const uint16_t* logoGet(const String& iata, const String& icao, bool allowFetch);

// True if a logo for this airline is stored in flash (no download, no decode).
bool logoHas(const String& iata, const String& icao);

// Save / remove a logo under an airline code (IATA "AC" or ICAO "ACA").
bool logoSave(const String& code, const uint16_t* px);
bool logoDelete(const String& code);
void logoDeleteAll();

// Codes of all logos stored in flash.
std::vector<String> logoList();

// Path in LittleFS for a code (for streaming it to the web app).
String logoPath(const String& code);

// Forget failed downloads, e.g. after the logo URL setting changes.
void logoForgetFailures();

// Logo sources, best first: a custom URL (if set in settings), then
// square logos, Kiwi's square logos, and wide logos cropped to the symbol.
enum LogoResult { LOGO_NONE, LOGO_OK, LOGO_BADGE };
int logoSourceCount();
const char* logoSourceName(int i);
// Download one source's version (for the app's "Change logo" picker).
LogoResult logoFetchFrom(int source, const String& iata, const String& icao, uint16_t* out);

// "Download common airlines": fetch ~120 airlines' logos in the background,
// skipping ones already stored. Call logosLoop() from the main loop.
void logoPrefetchStart();
void logoPrefetchStatus(int& done, int& total, int& got, bool& running);
void logosLoop();
