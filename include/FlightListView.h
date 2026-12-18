#pragma once

#include <Arduino.h>
#include "AppConfig.h"

class FlightListView {
public:
  static void draw();
  static void drawDetail(int index);
  static void handleTouch(int tx, int ty);
  static void clearDetail();

private:
  static void drawRow(int flightIdx, int displayRow, bool isSelected);

  static int selectedFlightIdx;
  static int currentPage;
};
