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

void setup() {
  Serial.begin(115200);
  upsSerial.begin(2400, SERIAL_8N1, UPS_RX_PIN, UPS_TX_PIN);
  delay(1000);
  Serial.println("UPS Live Monitor Started (Blazer QS @ 2400 baud)");
}

void loop() {
  if (pollUPS(ups)) {
    printTelemetry(ups);

    // Example Event Trigger: Detect AC Power Loss / Restoration
    if (ups.utilityFail && !lastUtilityState) {
      Serial.println(">>> ALERT: AC MAINS LOST! Running on Battery.");
      // Add Wi-Fi / Telegram / MQTT / Relay trigger here
    } else if (!ups.utilityFail && lastUtilityState) {
      Serial.println(">>> INFO: AC MAINS RESTORED.");
    }
    lastUtilityState = ups.utilityFail;

    // Example Event Trigger: Low Battery Warning
    if (ups.utilityFail && ups.batteryVoltage < 11.0) {
      Serial.println(">>> CRITICAL: BATTERY LOW (< 11.0V)!");
    }
  } else {
    Serial.println("Warning: No valid response from UPS.");
  }

  delay(2000); // Poll every 2 seconds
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

  // Expected format: (012.3 012.3 230.5 002 50.0 11.8 --.- 10001001
  int startIdx = resp.indexOf('(');
  if (startIdx == -1 || resp.length() - startIdx < 46) return false;

  String p = resp.substring(startIdx + 1); // Strip leading '('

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