#pragma once
#include <Arduino.h>
#include <time.h>

#include "flights.h"

bool displayBegin();
void displaySetBrightnessPct(uint8_t pct);  // 0 turns the panel off

// Full-screen frames. Each call draws a whole new frame and shows it.
// index/total: which of the cycled planes this is (for the page dots).
// more: planes in range beyond the ones being cycled (shown as "+N").
// On a followed flight, index 1 shows what it's doing instead of the numbers.
// Slides in from below when settings.animate is on and the plane changed.
void drawFlight(const Aircraft& a, const Route& r, int index, int total, int more);
void drawClock(const struct tm& t, bool offline, int planesFiltered);
void drawBlank();
void displayTick();  // call often: scrolls an airline name too long to fit
void drawMessage(const char* l1, const char* l2 = "", const char* l3 = "",
                 const char* l4 = "");

// The last frame shown, 128x64 RGB565 (row-major), for the web app preview.
const uint16_t* displayFrame();
