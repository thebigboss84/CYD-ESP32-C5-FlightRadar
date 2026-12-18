#include "Units.h"
#include "IssView.h"
#include "DisplayEngine.h"
#include "IssClient.h"
#include "OpenSkyClient.h"
#include <math.h>

static float normalizeLongitude(float lon) {
  while (lon > 180.0f) lon -= 360.0f;
  while (lon < -180.0f) lon += 360.0f;
  return lon;
}

static bool projectOnGlobe(float lat, float lon, float centerLon,
                           int centerX, int centerY, int radius,
                           int &x, int &y) {
  float latRad = lat * (float)M_PI / 180.0f;
  float lonRad = normalizeLongitude(lon - centerLon) * (float)M_PI / 180.0f;
  if (cosf(latRad) * cosf(lonRad) < 0.0f) return false;

  x = centerX + (int)(radius * cosf(latRad) * sinf(lonRad));
  y = centerY - (int)(radius * sinf(latRad));
  return true;
}

static void drawEarthView(Arduino_GFX *gfx, const IssRecord &iss,
                          float observerLat, float observerLon) {
  const int globeX = 250;
  const int globeY = CONTENT_Y + 94;
  const int globeR = 55;
  const float centerLon = normalizeLongitude(observerLon +
      normalizeLongitude(iss.lon - observerLon) * 0.5f);

  gfx->fillCircle(globeX, globeY, globeR, 0x010A);
  gfx->drawCircle(globeX, globeY, globeR, COL_CYAN);

  for (int latitude = -60; latitude <= 60; latitude += 30) {
    float latRad = latitude * (float)M_PI / 180.0f;
    int y = globeY - (int)(globeR * sinf(latRad));
    int halfWidth = (int)(globeR * cosf(latRad));
    gfx->drawFastHLine(globeX - halfWidth, y, halfWidth * 2, COL_DIM_GRAY);
  }

  for (int longitude = -60; longitude <= 60; longitude += 60) {
    int previousX = 0;
    int previousY = 0;
    bool hasPreviousPoint = false;
    for (int latitude = -90; latitude <= 90; latitude += 3) {
      int x, y;
      if (!projectOnGlobe((float)latitude, centerLon + longitude, centerLon,
                          globeX, globeY, globeR, x, y)) {
        hasPreviousPoint = false;
        continue;
      }
      if (hasPreviousPoint) gfx->drawLine(previousX, previousY, x, y, COL_DIM_GRAY);
      previousX = x;
      previousY = y;
      hasPreviousPoint = true;
    }
  }

  int observerX, observerY;
  if (projectOnGlobe(observerLat, observerLon, centerLon,
                     globeX, globeY, globeR, observerX, observerY)) {
    gfx->fillCircle(observerX, observerY, 3, COL_CYAN);
    gfx->drawCircle(observerX, observerY, 5, COL_WHITE);
    gfx->setTextColor(COL_CYAN);
    gfx->setCursor(observerX - 9, observerY - 12);
    gfx->print("YOU");
  }

  int issX, issY;
  if (projectOnGlobe(iss.lat, iss.lon, centerLon,
                     globeX, globeY, globeR, issX, issY)) {
    gfx->fillCircle(issX, issY, 4, COL_YELLOW);
    gfx->drawCircle(issX, issY, 6, COL_WHITE);
    gfx->setTextColor(COL_YELLOW);
    gfx->setCursor(issX - 9, issY + 9);
    gfx->print("ISS");
  }

  gfx->setTextColor(COL_CYAN);
  gfx->setCursor(globeX - 27, globeY + globeR + 8);
  gfx->print("EARTH VIEW");
}

void IssView::draw(const char *cityName, float observerLat, float observerLon) {
  Arduino_GFX *gfx = DisplayEngine::getGfx();
  if (!gfx) return;

  gfx->fillRect(0, CONTENT_Y, SCREEN_W, CONTENT_H, COL_BG_DARK);

  const IssRecord &iss = IssClient::getData();
  if (!iss.valid) {
    gfx->setTextColor(COL_GRAY);
    gfx->setTextSize(1);
    gfx->setCursor(80, CONTENT_Y + 80);
    gfx->print("Acquiring ISS orbital telemetry...");
    return;
  }

  gfx->setTextSize(1);
  gfx->setTextColor(COL_PURPLE);
  gfx->setCursor(10, CONTENT_Y + 8);
  gfx->print("ISS ORBIT / EARTH VIEW");
  gfx->drawFastHLine(10, CONTENT_Y + 20, SCREEN_W - 20, COL_DIM_GRAY);

  int boxY = CONTENT_Y + 28;
  gfx->setTextColor(COL_GRAY);
  gfx->setCursor(10, boxY); gfx->print("LATITUDE:  ");
  gfx->setTextColor(COL_WHITE);
  gfx->printf("%7.2f deg %s", fabsf(iss.lat), iss.lat >= 0 ? "N" : "S");

  gfx->setCursor(10, boxY + 16);
  gfx->setTextColor(COL_GRAY); gfx->print("LONGITUDE: ");
  gfx->setTextColor(COL_WHITE);
  gfx->printf("%7.2f deg %s", fabsf(iss.lon), iss.lon >= 0 ? "E" : "W");

  gfx->setCursor(10, boxY + 32);
  gfx->setTextColor(COL_GRAY); gfx->print("ALTITUDE:  ");
  gfx->setTextColor(COL_CYAN);
  gfx->printf("%.1f mi", Units::miles(iss.alt_km));

  gfx->setCursor(10, boxY + 48);
  gfx->setTextColor(COL_GRAY); gfx->print("VELOCITY:  ");
  gfx->setTextColor(COL_YELLOW);
  gfx->printf("%.0f mph", Units::mphFromKmh(iss.velocity_kmh));

  gfx->setCursor(10, boxY + 64);
  gfx->setTextColor(COL_GRAY); gfx->print("SUNLIGHT:  ");
  gfx->setTextColor(iss.daylight ? COL_YELLOW : COL_CYAN);
  gfx->print(iss.daylight ? "DAYLIGHT" : "ECLIPSED");

  gfx->drawFastHLine(10, boxY + 80, 168, COL_DIM_GRAY);
  gfx->setCursor(10, boxY + 88);
  gfx->setTextColor(COL_GRAY);
  gfx->printf("FROM %.18s", cityName);

  gfx->setCursor(10, boxY + 104);
  gfx->setTextColor(COL_WHITE);
  gfx->printf("RANGE: %.0f mi", Units::miles(iss.dist_km));

  gfx->setCursor(10, boxY + 120);
  gfx->printf("BEARING: %.0f deg %s", iss.bearing, OpenSkyClient::getCompassDir(iss.bearing));

  float theta = iss.dist_km / 6371.0f;
  float earthRadius = 6371.0f;
  float orbitalRadius = earthRadius + (iss.alt_km > 100.0f ? iss.alt_km : 420.0f);
  float slantRange = sqrtf(earthRadius * earthRadius + orbitalRadius * orbitalRadius -
                           2.0f * earthRadius * orbitalRadius * cosf(theta));
  float sinElevation = (orbitalRadius * cosf(theta) - earthRadius) / slantRange;
  float elevationDeg = asinf(constrain(sinElevation, -1.0f, 1.0f)) * 180.0f / (float)M_PI;

  gfx->setCursor(10, boxY + 136);
  gfx->setTextColor(elevationDeg > 0.0f ? COL_GREEN : COL_DIM_GRAY);
  gfx->printf("ELEV: %+.0f deg %s", elevationDeg,
              elevationDeg > 0.0f ? "ABOVE HORIZON" : "BELOW HORIZON");

  drawEarthView(gfx, iss, observerLat, observerLon);

  if (elevationDeg > 5.0f && iss.daylight) {
    int alertY = CONTENT_Y + CONTENT_H - 18;
    gfx->fillRoundRect(6, alertY, SCREEN_W - 12, 16, 3, 0x02E5);
    gfx->drawRoundRect(6, alertY, SCREEN_W - 12, 16, 3, COL_CYAN);
    gfx->setTextColor(COL_WHITE);
    gfx->setCursor(12, alertY + 4);
    gfx->printf("LOOK UP! ISS %.0f deg %s  ELEV +%.0f deg",
                iss.bearing, OpenSkyClient::getCompassDir(iss.bearing), elevationDeg);
  }
}
