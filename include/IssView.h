#pragma once

#include <Arduino.h>
#include "AppConfig.h"

class IssView {
public:
  static void draw(const char *cityName, float observerLat, float observerLon);
};
