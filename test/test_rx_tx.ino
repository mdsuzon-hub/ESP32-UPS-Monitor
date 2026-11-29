#include <HardwareSerial.h>

#define UPS_RX_PIN 16  // Connects to UPS data pin via 1k/2k voltage divider
#define UPS_TX_PIN 17  // Connects directly to the other UPS data pin
#define INVERT_UART false

HardwareSerial upsSerial(2);

const long baudRates[] = {2400, 9600, 1200, 4800, 19200};
const int numBauds = sizeof(baudRates) / sizeof(baudRates[0]);

struct Command {
  const char* name;
  const uint8_t* payload;
  size_t len;
};

const uint8_t cmd_Q1[]     = {'Q', '1', '\r'};
const uint8_t cmd_I[]      = {'I', '\r'};
const uint8_t cmd_F[]      = {'F', '\r'};
const uint8_t cmd_QS[]     = {'Q', 'S', '\r'};
const uint8_t cmd_QPIGS[]  = {'Q', 'P', 'I', 'G', 'S', 0xB7, 0xA9, '\r'};
const uint8_t cmd_QPI[]    = {'Q', 'P', 'I', 0xBE, 0xAC, '\r'};
const uint8_t cmd_APC[]    = {'Y'};
const uint8_t cmd_Cyber[]  = {'D', '\r'};
const uint8_t cmd_Modbus[] = {0x01, 0x03, 0x00, 0x00, 0x00, 0x04, 0x44, 0x09};

const Command commands[] = {
  {"Megatec Status (Q1)",          cmd_Q1,     sizeof(cmd_Q1)},
  {"Megatec Info (I)",             cmd_I,      sizeof(cmd_I)},
  {"Megatec Rating (F)",           cmd_F,      sizeof(cmd_F)},
  {"Blazer Alt Status (QS)",       cmd_QS,     sizeof(cmd_QS)},
  {"Voltronic Status (QPIGS+CRC)", cmd_QPIGS,  sizeof(cmd_QPIGS)},
  {"Voltronic ID (QPI+CRC)",       cmd_QPI,    sizeof(cmd_QPI)},
  {"APC Smart Mode (Y)",           cmd_APC,    sizeof(cmd_APC)},
  {"CyberPower Status (D)",        cmd_Cyber,  sizeof(cmd_Cyber)},
  {"Modbus RTU Poll",              cmd_Modbus, sizeof(cmd_Modbus)}
};
const int numCommands = sizeof(commands) / sizeof(commands[0]);

long detectedBaud = 0;

void setup() {
  Serial.begin(115200);
  delay(1500);
  Serial.println("\n==========================================");
  Serial.println("  ESP32 UPS Protocol Scanner (v3)");
  Serial.println("==========================================");

  runActiveScan();

  long activeBaud = (detectedBaud > 0) ? detectedBaud : 2400;
  upsSerial.begin(activeBaud, SERIAL_8N1, UPS_RX_PIN, UPS_TX_PIN, INVERT_UART);
  
  Serial.printf("\n[Interactive Mode Ready @ %ld baud]\n", activeBaud);
  Serial.println("Type a command (e.g. Q1, I, F) and press Enter.");
  Serial.println("(Set Serial Monitor line ending to 'Carriage Return' or 'Both NL & CR')");
}

void loop() {
  // Forward typed commands from Serial Monitor to UPS
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n') continue; // Ignore LF; UPS protocols expect CR (\r)
    upsSerial.write(c);
  }

  // Read any reply from UPS
  if (upsSerial.available()) {
    delay(60); // Allow full packet to arrive
    String resp = "";
    while (upsSerial.available()) {
      resp += (char)upsSerial.read();
    }
    printResponse(resp);
  }
}

void runActiveScan() {
  for (int b = 0; b < numBauds; b++) {
    long baud = baudRates[b];
    Serial.printf("\n--- Testing %ld baud ---\n", baud);
    upsSerial.begin(baud, SERIAL_8N1, UPS_RX_PIN, UPS_TX_PIN, INVERT_UART);
    delay(100);
    while (upsSerial.available()) upsSerial.read(); // Flush buffer

    for (int c = 0; c < numCommands; c++) {
      Serial.printf("  Sending %-28s -> ", commands[c].name);
      upsSerial.write(commands[c].payload, commands[c].len);
      upsSerial.flush();

      unsigned long start = millis();
      String response = "";
      while (millis() - start < 500) {
        while (upsSerial.available()) {
          response += (char)upsSerial.read();
        }
      }

      if (response.length() > 0) {
        if (isEcho(response, commands[c].payload, commands[c].len)) {
          Serial.println("ECHO ONLY (TX/RX swapped or shorted!)");
        } else {
          Serial.println("REAL UPS RESPONSE!");
          detectedBaud = baud;
        }
        printResponse(response);
      } else {
        Serial.println("no reply");
      }
      delay(150);
    }
    upsSerial.end();
    if (detectedBaud > 0) break;
  }
}

// Checks if received bytes just mirror what we transmitted
bool isEcho(const String& res, const uint8_t* sent, size_t len) {
  if (res.length() < len) return false;
  // Check end of buffer in case of leading noise byte
  size_t offset = res.length() - len;
  for (size_t i = 0; i < len; i++) {
    if ((uint8_t)res[offset + i] != sent[i]) return false;
  }
  return true;
}

void printResponse(const String& res) {
  Serial.print("      ASCII: ");
  for (size_t i = 0; i < res.length(); i++) {
    char c = res[i];
    Serial.print(isPrintable(c) ? c : '.');
  }
  Serial.println();

  Serial.print("      HEX  : ");
  for (size_t i = 0; i < res.length(); i++) {
    Serial.printf("%02X ", (uint8_t)res[i]);
  }
  Serial.println();
}