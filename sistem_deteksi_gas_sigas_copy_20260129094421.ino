#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <WiFiClientSecure.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ================= WIFI =================
const char* ssid = "Novel";
const char* password = "pppppppp";

// URL Google Apps Script
const char* sheetURL = "https://script.google.com/macros/s/AKfycbzQyVmicYx1ZPYWarbfVw901-6G2dWWuoX4zNdmttFx9WckXmF96KqsSF67DMUvjiMX/exec";

// ================= PIN =================
#define MQ2_PIN A0
#define BUZZER_PIN D5
#define LED_BAHAYA D6
#define LED_AMAN   D7

// ================= GAS =================
#define GAS_THRESHOLD 600

// ================= LCD =================
LiquidCrystal_I2C lcd(0x27, 16, 2);

// ================= BUZZER =================
int freq = 600;     // frekuensi awal sirine
bool naik = true;

void setup() {
  Serial.begin(115200);

  pinMode(LED_BAHAYA, OUTPUT);
  pinMode(LED_AMAN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  Wire.begin();
  lcd.init();
  lcd.backlight();

  lcd.setCursor(0, 0);
  lcd.print("Connecting WiFi");

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    lcd.print(".");
  }

  lcd.clear();
  lcd.print("WiFi Connected");
  delay(1500);
  lcd.clear();
}

void loop() {
  int gasValue = analogRead(MQ2_PIN);
  int persen = map(gasValue, 0, 1023, 0, 100);
  persen = constrain(persen, 0, 100);

  String status;

  if (gasValue > GAS_THRESHOLD) {
    status = "BAHAYA";

    digitalWrite(LED_BAHAYA, HIGH);
    digitalWrite(LED_AMAN, LOW);

    // ===== SIRINE NAIK TURUN =====
    tone(BUZZER_PIN, freq);

    if (naik) {
      freq += 60;
      if (freq >= 2000) naik = false;
    } else {
      freq -= 60;
      if (freq <= 800) naik = true;
    }

    delay(15);
  } 
  else {
    status = "AMAN";

    digitalWrite(LED_AMAN, HIGH);
    digitalWrite(LED_BAHAYA, LOW);

    noTone(BUZZER_PIN);
    freq = 600;
    naik = true;
  }

  // ===== LCD =====
  lcd.setCursor(0, 0);
  lcd.print("Gas: ");
  lcd.print(persen);
  lcd.print("%   ");

  lcd.setCursor(0, 1);
  lcd.print("Status: ");
  lcd.print(status);
  lcd.print("   ");

  // ===== KIRIM GOOGLE SHEET =====
  if (WiFi.status() == WL_CONNECTED) {
    WiFiClientSecure client;
    client.setInsecure();

    HTTPClient http;
    http.begin(client, sheetURL);
    http.addHeader("Content-Type", "application/json");

    String jsonData = "{";
    jsonData += "\"gas\":" + String(gasValue) + ",";
    jsonData += "\"persen\":" + String(persen) + ",";
    jsonData += "\"status\":\"" + status + "\"";
    jsonData += "}";

    int httpCode = http.POST(jsonData);
    Serial.print("HTTP Code: ");
    Serial.println(httpCode);

    http.end();
  }
}
