#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>
#include <math.h>
#include "config.h"

DHT dht(DHT_PIN, DHT_TYPE);
LiquidCrystal_I2C* lcd = nullptr;
uint8_t lcdAddr = 0;
bool imuOk = false;

bool alertAcked = false;
int prevRawAlert = 0;
uint8_t lcdPage = 0; // 0: T/H & Z, 1: ACK & faults

int lastBtnReading = HIGH;
int stableBtnState = HIGH;
unsigned long lastDebounceMs = 0;
unsigned long btnPressStartMs = 0;
bool longPressHandled = false;

bool writeReg(uint8_t addr, uint8_t reg, uint8_t val) {
  Wire.beginTransmission(addr);
  Wire.write(reg);
  Wire.write(val);
  return Wire.endTransmission() == 0;
}

bool readBytes(uint8_t addr, uint8_t reg, uint8_t* buf, size_t len) {
  Wire.beginTransmission(addr);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  size_t got = Wire.requestFrom(addr, len);
  if (got != len) return false;
  for (size_t i = 0; i < len; i++) buf[i] = Wire.read();
  return true;
}

void scanBus() {
  lcdAddr = 0;
  imuOk = false;
  for (uint8_t addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      if (addr == LCD_ADDR_PRIMARY || addr == LCD_ADDR_SECONDARY) lcdAddr = addr;
      if (addr == MPU_ADDR) imuOk = true;
    }
  }
}

void handleButton(unsigned long now) {
  int reading = digitalRead(BTN_PIN);

  if (reading != lastBtnReading) {
    lastDebounceMs = now;
    lastBtnReading = reading;
  }

  if ((now - lastDebounceMs) > BTN_DEBOUNCE_MS && reading != stableBtnState) {
    stableBtnState = reading;

    if (stableBtnState == LOW) {
      btnPressStartMs = now;
      longPressHandled = false;
    } else if (!longPressHandled) {
      alertAcked = !alertAcked;
      Serial.printf("# BTN short -> ACK=%d\n", alertAcked ? 1 : 0);
    }
  }

  if (stableBtnState == LOW && !longPressHandled && (now - btnPressStartMs) >= BTN_LONG_PRESS_MS) {
    longPressHandled = true;
    lcdPage = (lcdPage == 0) ? 1 : 0;
    Serial.printf("# BTN long -> page=%u\n", lcdPage);
  }
}

void setup() {
  Serial.begin(115200);
  delay(400);

  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  pinMode(BTN_PIN, INPUT_PULLUP);

  Wire.begin(SDA_PIN, SCL_PIN, I2C_CLOCK_HZ);
  scanBus();

  if (lcdAddr != 0) {
    lcd = new LiquidCrystal_I2C(lcdAddr, LCD_COLS, LCD_ROWS);
    lcd->init();
    lcd->backlight();
    lcd->clear();
    lcd->setCursor(0, 0);
    lcd->print("COLD-CHAIN INIT");
  }

  if (imuOk) {
    uint8_t who = 0;
    if (readBytes(MPU_ADDR, MPU_WHO_AM_I, &who, 1)) {
      writeReg(MPU_ADDR, MPU_PWR_MGMT_1, 0x00);
    } else {
      imuOk = false;
    }
  }

  dht.begin();
  Serial.println("ms,temp_c,hum_pct,gz,dht_fault,imu_fault,raw_alert,ack,led_on,page");
}

void loop() {
  unsigned long now = millis();
  handleButton(now);

  static unsigned long lastDht = 0;
  static float tempC = NAN;
  static float humPct = NAN;
  static int dhtFault = 1;

  if (now - lastDht >= DHT_INTERVAL_MS || lastDht == 0) {
    lastDht = now;
    float t = dht.readTemperature();
    float h = dht.readHumidity();
    if (!isnan(t) && !isnan(h)) {
      tempC = t;
      humPct = h;
      dhtFault = 0;
    } else {
      dhtFault = 1;
    }
  }

  static unsigned long lastUi = 0;
  if (now - lastUi >= UI_INTERVAL_MS) {
    lastUi = now;

    float gz = NAN;
    int imuFault = 1;
    uint8_t raw[6];
    if (imuOk && readBytes(MPU_ADDR, MPU_ACCEL_X_H, raw, 6)) {
      int16_t az = (raw[4] << 8) | raw[5];
      gz = az / ACCEL_LSB_PER_G;
      imuFault = 0;
    }

    bool tempAlert = (!isnan(tempC) && (tempC < TEMP_MIN_C || tempC > TEMP_MAX_C));
    bool shockAlert = (!isnan(gz) && (fabs(gz - 1.0f) > SHOCK_DELTA_G));
    int rawAlert = (tempAlert || shockAlert || dhtFault || imuFault) ? 1 : 0;

    if ((rawAlert == 1 && prevRawAlert == 0) || rawAlert == 0) {
      alertAcked = false;
    }
    prevRawAlert = rawAlert;

    int ledOn = (rawAlert == 1 && !alertAcked) ? 1 : 0;
    digitalWrite(LED_PIN, ledOn ? HIGH : LOW);

    Serial.printf("%lu,%.2f,%.2f,%.3f,%d,%d,%d,%d,%d,%u\n",
                  now, tempC, humPct, gz, dhtFault, imuFault,
                  rawAlert, alertAcked ? 1 : 0, ledOn, lcdPage);

    if (lcd != nullptr) {
      lcd->setCursor(0, 0);
      lcd->print("                ");
      lcd->setCursor(0, 1);
      lcd->print("                ");

      if (lcdPage == 0) {
        lcd->setCursor(0, 0);
        if (!isnan(tempC) && !isnan(humPct)) {
          const char* flag = (rawAlert == 0) ? "" : (alertAcked ? "A" : "!");
          lcd->printf("T:%.1fC H:%.0f%%%s", tempC, humPct, flag);
        } else {
          lcd->print("DHT:WAIT/NAN !");
        }

        lcd->setCursor(0, 1);
        if (!isnan(gz)) {
          const char* st = (rawAlert == 0) ? "OK" : (alertAcked ? "ACK" : "ALERT");
          lcd->printf("Z:%.2f %s", gz, st);
        } else {
          lcd->print("IMU ERR");
        }
      } else {
        lcd->setCursor(0, 0);
        lcd->printf("ACK:%s LED:%s", alertAcked ? "ON " : "OFF", ledOn ? "ON " : "OFF");
        lcd->setCursor(0, 1);
        lcd->printf("FLT D:%d I:%d", dhtFault, imuFault);
      }
    }
  }
}