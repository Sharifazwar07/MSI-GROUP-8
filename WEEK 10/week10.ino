#include <Wire.h>

// Modbus RTU Slave: Push Button (D2) + MPU6050 (I2C 0x68) + TF-Luna LiDAR (I2C 0x10) + Relay (D7)
// Register 0 = Push Button | 1 = MPU6050 Tilt Angle (deg) | 2 = TF-Luna Distance (cm) | 3 = Relay

const uint8_t SLAVE_ID = 1;
const uint8_t BTN_PIN = 2;
const uint8_t RELAY_PIN = 7;

const uint8_t MPU_ADDR = 0x68;
const uint8_t TFLUNA_ADDR = 0x10;

// Change to false if your relay module is active-HIGH
const bool RELAY_ACTIVE_LOW = true;

uint16_t regs[4] = {0, 0, 0, 0};
unsigned long lastSensorRead = 0;

uint16_t calcCRC(uint8_t *buf, int len) {
  uint16_t crc = 0xFFFF;
  for (int i = 0; i < len; i++) {
    crc ^= buf[i];
    for (int j = 0; j < 8; j++) {
      if (crc & 1) crc = (crc >> 1) ^ 0xA001;
      else crc >>= 1;
    }
  }
  return crc;
}

void setRelay(bool on) {
  if (RELAY_ACTIVE_LOW) {
    digitalWrite(RELAY_PIN, on ? LOW : HIGH);
  } else {
    digitalWrite(RELAY_PIN, on ? HIGH : LOW);
  }
  digitalWrite(LED_BUILTIN, on ? HIGH : LOW);
}

void initMPU6050() {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x6B);  // PWR_MGMT_1 register
  Wire.write(0x00);  // Wake up MPU6050
  Wire.endTransmission(true);
}

int16_t readMPU6050TiltDeg() {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x3B);  // ACCEL_XOUT_H starting register
  if (Wire.endTransmission(false) != 0) {
    return -999;     // MPU6050 not detected
  }

  if (Wire.requestFrom(MPU_ADDR, (uint8_t)6, (uint8_t)true) != 6) {
    return -999;
  }

  int16_t ax = (Wire.read() << 8) | Wire.read();
  int16_t ay = (Wire.read() << 8) | Wire.read();
  int16_t az = (Wire.read() << 8) | Wire.read();

  float angleX = atan2((float)ax, sqrt((float)ay * ay + (float)az * az)) * 180.0 / PI;
  return (int16_t)angleX;
}

int16_t readTFLunaDistanceCm() {
  Wire.beginTransmission(TFLUNA_ADDR);
  Wire.write(0x00);  // DIST_LOW register (distance in cm)
  if (Wire.endTransmission(false) != 0) {
    return -1;       // TF-Luna not detected
  }

  if (Wire.requestFrom(TFLUNA_ADDR, (uint8_t)2, (uint8_t)true) != 2) {
    return -1;
  }

  uint8_t distLow  = Wire.read();
  uint8_t distHigh = Wire.read();
  uint16_t distCm  = distLow | ((uint16_t)distHigh << 8);
  return (int16_t)distCm;
}

void setup() {
  Serial.begin(9600);
  Wire.begin();
#if defined(WIRE_HAS_TIMEOUT)
  Wire.setWireTimeout(25000, true);  // 25 ms timeout + auto-reset to prevent I2C hang
#endif
  initMPU6050();

  pinMode(BTN_PIN, INPUT_PULLUP);
  if (RELAY_ACTIVE_LOW) digitalWrite(RELAY_PIN, HIGH);
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(LED_BUILTIN, OUTPUT);
  setRelay(false);
}

void loop() {
  // Update Push Button state (1 = pressed, 0 = released)
  regs[0] = (digitalRead(BTN_PIN) == LOW) ? 1 : 0;

  // Update MPU6050 and TF-Luna readings every 100 ms
  if (millis() - lastSensorRead >= 100) {
    lastSensorRead = millis();
    regs[1] = (uint16_t)readMPU6050TiltDeg();
    regs[2] = (uint16_t)readTFLunaDistanceCm();
  }

  // Handle incoming Modbus RTU requests from Raspberry Pi
  if (Serial.available()) {
    uint8_t buf[16];
    int idx = 0;
    unsigned long lastByte = millis();

    while (millis() - lastByte < 20) {
      if (Serial.available()) {
        if (idx < 16) buf[idx++] = Serial.read();
        else Serial.read();
        lastByte = millis();
      }
    }

    if (idx == 8 && buf[0] == SLAVE_ID) {
      uint16_t rxCrc = buf[6] | ((uint16_t)buf[7] << 8);
      if (rxCrc == calcCRC(buf, 6)) {
        uint8_t fc = buf[1];

        // Function Code 03: Read Holding Registers
        if (fc == 0x03) {
          uint16_t start = ((uint16_t)buf[2] << 8) | buf[3];
          uint16_t qty   = ((uint16_t)buf[4] << 8) | buf[5];
          if (qty > 0 && start + qty <= 4) {
            uint8_t res[16];
            res[0] = SLAVE_ID;
            res[1] = 0x03;
            res[2] = qty * 2;
            for (uint16_t i = 0; i < qty; i++) {
              res[3 + i * 2] = regs[start + i] >> 8;
              res[4 + i * 2] = regs[start + i] & 0xFF;
            }
            int len = 3 + qty * 2;
            uint16_t crc = calcCRC(res, len);
            res[len]     = crc & 0xFF;
            res[len + 1] = crc >> 8;
            Serial.write(res, len + 2);
          }
        }
        // Function Code 06: Write Single Register (Relay Control)
        else if (fc == 0x06) {
          uint16_t addr = ((uint16_t)buf[2] << 8) | buf[3];
          uint16_t val  = ((uint16_t)buf[4] << 8) | buf[5];
          if (addr < 4) {
            regs[addr] = val;
            if (addr == 3) {
              setRelay(val != 0);
            }
            Serial.write(buf, 8);
          }
        }
      }
    }
  }
}