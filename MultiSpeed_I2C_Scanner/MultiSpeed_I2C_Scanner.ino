/*
  Multi‑Speed I2C Scanner

  This Arduino sketch performs non‑blocking I²C bus detection at multiple speeds 
  (100 kHz, 400 kHz, and 1 MHz), using optional custom SDA/SCL pins.
    • Scans each address (0x03–0x77) at defined bus speeds.
    • Device recognition based on popular IC/module names.
    • Automatic scans every 5 seconds, with a manual override: press 'S' or 's' via Serial Monitor.
    • Works across Arduino-compatible boards that support `Wire.setClock()`.
*/


// SET I2C PINS or set this to false to use default pins
#define CUSTOM_I2C_PINS true
#define SDA_PIN 7  // SDA pin
#define SCL_PIN 8  // SCL pin

//=======================================================================
#include <Wire.h>

const uint32_t speeds[] = { 100000, 400000, 1000000 };
const char* speedLabels[] = { "100kHz", "400kHz", "1MHz" };
const uint8_t numSpeeds = sizeof(speeds) / sizeof(speeds[0]);

bool results[128][numSpeeds];  // store ACK presence per address & speed

unsigned long nextScanMillis = 0;
const unsigned long scanInterval = 5000;  // 5-second scan interval

// Return known device name by address
const char* identifyDevice(uint8_t addr) {
  if (addr == 0x0B) return "LC709203F";
  if (addr >= 0x0C && addr <= 0x0F) return "MLX90393";
  if (addr == 0x10) return "VEML6075/VEML7700/PA1010D";
  if (addr == 0x11) return "Si4713";
  if (addr == 0x13) return "VCNL40xx";
  if (addr == 0x18 || addr == 0x19) return "LIS3DH/LSM303/MCP9808";
  if (addr == 0x1D || addr == 0x1E || addr == 0x1B) return "ADXL345/HMC5883/LIS3MDL";
  if (addr >= 0x20 && addr <= 0x27) return "MCP23008/17 or CH423";
  if (addr == 0x23) return "BH1750";
  if (addr == 0x28 || addr == 0x29 || addr == 0x2D) return "BNO055/CAP1188/TCS34725/VL53L0X";
  if (addr == 0x30 || addr == 0x36) return "MLX90640/NeoKey";
  if (addr == 0x38 || addr == 0x39) return "AHT20/AS7341/TSL2561/APDS9960";
  if (addr == 0x3C || addr == 0x3D) return "SSD1306/SH1106";
  if (addr >= 0x40 && addr <= 0x47) return "Si7021/HTU21D/INA219/INA260";
  if (addr >= 0x48 && addr <= 0x4B) return "ADS1115/TMP102/ADT7410";
  if (addr == 0x4C) return "EMC2101";
  if (addr >= 0x50 && addr <= 0x57) return "AT24Cxx";
  if (addr == 0x58) return "GP8302";
  if (addr == 0x59) return "GP8413";
  if (addr == 0x5A) return "MLX90614";
  if (addr == 0x5C) return "AM2320";
  if (addr == 0x5F) return "HTS221";
  if (addr >= 0x60 && addr <= 0x67) return "ATECC608A or GasDAC";
  if (addr == 0x68 || addr == 0x69) return "DS3231/MPU6050/AMG8833";
  if (addr >= 0x6A && addr <= 0x6B) return "LSM6DS33/ICM20649";
  if (addr >= 0x70 && addr <= 0x77) return "PCA9685/TCA9548A/BME/BMP";
  return "";
}


void setup() {
  Serial.begin(115200);
  while (!Serial)
    ;
  Serial.println("\nMulti‑Speed I2C Scanner\n");
  scheduleScan();  // start the initial scan timer
}

void loop() {
  // Auto‑trigger scan every scanInterval
  if (millis() >= nextScanMillis) {
    clearResults();
    runScan();
    printResults();
    scheduleScan();
  }

  // Manual scan trigger via serial 'S' or 's'
  if (Serial.available() > 0) {
    char c = Serial.read();
    if (c == 'S' || c == 's') {
      Serial.println("\nManual scan triggered.");
      clearResults();
      runScan();
      printResults();
      scheduleScan();
    }
  }
}

// Set up next automatic scan timestamp
void scheduleScan() {
  nextScanMillis = millis() + scanInterval;
}

// Reset results array
void clearResults() {
  memset(results, 0, sizeof(results));
}

// Perform full-speed scan at all defined bus speeds
void runScan() {
  Serial.println("\nMulti‑Speed I2C Scanner\n");
  for (uint8_t s = 0; s < numSpeeds; s++) {
#ifdef CUSTOM_I2C_PINS
    Wire.begin(SDA_PIN, SCL_PIN);
#else
    Wire.begin();  //  use default pins
#endif
    Wire.setClock(speeds[s]);
    delay(50);
    Serial.print("Scanning at ");
    Serial.print(speedLabels[s]);
    Serial.print("\t- ");
    Serial.println(Wire.getClock());
    for (uint8_t addr = 3; addr < 0x78; addr++) {
      Wire.beginTransmission(addr);
      if (Wire.endTransmission() == 0) {
        results[addr][s] = true;
      }
    }
  }
}

// Print formatted scan results with tab alignment
void printResults() {
  Serial.println("\nDevices found:");
  Serial.print("Address\t");
  for (uint8_t s = 0; s < numSpeeds; s++) {
    Serial.print(speedLabels[s]);
    if (s < numSpeeds - 1) Serial.print("\t");
  }
  Serial.println("\tDevice Match");

  for (uint8_t addr = 3; addr < 0x78; addr++) {
    bool any = false;
    for (uint8_t s = 0; s < numSpeeds; s++) {
      if (results[addr][s]) {
        any = true;
        break;
      }
    }
    if (!any) continue;

    Serial.print("0x");
    if (addr < 16) Serial.print("0");
    Serial.print(addr, HEX);
    Serial.print("\t");
    for (uint8_t s = 0; s < numSpeeds; s++) {
      Serial.print(results[addr][s] ? "*" : "");
      Serial.print("\t");
    }
    Serial.println(identifyDevice(addr));
  }

  Serial.println("\nScanning again in 5s, Enter 'S' to scan now\n");
}
