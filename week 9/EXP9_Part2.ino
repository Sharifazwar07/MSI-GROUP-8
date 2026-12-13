#include <SoftwareSerial.h>
#include "HUSKYLENS.h"

HUSKYLENS huskylens;
// Arduino RX = D4 (to HuskyLens TX), Arduino TX = D5 (to HuskyLens RX)
SoftwareSerial mySerial(4, 5);

// Define LED pins
const int LED_COLOR_1 = 8;   // LED for Learned Color ID 1
const int LED_COLOR_2 = 9;   // LED for Learned Color ID 2
const int LED_COLOR_3 = 10;  // LED for Learned Color ID 3

void turnOffAllLEDs() {
  digitalWrite(LED_COLOR_1, LOW);
  digitalWrite(LED_COLOR_2, LOW);
  digitalWrite(LED_COLOR_3, LOW);
}

void setup() {
  Serial.begin(9600);
  mySerial.begin(9600);

  // Set LED pins as OUTPUT
  pinMode(LED_COLOR_1, OUTPUT);
  pinMode(LED_COLOR_2, OUTPUT);
  pinMode(LED_COLOR_3, OUTPUT);
  turnOffAllLEDs();

  while (!huskylens.begin(mySerial)) {
    Serial.println("HuskyLens not connected! Check wiring and Protocol Type (Serial 9600).");
    delay(1000);
  }
  Serial.println("HuskyLens Ready.");
}

void loop() {
  unsigned long startTime = millis();

  if (!huskylens.request()) {
    Serial.println("Request failed!");
    turnOffAllLEDs();
    return;
  }

  if (huskylens.available()) {
    HUSKYLENSResult result = huskylens.read();
    unsigned long responseTime = millis() - startTime;

    // Reset all LEDs before turning on the matched color LED
    turnOffAllLEDs();

    String colorName = "Unknown";
    if (result.ID == 1) {
      colorName = "Color 1 (ID 1)";
      digitalWrite(LED_COLOR_1, HIGH);
    } else if (result.ID == 2) {
      colorName = "Color 2 (ID 2)";
      digitalWrite(LED_COLOR_2, HIGH);
    } else if (result.ID == 3) {
      colorName = "Color 3 (ID 3)";
      digitalWrite(LED_COLOR_3, HIGH);
    }

    Serial.print("Detected: ");
    Serial.print(colorName);
    Serial.print(" | Center (X,Y): (");
    Serial.print(result.xCenter);
    Serial.print(", ");
    Serial.print(result.yCenter);
    Serial.print(") | Size (WxH): ");
    Serial.print(result.width);
    Serial.print("x");
    Serial.print(result.height);
    Serial.print(" | Response Time: ");
    Serial.print(responseTime);
    Serial.println(" ms");
  } else {
    turnOffAllLEDs();
    Serial.println("No learned color detected.");
  }

  delay(200);
}
