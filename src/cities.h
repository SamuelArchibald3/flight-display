#pragma once
#include <Arduino.h>

// The city nearest to a position, from the list built into the firmware
// (assets/cities.bin), and how far away it is. Works without the internet.
String nearestCity(float lat, float lon, float& km);
