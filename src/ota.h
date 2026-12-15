#pragma once
#include <Arduino.h>

// Wi-Fi updates from GitHub releases (see OTA_REPO in config.h).

// Asks GitHub for the latest release's version ("2.2"). False if it can't.
bool otaLatest(String& version);

void otaRequest();      // install the latest release on the next otaLoop()
void otaLoop();         // blocks while installing, then restarts the board
void otaConfirmBoot();  // this firmware works: don't roll back to the last one

extern String gOtaError;  // why the last install failed ("" = it didn't)
