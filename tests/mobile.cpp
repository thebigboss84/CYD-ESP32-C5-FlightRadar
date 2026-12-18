#include "Mobile.h"
#include <cassert>

int main() {
  assert(!Mobile::night(80, 12, 0, 0));
  assert(Mobile::night(80, 12, 0, 180));
  assert(!Mobile::night(172, 0, 80, 0));
  assert(Mobile::night(355, 12, 80, 0));
  assert(!strcmp(Mobile::operatorHint("SWA123"), "Southwest"));
  assert(!Mobile::operatorHint("SWAT"));
  assert(!Mobile::operatorHint(""));

  assert(!strcmp(Mobile::categoryName(8), "Rotorcraft"));
  assert(!strcmp(Mobile::categoryName(255), "Unknown"));
  Mobile::History h{};
  for (int i=0; i<6; ++i) h.add("abc123", 1000 + i*90, i, -80);
  assert(h.count == 4 && h.points[0].lat == 5 && h.points[3].lat == 2);
  h.add("abc123", 1450, 5, -80);
  assert(h.points[1].lat == 4);
  h.add("abc123", 1800, 6, -80);
  assert(h.count == 1);
  h.add("def456", 1890, 7, -80);
  assert(h.count == 1 && h.points[0].lat == 7);
  h.add("def456", 1840, 8, -80);
  assert(h.count == 1);
}
