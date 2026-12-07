#include <Wire.h>
#include "MAX30105.h"
#include "heartRate.h"

MAX30105 particleSensor;

// ---- Tunables ----
const long  FINGER_THRESHOLD = 50000;  // IR below this = no finger on the sensor
const byte  RATE_SIZE        = 6;      // number of beats averaged
const float BPM_MIN          = 40.0;   // reject anything outside this range
const float BPM_MAX          = 200.0;
const float OUTLIER_RATIO    = 0.30;   // reject beats >30% away from current average
const unsigned long PRINT_INTERVAL_MS = 500;

// ---- State ----
float rates[RATE_SIZE];
byte  rateSpot  = 0;
byte  rateCount = 0;        // how many valid readings are stored (<= RATE_SIZE)
unsigned long lastBeat = 0; // time of last beat (0 = none yet)
float beatsPerMinute = 0;   // instantaneous BPM
float beatAvg = 0;          // averaged BPM
unsigned long lastPrint = 0;

void resetMeasurement() {
  rateSpot = 0;
  rateCount = 0;
  lastBeat = 0;
  beatsPerMinute = 0;
  beatAvg = 0;
}

void addReading(float bpm) {
  rates[rateSpot] = bpm;
  rateSpot = (rateSpot + 1) % RATE_SIZE;
  if (rateCount < RATE_SIZE) rateCount++;

  float sum = 0;
  for (byte i = 0; i < rateCount; i++) sum += rates[i];
  beatAvg = sum / rateCount;
}

void setup() {
  Serial.begin(115200);
  Wire.begin(0, 1); // SDA=21, SCL=22 on most ESP32 boards

  if (!particleSensor.begin(Wire, I2C_SPEED_FAST)) {
    Serial.println("MAX30102 not found. Check wiring/power.");
    while (1) delay(1000);
  }

  // ledBrightness, sampleAverage, ledMode, sampleRate, pulseWidth, adcRange
  byte ledBrightness = 60;   // 0x00-0xFF; raise if IR is too low, lower if saturated
  byte sampleAverage = 4;
  byte ledMode       = 2;    // 2 = Red + IR (IR is what we use for BPM)
  int  sampleRate    = 100;
  int  pulseWidth    = 411;
  int  adcRange      = 4096;
  particleSensor.setup(ledBrightness, sampleAverage, ledMode, sampleRate, pulseWidth, adcRange);

  Serial.println("Place your index finger on the sensor with steady, light pressure.");
}

void loop() {
  long irValue = particleSensor.getIR();
  unsigned long now = millis();

  if (irValue < FINGER_THRESHOLD) {
    // No finger: discard old data so stale BPM isn't reported
    resetMeasurement();
  } else if (checkForBeat(irValue)) {
    if (lastBeat != 0) { // first beat only starts the timer
      float bpm = 60000.0 / (now - lastBeat);

      bool inRange = (bpm >= BPM_MIN && bpm <= BPM_MAX);
      bool notOutlier = (rateCount < 3) ||
                        (fabs(bpm - beatAvg) <= beatAvg * OUTLIER_RATIO);

      if (inRange && notOutlier) {
        beatsPerMinute = bpm;
        addReading(bpm);
      }
    }
    lastBeat = now;
  }

  // Print at a fixed interval instead of every loop iteration
  if (now - lastPrint >= PRINT_INTERVAL_MS) {
    lastPrint = now;
    Serial.print("IR:");
    Serial.print(irValue);
    if (irValue < FINGER_THRESHOLD) {
      Serial.println("  No finger?");
    } else if (rateCount == 0) {
      Serial.println("  Measuring...");
    } else {
      Serial.print("  BPM=");
      Serial.print(beatsPerMinute, 1);
      Serial.print("  Avg BPM=");
      Serial.print(beatAvg, 1);
      Serial.print("  (");
      Serial.print(rateCount);
      Serial.println(" beats)");
    }
  }
}
