// Distance Sensor - ECE 341 Team 42
// ESP32 + VL53L0X + LCD1602, shows distance in cm 4x a second and prints CSV to serial (115200)

#include <Wire.h>
#include <WiFi.h>
#include <LiquidCrystal.h>
#include <VL53L0X.h>

const int OFFSET_MM = -37;    // calibration offset if off
const int UPDATE_MS = 100;  // screen refresh time, ER3 needs 1000 or less 
const int MIN_CM = 6;      // below this says "Too close" (ER2 requires atleast 10cm)
const int MAX_CM = 200;     // above this says "Too far" (ER2 requires atleast 120 cm)

LiquidCrystal lcd(16, 17, 18, 19, 23, 4);  // RS, E, D4, D5, D6, D7
VL53L0X sensor;
bool sensorOk = false;
long sum = 0;
int count = 0;
unsigned long lastUpdate = 0;
bool blink = false;

void setup() {
  WiFi.mode(WIFI_OFF);     // no wifi, saves battery
  setCpuFrequencyMhz(80);  // slower cpu, also saves battery
  Serial.begin(115200);
  lcd.begin(16, 2);
  Wire.begin(21, 22);      // SDA, SCL
  Serial.println("time_ms,samples,raw_mm,distance_cm,status");
}

void loop() {
  // connect (or reconnect) the sensor
  if (!sensorOk && sensor.init()) {
    sensor.setTimeout(100);
    sensor.startContinuous();
    sensorOk = true;
  }

  // keep adding up readings until it's time to refresh
  if (sensorOk) {
    int mm = sensor.readRangeContinuousMillimeters();
    if (sensor.timeoutOccurred()) sensorOk = false;
    else if (mm < 2000) { sum += mm; count++; }  // ~8190 means nothing there
  }

  if (millis() - lastUpdate < UPDATE_MS) return;
  lastUpdate = millis();

  int raw = 0;
  float cm = 0;
  const char *status;
  blink = !blink;  // * in the corner flips every refresh so you can see it's live

  lcd.setCursor(0, 0);
  if (count > 0) {
    raw = (sum + count / 2) / count;  // average
    int mm = max(raw + OFFSET_MM, 0);
    cm = mm / 10.0;
    lcd.printf("Dist: %6.1f cm%c", cm, blink ? '*' : ' ');
    if (cm < MIN_CM) status = "Too close";
    else if (cm > MAX_CM) status = "Too far";
    else status = "In range";
  } else {
    lcd.printf("Dist:    --- cm%c", blink ? '*' : ' ');
    status = sensorOk ? "No target" : "Sensor error";
  }
  lcd.setCursor(0, 1);
  lcd.printf("%-16s", status);

  Serial.printf("%lu,%d,%d,%.1f,%s\n", lastUpdate, count, raw, cm, status);
  sum = 0;
  count = 0;
}
