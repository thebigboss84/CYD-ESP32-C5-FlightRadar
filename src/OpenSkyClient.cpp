#include "Mobile.h"
#include "Units.h"
#include "OpenSkyClient.h"
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <math.h>
#include <time.h>

FlightRecord OpenSkyClient::flights[MAX_TRACKED_FLIGHTS];
int OpenSkyClient::flightCount = 0;
unsigned long OpenSkyClient::lastSuccessfulFetchMs = 0;

float OpenSkyClient::calcHaversine(float lat1, float lon1, float lat2, float lon2) {
  const float R = 6371.0f;
  float dLat = (lat2 - lat1) * (float)M_PI / 180.0f;
  float dLon = (lon2 - lon1) * (float)M_PI / 180.0f;
  float a = sinf(dLat / 2.0f) * sinf(dLat / 2.0f)
          + cosf(lat1 * (float)M_PI / 180.0f) * cosf(lat2 * (float)M_PI / 180.0f)
          * sinf(dLon / 2.0f) * sinf(dLon / 2.0f);
  return R * 2.0f * atan2f(sqrtf(a), sqrtf(1.0f - a));
}

float OpenSkyClient::calcBearing(float lat1, float lon1, float lat2, float lon2) {
  float l1 = lat1 * (float)M_PI / 180.0f;
  float l2 = lat2 * (float)M_PI / 180.0f;
  float dl = (lon2 - lon1) * (float)M_PI / 180.0f;
  float x  = sinf(dl) * cosf(l2);
  float y  = cosf(l1) * sinf(l2) - sinf(l1) * cosf(l2) * cosf(dl);
  return fmodf(atan2f(x, y) * 180.0f / (float)M_PI + 360.0f, 360.0f);
}

const char *OpenSkyClient::getCompassDir(float b) {
  static const char *dirs[] = { "N", "NE", "E", "SE", "S", "SW", "W", "NW", "N" };
  int idx = (int)((b + 22.5f) / 45.0f) % 8;
  return dirs[idx];
}

void OpenSkyClient::insertSorted(const FlightRecord &rec) {
  if (flightCount < MAX_TRACKED_FLIGHTS) {
    int pos = flightCount;
    for (int i = 0; i < flightCount; i++) {
      if (rec.dist_km < flights[i].dist_km) {
        pos = i;
        break;
      }
    }
    for (int i = flightCount; i > pos; i--) {
      flights[i] = flights[i - 1];
    }
    flights[pos] = rec;
    flightCount++;
  } else if (rec.dist_km < flights[MAX_TRACKED_FLIGHTS - 1].dist_km) {
    int pos = MAX_TRACKED_FLIGHTS - 1;
    for (int i = 0; i < MAX_TRACKED_FLIGHTS; i++) {
      if (rec.dist_km < flights[i].dist_km) {
        pos = i;
        break;
      }
    }
    for (int i = MAX_TRACKED_FLIGHTS - 1; i > pos; i--) {
      flights[i] = flights[i - 1];
    }
    flights[pos] = rec;
  }
}

int OpenSkyClient::getCount() {
  return flightCount;
}

const FlightRecord *OpenSkyClient::getFlight(int index) {
  if (index >= 0 && index < flightCount) return &flights[index];
  return nullptr;
}

int OpenSkyClient::getDataAgeSeconds() {
  if (lastSuccessfulFetchMs == 0) return -1;
  return (int)((millis() - lastSuccessfulFetchMs) / 1000UL);
}

bool OpenSkyClient::fetch(float userLat, float userLon, float radiusKm) {
  float degLat = radiusKm / 111.0f;
  float degLon = radiusKm / (111.0f * cosf(userLat * (float)M_PI / 180.0f));

  char url[256];
  snprintf(url, sizeof(url),
    "https://opensky-network.org/api/states/all?lamin=%.4f&lomin=%.4f&lamax=%.4f&lomax=%.4f&extended=1",
    userLat - degLat, userLon - degLon,
    userLat + degLat, userLon + degLon);

  Serial.printf("[OpenSky] Fetching: %s\n", url);

  WiFiClientSecure client;
  client.setInsecure();

  HTTPClient http;
  http.begin(client, url);
  http.setTimeout(15000);
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);

  int httpCode = http.GET();
  if (httpCode != HTTP_CODE_OK) {
    Serial.printf("[OpenSky] HTTP error: %d\n", httpCode);
    http.end();
    flightCount = 0;
    lastSuccessfulFetchMs = 0;
    return false;
  }

  String payload = http.getString();
  http.end();

  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, payload);

  if (err) {
    Serial.printf("[OpenSky] JSON parse failed: %s\n", err.c_str());
    flightCount = 0;
    lastSuccessfulFetchMs = 0;
    return false;
  }

  JsonArray states = doc["states"].as<JsonArray>();
  flightCount = 0;

  if (states.isNull()) {
    Serial.println("[OpenSky] No aircraft returned");
    lastSuccessfulFetchMs = millis();
    return true;
  }

  time_t nowEpoch = time(nullptr);
  bool hasValidClock = nowEpoch > 1700000000;

  for (JsonArray state : states) {
    if (state[5].isNull() || state[6].isNull()) continue;

    float lon = state[5].as<float>();
    float lat = state[6].as<float>();
    int64_t positionEpoch = 0;
    if (!state[3].isNull()) {
      positionEpoch = state[3].as<int64_t>();
    } else if (!state[4].isNull()) {
      positionEpoch = state[4].as<int64_t>();
    }
    int positionAgeSec = 0;
    if (hasValidClock && positionEpoch > 0) {
      positionAgeSec = (int)((int64_t)nowEpoch - positionEpoch);
      if (positionAgeSec < -15 || positionAgeSec > MAX_POSITION_AGE_SEC) continue;
    }
    float dist = calcHaversine(userLat, userLon, lat, lon);
    if (dist > radiusKm) continue;

    FlightRecord r = {};
    const char *icao = state[0] | "UNK";
    strncpy(r.icao, icao, sizeof(r.icao) - 1);
    r.icao[sizeof(r.icao) - 1] = '\0';

    String cs = String(state[1] | "");
    cs.trim();
    if (cs.length() == 0) cs = String(r.icao);
    strncpy(r.callsign, cs.c_str(), sizeof(r.callsign) - 1);
    r.callsign[sizeof(r.callsign) - 1] = '\0';

    const char *ctry = state[2] | "";
    strncpy(r.country, ctry, sizeof(r.country) - 1);
    r.country[sizeof(r.country) - 1] = '\0';

    r.lat       = lat;
    r.lon       = lon;
    r.alt_m     = state[7].isNull()  ? NAN  : state[7].as<float>();
    r.on_ground = state[8].isNull()  ? false : state[8].as<bool>();
    r.vel_ms    = state[9].isNull()  ? 0.0f : state[9].as<float>();
    r.track     = state[10].isNull() ? 0.0f : state[10].as<float>();
    r.vertical_rate_ms = state[11].isNull() ? NAN : state[11].as<float>();
    r.dist_km   = dist;
    r.bearing   = calcBearing(userLat, userLon, lat, lon);
    r.position_age_sec = positionAgeSec;
    r.category = state[17] | 0;
    r.positionEpoch = state[3] | 0U;
    const char *op = Mobile::operatorHint(r.callsign);
    if (op) snprintf(r.airline, sizeof(r.airline), "%s", op);

    // 1. Squawk parsing & Emergency Interception (7700/7600/7500)
    const char *sq = state[14] | "";
    strncpy(r.squawk, sq, sizeof(r.squawk) - 1);
    r.squawk[sizeof(r.squawk) - 1] = '\0';

    r.is_emergency = false;
    r.emergency_code = 0;
    if (strcmp(r.squawk, "7700") == 0 || strcmp(r.squawk, "7600") == 0 || strcmp(r.squawk, "7500") == 0) {
      r.is_emergency = true;
      r.emergency_code = atoi(r.squawk);
      Serial.printf("[ALERT] EMERGENCY SQUAWK %s DETECTED! Flight: %s, Alt: %.0fft\n",
                    r.squawk, r.callsign, Units::feet(r.alt_m));
    }

    // 2. Military Aircraft Classification
    String csUpper = cs;
    csUpper.toUpperCase();
    String icaoLower = String(r.icao);
    icaoLower.toLowerCase();

    r.is_military = false;
    if (csUpper.startsWith("RCH") || csUpper.startsWith("REACH") ||
        csUpper.startsWith("JAKE") || csUpper.startsWith("TOPCAT") ||
        csUpper.startsWith("NAVY") || csUpper.startsWith("USAF") ||
        csUpper.startsWith("GUARD") || csUpper.startsWith("PAT") ||
        csUpper.startsWith("DUKE") || csUpper.startsWith("VIPER") ||
        csUpper.startsWith("COBRA") || csUpper.startsWith("HAWK") ||
        csUpper.startsWith("HOIST") || csUpper.startsWith("CNV") ||
        csUpper.startsWith("VMX") || csUpper.startsWith("AF1") ||
        icaoLower.startsWith("ae") || icaoLower.startsWith("af")) {
      r.is_military = true;
    }

    // 3. Police, Sheriff, CalFire & Medical Helo Classification
    r.is_helo_police = false;
    if (r.category == 8 || csUpper.startsWith("CHP") || csUpper.startsWith("LAPD") ||
        csUpper.startsWith("LASD") || csUpper.startsWith("AIR") ||
        csUpper.startsWith("CALFIRE") || csUpper.startsWith("TANKER") ||
        csUpper.startsWith("MERCY") || csUpper.startsWith("ANGEL") ||
        csUpper.startsWith("MEDEVAC") || csUpper.startsWith("LIFE") ||
        csUpper.startsWith("POLICE") || csUpper.startsWith("SHERIFF") ||
        (r.category < 2 && !r.on_ground && r.alt_m > 0 && r.alt_m < 850.0f && r.vel_ms > 5.0f && r.vel_ms < 75.0f)) {
      r.is_helo_police = true;
    }

    insertSorted(r);
  }

  // Keep geographic samples, then reproject around the current GPS location.
  // The incoming proximity sort may change on every request.
  static Mobile::History banks[2][MAX_TRACKED_FLIGHTS] = {};
  static int active = 0;
  auto &previous = banks[active];
  active ^= 1;
  auto &current = banks[active];
  memset(current, 0, sizeof(current));
  for (int i = 0; i < flightCount; ++i) {
    FlightRecord &f = flights[i];
    if (f.on_ground || !f.positionEpoch || strlen(f.icao) != 6) continue;
    Mobile::History &h = current[i];
    for (const auto &old : previous) {
      if (strcmp(old.id, f.icao) == 0) {
        h = old;
        break;
      }
    }
    h.add(f.icao, f.positionEpoch, f.lat, f.lon);
    for (int j = 1; j < h.count; ++j) {
      const auto &p = h.points[j];
      f.trail[f.trailCount++] = {calcHaversine(userLat, userLon, p.lat, p.lon),
                                 calcBearing(userLat, userLon, p.lat, p.lon)};
    }
  }

  Serial.printf("[OpenSky] Processed %d flights in range\n", flightCount);

  lastSuccessfulFetchMs = millis();

  return true;
}

bool OpenSkyClient::hasActiveEmergency() {
  for (int i = 0; i < flightCount; i++) {
    if (flights[i].is_emergency) return true;
  }
  return false;
}

const FlightRecord *OpenSkyClient::getEmergencyFlight() {
  for (int i = 0; i < flightCount; i++) {
    if (flights[i].is_emergency) return &flights[i];
  }
  return nullptr;
}

bool OpenSkyClient::hasAircraftOverhead(float thresholdKm) {
  for (int i = 0; i < flightCount; i++) {
    if (!flights[i].on_ground && flights[i].dist_km <= thresholdKm) {
      return true;
    }
  }
  return false;
}
