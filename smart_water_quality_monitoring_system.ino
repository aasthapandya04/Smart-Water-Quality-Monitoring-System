#include <OneWire.h>
#include <DallasTemperature.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <WiFi.h>
#include <ThingSpeak.h>
#include "secrets.h"

// ================= SETTINGS =================
#define TEMP_TYPE          1       // 1 = DS18B20, 2 = NTC 10k thermistor
#define ACTIVE_BUZZER      true    // true = active buzzer, false = passive
#define USE_LCD            true
#define ENABLE_THINGSPEAK  false   // set true after entering WiFi + keys

const char* WIFI_SSID     = "YOUR_WIFI_NAME";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";
unsigned long CHANNEL_ID  = 0;                 // your ThingSpeak channel ID
const char* WRITE_API_KEY = "YOUR_WRITE_KEY";

// Placeholder limits, calibrate with your own readings
#define TDS_LIMIT_PPM      500
#define TURBIDITY_LIMIT_V  2.0     // below this = cloudy water

// ================= PINS =================
#define TDS_PIN        34
#define TURBIDITY_PIN  35
#define RED_LED        26
#define GREEN_LED      27
#define BUZZER         25
#define DS18B20_PIN     4
#define NTC_PIN        32
#define SDA_PIN        21
#define SCL_PIN        22

// NTC constants
const float SERIES_R  = 10000.0;
const float NOMINAL_R = 10000.0;
const float BETA      = 3950.0;

OneWire oneWire(DS18B20_PIN);
DallasTemperature ds18b20(&oneWire);
LiquidCrystal_I2C *lcd = nullptr;
WiFiClient client;
unsigned long lastUpload = 0;

// ---------- Helpers ----------
float readVoltage(int pin) {
  long sum = 0;
  for (int i = 0; i < 30; i++) {
    sum += analogReadMilliVolts(pin);
    delay(5);
  }
  return (sum / 30.0) / 1000.0;
}

float readTemperature() {
#if TEMP_TYPE == 1
  ds18b20.requestTemperatures();
  float t = ds18b20.getTempCByIndex(0);
  if (t == DEVICE_DISCONNECTED_C) return -127.0;
  return t;
#else
  int adc = analogRead(NTC_PIN);
  if (adc <= 0 || adc >= 4095) return -127.0;
  float r = SERIES_R * adc / (4095.0 - adc);
  float k = 1.0 / (log(r / NOMINAL_R) / BETA + 1.0 / 298.15);
  return k - 273.15;
#endif
}

float calculateTDS(float voltage, float tempC) {
  float comp = 1.0 + 0.02 * (tempC - 25.0);
  float v = voltage / comp;
  float tds = (133.42 * v * v * v - 255.86 * v * v + 857.39 * v) * 0.5;
  return tds < 0 ? 0 : tds;
}

void buzzer(bool on) {
  if (ACTIVE_BUZZER) digitalWrite(BUZZER, on ? HIGH : LOW);
  else { if (on) tone(BUZZER, 2000); else noTone(BUZZER); }
}

void setupLCD() {
#if USE_LCD
  Wire.begin(SDA_PIN, SCL_PIN);
  byte address = 0;
  for (byte a = 1; a < 127; a++) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) { address = a; break; }
  }
  if (address == 0) {
    Serial.println("LCD not found (check wiring), continuing without LCD");
    return;
  }
  Serial.print("LCD found at 0x");
  Serial.println(address, HEX);
  lcd = new LiquidCrystal_I2C(address, 16, 2);
  lcd->init();
  lcd->backlight();
  lcd->setCursor(0, 0);
  lcd->print("Water Quality");
  lcd->setCursor(0, 1);
  lcd->print("Monitor Ready");
  delay(1500);
  lcd->clear();
#endif
}

void showLCD(float tempC, float tdsPPM, float turbV, bool impure) {
  if (!lcd) return;
  char l1[17], l2[17];
  if (tempC == -127.0) snprintf(l1, sizeof(l1), "T:--.-C TDS:%d", (int)tdsPPM);
  else snprintf(l1, sizeof(l1), "T:%.1fC TDS:%d", tempC, (int)tdsPPM);
  snprintf(l2, sizeof(l2), "Turb:%.1fV %s", turbV, impure ? "IMPURE" : "PURE");
  lcd->clear();
  lcd->setCursor(0, 0); lcd->print(l1);
  lcd->setCursor(0, 1); lcd->print(l2);
}

void connectWiFi() {
#if ENABLE_THINGSPEAK
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to WiFi");
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 15000) {
    delay(500);
    Serial.print(".");
  }
  Serial.println(WiFi.status() == WL_CONNECTED ? "\nWiFi connected" : "\nWiFi failed");
  ThingSpeak.begin(client);
#endif
}

void uploadThingSpeak(float tempC, float tdsPPM, float turbV, bool impure) {
#if ENABLE_THINGSPEAK
  if (millis() - lastUpload < 20000) return;   // free plan: 15 s minimum
  if (WiFi.status() != WL_CONNECTED) { WiFi.reconnect(); return; }
  if (tempC != -127.0) ThingSpeak.setField(1, tempC);
  ThingSpeak.setField(2, turbV);
  ThingSpeak.setField(3, tdsPPM);
  ThingSpeak.setField(4, impure ? 1 : 0);
  int code = ThingSpeak.writeFields(CHANNEL_ID, WRITE_API_KEY);
  Serial.println(code == 200 ? "ThingSpeak: upload OK" : "ThingSpeak: upload failed");
  lastUpload = millis();
#endif
}

// ---------- Setup ----------
void setup() {
  Serial.begin(115200);

  pinMode(RED_LED, OUTPUT);
  pinMode(GREEN_LED, OUTPUT);
  pinMode(BUZZER, OUTPUT);
  buzzer(false);

  analogReadResolution(12);
  analogSetAttenuation(ADC_11db);

#if TEMP_TYPE == 1
  ds18b20.begin();
  Serial.print("DS18B20 devices found: ");
  Serial.println(ds18b20.getDeviceCount());
#endif

  setupLCD();

  // LED startup test
  digitalWrite(RED_LED, HIGH);   delay(600);
  digitalWrite(RED_LED, LOW);
  digitalWrite(GREEN_LED, HIGH); delay(600);
  digitalWrite(GREEN_LED, LOW);

  connectWiFi();
  Serial.println("SMART WATER QUALITY MONITORING SYSTEM STARTED");
}

// ---------- Loop ----------
void loop() {
  float tempC = readTemperature();
  float tdsV  = readVoltage(TDS_PIN);
  float turbV = readVoltage(TURBIDITY_PIN);

  float tempForTDS = (tempC == -127.0) ? 25.0 : tempC;
  float tdsPPM = calculateTDS(tdsV, tempForTDS);

  bool impure = (tdsPPM > TDS_LIMIT_PPM) || (turbV < TURBIDITY_LIMIT_V);

  if (impure) {
    digitalWrite(RED_LED, HIGH);
    digitalWrite(GREEN_LED, LOW);
    buzzer(true);
  } else {
    digitalWrite(RED_LED, LOW);
    digitalWrite(GREEN_LED, HIGH);
    buzzer(false);
  }

  Serial.println("------ READINGS ------");
  if (tempC == -127.0) Serial.println("Temperature: sensor not detected");
  else { Serial.print("Temperature: "); Serial.print(tempC, 1); Serial.println(" C"); }
  Serial.print("TDS: ");       Serial.print(tdsPPM, 0); Serial.print(" ppm (");
  Serial.print(tdsV, 2);       Serial.println(" V)");
  Serial.print("Turbidity: "); Serial.print(turbV, 2);  Serial.println(" V");
  Serial.println(impure ? "WATER: IMPURE" : "WATER: PURE");

  showLCD(tempC, tdsPPM, turbV, impure);
  uploadThingSpeak(tempC, tdsPPM, turbV, impure);

  delay(1500);
}


 check this code i am not getting the actual value