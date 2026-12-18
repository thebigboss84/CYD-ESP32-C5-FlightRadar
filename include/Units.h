#pragma once

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Keep API, geometry and saved settings in their original units.
namespace Units {
constexpr float miles(float km) { return km / 1.609344f; }
constexpr float mphFromKmh(float kmh) { return miles(kmh); }
constexpr float mphFromMps(float mps) { return mps / 0.44704f; }
constexpr float feet(float meters) { return meters / 0.3048f; }
constexpr float fahrenheit(float c) { return c * 1.8f + 32.0f; }

// USGS often includes a second distance, e.g. "8 km NE of Ridgecrest".
inline void formatPlace(char *out, size_t size, const char *place) {
  char *end;
  float km = strtof(place, &end);
  if (end != place && strncmp(end, " km ", 4) == 0)
    snprintf(out, size, "%.1f mi %s", miles(km), end + 4);
  else
    snprintf(out, size, "%s", place);
}
}
