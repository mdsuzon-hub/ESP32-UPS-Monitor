#include <HardwareSerial.h>

#define UPS_RX_PIN 16  // Connects to UPS TXD via 1k/2k voltage divider
#define UPS_TX_PIN 17  // Connects directly to UPS RXD
#define UPS_BAUD   2400

HardwareSerial upsSerial(2);

// List of common Blazer / Megatec / Voltronic commands to probe
const char* knownCommands[] = {
  "QS",    // Blazer Status Inquiry (Confirmed working)
  "F",     // Rating Information (Confirmed working)
  "Q",     // Toggle Beeper On/Off (Confirmed working)
  "T",     // 10-Second Battery Self-Test
  "TL",    // Test Until Battery Low
  "CT",    // Cancel Battery Test
  "I",     // UPS Information / Model
  "Q1",    // Standard Megatec Status
  "QMOD",  // Voltronic Mode Inquiry
  "QPI",   // Voltronic Protocol ID
  "QID",   // Voltronic Serial Number
  "QVFW",  // Main CPU Firmware Version
  "QFLAG", // Enable/Disable Flag Status
  "B",     // Battery Status (APC/Legacy)
  "D",     // CyberPower / Legacy Status
  "M",     // Max Voltage / Legacy
  "W"      // Warning Status / Legacy
};
const int numKnownCommands = sizeof(knownCommands) / sizeof(knownCommands[0]);

void setup() {
  Serial.begin(115200);
  upsSerial.begin(UPS_BAUD, SERIAL_8N1, UPS_RX_PIN, UPS_TX_PIN);

  delay(500);
  while (upsSerial.available()) upsSerial.read(); // Flush startup noise

  printHelp();
}

void loop() {
  if (!Serial.available()) return;

  String input = Serial.readStringUntil('\n');
  input.trim(); // Remove spaces, \r, and \n

  if (input.length() == 0) return;

  if (input.equalsIgnoreCase("help") || input == "?") {
    printHelp();
  } else if (input.equalsIgnoreCase("sweep")) {
    runCommandSweep();
  } else {
    // Send whatever command you typed + '\r'
    testSingleCommand(input);
  }
}

void testSingleCommand(const String& cmd) {
  // Clear any leftover bytes in RX buffer
  while (upsSerial.available()) upsSerial.read();

  String payload = cmd + "\r";
  Serial.printf("\n[TX] Sending \"%s\\r\"  (HEX: ", cmd.c_str());
  for (size_t i = 0; i < payload.length(); i++) {
    Serial.printf("%02X ", (uint8_t)payload[i]);
  }
  Serial.println(")");

  upsSerial.print(payload);
  upsSerial.flush();

  // Wait up to 800ms for response
  String resp = "";
  unsigned long start = millis();
  while (millis() - start < 800) {
    while (upsSerial.available()) {
      char c = upsSerial.read();
      resp += c;
    }
    // Stop early if we got a carriage return after receiving data
    if (resp.length() > payload.length() && resp.endsWith("\r")) {
      break;
    }
  }

  if (resp.length() == 0) {
    Serial.println("[RX] No reply (Timeout).");
    return;
  }

  // Check if UPS simply echoed our command back (means unsupported)
  if (resp == payload || (resp.endsWith(payload) && resp.length() <= payload.length() + 1)) {
    Serial.println("[RX] Status: UNSUPPORTED (UPS echoed command back)");
  } else {
    Serial.println("[RX] Status: SUPPORTED RESPONSE!");
  }

  // Print ASCII
  Serial.print("     ASCII : ");
  for (size_t i = 0; i < resp.length(); i++) {
    char c = resp[i];
    if (c == '\r') Serial.print("\\r");
    else if (c == '\n') Serial.print("\\n");
    else if (isPrintable(c)) Serial.print(c);
    else Serial.print('.');
  }
  Serial.println();

  // Print HEX
  Serial.print("     HEX   : ");
  for (size_t i = 0; i < resp.length(); i++) {
    Serial.printf("%02X ", (uint8_t)resp[i]);
  }
  Serial.println();
}

void runCommandSweep() {
  Serial.println("\n==========================================");
  Serial.println("  Running Automated Command Sweep...");
  Serial.println("==========================================");

  for (int i = 0; i < numKnownCommands; i++) {
    String cmd = String(knownCommands[i]);

    // Safety notice: skip T and TL during sweep so it doesn't unexpectedly trigger battery tests
    if (cmd == "T" || cmd == "TL") {
      Serial.printf("\n[SKIP] Skipping \"%s\" during sweep (test it manually if desired).\n", cmd.c_str());
      continue;
    }

    testSingleCommand(cmd);
    delay(300);
  }

  Serial.println("\n==========================================");
  Serial.println("  Sweep Complete! Type any command manually.");
  Serial.println("==========================================");
}

void printHelp() {
  Serial.println("\n==================================================");
  Serial.println("  ESP32 UPS Manual Command & Parameter Tester");
  Serial.println("==================================================");
  Serial.println("How to use:");
  Serial.println("  - Type ANY command (e.g., QS, F, Q, T, CT) and press Enter.");
  Serial.println("  - Type 'sweep' to auto-test 15+ standard UPS commands.");
  Serial.println("  - Type 'help' to see this menu again.");
  Serial.println("\nSafe Commands to Try:");
  Serial.println("  QS     -> Live telemetry & 8 status bits");
  Serial.println("  F      -> UPS factory ratings (V, A, BatV, Hz)");
  Serial.println("  Q      -> Toggle buzzer ON / OFF");
  Serial.println("  T      -> 10-second battery test");
  Serial.println("  CT     -> Cancel active battery test");
  Serial.println("  I      -> UPS brand/model info");
  Serial.println("\nWarning: Avoid typing 'S00' or 'S01' unless you want");
  Serial.println("         the UPS to shut down its AC output!");
  Serial.println("==================================================");
}