#include <HardwareSerial.h>

#define UPS_RX_PIN 16  // Connects to UPS TXD via 1k/2k voltage divider
#define UPS_TX_PIN 17  // Connects directly to UPS RXD

HardwareSerial upsSerial(2);

struct UPSData {
  float inputVoltage;
  float faultVoltage;
  float outputVoltage;
  int loadPercent;
  float frequency;
  float batteryVoltage;
  bool utilityFail;     // Bit 7: True = AC Power Out (On Battery)
  bool batteryLow;      // Bit 6: True = Battery Critical
  bool bypassActive;    // Bit 5: True = AVR Boost/Buck or Bypass
  bool upsFailed;       // Bit 4: True = Hardware Fault
  bool isStandby;       // Bit 3: True = Offline/Standby UPS
  bool testInProgress;  // Bit 2: True = Self-Test Running
  bool shutdownActive;  // Bit 1: True = Shutdown Pending
  bool beeperOn;        // Bit 0: True = Buzzer Enabled
  bool valid;
};

UPSData ups;
bool lastUtilityState = false;
unsigned long lastPollTime = 0;
const unsigned long POLL_INTERVAL = 2000; // Poll every 2 seconds

void setup() {
  Serial.begin(115200);
  upsSerial.begin(2400, SERIAL_8N1, UPS_RX_PIN, UPS_TX_PIN);
  
  // Flush startup noise so first poll succeeds cleanly
  delay(500);
  while (upsSerial.available()) upsSerial.read();

  Serial.println("\n==========================================");
  Serial.println("  ESP32 UPS Monitor & Buzzer Controller");
  Serial.println("  Commands: 'off', 'on', 'toggle', 'test'");
  Serial.println("==========================================");
}

void loop() {
  // 1. Check for user commands typed in Serial Monitor
  handleSerialCommands();

  // 2. Non-blocking poll every 2 seconds (keeps Serial Monitor responsive)
  if (millis() - lastPollTime >= POLL_INTERVAL) {
    lastPollTime = millis();

    if (pollUPS(ups)) {
      printTelemetry(ups);

      // Alert when AC power fails or returns
      if (ups.utilityFail && !lastUtilityState) {
        Serial.println(">>> ALERT: AC MAINS LOST! Running on Battery.");
      } else if (!ups.utilityFail && lastUtilityState) {
        Serial.println(">>> INFO: AC MAINS RESTORED.");
      }
      lastUtilityState = ups.utilityFail;

      if (ups.utilityFail && ups.batteryVoltage < 11.0) {
        Serial.println(">>> CRITICAL: BATTERY LOW (< 11.0V)!");
      }
    } else {
      Serial.println("Warning: No valid response from UPS.");
    }
  }
}

void handleSerialCommands() {
  if (!Serial.available()) return;

  String cmd = Serial.readStringUntil('\n');
  cmd.trim();
  cmd.toLowerCase();

  if (cmd == "off" || cmd == "0") {
    setBeeper(false);
  } else if (cmd == "on" || cmd == "1") {
    setBeeper(true);
  } else if (cmd == "toggle") {
    Serial.println(">>> Toggling UPS beeper...");
    upsSerial.print("Q\r");
    upsSerial.flush();
    delay(250);
  } else if (cmd == "test") {
    Serial.println(">>> Starting 10-second battery self-test...");
    upsSerial.print("T\r");
    upsSerial.flush();
    delay(250);
  } else if (cmd.length() > 0) {
    Serial.println("Unknown command. Use: off, on, toggle, or test");
  }
}

void setBeeper(bool targetState) {
  // Refresh current UPS state first so we know if a toggle is needed
  if (!pollUPS(ups)) {
    Serial.println(">>> Failed to read UPS state before changing beeper.");
    return;
  }

  if (ups.beeperOn == targetState) {
    Serial.printf(">>> Beeper is already %s.\n", targetState ? "ON" : "OFF");
    return;
  }

  Serial.printf(">>> Turning UPS beeper %s...\n", targetState ? "ON" : "OFF");
  upsSerial.print("Q\r");
  upsSerial.flush();
  delay(250);

  // Confirm the change immediately
  if (pollUPS(ups)) {
    Serial.printf(">>> Confirmed: Beep is now %s.\n", ups.beeperOn ? "ON" : "OFF");
  }
}

bool pollUPS(UPSData &data) {
  data.valid = false;
  while (upsSerial.available()) upsSerial.read(); // Clear stale bytes

  upsSerial.print("QS\r");
  upsSerial.flush();

  String resp = "";
  unsigned long start = millis();
  while (millis() - start < 600) {
    while (upsSerial.available()) {
      char c = upsSerial.read();
      if (c == '\r') break;
      resp += c;
    }
    if (resp.length() >= 46) break;
  }

  int startIdx = resp.indexOf('(');
  if (startIdx == -1 || resp.length() - startIdx < 46) return false;

  String p = resp.substring(startIdx + 1);

  data.inputVoltage   = p.substring(0, 5).toFloat();
  data.faultVoltage   = p.substring(6, 11).toFloat();
  data.outputVoltage  = p.substring(12, 17).toFloat();
  data.loadPercent    = p.substring(18, 21).toInt();
  data.frequency      = p.substring(22, 26).toFloat();
  data.batteryVoltage = p.substring(27, 31).toFloat();

  String bits = p.substring(37, 45);
  if (bits.length() == 8) {
    data.utilityFail    = (bits[0] == '1');
    data.batteryLow     = (bits[1] == '1');
    data.bypassActive   = (bits[2] == '1');
    data.upsFailed      = (bits[3] == '1');
    data.isStandby      = (bits[4] == '1');
    data.testInProgress = (bits[5] == '1');
    data.shutdownActive = (bits[6] == '1');
    data.beeperOn       = (bits[7] == '1');
    data.valid = true;
  }

  return data.valid;
}

void printTelemetry(const UPSData &d) {
  Serial.printf("In: %.1fV | Out: %.1fV | Load: %d%% | Freq: %.1fHz | Bat: %.2fV | Mode: %s | Beep: %s\n",
                d.inputVoltage,
                d.outputVoltage,
                d.loadPercent,
                d.frequency,
                d.batteryVoltage,
                d.utilityFail ? "BATTERY" : "AC MAINS",
                d.beeperOn ? "ON" : "OFF");
}