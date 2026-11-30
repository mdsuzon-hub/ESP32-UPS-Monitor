/*
  ESP32 UPS Monitor + Web Dashboard (Command Center UI)  -  v2
  ---------------------------------
  - Reads UPS over UART2 (Q1/QS/F protocol, 2400 baud)
  - Serves a responsive dashboard (no external UI libraries)
  - Live KPIs, Firebase monthly history, event log, raw frames, CSV export
  - Persistent beeper ON/OFF, momentary Q toggle, self-test (T / CT), raw console
  - NEW: on-device charge/discharge trend, learned discharge rate (saved in NVS),
         runtime / time-to-full forecast, outage statistics

  Libraries: ESP32 Arduino core (WiFi, WebServer, ESPmDNS, HTTPClient).
  UI lives in index_html.h (same folder).
  Open:  http://ups-monitor.local   or the IP printed in Serial Monitor.
*/

#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <HardwareSerial.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <Preferences.h>
#include <stddef.h>
#include <esp_attr.h>
#include <esp_sleep.h>
#include <time.h>
#include "index_html.h"

// ======================= USER SETTINGS =======================
const char* WIFI_SSID = "*_*";
const char* WIFI_PASS = "@honey@bee";
const char* HOSTNAME  = "ups-monitor";

// Optional password for the dashboard (empty = open on your LAN)
const char* WEB_USER  = "admin";
const char* WEB_PASS  = "";

#define UPS_RX_PIN 16   // UPS TXD -> (1k/2k divider) -> GPIO16
#define UPS_TX_PIN 17   // GPIO17 -> UPS RXD
#define UPS_BAUD   2400

const long GMT_OFFSET_SEC = 6 * 3600;   // Bangladesh UTC+6
// Public RTDB rules must allow read/write under /upsHistory/{year}/{month}.
const char* FIREBASE_DB_URL = "https://aquasync-esp32-default-rtdb.asia-southeast1.firebasedatabase.app";

static const char FIREBASE_ROOT_CA[] PROGMEM = R"PEM(
-----BEGIN CERTIFICATE-----
MIIFVzCCAz+gAwIBAgINAgPlk28xsBNJiGuiFzANBgkqhkiG9w0BAQwFADBHMQsw
CQYDVQQGEwJVUzEiMCAGA1UEChMZR29vZ2xlIFRydXN0IFNlcnZpY2VzIExMQzEU
MBIGA1UEAxMLR1RTIFJvb3QgUjEwHhcNMTYwNjIyMDAwMDAwWhcNMzYwNjIyMDAw
MDAwWjBHMQswCQYDVQQGEwJVUzEiMCAGA1UEChMZR29vZ2xlIFRydXN0IFNlcnZp
Y2VzIExMQzEUMBIGA1UEAxMLR1RTIFJvb3QgUjEwggIiMA0GCSqGSIb3DQEBAQUA
A4ICDwAwggIKAoICAQC2EQKLHuOhd5s73L+UPreVp0A8of2C+X0yBoJx9vaMf/vo
27xqLpeXo4xL+Sv2sfnOhB2x+cWX3u+58qPpvBKJXqeqUqv4IyfLpLGcY9vXmX7w
Cl7raKb0xlpHDU0QM+NOsROjyBhsS+z8CZDfnWQpJSMHobTSPS5g4M/SCYe7zUjw
TcLCeoiKu7rPWRnWr4+wB7CeMfGCwcDfLqZtbBkOtdh+JhpFAz2weaSUKK0Pfybl
qAj+lug8aJRT7oM6iCsVlgmy4HqMLnXWnOunVmSPlk9orj2XwoSPwLxAwAtcvfaH
szVsrBhQf4TgTM2S0yDpM7xSma8ytSmzJSq0SPly4cpk9+aCEI3oncKKiPo4Zor8
Y/kB+Xj9e1x3+naH+uzfsQ55lVe0vSbv1gHR6xYKu44LtcXFilWr06zqkUspzBmk
MiVOKvFlRNACzqrOSbTqn3yDsEB750Orp2yjj32JgfpMpf/VjsPOS+C12LOORc92
wO1AK/1TD7Cn1TsNsYqiA94xrcx36m97PtbfkSIS5r762DL8EGMUUXLeXdYWk70p
aDPvOmbsB4om3xPXV2V4J95eSRQAogB/mqghtqmxlbCluQ0WEdrHbEg8QOB+DVrN
VjzRlwW5y0vtOUucxD/SVRNuJLDWcfr0wbrM7Rv1/oFB2ACYPTrIrnqYNxgFlQID
AQABo0IwQDAOBgNVHQ8BAf8EBAMCAYYwDwYDVR0TAQH/BAUwAwEB/zAdBgNVHQ4E
FgQU5K8rJnEaK0gnhS9SZizv8IkTcT4wDQYJKoZIhvcNAQEMBQADggIBAJ+qQibb
C5u+/x6Wki4+omVKapi6Ist9wTrYggoGxval3sBOh2Z5ofmmWJyq+bXmYOfg6LEe
QkEzCzc9zolwFcq1JKjPa7XSQCGYzyI0zzvFIoTgxQ6KfF2I5DUkzps+GlQebtuy
h6f88/qBVRRiClmpIgUxPoLW7ttXNLwzldMXG+gnoot7TiYaelpkttGsN/H9oPM4
7HLwEXWdyzRSjeZ2axfG34arJ45JK3VmgRAhpuo+9K4l/3wV3s6MJT/KYnAK9y8J
ZgfIPxz88NtFMN9iiMG1D53Dn0reWVlHxYciNuaCp+0KueIHoI17eko8cdLiA6Ef
MgfdG+RCzgwARWGAtQsgWSl4vflVy2PFPEz0tv/bal8xa5meLMFrUKTX5hgUvYU/
Z6tGn6D/Qqc6f1zLXbBwHSs09dR2CQzreExZBfMzQsNhFRAbd03OIozUhfJFfbdT
6u9AWpQKXCBfTkBdYiJ23//OYb2MI3jSNwLgjt7RETeJ9r/tSQdirpLsQBqvFAnZ
0E6yove+7u7Y/9waLd64NnHi/Hm3lCXRSHNboTXns5lndcEZOitHTtNCjv0xyBZm
2tIMPNuzjsmhDYAPexZ3FL//2wmUspO8IFgV6dtxQ/PeEMMA3KgqlbbC1j+Qa3bb
bP6MvPJwNQzcmRk13NfIRmPVNnGuV/u3gm3c
-----END CERTIFICATE-----
)PEM";

// Resting-voltage estimate for a 12 V lead-acid battery; charging/load voltage is less accurate.
const float BAT_EMPTY_V = 10.5;
const float BAT_FULL_V  = 12.7;
const float BAT_LOW_V   = 11.0;         // serial warning threshold
static const uint32_t BATTERY_MODEL_MAGIC = 0x42544D31;
static const uint16_t BATTERY_MODEL_VERSION = 1;

// Forecast model
const float DRAIN_DEFAULT_K   = 6.0f;   // % of battery per hour, per 1% UPS load (learned later)
const float CHARGE_DEFAULT_PH = 6.0f;   // % per hour assumed right after an outage if no trend yet
const float RUNTIME_CUTOFF    = 10.0f;  // runtime is predicted down to this % (UPS low-battery point)

const uint32_t POLL_INTERVAL_MS = 2000;
const uint32_t HIST_STEP_S      = 5;    // history sample every 5 s
// =============================================================

#define HIST_N 720     // 720 x 5 s = 1 hour
#define EV_N   40
#define LOG_N  30
#define TREND_N 48     // 48 x 15 s = 12 minute trend window

HardwareSerial upsSerial(2);
WebServer server(80);
Preferences upsPreferences;

enum BeeperMode : uint8_t { BEEPER_MOMENTARY = 0, BEEPER_FIXED_ON = 1, BEEPER_FIXED_OFF = 2 };
BeeperMode beeperMode = BEEPER_MOMENTARY;
bool upsPreferencesReady = false;
uint32_t lastBeeperEnforceMs = 0;
bool beeperEnforceAttempted = false;

struct UPSData {
  float inV, fltV, outV;
  int   load;
  float freq, bat, temp;
  char  bits[9];
  bool  utilityFail, batteryLow, bypass, upsFailed, standby, test, shutdown, beeper;
};

struct Rated { float volt, bat, freq; int curr; bool valid; };

struct MM { float mn = 1e9, mx = -1e9; };
struct Stats { MM in, out, load, freq, bat; } stats;

struct Event { uint32_t up; uint32_t epoch; uint8_t lvl; char msg[56]; };

struct BatteryModelRecord {
  uint32_t magic;
  uint16_t version;
  uint16_t reserved;
  float socPct;
  float variance;
  float noiseVariance;
  uint32_t samples;
  uint32_t checksum;
};

struct BatteryEstimator {
  float socPct = 0;
  float variance = 64;
  float noiseVariance = 25;
  float lastSavedSocPct = 0;
  uint32_t samples = 0;
  uint32_t lastUpdateMs = 0;
  uint32_t lastPersistMs = 0;
  bool initialized = false;
  bool persisted = false;
  bool saveFailed = false;
} batteryEstimator;

// ---- trend / forecast / outage state
struct TrendSample { uint32_t ms; float soc; float v; };
TrendSample tr[TREND_N];
uint8_t  trHead = 0, trN = 0;
uint32_t lastTrendMs = 0, lastLearnMs = 0;
float    drainK = DRAIN_DEFAULT_K;
uint32_t drainN = 0;

uint32_t outageCount = 0, outageStartMs = 0, lastOutS = 0, longOutS = 0, onBatTotS = 0, lastOutageEndMs = 0;
bool     outageActive = false, haveOutageEnd = false;

struct Forecast { uint8_t mode; float rate; float etaS; const char* src; };

UPSData ups = {};
Rated   rated = {0, 0, 0, 0, false};
String  lastQS, lastF;
bool    hasData = false, online = false;
uint32_t lastOkMs = 0, lastPollMs = 0, lastFMs = 0, lastHistMs = 0;
uint32_t okCount = 0, failCount = 0;
uint8_t  consecFail = 0;

int16_t hIn[HIST_N], hOut[HIST_N], hBat[HIST_N], hLoad[HIST_N], hFreq[HIST_N];
uint32_t histTotal = 0;

Event    events[EV_N];
uint32_t evTotal = 0;
String   logBuf[LOG_N];
uint32_t logTotal = 0;

bool ntpStarted = false;
uint32_t lastWifiTry = 0;

// ---------------------------------------------------------- helpers
uint32_t nowEpoch() {
  time_t t = time(nullptr);
  return t > 1700000000 ? (uint32_t)t : 0;
}

void addEvent(uint8_t lvl, const char* msg) {
  Event& e = events[evTotal % EV_N];
  e.up = millis() / 1000;
  e.epoch = nowEpoch();
  e.lvl = lvl;
  strlcpy(e.msg, msg, sizeof(e.msg));
  evTotal++;
  Serial.printf(">>> %s\n", msg);
}

void logLine(const String& s) {
  logBuf[logTotal % LOG_N] = s;
  logTotal++;
}

String jsonEsc(const String& s) {
  String o;
  o.reserve(s.length() + 8);
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '"' || c == '\\') { o += '\\'; o += c; }
    else if (c == '\r') o += "\\r";
    else if ((uint8_t)c < 32 || (uint8_t)c > 126) { char b[8]; snprintf(b, 8, "\\u%04x", (uint8_t)c); o += b; }
    else o += c;
  }
  return o;
}

String jf(float v, int d) { return isnan(v) ? String("null") : String(v, (unsigned int)d); }

int splitTokens(const String& s, String* t, int maxT) {
  int n = 0, i = 0, L = s.length();
  while (i < L && n < maxT) {
    while (i < L && s[i] == ' ') i++;
    int j = i;
    while (j < L && s[j] != ' ') j++;
    if (j > i) t[n++] = s.substring(i, j);
    i = j;
  }
  return n;
}

void mmUpd(MM& m, float v) { if (v < m.mn) m.mn = v; if (v > m.mx) m.mx = v; }

String mmJson(const MM& m, int d) {
  if (m.mn > m.mx) return "null";
  return "[" + String(m.mn, d) + "," + String(m.mx, d) + "]";
}

// ---------------------------------------------------------- UPS I/O
bool upsQuery(const char* cmd, String& resp, uint32_t timeoutMs, bool logIt) {
  while (upsSerial.available()) upsSerial.read();
  upsSerial.print(cmd);
  upsSerial.print('\r');
  upsSerial.flush();
  if (logIt) logLine(String("TX  ") + cmd);

  resp = "";
  uint32_t start = millis();
  while (millis() - start < timeoutMs) {
    while (upsSerial.available()) {
      char c = upsSerial.read();
      if (c == '\r') {
        if (resp.length()) { if (logIt) logLine("RX  " + resp); return true; }
        continue;
      }
      if (c == '\n') continue;
      if (resp.length() < 120) resp += c;
    }
    delay(1);
  }
  if (logIt) logLine(resp.length() ? "RX* " + resp + "  (no CR)" : String("RX  (timeout / no reply)"));
  return resp.length() > 0;
}

bool parseQS(const String& resp, UPSData& d) {
  int s = resp.indexOf('(');
  if (s < 0) return false;
  String t[8];
  if (splitTokens(resp.substring(s + 1), t, 8) < 8) return false;
  if (t[7].length() != 8) return false;

  d.inV  = t[0].toFloat();
  d.fltV = t[1].toFloat();
  d.outV = t[2].toFloat();
  d.load = t[3].toInt();
  d.freq = t[4].toFloat();
  d.bat  = t[5].toFloat();
  d.temp = (t[6].indexOf('-') >= 0) ? NAN : t[6].toFloat();
  t[7].toCharArray(d.bits, 9);

  d.utilityFail = d.bits[0] == '1';
  d.batteryLow  = d.bits[1] == '1';
  d.bypass      = d.bits[2] == '1';
  d.upsFailed   = d.bits[3] == '1';
  d.standby     = d.bits[4] == '1';
  d.test        = d.bits[5] == '1';
  d.shutdown    = d.bits[6] == '1';
  d.beeper      = d.bits[7] == '1';
  return true;
}

bool parseF(const String& resp, Rated& r) {
  int s = resp.indexOf('#');
  if (s < 0) return false;
  String t[4];
  if (splitTokens(resp.substring(s + 1), t, 4) < 4) return false;
  r.volt = t[0].toFloat();
  r.curr = t[1].toInt();
  r.bat  = t[2].toFloat();
  r.freq = t[3].toFloat();
  r.valid = true;
  return true;
}

float batteryPercentFromVoltage(float voltage) {
  static const float curve[][2] = {
    {10.50f, 0.0f}, {11.31f, 10.0f}, {11.58f, 20.0f}, {11.75f, 30.0f},
    {11.90f, 40.0f}, {12.06f, 50.0f}, {12.20f, 60.0f}, {12.32f, 70.0f},
    {12.42f, 80.0f}, {12.50f, 90.0f}, {12.70f, 100.0f}
  };
  if (!isfinite(voltage)) return NAN;
  if (voltage <= BAT_EMPTY_V) return 0.0f;
  if (voltage >= BAT_FULL_V) return 100.0f;

  for (size_t i = 1; i < sizeof(curve) / sizeof(curve[0]); i++) {
    if (voltage <= curve[i][0]) {
      float fraction = (voltage - curve[i - 1][0]) / (curve[i][0] - curve[i - 1][0]);
      return curve[i - 1][1] + fraction * (curve[i][1] - curve[i - 1][1]);
    }
  }
  return 100.0f;
}

uint32_t batteryModelChecksum(const BatteryModelRecord& record) {
  const uint8_t* bytes = reinterpret_cast<const uint8_t*>(&record);
  uint32_t crc = 0xFFFFFFFFUL;
  for (size_t i = 0; i < offsetof(BatteryModelRecord, checksum); i++) {
    crc ^= bytes[i];
    for (uint8_t bit = 0; bit < 8; bit++)
      crc = (crc >> 1) ^ (0xEDB88320UL & (0UL - (crc & 1UL)));
  }
  return ~crc;
}

void loadBatteryEstimator() {
  if (!upsPreferencesReady) return;
  size_t storedSize = upsPreferences.getBytesLength("batteryModel");
  if (storedSize == 0) {
    Serial.println("No saved battery model; learning from voltage readings.");
    return;
  }
  if (storedSize != sizeof(BatteryModelRecord)) {
    Serial.println("Saved battery model has an unsupported size; starting fresh.");
    return;
  }

  BatteryModelRecord record = {};
  if (upsPreferences.getBytes("batteryModel", &record, sizeof(record)) != sizeof(record) ||
      record.magic != BATTERY_MODEL_MAGIC ||
      record.version != BATTERY_MODEL_VERSION ||
      record.checksum != batteryModelChecksum(record) ||
      !isfinite(record.socPct) || record.socPct < 0 || record.socPct > 100 ||
      !isfinite(record.variance) || record.variance < 1 || record.variance > 2500 ||
      !isfinite(record.noiseVariance) || record.noiseVariance < 4 || record.noiseVariance > 225) {
    Serial.println("Saved battery model failed validation; starting fresh.");
    return;
  }

  batteryEstimator.socPct = record.socPct;
  batteryEstimator.variance = record.variance;
  batteryEstimator.noiseVariance = record.noiseVariance;
  batteryEstimator.samples = record.samples;
  batteryEstimator.lastSavedSocPct = record.socPct;
  batteryEstimator.lastUpdateMs = millis();
  batteryEstimator.lastPersistMs = batteryEstimator.lastUpdateMs;
  batteryEstimator.initialized = true;
  batteryEstimator.persisted = true;
  Serial.printf("Restored battery model (%lu readings, %.1f%% estimate).\n",
                (unsigned long)batteryEstimator.samples, batteryEstimator.socPct);
}

bool saveBatteryEstimator() {
  if (!upsPreferencesReady || !batteryEstimator.initialized) return false;
  BatteryModelRecord record = {};
  record.magic = BATTERY_MODEL_MAGIC;
  record.version = BATTERY_MODEL_VERSION;
  record.socPct = batteryEstimator.socPct;
  record.variance = batteryEstimator.variance;
  record.noiseVariance = batteryEstimator.noiseVariance;
  record.samples = batteryEstimator.samples;
  record.checksum = batteryModelChecksum(record);

  if (upsPreferences.putBytes("batteryModel", &record, sizeof(record)) != sizeof(record)) {
    Serial.println("Could not save battery model to NVS.");
    batteryEstimator.saveFailed = true;
    return false;
  }
  batteryEstimator.lastSavedSocPct = batteryEstimator.socPct;
  batteryEstimator.lastPersistMs = millis();
  batteryEstimator.persisted = true;
  batteryEstimator.saveFailed = false;
  return true;
}

void maybeSaveBatteryEstimator() {
  if (!upsPreferencesReady || !batteryEstimator.initialized) return;
  uint32_t now = millis();
  uint32_t sinceSave = now - batteryEstimator.lastPersistMs;
  bool due = !batteryEstimator.persisted
      ? batteryEstimator.lastPersistMs == 0 || sinceSave >= 300000UL
      : sinceSave >= 300000UL ||
        (sinceSave >= 60000UL && fabsf(batteryEstimator.socPct - batteryEstimator.lastSavedSocPct) >= 2.0f);
  if (!due) return;
  batteryEstimator.lastPersistMs = now;
  saveBatteryEstimator();
}

void updateBatteryEstimator(const UPSData& sample) {
  float measurement = batteryPercentFromVoltage(sample.bat);
  if (!isfinite(measurement) || sample.bat < 8.0f || sample.bat > 16.0f) return;

  uint32_t now = millis();
  if (!batteryEstimator.initialized) {
    batteryEstimator.socPct = measurement;
    batteryEstimator.variance = 64.0f;
    batteryEstimator.noiseVariance = 25.0f;
    batteryEstimator.samples = 0;
    batteryEstimator.initialized = true;
  } else {
    uint32_t elapsedMs = now - batteryEstimator.lastUpdateMs;
    float elapsedSteps = elapsedMs == 0 ? 1.0f : constrain(elapsedMs / 2000.0f, 1.0f, 15.0f);
    float processNoise = (sample.utilityFail ? 0.65f : 0.18f) * elapsedSteps;
    batteryEstimator.variance += processNoise;

    float residual = measurement - batteryEstimator.socPct;
    float residualSquared = fminf(residual * residual, 400.0f);
    batteryEstimator.noiseVariance = constrain(
        batteryEstimator.noiseVariance * 0.97f + residualSquared * 0.03f, 4.0f, 225.0f);
    float measurementVariance = (sample.utilityFail ? 48.0f : 12.0f) +
                               fminf(batteryEstimator.noiseVariance, 100.0f);
    if (sample.test) measurementVariance *= 1.5f;

    float innovationLimit = fmaxf(8.0f, 3.0f * sqrtf(batteryEstimator.variance + measurementVariance));
    float innovation = constrain(residual, -innovationLimit, innovationLimit);
    float gain = batteryEstimator.variance / (batteryEstimator.variance + measurementVariance);
    batteryEstimator.socPct = constrain(batteryEstimator.socPct + gain * innovation, 0.0f, 100.0f);
    batteryEstimator.variance = constrain(
        (1.0f - gain) * batteryEstimator.variance + processNoise * 0.1f, 1.0f, 2500.0f);
  }

  if (sample.utilityFail && sample.batteryLow) {
    batteryEstimator.socPct = fminf(batteryEstimator.socPct, 10.0f);
    batteryEstimator.variance = fminf(batteryEstimator.variance, 25.0f);
  }
  batteryEstimator.lastUpdateMs = now;
  if (batteryEstimator.samples < UINT32_MAX) batteryEstimator.samples++;
  maybeSaveBatteryEstimator();
}

float batPercent() {
  return batteryEstimator.initialized ? batteryEstimator.socPct : batteryPercentFromVoltage(ups.bat);
}

// ---------------------------------------------------------- trend + forecast
void pushTrend() {
  float soc = batPercent();
  if (!isfinite(soc) || !isfinite(ups.bat)) return;
  tr[trHead] = { millis(), soc, ups.bat };
  trHead = (trHead + 1) % TREND_N;
  if (trN < TREND_N) trN++;
}

// Linear regression of filtered SoC (%/h) and battery voltage (V/h) over the trend window.
bool trendSlope(float& vph, float& pph) {
  if (trN < 8) return false;
  uint8_t first = (trHead + TREND_N - trN) % TREND_N;
  uint8_t last  = (trHead + TREND_N - 1) % TREND_N;
  double spanS = (double)(tr[last].ms - tr[first].ms) / 1000.0;
  if (spanS < 105.0) return false;

  double mt = 0, mv = 0, mp = 0;
  for (uint8_t i = 0; i < trN; i++) {
    const TrendSample& s = tr[(first + i) % TREND_N];
    mt += (double)(s.ms - tr[first].ms) / 3600000.0; mv += s.v; mp += s.soc;
  }
  mt /= trN; mv /= trN; mp /= trN;
  double var = 0, cv = 0, cp = 0;
  for (uint8_t i = 0; i < trN; i++) {
    const TrendSample& s = tr[(first + i) % TREND_N];
    double dt = (double)(s.ms - tr[first].ms) / 3600000.0 - mt;
    var += dt * dt; cv += dt * (s.v - mv); cp += dt * (s.soc - mp);
  }
  if (var <= 0) return false;
  vph = (float)(cv / var);
  pph = (float)(cp / var);
  return true;
}

Forecast computeForecast() {
  Forecast f = {0, 0, -1, "none"};
  if (!online || !hasData || !batteryEstimator.initialized) return f;
  float soc = batteryEstimator.socPct, vph = 0, pph = 0;
  bool tv = trendSlope(vph, pph);

  if (ups.utilityFail) {
    f.mode = 2;
    float model = drainK * fmaxf((float)ups.load, 3.0f);
    if (tv && pph < -0.5f) { f.rate = 0.6f * (-pph) + 0.4f * model; f.src = "measured + learned"; }
    else { f.rate = model; f.src = drainN ? "learned" : "default"; }
    f.etaS = fmaxf(0.0f, soc - RUNTIME_CUTOFF) / f.rate * 3600.0f;
  } else if (tv && pph > 1.0f && vph > 0.05f) {
    f.mode = 1; f.rate = pph; f.src = "measured";
    f.etaS = fminf((100.0f - soc) / pph * 3600.0f, 72.0f * 3600.0f);
  } else if (haveOutageEnd && millis() - lastOutageEndMs < 12UL * 3600UL * 1000UL && soc < 95.0f && !(tv && pph < 0.3f)) {
    f.mode = 1; f.rate = CHARGE_DEFAULT_PH; f.src = "assumed";
    f.etaS = (100.0f - soc) / CHARGE_DEFAULT_PH * 3600.0f;
  }
  return f;
}

void saveDrain() {
  if (!upsPreferencesReady) return;
  upsPreferences.putFloat("drainK", drainK);
  upsPreferences.putUInt("drainN", drainN);
}

// Learn how fast THIS battery drains per 1% of load, from real outages.
void learnDrain() {
  if (!ups.utilityFail || ups.load < 5 || millis() - lastLearnMs < 30000UL) return;
  float vph, pph;
  if (!trendSlope(vph, pph) || pph > -2.0f) return;
  lastLearnMs = millis();
  float k = constrain(-pph / (float)ups.load, 0.05f, 50.0f);
  drainK = drainN == 0 ? k : constrain(drainK * 0.85f + k * 0.15f, 0.05f, 50.0f);
  drainN++;
  if (drainN == 1 || drainN % 4 == 0) saveDrain();
}

void trackOutage(const UPSData& d) {
  if (d.utilityFail && !outageActive) {
    outageActive = true; outageStartMs = millis(); outageCount++; trN = 0;
  } else if (!d.utilityFail && outageActive) {
    outageActive = false;
    uint32_t dur = (millis() - outageStartMs) / 1000;
    lastOutS = dur; if (dur > longOutS) longOutS = dur;
    onBatTotS += dur; lastOutageEndMs = millis(); haveOutageEnd = true; trN = 0;
    saveDrain();
  }
}

const char* statusText() {
  if (!online) return "OFFLINE";
  if (ups.upsFailed) return "FAULT";
  if (ups.utilityFail && ups.batteryLow) return "BATTERY LOW";
  if (ups.utilityFail) return "ON BATTERY";
  if (ups.test) return "SELF-TEST";
  if (ups.bypass) return "AVR ACTIVE";
  return "ONLINE";
}

int statusLevel() {   // 0 ok, 1 warn, 2 error
  if (!online || ups.upsFailed || ups.batteryLow) return 2;
  if (ups.utilityFail) return 1;
  return 0;
}

void detectEvents(const UPSData& n) {
  static bool havePrev = false;
  static UPSData p;
  if (havePrev) {
    if (n.utilityFail != p.utilityFail) addEvent(n.utilityFail ? 2 : 0, n.utilityFail ? "AC mains lost - running on battery" : "AC mains restored");
    if (n.batteryLow != p.batteryLow)   addEvent(n.batteryLow ? 2 : 0, n.batteryLow ? "Battery low warning" : "Battery low cleared");
    if (n.upsFailed != p.upsFailed)     addEvent(n.upsFailed ? 2 : 0, n.upsFailed ? "UPS hardware fault" : "UPS fault cleared");
    if (n.test != p.test)               addEvent(0, n.test ? "Self-test started" : "Self-test finished");
    if (n.bypass != p.bypass)           addEvent(1, n.bypass ? "AVR boost/buck active" : "AVR back to normal");
    if (n.shutdown != p.shutdown)       addEvent(n.shutdown ? 2 : 0, n.shutdown ? "Shutdown pending" : "Shutdown cancelled");
    if (n.beeper != p.beeper)           addEvent(0, n.beeper ? "Beeper enabled" : "Beeper muted");
  }
  p = n;
  havePrev = true;
}

void pushHist() {
  uint32_t i = histTotal % HIST_N;
  hIn[i]   = lroundf(ups.inV * 10);
  hOut[i]  = lroundf(ups.outV * 10);
  hBat[i]  = lroundf(ups.bat * 100);
  hLoad[i] = ups.load;
  hFreq[i] = lroundf(ups.freq * 10);
  histTotal++;
}

void saveFirebaseHistory() {
  if (WiFi.status() != WL_CONNECTED) return;

  uint32_t epoch = nowEpoch();
  if (!epoch) return;
  time_t sampleTime = epoch;
  struct tm localTime;
  if (!localtime_r(&sampleTime, &localTime)) return;

  char path[160];
  snprintf(path, sizeof(path), "%s/upsHistory/%04d/%02d/%lu.json",
           FIREBASE_DB_URL, localTime.tm_year + 1900, localTime.tm_mon + 1, (unsigned long)epoch);

  String body;
  body.reserve(lastQS.length() + lastF.length() + 32);
  body = "{\"rawQS\":\"" + jsonEsc(lastQS) + "\",\"rawF\":\"" + jsonEsc(lastF) + "\"}";

  WiFiClientSecure client;
  client.setCACert(FIREBASE_ROOT_CA);
  HTTPClient request;
  if (!request.begin(client, path)) {
    Serial.println("Firebase history: request initialization failed");
    return;
  }
  request.setConnectTimeout(2000);
  request.setTimeout(2000);
  request.addHeader("Content-Type", "application/json");
  int code = request.PUT(body);
  if (code < 200 || code >= 300) {
    Serial.printf("Firebase history write failed: HTTP %d\n", code);
  }
  request.end();
}

bool readUPSState(UPSData& data) {
  String response;
  if (!upsQuery("QS", response, 700, false)) return false;
  lastQS = response;
  return parseQS(response, data);
}

void acceptUPSState(const UPSData& data) {
  detectEvents(data);
  trackOutage(data);
  ups = data;
  updateBatteryEstimator(data);
  lastOkMs = millis();
  consecFail = 0;
  online = true;
  hasData = true;
}

const char* beeperModeName() {
  if (beeperMode == BEEPER_FIXED_ON) return "on";
  if (beeperMode == BEEPER_FIXED_OFF) return "off";
  return "momentary";
}

void enforceBeeperMode() {
  if (beeperMode == BEEPER_MOMENTARY) return;
  bool target = beeperMode == BEEPER_FIXED_ON;
  if (ups.beeper == target) return;
  if (beeperEnforceAttempted && millis() - lastBeeperEnforceMs < 5000UL) return;
  lastBeeperEnforceMs = millis();
  beeperEnforceAttempted = true;

  String response;
  upsQuery("Q", response, 400, true);
  delay(300);
  UPSData current = {};
  if (readUPSState(current)) acceptUPSState(current);
  else Serial.println("Could not verify persistent beeper mode; will retry");
}

void pollUPS() {
  String r;
  UPSData tmp = {};
  bool got = upsQuery("QS", r, 700, false);
  if (got) lastQS = r;
  bool ok = got && parseQS(r, tmp);

  if (ok) {
    bool wasOnline = online;
    bool hadData = hasData;
    acceptUPSState(tmp);
    okCount++;
    if (!wasOnline) addEvent(0, hadData ? "UPS communication restored" : "Connected to UPS");
    enforceBeeperMode();

    mmUpd(stats.in, ups.inV);  mmUpd(stats.out, ups.outV);
    mmUpd(stats.load, ups.load); mmUpd(stats.freq, ups.freq); mmUpd(stats.bat, ups.bat);

    if (millis() - lastTrendMs >= 15000UL || trN == 0) { lastTrendMs = millis(); pushTrend(); }
    learnDrain();

    if (millis() - lastHistMs >= HIST_STEP_S * 1000UL || histTotal == 0) {
      lastHistMs = millis();
      pushHist();
      saveFirebaseHistory();
    }

    Serial.printf("In: %.1fV | Out: %.1fV | Load: %d%% | Freq: %.1fHz | Bat: %.2fV | %s | Beep: %s\n",
                  ups.inV, ups.outV, ups.load, ups.freq, ups.bat, statusText(), ups.beeper ? "ON" : "OFF");
    if (ups.utilityFail && ups.bat < BAT_LOW_V) Serial.println(">>> CRITICAL: battery voltage low!");
  } else {
    failCount++;
    if (++consecFail >= 3 && online) {
      online = false;
      addEvent(2, "Lost communication with UPS");
    }
    Serial.println("Warning: no valid response from UPS.");
  }

  // Rated info (F) - refresh occasionally
  uint32_t every = rated.valid ? 60000UL : 10000UL;
  if (ok && (lastFMs == 0 || millis() - lastFMs > every)) {
    lastFMs = millis();
    String fr;
    if (upsQuery("F", fr, 700, false)) {
      lastF = fr;
      Rated tr2 = rated;
      if (parseF(fr, tr2)) rated = tr2;
    }
  }
}

String setBeeper(bool target, bool& ok) {
  UPSData current = {};
  if (!readUPSState(current)) { ok = false; return "Could not read UPS state"; }
  acceptUPSState(current);
  if (current.beeper == target) { ok = true; return target ? "Beeper is already ON" : "Beeper is already OFF"; }

  String response;
  upsQuery("Q", response, 400, true);
  delay(300);
  if (readUPSState(current)) {
    acceptUPSState(current);
    ok = current.beeper == target;
    return ok ? (target ? "Beeper turned ON" : "Beeper turned OFF") : "Command sent, but beeper state did not change";
  }
  ok = false;
  return "Toggle sent, but the new beeper state could not be confirmed";
}

bool persistBeeperMode(BeeperMode mode) {
  if (!upsPreferencesReady || upsPreferences.putUChar("beepMode", (uint8_t)mode) == 0) return false;
  beeperMode = mode;
  beeperEnforceAttempted = false;
  return true;
}

String setPersistentBeeper(BeeperMode mode, bool& ok) {
  if (!persistBeeperMode(mode)) {
    ok = false;
    return "Could not save persistent beeper mode";
  }
  bool applied = false;
  String result = setBeeper(mode == BEEPER_FIXED_ON, applied);
  ok = true;
  String modeText = mode == BEEPER_FIXED_ON ? "Fixed ON" : "Fixed OFF";
  return applied
    ? modeText + " mode saved and applied; it will be restored after restart"
    : modeText + " mode saved; waiting for UPS response (" + result + ")";
}

String toggleBeeper(bool& ok) {
  if (beeperMode != BEEPER_MOMENTARY && !persistBeeperMode(BEEPER_MOMENTARY)) {
    ok = false;
    return "Could not clear persistent beeper mode; toggle cancelled";
  }

  UPSData current = {};
  if (!readUPSState(current)) { ok = false; return "Could not read UPS state"; }
  acceptUPSState(current);
  bool target = !current.beeper;

  String response;
  upsQuery("Q", response, 400, true);
  delay(300);
  if (!readUPSState(current)) { ok = false; return "Toggle sent, but the new beeper state could not be confirmed"; }
  acceptUPSState(current);
  ok = current.beeper == target;
  return ok ? (target ? "Toggled beeper ON" : "Toggled beeper OFF") : "Toggle command sent, but beeper state did not change";
}

// ---------------------------------------------------------- web handlers
bool authed() {
  if (strlen(WEB_PASS) == 0) return true;
  if (server.authenticate(WEB_USER, WEB_PASS)) return true;
  server.requestAuthentication();
  return false;
}

void handleRoot() {
  if (!authed()) return;
  server.send_P(200, "text/html", INDEX_HTML);
}

void handleStatus() {
  if (!authed()) return;
  String s;
  s.reserve(2200);
  s += "{\"online\":"; s += online ? "true" : "false";
  s += ",\"had\":"; s += hasData ? "true" : "false";
  s += ",\"up\":" + String(millis() / 1000);
  s += ",\"epoch\":" + String(nowEpoch());
  s += ",\"rssi\":" + String(WiFi.RSSI());
  s += ",\"ip\":\"" + WiFi.localIP().toString() + "\"";
  s += ",\"host\":\"" + String(HOSTNAME) + "\"";
  s += ",\"status\":\""; s += statusText(); s += "\"";
  s += ",\"lvl\":" + String(statusLevel());
  s += ",\"beeperMode\":\""; s += beeperModeName(); s += "\"";
  s += ",\"batModelSamples\":" + String(batteryEstimator.samples);
  s += ",\"batModelStored\":"; s += batteryEstimator.persisted ? "true" : "false";
  s += ",\"batModelStorageAvailable\":"; s += upsPreferencesReady ? "true" : "false";
  s += ",\"batModelSaveFailed\":"; s += batteryEstimator.saveFailed ? "true" : "false";
  if (hasData) {
    s += ",\"inV\":" + jf(ups.inV, 1) + ",\"fltV\":" + jf(ups.fltV, 1) + ",\"outV\":" + jf(ups.outV, 1);
    s += ",\"load\":" + String(ups.load) + ",\"freq\":" + jf(ups.freq, 1) + ",\"bat\":" + jf(ups.bat, 2);
    float batteryPct = batPercent();
    s += ",\"batPct\":" + (isfinite(batteryPct) ? String(batteryPct, 1) : String("null")) + ",\"temp\":" + jf(ups.temp, 1);
    s += ",\"bits\":\""; s += ups.bits; s += "\"";
    s += ",\"f\":{\"ut\":"; s += ups.utilityFail ? 1 : 0;
    s += ",\"bl\":"; s += ups.batteryLow ? 1 : 0;
    s += ",\"by\":"; s += ups.bypass ? 1 : 0;
    s += ",\"uf\":"; s += ups.upsFailed ? 1 : 0;
    s += ",\"sb\":"; s += ups.standby ? 1 : 0;
    s += ",\"ts\":"; s += ups.test ? 1 : 0;
    s += ",\"sd\":"; s += ups.shutdown ? 1 : 0;
    s += ",\"bp\":"; s += ups.beeper ? 1 : 0;
    s += "}";
    s += ",\"age\":" + String(millis() - lastOkMs);
  } else {
    s += ",\"inV\":null,\"fltV\":null,\"outV\":null,\"load\":null,\"freq\":null,\"bat\":null,\"batPct\":null,\"temp\":null,\"bits\":\"\",\"f\":{},\"age\":null";
  }
  if (rated.valid)
    s += ",\"rated\":{\"v\":" + String(rated.volt, 1) + ",\"a\":" + String(rated.curr) + ",\"b\":" + String(rated.bat, 2) + ",\"f\":" + String(rated.freq, 1) + "}";
  else
    s += ",\"rated\":null";

  // forecast + learning
  Forecast fc = computeForecast();
  float tvph = 0, tpph = 0;
  bool tv = trendSlope(tvph, tpph);
  s += ",\"fc\":{\"m\":" + String(fc.mode) + ",\"rate\":" + jf(fc.rate, 1) + ",\"eta\":" + String(fc.etaS < 0 ? -1L : (long)fc.etaS);
  s += ",\"src\":\""; s += fc.src; s += "\"";
  s += ",\"k\":" + jf(drainK, 2) + ",\"kn\":" + String(drainN) + ",\"cut\":" + String((int)RUNTIME_CUTOFF);
  s += ",\"tv\":" + (tv ? jf(tvph, 3) : String("null")) + ",\"tp\":" + (tv ? jf(tpph, 1) : String("null")) + ",\"n\":" + String(trN) + "}";
  uint32_t curOut = outageActive ? (millis() - outageStartMs) / 1000 : 0;
  s += ",\"out\":{\"n\":" + String(outageCount) + ",\"cur\":" + String(curOut) + ",\"last\":" + String(lastOutS) +
       ",\"max\":" + String(longOutS > curOut ? longOutS : curOut) + ",\"tot\":" + String(onBatTotS + curOut) + "}";

  s += ",\"rawQS\":\"" + jsonEsc(lastQS) + "\",\"rawF\":\"" + jsonEsc(lastF) + "\"";
  s += ",\"ok\":" + String(okCount) + ",\"fail\":" + String(failCount) + ",\"evSeq\":" + String(evTotal);
  s += ",\"st\":{\"in\":" + mmJson(stats.in, 1) + ",\"out\":" + mmJson(stats.out, 1) + ",\"load\":" + mmJson(stats.load, 0) +
       ",\"freq\":" + mmJson(stats.freq, 1) + ",\"bat\":" + mmJson(stats.bat, 2) + "}}";
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", s);
}

void sendSeries(const char* key, int16_t* arr, float div, int dec, uint32_t from, uint32_t total, bool last) {
  String o;
  o.reserve((total - from) * 6 + 24);
  o += "\""; o += key; o += "\":[";
  for (uint32_t q = from; q < total; q++) {
    if (q > from) o += ',';
    o += String((float)arr[q % HIST_N] / div, (unsigned int)dec);
  }
  o += last ? "]}" : "],";
  server.sendContent(o);
}

void handleHistory() {
  if (!authed()) return;
  uint32_t total = histTotal;
  uint32_t since = server.arg("since").toInt();
  if (since > total) since = 0;
  uint32_t have = total < HIST_N ? total : HIST_N;
  uint32_t oldest = total - have;
  uint32_t from = since > oldest ? since : oldest;

  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", "");
  server.sendContent("{\"seq\":" + String(total) + ",\"from\":" + String(from) + ",\"step\":" + String(HIST_STEP_S) + ",");
  sendSeries("in",   hIn,   10.0f,  1, from, total, false);
  sendSeries("out",  hOut,  10.0f,  1, from, total, false);
  sendSeries("bat",  hBat,  100.0f, 2, from, total, false);
  sendSeries("load", hLoad, 1.0f,   0, from, total, false);
  sendSeries("freq", hFreq, 10.0f,  1, from, total, true);
  server.sendContent("");
}

void handleEvents() {
  if (!authed()) return;
  String o = "[";
  uint32_t n = evTotal < EV_N ? evTotal : EV_N;
  for (uint32_t i = 0; i < n; i++) {
    Event& e = events[(evTotal - 1 - i) % EV_N];
    if (i) o += ',';
    o += "{\"l\":" + String(e.lvl) + ",\"u\":" + String(e.up) + ",\"t\":" + String(e.epoch) + ",\"m\":\"" + jsonEsc(String(e.msg)) + "\"}";
  }
  o += "]";
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", o);
}

void handleLog() {
  if (!authed()) return;
  String o = "[";
  uint32_t n = logTotal < LOG_N ? logTotal : LOG_N;
  for (uint32_t i = 0; i < n; i++) {
    if (i) o += ',';
    o += "\"" + jsonEsc(logBuf[(logTotal - n + i) % LOG_N]) + "\"";
  }
  o += "]";
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", o);
}

void reply(bool ok, const String& msg) {
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", String("{\"ok\":") + (ok ? "true" : "false") + ",\"msg\":\"" + jsonEsc(msg) + "\"}");
}

void handleCmd() {
  if (!authed()) return;
  String c = server.arg("c");
  String r;
  bool ok = true;

  if (c == "beep_on")        { String m = setPersistentBeeper(BEEPER_FIXED_ON, ok); reply(ok, m); }
  else if (c == "beep_off")  { String m = setPersistentBeeper(BEEPER_FIXED_OFF, ok); reply(ok, m); }
  else if (c == "toggle")    { String m = toggleBeeper(ok); reply(ok, m); }
  else if (c == "test")      { upsQuery("T", r, 400, true); reply(true, "Self-test command (T) sent"); }
  else if (c == "cancel_test") { upsQuery("CT", r, 400, true); reply(true, "Cancel-test command (CT) sent"); }
  else if (c == "reset_stats") { stats = Stats(); reply(true, "Min/max reset"); }
  else if (c == "reset_learn") { drainK = DRAIN_DEFAULT_K; drainN = 0; trN = 0; saveDrain(); reply(true, "Learned runtime model reset"); }
  else if (c == "raw") {
    String q = server.arg("q");
    q.trim(); q.toUpperCase();
    if (q == "QS" || q == "Q1" || q == "F" || q == "I") {
      bool got = upsQuery(q.c_str(), r, 900, true);
      reply(got, got ? r : String("No reply from UPS"));
    } else {
      reply(false, "Only QS, Q1, F and I are allowed in the console");
    }
  }
  else reply(false, "Unknown command");

  lastPollMs = 0;   // refresh data right after any command
}

// ---------------------------------------------------------- serial console
void handleSerialCommands() {
  if (!Serial.available()) return;
  String cmd = Serial.readStringUntil('\n');
  cmd.trim(); cmd.toLowerCase();
  bool ok; String r;
  if (cmd == "off" || cmd == "0")      Serial.println(">>> " + setPersistentBeeper(BEEPER_FIXED_OFF, ok));
  else if (cmd == "on" || cmd == "1")  Serial.println(">>> " + setPersistentBeeper(BEEPER_FIXED_ON, ok));
  else if (cmd == "toggle")            Serial.println(">>> " + toggleBeeper(ok));
  else if (cmd == "test")              { upsQuery("T", r, 400, true); Serial.println(">>> T sent"); }
  else if (cmd.length())               Serial.println("Commands: on/off (fixed), toggle (momentary), test");
}

// ---------------------------------------------------------- WiFi
void connectWiFi(bool wait) {
  WiFi.mode(WIFI_STA);
  WiFi.setHostname(HOSTNAME);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  if (!wait) return;
  Serial.print("Connecting to WiFi");
  uint32_t t = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t < 20000) { delay(400); Serial.print('.'); }
  Serial.println();
}

void onWiFiUp() {
  Serial.print("WiFi OK. Dashboard: http://");
  Serial.println(WiFi.localIP());
  if (MDNS.begin(HOSTNAME)) { MDNS.addService("http", "tcp", 80); Serial.printf("Also: http://%s.local\n", HOSTNAME); }
  if (!ntpStarted) { configTime(GMT_OFFSET_SEC, 0, "pool.ntp.org", "time.google.com"); ntpStarted = true; }
}

// ---------------------------------------------------------- setup / loop
RTC_DATA_ATTR uint32_t startupSleepMarker = 0;
static const uint32_t STARTUP_SLEEP_MARKER = 0x55505331;

void systemInit() {
  upsPreferencesReady = upsPreferences.begin("upsMonitor", false);
  if (upsPreferencesReady) {
    uint8_t savedMode = upsPreferences.getUChar("beepMode", BEEPER_MOMENTARY);
    if (savedMode <= BEEPER_FIXED_OFF) beeperMode = (BeeperMode)savedMode;
    else {
      Serial.println("Invalid saved beeper mode; using momentary mode");
      if (upsPreferences.putUChar("beepMode", BEEPER_MOMENTARY) == 0)
        Serial.println("Could not reset saved beeper mode");
    }
    float k = upsPreferences.getFloat("drainK", DRAIN_DEFAULT_K);
    if (isfinite(k) && k >= 0.05f && k <= 50.0f) {
      drainK = k;
      drainN = upsPreferences.getUInt("drainN", 0);
      if (drainN) Serial.printf("Restored learned drain rate: %.2f %%/h per 1%% load (%lu updates)\n", drainK, (unsigned long)drainN);
    }
  } else {
    Serial.println("Could not open beeper settings; fixed modes unavailable");
  }
  loadBatteryEstimator();
  upsSerial.begin(UPS_BAUD, SERIAL_8N1, UPS_RX_PIN, UPS_TX_PIN);
  delay(500);
  while (upsSerial.available()) upsSerial.read();

  Serial.println("  Starting WiFi, UPS serial, and web server...");

  connectWiFi(true);
  if (WiFi.status() == WL_CONNECTED) onWiFiUp();
  else Serial.println("WiFi not connected yet - will keep retrying.");

  server.on("/", handleRoot);
  server.on("/api/status", handleStatus);
  server.on("/api/history", handleHistory);
  server.on("/api/events", handleEvents);
  server.on("/api/log", handleLog);
  server.on("/api/cmd", handleCmd);
  server.onNotFound([]() { server.send(404, "text/plain", "Not found"); });
  server.begin();

  Serial.println("  System fully initialized.");
}

void waitWithMillis(uint32_t durationMs) {
  uint32_t start = millis();
  while (millis() - start < durationMs) delay(1);
}

void setup() {
  const bool resumedFromStartupSleep =
      esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_TIMER &&
      startupSleepMarker == STARTUP_SLEEP_MARKER;
  esp_err_t sleepResult = ESP_OK;

  if (resumedFromStartupSleep) {
    startupSleepMarker = 0;
  } else {
    startupSleepMarker = STARTUP_SLEEP_MARKER;
    sleepResult = esp_sleep_enable_timer_wakeup(5000000ULL);
    if (sleepResult == ESP_OK) esp_deep_sleep_start();
    startupSleepMarker = 0;
  }

  const uint32_t originalCpuFrequencyMhz = getCpuFrequencyMhz();
  const bool cpuFrequencyReduced = setCpuFrequencyMhz(80);
  const bool wifiOff = WiFi.mode(WIFI_OFF);
  if (!resumedFromStartupSleep) waitWithMillis(5000);
  waitWithMillis(2000);

  const bool cpuFrequencyRestored =
      originalCpuFrequencyMhz != 0 && setCpuFrequencyMhz(originalCpuFrequencyMhz);
  waitWithMillis(3000);

  Serial.begin(115200);
  Serial.println("\n==========================================");
  Serial.println("  ESP32 UPS Monitor + Web Dashboard");
  Serial.println("  Startup power sequence complete (10 seconds).");
  Serial.println("  Serial cmds: on/off (fixed), toggle (momentary), test");
  Serial.println("==========================================");
  if (sleepResult != ESP_OK)
    Serial.printf("Deep sleep timer setup failed (%d); used awake fallback.\n", (int)sleepResult);
  if (!cpuFrequencyReduced) Serial.println("Could not reduce CPU frequency to 80 MHz.");
  if (!cpuFrequencyRestored) Serial.println("Could not restore the original CPU frequency.");
  if (!wifiOff) Serial.println("Could not set Wi-Fi to WIFI_OFF.");
  systemInit();
}

void loop() {
  static bool wasUp = (WiFi.status() == WL_CONNECTED);

  server.handleClient();
  handleSerialCommands();

  bool up = (WiFi.status() == WL_CONNECTED);
  if (up && !wasUp) onWiFiUp();
  if (!up && millis() - lastWifiTry > 15000) { lastWifiTry = millis(); WiFi.disconnect(); WiFi.begin(WIFI_SSID, WIFI_PASS); }
  wasUp = up;

  if (lastPollMs == 0 || millis() - lastPollMs >= POLL_INTERVAL_MS) {
    pollUPS();
    lastPollMs = millis();
  }
}
