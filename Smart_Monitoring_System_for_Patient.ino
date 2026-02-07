#define BLYNK_PRINT Serial
#include <WiFi.h>
#include <BlynkSimpleEsp32.h>

#include <DHT.h>
#include <Wire.h>
#include "MAX30105.h"
#include "heartRate.h"

// ---------------- Blynk ----------------
char auth[] = "YOUR_BLYNK_AUTH_TOKEN";
char ssid[] = "YOUR_WIFI_NAME";
char pass[] = "YOUR_WIFI_PASSWORD";

// ---------------- Pins ----------------
#define ECG_PIN 34
#define LO_PLUS 32
#define LO_MINUS 33

#define DHTPIN 4
#define DHTTYPE DHT11   // or DHT22

// ---------------- Objects ----------------
DHT dht(DHTPIN, DHTTYPE);
MAX30105 particleSensor;

BlynkTimer timer;

// ---------------- Variables ----------------
long irValue;
float bpm;
float spo2;
int ecgValue;

// ---------------- Functions ----------------

void readECG() {
  if ((digitalRead(LO_PLUS) == 1) || (digitalRead(LO_MINUS) == 1)) {
    Serial.println("Leads Off!");
    Blynk.virtualWrite(V0, 0);
  } else {
    ecgValue = analogRead(ECG_PIN);
    Serial.print("ECG: ");
    Serial.println(ecgValue);
    Blynk.virtualWrite(V0, ecgValue);
  }
}

void readDHT() {
  float temp = dht.readTemperature();
  float hum = dht.readHumidity();

  if (!isnan(temp) && !isnan(hum)) {
    Serial.print("Temp: ");
    Serial.print(temp);
    Serial.print("  Hum: ");
    Serial.println(hum);

    Blynk.virtualWrite(V3, temp);
    Blynk.virtualWrite(V4, hum);
  }
}

void readMAX30102() {
  irValue = particleSensor.getIR();

  if (checkForBeat(irValue)) {
    static long lastBeat = 0;
    long delta = millis() - lastBeat;
    lastBeat = millis();

    bpm = 60 / (delta / 1000.0);

    if (bpm < 255 && bpm > 20) {
      Serial.print("BPM: ");
      Serial.println(bpm);
      Blynk.virtualWrite(V1, bpm);
    }
  }

  // Fake SpO2 estimation (basic)
  spo2 = random(95, 100);  // For demo
  Serial.print("SpO2: ");
  Serial.println(spo2);
  Blynk.virtualWrite(V2, spo2);
}

// ---------------- Setup ----------------

void setup() {
  Serial.begin(115200);

  pinMode(LO_PLUS, INPUT);
  pinMode(LO_MINUS, INPUT);

  dht.begin();

  Wire.begin();
  particleSensor.begin(Wire, I2C_SPEED_FAST);
  particleSensor.setup();

  Blynk.begin(auth, ssid, pass);

  timer.setInterval(200L, readECG);
  timer.setInterval(2000L, readDHT);
  timer.setInterval(1000L, readMAX30102);
}

// ---------------- Loop ----------------

void loop() {
  Blynk.run();
  timer.run();
}
