#pragma once
// Fits two numbers on one line of the FlightWall layout. Needs no hardware, so
// it can be checked on a PC: see test/metric_line_test.cpp.
#include <string>

struct MetricText {
  std::string tag;    // "Dst"
  std::string value;  // "25"
  std::string unit;   // "km"
  std::string tail;   // " S", nice to have
};

// "Alt:4.1kft,Spd:250mph". If that's too long, drops the tails, then the first
// number's unit, then every unit.
inline std::string metricLine(const MetricText* m, int n, size_t maxChars) {
  std::string line;
  for (int drop = 0; drop <= 3; drop++) {
    line.clear();
    for (int i = 0; i < n; i++) {
      if (i) line += ",";
      line += m[i].tag + ":" + m[i].value;
      if (drop < 2 || (drop == 2 && i > 0)) line += m[i].unit;
      if (drop == 0) line += m[i].tail;
    }
    if (line.size() <= maxChars) return line;
  }
  return line.substr(0, maxChars);
}
