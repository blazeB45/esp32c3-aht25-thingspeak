/*
  ESP32-C3 SuperMini + AHT25: temperature and humidity to ThingSpeak, with deep sleep
  Sensor: AHT25 on I2C (SDA GPIO8, SCL GPIO9), AHT20-compatible, address 0x38
  Cloud:  ThingSpeak channel with field1 = temperature, field2 = humidity
  Cycle:  wake, read the sensor, connect to WiFi, send, deep sleep for 5 minutes

  Do not commit your real WiFi name, WiFi password or ThingSpeak Write API key
  to a public repository.
*/
#include <Wire.h>
#include <Adafruit_AHTX0.h>
#include <WiFi.h>
#include <HTTPClient.h>

// ============================================
// CONFIGURATION - UPDATE THESE 3 VALUES
// ============================================
const char* ssid     = "YOUR_WIFI_NAME";
const char* password = "YOUR_WIFI_PASSWORD";
const char* apiKey   = "YOUR_THINGSPEAK_WRITE_API_KEY";
// ============================================

const char* server = "api.thingspeak.com";
#define uS_TO_S_FACTOR 1000000ULL
#define TIME_TO_SLEEP 300

// ESP32-C3 Supermini pins
#define SDA_PIN 8
#define SCL_PIN 9
#define LED_PIN 8  // LED is on the same pin as SDA

Adafruit_AHTX0 aht;  // AHT25 is AHT20-compatible (I2C addr 0x38)
float temperature = 0;
float humidity = 0;

void setup() {
  Serial.begin(115200);
  delay(2000);

  Serial.println("\n\n==================================");
  Serial.println("ESP32-C3 AHT25 ThingSpeak Monitor");
  Serial.println("==================================");

  esp_sleep_enable_timer_wakeup(TIME_TO_SLEEP * uS_TO_S_FACTOR);

  // Initialize I2C first (GPIO8 as SDA)
  Wire.begin(SDA_PIN, SCL_PIN);
  delay(100);

  // Read sensor (I2C active, LED not controlled yet)
  if (!readSensorWithRetry()) {
    Serial.println("❌ Failed to read sensor!");
    goToSleep();
  }

  Serial.printf("🌡️  Temperature: %.2f °C\n", temperature);
  Serial.printf("💧 Humidity: %.2f %%\n", humidity);

  // Configure LED pin AFTER reading sensor (shares pin with SDA)
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  blinkLED(2, 200);

  if (connectWiFi()) {
    blinkLED(1, 500);
    sendToThingSpeak();
    blinkLED(3, 150);
  } else {
    blinkLED(5, 200);
  }

  Serial.println("\n💤 Going to deep sleep for 5 minutes...");
  Serial.flush();
  delay(100);
  goToSleep();
}

bool readSensorWithRetry() {
  delay(100);  // AHT25 needs ~100 ms after power-up

  bool ok = false;
  for (int attempt = 1; attempt <= 3; attempt++) {
    if (aht.begin(&Wire)) {
      ok = true;
      break;
    }
    delay(500);
  }
  if (!ok) return false;

  for (int attempt = 1; attempt <= 3; attempt++) {
    sensors_event_t humidity_event, temp_event;
    if (aht.getEvent(&humidity_event, &temp_event)) {
      temperature = temp_event.temperature;
      humidity = humidity_event.relative_humidity;
      return true;
    }
    delay(100);
  }
  return false;
}

void blinkLED(int count, int delayMs) {
  for (int i = 0; i < count; i++) {
    digitalWrite(LED_PIN, HIGH);
    delay(delayMs);
    digitalWrite(LED_PIN, LOW);
    if (i < count - 1) delay(delayMs);
  }
}

bool connectWiFi() {
  Serial.println("\n📡 Connecting to WiFi...");

  unsigned long lastBlink = 0;
  bool ledState = false;

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);

  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 25) {
    delay(500);
    Serial.print(".");
    attempts++;

    if (millis() - lastBlink > 500) {
      ledState = !ledState;
      digitalWrite(LED_PIN, ledState);
      lastBlink = millis();
    }
  }

  digitalWrite(LED_PIN, LOW);

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n✅ WiFi connected!");
    Serial.print("IP: ");
    Serial.println(WiFi.localIP());
    return true;
  } else {
    Serial.println("\n❌ WiFi failed!");
    return false;
  }
}

void sendToThingSpeak() {
  if (WiFi.status() != WL_CONNECTED) return;

  Serial.println("📤 Sending to ThingSpeak...");

  for (int i = 0; i < 5; i++) {
    digitalWrite(LED_PIN, HIGH);
    delay(100);
    digitalWrite(LED_PIN, LOW);
    delay(100);
  }

  HTTPClient http;
  String url = "http://" + String(server) + "/update";
  url += "?api_key=" + String(apiKey);
  url += "&field1=" + String(temperature, 2);
  url += "&field2=" + String(humidity, 2);

  http.begin(url);
  http.setTimeout(10000);

  int httpCode = http.GET();

  if (httpCode == HTTP_CODE_OK) {
    String response = http.getString();
    Serial.print("ThingSpeak response: ");
    Serial.println(response);

    if (response.toInt() > 0) {
      Serial.println("✅ Data sent successfully!");
    } else {
      Serial.println("❌ ThingSpeak rejected data");
    }
  } else {
    Serial.printf("❌ HTTP error: %d\n", httpCode);
  }

  http.end();
}

void goToSleep() {
  pinMode(LED_PIN, OUTPUT);
  for (int i = 0; i < 3; i++) {
    digitalWrite(LED_PIN, HIGH);
    delay(300);
    digitalWrite(LED_PIN, LOW);
    delay(300);
  }

  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);

  pinMode(LED_PIN, INPUT);

  delay(100);
  esp_deep_sleep_start();
}

void loop() {}
