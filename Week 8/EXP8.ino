#include "DHT.h"
#include "BluetoothSerial.h"

#define DHTPIN 4        // DHT22 DATA pin connected to GPIO 4 (D4)
#define DHTTYPE DHT22
#define LED_PIN 2       // ESP32 built-in blue LED (simulating a fan)

DHT dht(DHTPIN, DHTTYPE);
BluetoothSerial SerialBT;

unsigned long lastReadTime = 0;
const unsigned long readInterval = 2000; // Read every 2 seconds

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  dht.begin();
  SerialBT.begin("ESP32_Temp_Monitor"); // Bluetooth device name

  Serial.println("DHT22 + Bluetooth Monitoring Ready!");
  Serial.println("Pair with Bluetooth device: ESP32_Temp_Monitor");
}

void loop() {
  // 1. Receive control commands via Bluetooth
  if (SerialBT.available()) {
    String cmd = SerialBT.readStringUntil('\n');
    cmd.trim();
    cmd.toUpperCase();

    if (cmd == "FAN ON") {
      digitalWrite(LED_PIN, HIGH);
      Serial.println("Command received: FAN ON (LED ON)");
    } else if (cmd == "FAN OFF") {
      digitalWrite(LED_PIN, LOW);
      Serial.println("Command received: FAN OFF (LED OFF)");
    }
  }

  // 2. Read and transmit temperature every 2 seconds
  if (millis() - lastReadTime >= readInterval) {
    lastReadTime = millis();

    float temp = dht.readTemperature(); // Default in °C
    float hum = dht.readHumidity();

    if (!isnan(temp) && !isnan(hum)) {
      // Send numeric temperature only for easy parsing in Python
      SerialBT.println(temp);

      // Debug output via USB Serial Monitor
      Serial.print("Temp: ");
      Serial.print(temp);
      Serial.print(" °C | Hum: ");
      Serial.print(hum);
      Serial.println(" %");
    } else {
      Serial.println("Failed to read from DHT22 sensor!");
    }
  }
}