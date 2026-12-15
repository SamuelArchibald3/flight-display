// g++ -std=c++11 test/metric_line_test.cpp -o metric_test && ./metric_test
#undef NDEBUG
#include "../src/metric_line.h"

#include <cassert>
#include <cstdio>

int main() {
  MetricText alt{"Alt", "4.1k", "ft", ""}, spd{"Spd", "250", "mph", ""};
  MetricText vr{"Vr", "-1280", "fpm", ""}, dst{"Dst", "25", "km", " S"};
  MetricText a[] = {alt, spd}, b[] = {vr, dst}, c[] = {alt, vr};
  assert(metricLine(a, 2, 21) == "Alt:4.1kft,Spd:250mph");
  assert(metricLine(b, 2, 21) == "Vr:-1280fpm,Dst:25km");    // tail dropped
  assert(metricLine(c, 2, 21) == "Alt:4.1k,Vr:-1280fpm");    // first unit dropped
  assert(metricLine(c, 2, 17) == "Alt:4.1k,Vr:-1280");       // both units dropped
  assert(metricLine(c, 2, 10) == "Alt:4.1k,V");
  assert(metricLine(&dst, 1, 21) == "Dst:25km S");
  puts("metric_line: ok");
}
