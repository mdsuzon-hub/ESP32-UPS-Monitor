/*
  ESP32 UPS Monitor + Web Dashboard (Command Center UI)
  ---------------------------------
  - Reads UPS over UART2 (Q1/QS/F protocol, 2400 baud)
  - Serves a responsive dashboard (no external libs / no internet needed)
  - Live KPIs, rings, 1-hour history charts, event log, raw frames, CSV export
  - Beeper control (Q toggle), self-test (T / CT), read-only raw console

  Libraries: only the ESP32 Arduino core (WiFi, WebServer, ESPmDNS).
  UI lives in index_html.h (same folder).
  Open:  http://ups-monitor.local   or the IP printed in Serial Monitor.
*/

#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <HardwareSerial.h>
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

// Battery % is only an ESTIMATE from voltage (12V lead-acid)
const float BAT_EMPTY_V = 10.5;
const float BAT_FULL_V  = 12.7;
const float BAT_LOW_V   = 11.0;         // serial warning threshold

const uint32_t POLL_INTERVAL_MS = 2000;
const uint32_t HIST_STEP_S      = 5;    // history sample every 5 s
// =============================================================

#define HIST_N 720     // 720 x 5 s = 1 hour
#define EV_N   40
#define LOG_N  30

HardwareSerial upsSerial(2);
WebServer server(80);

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

float batPercent() {
  float p = (ups.bat - BAT_EMPTY_V) / (BAT_FULL_V - BAT_EMPTY_V) * 100.0f;
  return constrain(p, 0.0f, 100.0f);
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

void pollUPS() {
  String r;
  UPSData tmp = {};
  bool got = upsQuery("QS", r, 700, false);
  if (got) lastQS = r;
  bool ok = got && parseQS(r, tmp);

  if (ok) {
    detectEvents(tmp);
    ups = tmp;
    lastOkMs = millis();
    okCount++;
    consecFail = 0;
    if (!online) addEvent(0, hasData ? "UPS communication restored" : "Connected to UPS");
    online = true;
    hasData = true;

    mmUpd(stats.in, ups.inV);  mmUpd(stats.out, ups.outV);
    mmUpd(stats.load, ups.load); mmUpd(stats.freq, ups.freq); mmUpd(stats.bat, ups.bat);

    if (millis() - lastHistMs >= HIST_STEP_S * 1000UL || histTotal == 0) {
      lastHistMs = millis();
      pushHist();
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
      Rated tr = rated;
      if (parseF(fr, tr)) rated = tr;
    }
  }
}

String setBeeper(bool target, bool& ok) {
  String r;
  UPSData t = {};
  if (!(upsQuery("QS", r, 700, false) && parseQS(r, t))) { ok = false; return "Could not read UPS state"; }
  if (t.beeper == target) { ok = true; return target ? "Beeper is already ON" : "Beeper is already OFF"; }
  upsQuery("Q", r, 400, true);
  delay(300);
  if (upsQuery("QS", r, 700, false) && parseQS(r, t)) {
    ups = t;
    ok = (t.beeper == target);
    return ok ? (target ? "Beeper turned ON" : "Beeper turned OFF") : "Command sent, but beeper state did not change";
  }
  ok = true;
  return "Command sent";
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
  s.reserve(1400);
  s += "{\"online\":"; s += online ? "true" : "false";
  s += ",\"had\":"; s += hasData ? "true" : "false";
  s += ",\"up\":" + String(millis() / 1000);
  s += ",\"epoch\":" + String(nowEpoch());
  s += ",\"rssi\":" + String(WiFi.RSSI());
  s += ",\"ip\":\"" + WiFi.localIP().toString() + "\"";
  s += ",\"host\":\"" + String(HOSTNAME) + "\"";
  s += ",\"status\":\""; s += statusText(); s += "\"";
  s += ",\"lvl\":" + String(statusLevel());
  if (hasData) {
    s += ",\"inV\":" + jf(ups.inV, 1) + ",\"fltV\":" + jf(ups.fltV, 1) + ",\"outV\":" + jf(ups.outV, 1);
    s += ",\"load\":" + String(ups.load) + ",\"freq\":" + jf(ups.freq, 1) + ",\"bat\":" + jf(ups.bat, 2);
    s += ",\"batPct\":" + String(batPercent(), 0) + ",\"temp\":" + jf(ups.temp, 1);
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

  if (c == "beep_on")        { String m = setBeeper(true, ok);  reply(ok, m); }
  else if (c == "beep_off")  { String m = setBeeper(false, ok); reply(ok, m); }
  else if (c == "toggle")    { upsQuery("Q", r, 400, true); reply(true, "Toggle command (Q) sent"); }
  else if (c == "test")      { upsQuery("T", r, 400, true); reply(true, "Self-test command (T) sent"); }
  else if (c == "cancel_test") { upsQuery("CT", r, 400, true); reply(true, "Cancel-test command (CT) sent"); }
  else if (c == "reset_stats") { stats = Stats(); reply(true, "Min/max reset"); }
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
  if (cmd == "off" || cmd == "0")      Serial.println(">>> " + setBeeper(false, ok));
  else if (cmd == "on" || cmd == "1")  Serial.println(">>> " + setBeeper(true, ok));
  else if (cmd == "toggle")            { upsQuery("Q", r, 400, true); Serial.println(">>> Q sent"); }
  else if (cmd == "test")              { upsQuery("T", r, 400, true); Serial.println(">>> T sent"); }
  else if (cmd.length())               Serial.println("Commands: off, on, toggle, test");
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
void setup() {
  Serial.begin(115200);
  upsSerial.begin(UPS_BAUD, SERIAL_8N1, UPS_RX_PIN, UPS_TX_PIN);
  delay(500);
  while (upsSerial.available()) upsSerial.read();

  Serial.println("\n==========================================");
  Serial.println("  ESP32 UPS Monitor + Web Dashboard");
  Serial.println("  Serial cmds: on, off, toggle, test");
  Serial.println("==========================================");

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
