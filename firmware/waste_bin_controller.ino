/*
  Smart Waste Segregation Bin - Controller Firmware
  Board: ESP32 Dev Module

  Logic:
  1. Item drops into holding chamber, Gate (Servo0) is closed.
  2. Read IR moisture, inductive proximity, and load cell.
  3. Decide category:
       - Wet          -> Bin 4
       - Dry + Metal  -> Bin 2
       - Dry + Heavy  -> Bin 2
       - Dry + Light  -> Bin 1
  4. Set Flap A (Servo1) and Flap B (Servo2) to route the item.
  5. Open Gate (Servo0), wait for item to pass, close gate, reset flaps.
  6. Separately, poll 4 ultrasonic sensors for bin fill level and
     report to a server when any bin crosses FULL_THRESHOLD_PERCENT.

  NOTE: This is a starter scaffold - calibrate thresholds for your
  actual sensors and materials before relying on it.
*/

#include <ESP32Servo.h>
#include "HX711.h"

// ---------- Pin definitions ----------
const int PIN_GATE_SERVO   = 13;
const int PIN_FLAP_A_SERVO = 12;
const int PIN_FLAP_B_SERVO = 14;

const int PIN_IR_MOISTURE   = 34; // analog
const int PIN_INDUCTIVE     = 35; // digital, HIGH = metal detected

const int PIN_LOADCELL_DT   = 4;
const int PIN_LOADCELL_SCK  = 5;

// Ultrasonic fill sensors (trig, echo) - one pair per bin
const int TRIG_BIN[4] = {16, 17, 18, 19};
const int ECHO_BIN[4] = {21, 22, 23, 25};

// ---------- Thresholds (CALIBRATE THESE) ----------
const int MOISTURE_WET_THRESHOLD = 600;     // analog reading above this = wet
const float LOAD_HEAVY_THRESHOLD_G = 80.0;  // grams, above this = "heavy" (glass/metal-ish)
const int FULL_THRESHOLD_PERCENT = 80;

// Servo angles (calibrate to your mechanical build)
const int GATE_CLOSED = 0,   GATE_OPEN = 90;
const int FLAPA_WET = 30,    FLAPA_DRY = 150;
const int FLAPB_LIGHT = 30,  FLAPB_HEAVY = 150;

Servo gateServo, flapAServo, flapBServo;
HX711 scale;

// Bin heights when empty (cm) - used to compute fill %
const float BIN_EMPTY_DISTANCE_CM = 60.0;

void setup() {
  Serial.begin(115200);

  gateServo.attach(PIN_GATE_SERVO);
  flapAServo.attach(PIN_FLAP_A_SERVO);
  flapBServo.attach(PIN_FLAP_B_SERVO);

  gateServo.write(GATE_CLOSED);
  flapAServo.write(FLAPA_DRY);
  flapBServo.write(FLAPB_LIGHT);

  pinMode(PIN_INDUCTIVE, INPUT);
  pinMode(PIN_IR_MOISTURE, INPUT);

  for (int i = 0; i < 4; i++) {
    pinMode(TRIG_BIN[i], OUTPUT);
    pinMode(ECHO_BIN[i], INPUT);
  }

  scale.begin(PIN_LOADCELL_DT, PIN_LOADCELL_SCK);
  scale.set_scale(); // TODO: calibrate with known weight
  scale.tare();

  Serial.println("Smart Waste Bin - controller ready.");
}

void loop() {
  if (itemDetectedInChamber()) {
    handleItemSorting();
  }

  checkFillLevelsAndAlert();
  delay(200);
}

// Placeholder: replace with an actual IR break-beam or proximity
// sensor at the chamber entrance to detect an item has arrived.
bool itemDetectedInChamber() {
  return false; // TODO: implement item-present detection
}

void handleItemSorting() {
  int moistureVal = analogRead(PIN_IR_MOISTURE);
  bool isMetal = digitalRead(PIN_INDUCTIVE) == HIGH;
  float weightG = scale.get_units(5);

  bool isWet = moistureVal > MOISTURE_WET_THRESHOLD;

  if (isWet) {
    flapAServo.write(FLAPA_WET);
    Serial.println("-> Bin 4 (Wet/Food)");
  } else {
    flapAServo.write(FLAPA_DRY);
    bool isHeavyOrMetal = isMetal || (weightG > LOAD_HEAVY_THRESHOLD_G);
    if (isHeavyOrMetal) {
      flapBServo.write(FLAPB_HEAVY);
      Serial.println("-> Bin 2 (Glass/Metal)");
    } else {
      flapBServo.write(FLAPB_LIGHT);
      Serial.println("-> Bin 1 (Paper/Covers)");
    }
  }

  delay(300); // allow flaps to settle before releasing
  gateServo.write(GATE_OPEN);
  delay(700); // allow item to fall through
  gateServo.write(GATE_CLOSED);
}

float readDistanceCm(int trigPin, int echoPin) {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  long duration = pulseIn(echoPin, HIGH, 30000);
  return duration * 0.0343 / 2.0;
}

void checkFillLevelsAndAlert() {
  for (int i = 0; i < 4; i++) {
    float distance = readDistanceCm(TRIG_BIN[i], ECHO_BIN[i]);
    if (distance <= 0) continue; // no echo / out of range

    float fillPercent = (1.0 - (distance / BIN_EMPTY_DISTANCE_CM)) * 100.0;
    fillPercent = constrain(fillPercent, 0, 100);

    if (fillPercent >= FULL_THRESHOLD_PERCENT) {
      sendFillAlert(i, fillPercent);
    }
  }
}

void sendFillAlert(int binIndex, float fillPercent) {
  // TODO: implement WiFi/HTTP POST or GSM/SMS to your dashboard backend
  Serial.printf("ALERT: Bin %d is %.0f%% full\n", binIndex + 1, fillPercent);
}
