#include "Units.h"
#include "FlightRadarView.h"
#include "DisplayEngine.h"
#include "OpenSkyClient.h"
#include "SeismicClient.h"
#include "GpsManager.h"
#include "FlightListView.h"
#include "Mobile.h"
#include <math.h>

float FlightRadarView::sweepAngle = 0.0f;
float FlightRadarView::currentRadiusKm = 100.0f;
TrafficFilter FlightRadarView::activeFilter = FILTER_ALL;
static float scanRadiusKm = 0.0f;

static bool courseUp = false;
static float rotationDeg = 0;
static bool trackingCourse = false;
static char selectedId[8] = {};
struct Target { int x, y, index; };
static Target targets[MAX_TRACKED_FLIGHTS];
static int targetCount;

void FlightRadarView::clearDetail() {
  selectedId[0] = 0;
}

void FlightRadarView::cycleZoom() {
  // Only zoom out as far as the area requested from OpenSky.
  const float rangesKm[] = {25, 50, 100, 150, 250};
  float next = rangesKm[0];
  for (float range : rangesKm) {
    if (range > currentRadiusKm && range <= scanRadiusKm) {
      next = range;
      break;
    }
  }
  currentRadiusKm = next;
  Serial.printf("[Radar] Zoom scale changed to: %.0f mi\n", Units::miles(currentRadiusKm));
}

void FlightRadarView::cycleFilter() {
  activeFilter = (TrafficFilter)((activeFilter + 1) % FILTER_COUNT);
  const char *names[] = { "ALL", "MILITARY", "POLICE/HELO" };
  Serial.printf("[Radar] Traffic filter changed to: %s\n", names[activeFilter]);
}

float FlightRadarView::getZoomRadius() {
  return currentRadiusKm;
}

TrafficFilter FlightRadarView::getActiveFilter() {
  return activeFilter;
}

bool FlightRadarView::handleTouch(int tx, int ty) {
  if (selectedId[0]) {
    clearDetail();
    draw(scanRadiusKm);
    return true;
  }
  if (tx >= 250 && ty >= CONTENT_Y + CONTENT_H - 36) {
    courseUp = !courseUp;
    draw(scanRadiusKm);
    return true;
  }
  // Check touch on Top-Left HUD Card (generous hit box for finger tap)
  if (tx >= 0 && tx <= 90 && ty >= CONTENT_Y && ty <= CONTENT_Y + 48) {
    if (ty <= CONTENT_Y + 15) {
      cycleZoom();
    } else {
      cycleFilter();
    }
    draw(scanRadiusKm);
    return true;
  }
  int best = 13 * 13;
  int index = -1;
  for (int i = 0; i < targetCount; ++i) {
    int dx = tx - targets[i].x, dy = ty - targets[i].y;
    int d = dx*dx + dy*dy;
    if (d < best) {
      best = d;
      index = targets[i].index;
    }
  }
  const FlightRecord *flight = OpenSkyClient::getFlight(index);
  if (!flight) return false;
  snprintf(selectedId, sizeof(selectedId), "%s", flight->icao);
  FlightListView::drawDetail(index);
  return true;
}

bool FlightRadarView::checkSeismicBannerTouch(int tx, int ty) {
  if (selectedId[0]) return false;
  if (SeismicClient::hasActiveAlert()) {
    const FlightRecord *emg = OpenSkyClient::getEmergencyFlight();
    int bannerY = emg ? (CONTENT_Y + 62) : (CONTENT_Y + 42);
    if (tx >= 10 && tx <= SCREEN_W - 10 && ty >= bannerY && ty <= bannerY + 22) {
      return true;
    }
  }
  return false;
}

// Preserve the painted scope while animating. Only sweep through black
// pixels, so even a one-pixel trail survives every pass.
static Arduino_Canvas *scope = nullptr;

static int displayedAge = -1;

static void drawFeedAge(Arduino_GFX *gfx, int age) {
  displayedAge = age;
  gfx->fillRect(SCREEN_W - 64, CONTENT_Y + 33, 56, 8, 0x0842);
  gfx->setTextSize(1);
  gfx->setTextColor(age >= 0 && age <= 30 ? COL_GREEN : COL_YELLOW);
  gfx->setCursor(SCREEN_W - 64, CONTENT_Y + 33);
  if (age < 0) gfx->print("FEED --");
  else if (age > 999) gfx->print("FEED OLD");
  else gfx->printf("FEED %ds", age);
}

void FlightRadarView::draw(float defaultRadiusKm) {
  Arduino_GFX *gfx = DisplayEngine::getGfx();
  if (!gfx) return;

  targetCount = 0;
  if (SeismicClient::hasActiveAlert() || OpenSkyClient::hasActiveEmergency()) clearDetail();
  if (selectedId[0]) {
    for (int i = 0; i < OpenSkyClient::getCount(); ++i) {
      if (!strcmp(OpenSkyClient::getFlight(i)->icao, selectedId)) {
        FlightListView::drawDetail(i);
        return;
      }
    }
    clearDetail();
  }

  float course = GpsManager::getCourse();
  trackingCourse = courseUp && isfinite(course);
  rotationDeg = trackingCourse ? course : 0;

  // Honor the saved range on first entry, then preserve the user's touch choice.
  if (scanRadiusKm != defaultRadiusKm) {
    currentRadiusKm = defaultRadiusKm;
    scanRadiusKm = defaultRadiusKm;
  }
  float radiusKm = currentRadiusKm;

  static Arduino_Canvas cache(SCREEN_W, CONTENT_Y + CONTENT_H, nullptr);
  static bool buffered = psramFound() && cache.begin(GFX_SKIP_OUTPUT_BEGIN);
  if (buffered) {
    scope = &cache;
    gfx = scope;
  }
  // 1. Deep aerospace pitch-black canvas
  gfx->fillRect(0, CONTENT_Y, SCREEN_W, CONTENT_H, 0x0000);

  const int cx = 160;
  const int cy = 119;
  const int r  = 90;

  // 2. Dual Outer Bezel Ring (Tactical Cyan / Teal)
  gfx->drawCircle(cx, cy, r,     0x04F5); // Bright tactical cyan bezel
  gfx->drawCircle(cx, cy, r + 1, 0x0269); // Darker shadow ring

  // Compass ticks around outer rim (every 45 deg)
  for (int a = 0; a < 360; a += 45) {
    float rad = (a - rotationDeg) * Mobile::rad;
    int x1 = cx + (int)(sinf(rad) * (r - 1));
    int y1 = cy - (int)(cosf(rad) * (r - 1));
    int x2 = cx + (int)(sinf(rad) * (r - 4));
    int y2 = cy - (int)(cosf(rad) * (r - 4));
    gfx->drawLine(x1, y1, x2, y2, 0x0357);
  }

  // Cardinal direction markers
  gfx->setTextSize(1);
  const char *directions[] = {"N","E","S","W"};
  for (int i = 0; i < 4; ++i) {
    float angle = (i * 90 - rotationDeg) * Mobile::rad;
    gfx->setTextColor(i ? 0x0357 : COL_CYAN);
    gfx->setCursor(cx + (int)(94 * sinf(angle)) - 3, cy - (int)(93 * cosf(angle)) - 4);
    gfx->print(directions[i]);
  }
  int buttonY = CONTENT_Y + CONTENT_H - 29;
  gfx->fillRoundRect(252, buttonY, 64, 24, 4, 0x0842);
  gfx->drawRoundRect(252, buttonY, 64, 24, 4, 0x0269);
  gfx->setCursor(257, buttonY + 8);
  gfx->setTextColor(trackingCourse ? COL_GREEN : COL_CYAN);
  if (trackingCourse) gfx->printf("UP %03ddeg", (int)roundf(rotationDeg) % 360);
  else gfx->print(courseUp ? "N / WAIT" : "NORTH UP");

  // 3. Subtle Inner Range Rings (50% and 100% range)
  gfx->drawCircle(cx, cy, r / 2, 0x0185); // Faint dark cyan 50% ring

  // Faint gapped crosshairs
  gfx->drawFastHLine(cx - r + 6, cy, (r / 2) - 10, 0x0144);
  gfx->drawFastHLine(cx + 4,     cy, (r / 2) - 10, 0x0144);
  gfx->drawFastVLine(cx, cy - r + 6, (r / 2) - 10, 0x0144);
  gfx->drawFastVLine(cx, cy + 4,     (r / 2) - 10, 0x0144);

  // Range distance tags (top-right diagonal)
  char rBuf[16];
  gfx->setTextColor(0x02CF);
  snprintf(rBuf, sizeof(rBuf), "%.0fmi", Units::miles(radiusKm * 0.5f));
  gfx->setCursor(cx + (r / 2) - 10, cy - (r / 2) + 2);
  gfx->print(rBuf);

  snprintf(rBuf, sizeof(rBuf), "%.0fmi", Units::miles(radiusKm));
  gfx->setCursor(cx + r - 32, cy - (r * 7 / 10));
  gfx->print(rBuf);

  // Center Home / GPS Location Bullseye
  gfx->drawCircle(cx, cy, 3, 0x07E0);
  gfx->drawPixel(cx, cy, COL_WHITE);

  // 4. Corner Avionics Badges
  int count = OpenSkyClient::getCount();

  // Top-Left Badge: Range (Tap to Zoom) & Filter (Tap to Filter)
  gfx->fillRoundRect(4, CONTENT_Y + 4, 78, 34, 4, 0x0842);
  gfx->drawRoundRect(4, CONTENT_Y + 4, 78, 34, 4, 0x0269);

  gfx->setTextColor(0x8410); gfx->setCursor(8, CONTENT_Y + 7);  gfx->print("RANGE ");
  gfx->setTextColor(COL_CYAN); gfx->printf("%.0fmi", Units::miles(radiusKm));

  gfx->setTextColor(0x8410); gfx->setCursor(8, CONTENT_Y + 17); gfx->print("FILTER ");
  if (activeFilter == FILTER_ALL) {
    gfx->setTextColor(count > 0 ? 0x07E0 : COL_YELLOW); gfx->print("ALL");
  } else if (activeFilter == FILTER_MILITARY) {
    gfx->setTextColor(0xFD20); gfx->print("MIL");
  } else {
    gfx->setTextColor(0x07E0); gfx->print("HELO");
  }

  gfx->setCursor(8, CONTENT_Y + 27);
  if (GpsManager::hasFix()) {
    gfx->setTextColor(0x07E0);
    gfx->print("TAP TOP ROWS");
  } else {
    gfx->setTextColor(0x8410);
    gfx->print("TAP TOP ROWS");
  }

  // OpenSky returns nearest first. Match the badge to the current scope.
  auto inScope = [radiusKm](const FlightRecord *f) {
    if (!f || f->dist_km > radiusKm) return false;
    if (activeFilter == FILTER_MILITARY) return f->is_military;
    if (activeFilter == FILTER_HELO_POLICE) return f->is_helo_police;
    return true;
  };
  const FlightRecord *closest = nullptr;
  for (int i = 0; i < count; ++i) {
    const FlightRecord *candidate = OpenSkyClient::getFlight(i);
    if (inScope(candidate)) {
      closest = candidate;
      break;
    }
  }

  gfx->fillRoundRect(SCREEN_W - 68, CONTENT_Y + 4, 64, 39, 4, 0x0842);
  gfx->drawRoundRect(SCREEN_W - 68, CONTENT_Y + 4, 64, 39, 4, 0x0269);
  gfx->setTextColor(0x8410);
  gfx->setCursor(SCREEN_W - 64, CONTENT_Y + 6);
  gfx->print("CLOSEST");
  gfx->setCursor(SCREEN_W - 64, CONTENT_Y + 15);
  if (closest) {
    gfx->setTextColor(COL_YELLOW);
    gfx->printf("%.1fmi", Units::miles(closest->dist_km));
    gfx->setTextColor(COL_CYAN);
    gfx->setCursor(SCREEN_W - 64, CONTENT_Y + 24);
    gfx->printf("%.8s", closest->callsign);
  } else {
    gfx->setTextColor(COL_GRAY);
    gfx->print("NONE");
  }
  drawFeedAge(gfx, OpenSkyClient::getDataAgeSeconds());

  // Compact altitude legend keeps the radar edge clear for target labels.
  const int legendY = CONTENT_Y + CONTENT_H - 10;
  gfx->setTextColor(0x07FF); gfx->setCursor(6, legendY); gfx->print("HI");
  gfx->setTextColor(0x07E0); gfx->setCursor(26, legendY); gfx->print("MID");
  gfx->setTextColor(0xFFE0); gfx->setCursor(52, legendY); gfx->print("LOW");
  gfx->setTextColor(0x632C); gfx->setCursor(78, legendY); gfx->print("GND");

  // 6. Draw Aircraft Targets
  float scale = (float)(r - 2) / radiusKm;
  int labelsDrawn = 0;

  for (int i = 0; i < count; i++) {
    const FlightRecord *f = OpenSkyClient::getFlight(i);
    if (!inScope(f)) continue;

    float bngRad = (f->bearing - rotationDeg) * Mobile::rad;
    int sx = cx + (int)(sinf(bngRad) * f->dist_km * scale);
    int sy = cy - (int)(cosf(bngRad) * f->dist_km * scale);

    // Clip strictly within radar scope circle
    int dx = sx - cx;
    int dy = sy - cy;
    if ((dx * dx + dy * dy) > (r - 2) * (r - 2)) continue;

    targets[targetCount++] = {sx, sy, i};
    const uint16_t fade[] = {0x03B0, 0x026B, 0x0186};
    float lastX = sx, lastY = sy;
    for (int j = 0; j < f->trailCount; ++j) {
      auto p = f->trail[j];
      if (p.distanceKm > radiusKm) break;
      float angle = (p.bearing - rotationDeg) * Mobile::rad;
      float x = cx + sinf(angle) * p.distanceKm * scale;
      float y = cy - cosf(angle) * p.distanceKm * scale;
      float length = hypotf(x-lastX, y-lastY);
      for (float d = 3; d < length; d += 4)
        gfx->drawPixel(lastX + (x-lastX)*d/length, lastY + (y-lastY)*d/length, fade[j]);
      gfx->drawPixel(x, y, fade[j]);
      lastX = x;
      lastY = y;
    }

    // Altitude / Emergency Color
    uint16_t col;
    if (f->is_emergency) col = 0xF800;                 // Flash Red
    else if (f->is_military) col = 0xFD20;             // Military Orange
    else if (f->is_helo_police) col = 0x07E0;          // Police Emerald
    else if (f->on_ground) col = 0x632C;               // Muted gray
    else if (!isnan(f->alt_m) && f->alt_m > 6096.0f) col = 0x07FF; // Cyan (> 20,000 ft)
    else if (!isnan(f->alt_m) && f->alt_m > 3048.0f) col = 0x07E0; // Emerald Green (10k - 20k ft)
    else col = 0xFFE0;                                  // Amber Yellow (< 10,000 ft)

    if (f->on_ground) {
      // Ground target: small 3x3 square
      gfx->fillRect(sx - 1, sy - 1, 3, 3, col);
    } else if (f->is_helo_police) {
      // Helicopter / First Responder: '+' crosshair blip
      gfx->drawFastHLine(sx - 3, sy, 7, col);
      gfx->drawFastVLine(sx, sy - 3, 7, col);
      gfx->drawPixel(sx, sy, COL_WHITE);
    } else {
      // Directional chevron
      float trkRad = (f->track - rotationDeg) * Mobile::rad;
      float sinT = sinf(trkRad);
      float cosT = cosf(trkRad);

      gfx->fillCircle(sx, sy, 2, col);
      gfx->drawPixel(sx, sy, COL_WHITE);

      int hx = sx + (int)(sinT * 8.0f);
      int hy = sy - (int)(cosT * 8.0f);
      gfx->drawLine(sx, sy, hx, hy, col);

      int wx = sx + (int)(sinT * 3.0f);
      int wy = sy - (int)(cosT * 3.0f);
      int w1x = wx + (int)(-cosT * 3.0f);
      int w1y = wy - (int)( sinT * 3.0f);
      int w2x = wx - (int)(-cosT * 3.0f);
      int w2y = wy + (int)( sinT * 3.0f);
      gfx->drawLine(w1x, w1y, w2x, w2y, col);
    }

    // Emergency Target Reticle
    if (f->is_emergency) {
      gfx->drawRect(sx - 6, sy - 6, 13, 13, 0xF800);
      gfx->drawRect(sx - 7, sy - 7, 15, 15, 0xFFFF);
    }

    // Smart Callout Tags: Top 3 closest aircraft
    if (!f->on_ground && labelsDrawn < 3 && strlen(f->callsign) > 1) {
      labelsDrawn++;
      int tagLen = strlen(f->callsign);
      int tagW = tagLen * 6 + 4;
      int tagH = 9;

      int tx = sx + 8;
      int ty = sy - 4;
      if (tx + tagW > SCREEN_W - 68) tx = sx - tagW - 8;
      if (ty < CONTENT_Y + 40) ty = CONTENT_Y + 40;
      if (ty + tagH > CONTENT_Y + CONTENT_H - 22) ty = CONTENT_Y + CONTENT_H - 31;

      gfx->fillRect(tx - 1, ty - 1, tagW, tagH, 0x0000);
      gfx->drawRect(tx - 1, ty - 1, tagW, tagH, f->is_emergency ? 0xF800 : 0x0269);
      gfx->drawLine(sx, sy, (tx > sx) ? (tx - 1) : (tx + tagW), ty + 4, f->is_emergency ? 0xF800 : 0x0269);

      gfx->setTextColor(col);
      gfx->setCursor(tx + 1, ty);
      gfx->print(f->callsign);
    }
  }

  // 7. Draw Seismic Epicenter Warning Ripples (if in range)
  if (SeismicClient::hasActiveAlert()) {
    const SeismicRecord &q = SeismicClient::getFeatured();
    if (q.valid && q.dist_km <= radiusKm) {
      float qBngRad = (q.bearing - rotationDeg) * Mobile::rad;
      int qx = cx + (int)(sinf(qBngRad) * q.dist_km * scale);
      int qy = cy - (int)(cosf(qBngRad) * q.dist_km * scale);
      int qdx = qx - cx;
      int qdy = qy - cy;
      if ((qdx * qdx + qdy * qdy) <= (r - 2) * (r - 2)) {
        gfx->drawCircle(qx, qy, 4, 0xF800);  // Inner Red
        gfx->drawCircle(qx, qy, 8, 0xFD20);  // Middle Orange
        gfx->drawCircle(qx, qy, 12, 0xFFE0); // Outer Yellow
        gfx->fillCircle(qx, qy, 2, COL_WHITE);
      }
    }
  }

  // Clean empty state
  if (!closest) {
    gfx->fillRoundRect(cx - 58, cy - 8, 116, 18, 4, 0x0842);
    gfx->drawRoundRect(cx - 58, cy - 8, 116, 18, 4, 0x0269);
    gfx->setTextColor(COL_YELLOW);
    gfx->setCursor(cx - 50, cy - 3);
    gfx->print(displayedAge < 0 ? "FEED UNAVAILABLE" : "NO TARGETS SHOWN");
  }
  // 5. Emergency Squawk Alert Banner (If Active)
  const FlightRecord *emg = OpenSkyClient::getEmergencyFlight();
  int bannerY = CONTENT_Y + 42;
  if (emg) {
    gfx->fillRoundRect(20, bannerY, SCREEN_W - 40, 18, 4, 0xF800); // Bright Red Banner
    gfx->drawRoundRect(20, bannerY, SCREEN_W - 40, 18, 4, 0xFFFF);
    gfx->setTextColor(0xFFFF);
    gfx->setTextSize(1);
    gfx->setCursor(26, bannerY + 5);
    gfx->printf("! EMERGENCY %s: %s (%.0fft)",
                emg->squawk, emg->callsign, Units::feet(emg->alt_m));
    bannerY += 20;
  }

  // 5b. Seismic Warning Alert Banner (If Active within 200km)
  if (SeismicClient::hasActiveAlert()) {
    const SeismicRecord &q = SeismicClient::getFeatured();
    if (q.valid) {
      gfx->fillRoundRect(16, bannerY, SCREEN_W - 32, 18, 4, 0xC800); // Warning Crimson
      gfx->drawRoundRect(16, bannerY, SCREEN_W - 32, 18, 4, 0xFD20); // Amber Border
      gfx->setTextColor(0xFFFF);
      gfx->setTextSize(1);
      gfx->setCursor(22, bannerY + 5);
      gfx->printf("! M%.1f %.17s %3.0fmi %dmin [TAP]",
                  q.mag, q.place, Units::miles(q.dist_km), q.age_min);
    }
  }

  if (scope) {
    DisplayEngine::getGfx()->draw16bitRGBBitmap(0, CONTENT_Y,
      scope->getFramebuffer() + CONTENT_Y * SCREEN_W, SCREEN_W, CONTENT_H);
  }
}

void FlightRadarView::updateSweep(float defaultRadiusKm) {
  Arduino_GFX *gfx = DisplayEngine::getGfx();
  if (!gfx) return;

  const int cx = 160;
  const int cy = 119;
  const int r = 90;

  if (selectedId[0]) return;
  if (courseUp) {
    float course = GpsManager::getCourse();
    if (trackingCourse != isfinite(course) ||
        (trackingCourse && fabsf(remainderf(course - rotationDeg, 360)) >= 5)) {
      draw(defaultRadiusKm);
      return;
    }
  }
  int age = OpenSkyClient::getDataAgeSeconds();
  if (age != displayedAge) drawFeedAge(gfx, age);

  auto beam = [&](float degrees, uint16_t color) {
    float dx = sinf(degrees * Mobile::rad);
    float dy = -cosf(degrees * Mobile::rad);
    if (!scope) {
      // On boards without PSRAM keep the animation on the bezel.
      gfx->drawPixel(cx + (int)(dx * r), cy + (int)(dy * r), color ? COL_GREEN : 0x04F5);
      return;
    }
    const uint16_t *pixels = scope->getFramebuffer();
    for (int d = 5; d < r - 1; ++d) {
      int x = cx + (int)(dx * d);
      int y = cy + (int)(dy * d);
      if (pixels[y * SCREEN_W + x] == COL_BLACK) gfx->drawPixel(x, y, color);
    }
  };
  beam(sweepAngle, COL_BLACK);
  sweepAngle = fmodf(sweepAngle + 3, 360);
  beam(sweepAngle, 0x02E5);
}
