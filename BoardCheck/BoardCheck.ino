/*
  BoardCheck - Step 1 of the ESP32-S3 internet radio

  Confirms the board has what the radio needs before any wiring:
    1. 16 MB of flash
    2. 8 MB of PSRAM that can be written and read back
    3. Working 2.4 GHz Wi-Fi (scans only, no password needed)

  Arduino IDE settings (Tools menu):
    Board:            ESP32S3 Dev Module
    Flash Size:       16MB (128Mb)
    PSRAM:            OPI PSRAM
    USB CDC On Boot:  Disabled when plugged into the port marked UART or COM
                      Enabled when plugged into the port marked USB
  Serial Monitor:     115200 baud
*/

#include <WiFi.h>

const uint32_t MB = 1024UL * 1024UL;
const uint32_t EXPECTED_FLASH_MB = 16;
const uint32_t MIN_PSRAM_BYTES = 7 * MB;  // an 8 MB chip can report slightly less
const size_t TEST_BYTES = 4 * MB;

bool report(const char *name, bool passed) {
  Serial.printf("[%s] %s\n\n", passed ? "PASS" : "FAIL", name);
  return passed;
}

bool checkFlash() {
  uint32_t flashMB = ESP.getFlashChipSize() / MB;
  Serial.printf("Flash: %lu MB\n", (unsigned long)flashMB);
  return report("Flash size", flashMB == EXPECTED_FLASH_MB);
}

bool checkPsram() {
  if (!psramFound()) {
    Serial.println("PSRAM: not found. Check Tools > PSRAM is set to OPI PSRAM.");
    return report("PSRAM", false);
  }
  Serial.printf("PSRAM: %lu bytes\n", (unsigned long)ESP.getPsramSize());

  uint32_t *buffer = (uint32_t *)ps_malloc(TEST_BYTES);
  if (buffer == nullptr) {
    Serial.println("PSRAM: could not allocate the test buffer.");
    return report("PSRAM", false);
  }

  // Write a different value to every word, then read them all back.
  const size_t words = TEST_BYTES / sizeof(uint32_t);
  for (size_t i = 0; i < words; i++) {
    buffer[i] = i ^ 0xA5A5A5A5;
  }
  size_t errors = 0;
  for (size_t i = 0; i < words; i++) {
    if (buffer[i] != (i ^ 0xA5A5A5A5)) {
      errors++;
    }
  }
  free(buffer);

  Serial.printf("PSRAM: tested 4 MB, %u errors\n", (unsigned)errors);
  return report("PSRAM", errors == 0 && ESP.getPsramSize() >= MIN_PSRAM_BYTES);
}

bool checkWiFi() {
  Serial.println("Wi-Fi: scanning...");
  WiFi.mode(WIFI_STA);
  int count = WiFi.scanNetworks();
  for (int i = 0; i < count; i++) {
    Serial.printf("  %-32s %d dBm\n", WiFi.SSID(i).c_str(), (int)WiFi.RSSI(i));
  }
  WiFi.scanDelete();
  Serial.printf("Wi-Fi: %d networks found\n", count);
  return report("Wi-Fi scan", count > 0);
}

void setup() {
  Serial.begin(115200);
  delay(3000);  // time to open the Serial Monitor

  Serial.println("\n=== ESP32-S3 radio board check ===");
  Serial.printf("Chip: %s, revision %d, %d cores\n\n", ESP.getChipModel(),
                (int)ESP.getChipRevision(), (int)ESP.getChipCores());

  bool flashOk = checkFlash();
  bool psramOk = checkPsram();
  bool wifiOk = checkWiFi();

  Serial.println(flashOk && psramOk && wifiOk
                   ? "RESULT: board is ready for the radio."
                   : "RESULT: at least one check failed. See above.");
}

void loop() {
  delay(1000);
}
