// Run with c++ -std=c++11 -Iinclude tests/units.cpp -o /tmp/units && /tmp/units
#include "Units.h"
#include <cassert>
#include <cmath>

int main() {
  assert(Units::fahrenheit(-40) == -40);
  assert(Units::fahrenheit(0) == 32);
  assert(Units::fahrenheit(100) == 212);
  assert(std::fabs(Units::feet(3048) - 10000) < 0.01f);
  assert(std::fabs(Units::mphFromMps(26.8224f) - 60) < 0.001f);
  assert(std::fabs(Units::mphFromKmh(96.56064f) - 60) < 0.001f);

  const int km[] = {25, 50, 100, 150, 250};
  const int mi[] = {16, 31, 62, 93, 155};
  for (int i = 0; i < 5; ++i)
    assert(std::lround(Units::miles(km[i])) == mi[i]);

  char place[48];
  Units::formatPlace(place, sizeof(place), "8 km NE of Ridgecrest");
  assert(strcmp(place, "5.0 mi NE of Ridgecrest") == 0);
  Units::formatPlace(place, sizeof(place), "Northern California");
  assert(strcmp(place, "Northern California") == 0);
  Units::formatPlace(place, 8, "8 km NE of Ridgecrest");
  assert(place[7] == 0);
}
