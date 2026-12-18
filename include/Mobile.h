#pragma once
#include <math.h>
#include <stdint.h>
#include <string.h>

namespace Mobile {
constexpr float rad = 0.01745329252f;

// Approximate solar elevation from UTC and location. Civil twilight avoids
// switching brightness as soon as the sun dips below the horizon.
inline bool night(int day, float utcHours, float lat, float lon) {
  float dec = 23.44f * rad * sinf((day - 80) * 360 * rad / 365.25f);
  float hour = (15 * (utcHours - 12) + lon) * rad;
  float elevationSin = sinf(lat * rad) * sinf(dec) + cosf(lat * rad) * cosf(dec) * cosf(hour);
  return elevationSin < sinf(-6 * rad);
}

inline const char *operatorHint(const char *id) {
  struct Operator { const char *code, *name; };
  static const Operator operators[] = {
    {"AAL","American"}, {"UAL","United"}, {"DAL","Delta"}, {"SWA","Southwest"},
    {"JBU","JetBlue"}, {"ASA","Alaska"}, {"FFT","Frontier"}, {"SKW","SkyWest"},
    {"AAY","Allegiant"}, {"RPA","Republic"}, {"ENY","Envoy"}, {"FDX","FedEx"},
    {"UPS","UPS"}, {"ACA","Air Canada"}, {"BAW","British Airways"}, {"DLH","Lufthansa"}
  };
  if (strlen(id) >= 4 && id[3] >= '0' && id[3] <= '9')
    for (auto &op : operators)
      if (strncmp(id, op.code, 3) == 0) return op.name;
  return nullptr;
}

inline const char *categoryName(unsigned category) {
  static const char *const labels[] = {
    "Unknown", "Unknown", "Light", "Small", "Large", "High-vortex large",
    "Heavy", "High performance", "Rotorcraft", "Glider", "Lighter than air",
    "Parachutist", "Ultralight", "Unknown", "UAV", "Space vehicle",
    "Emergency vehicle", "Service vehicle", "Point obstacle",
    "Cluster obstacle", "Line obstacle"
  };
  return category < sizeof(labels)/sizeof(labels[0]) ? labels[category] : "Unknown";
}

struct Position { float lat, lon; };
struct History {
  char id[8];
  uint32_t stamp;
  Position points[4];
  int count;

  void add(const char *icao, uint32_t epoch, float lat, float lon) {
    if (strcmp(icao, id) || epoch < stamp || epoch - stamp > 210) count = 0;
    if (count && epoch == stamp) return;
    strncpy(id, icao, sizeof(id)-1);
    id[sizeof(id)-1] = 0;
    if (count < 4) ++count;
    for (int i = count-1; i > 0; --i) points[i] = points[i-1];
    points[0] = {lat, lon};
    stamp = epoch;
  }
};
}
