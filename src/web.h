#pragma once
#include <Arduino.h>

#include <vector>

#include "flights.h"

// Shared state owned by main.cpp, read (and a little of it written) by the
// web app.
extern std::vector<Aircraft> gPlanes;
extern int gFilteredOut;
extern int gFetchFails;
extern uint32_t gLastFetchMs;
extern String gShowingHex;
extern bool gSleeping;
extern String gPinHex;
extern uint32_t gPinUntil;
extern bool gRedraw;

void webBegin();
void webLoop();

// True once after settings were saved, so main can refetch and redraw.
bool webConsumeRefresh();
