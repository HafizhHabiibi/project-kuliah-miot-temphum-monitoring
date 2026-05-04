#include <Arduino.h>
#include <WiFi.h>
#include <Firebase_ESP_Client.h>
#include "DHT.h"
#include <time.h>

// WiFi
#define WIFI_SSID "OOO PRO MAX"
#define WIFI_PASSWORD "ririmimiciko123"

// Firebase
#define API_KEY "AIzaSyAnghWlZyYhGZ0zAsgkJPRyPFWIIoAyasQ"
#define DATABASE_URL "miot-temp-humidity-monitor-default-rtdb.asia-southeast1.firebasedatabase.app"

// DHT
#define DHTPIN 4
#define DHTTYPE DHT22

DHT dht(DHTPIN, DHTTYPE);

// Firebase object
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

void setup() {
  Serial.begin(115200);
  dht.begin();

  // Connect WiFi
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(500);
  }
  Serial.println("\nConnected!");

  // Sinkron waktu dari NTP (UTC+7 = WIB)
  configTime(7 * 3600, 0, "pool.ntp.org");
  Serial.print("Sinkron waktu NTP");
  while (time(nullptr) < 100000) {
    Serial.print(".");
    delay(500);
  }
  Serial.println("\nWaktu siap!");

  // Firebase config
  config.api_key = API_KEY;
  config.database_url = DATABASE_URL;
  config.signer.test_mode = true;

  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);
}

void loop() {
  float suhu = dht.readTemperature();
  float kelembaban = dht.readHumidity();

  if (isnan(suhu) || isnan(kelembaban)) {
    Serial.println("Gagal membaca DHT!");
    delay(2000);
    return;
  }

  Serial.print("Suhu: ");       Serial.println(suhu);
  Serial.print("Kelembaban: "); Serial.println(kelembaban);

  if (Firebase.ready()) {
    unsigned long waktu = time(nullptr);
    char path[60];

    // ===== REALTIME =====
    Firebase.RTDB.setFloat(&fbdo, "/sensor/suhu",       suhu);
    Firebase.RTDB.setFloat(&fbdo, "/sensor/kelembaban", kelembaban);
    Firebase.RTDB.setInt  (&fbdo, "/sensor/timestamp",  waktu);

    // ===== HISTORY =====
    snprintf(path, sizeof(path), "/history/%lu/suhu", waktu);
    Firebase.RTDB.setFloat(&fbdo, path, suhu);

    snprintf(path, sizeof(path), "/history/%lu/kelembaban", waktu);
    Firebase.RTDB.setFloat(&fbdo, path, kelembaban);

    snprintf(path, sizeof(path), "/history/%lu/timestamp", waktu);
    Firebase.RTDB.setInt  (&fbdo, path, waktu);

    Serial.println("Data terkirim ke Firebase");
  } else {
    Serial.println("Firebase belum ready");
  }

  delay(3000);
}