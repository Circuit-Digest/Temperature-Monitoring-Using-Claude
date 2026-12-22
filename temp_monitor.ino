/*
  Temperature monitor -> CircuitDigest Cloud (ESP32 + DHT11; DHT22 also works)
  Written for CircuitDigestCloud library v2.1.1 (Library Manager).

  Wiring (ESP32 DevKit):
    DHT11 VCC  -> 3V3
    DHT11 GND  -> GND
    DHT11 DATA -> GPIO 4  (add a 10k pull-up to 3V3 if your module has none)

  Libraries (Arduino Library Manager):
    - CircuitDigestCloud   (also installs PubSubClient)
    - DHT sensor library   (Adafruit)  + Adafruit Unified Sensor

  Dashboard setup (circuitdigest.cloud/iot-dashboard):
    Devices   -> Register -> copy Device ID + Connection Key
    Variables -> add "temperature-1" (float) and "humidity-1" (float)
*/

#include <CircuitDigestCloud.h>
#include <DHT.h>

// ---- Fill in your credentials ----
#define WIFI_SSID      "YOUR_WIFI_SSID"
#define WIFI_PASS      "YOUR_WIFI_PASSWORD"
#define DEVICE_ID      "YOUR_DEVICE_ID"        // Physical Device ID (dashboard)
#define CONNECTION_KEY "YOUR_CONNECTION_KEY"   // Connection Key (dashboard)
#define API_KEY        "YOUR_API_KEY"          // API Key (dashboard), e.g. cd_live_xxx

// ---- Variable keys: must match the Variables page exactly ----
#define TEMP_VAR "temperature-1"
#define HUM_VAR  "humidity-1"

#define DHT_PIN  4
#define DHT_TYPE DHT11   // DHT11 = blue sensor; use DHT22 for the white one
#define PUBLISH_INTERVAL_MS 10000

DHT dht(DHT_PIN, DHT_TYPE);
CircuitDigestCloud CDcloud;   // the library handles WiFi + TLS itself

void setup() {
  Serial.begin(115200);
  dht.begin();

  // Connects WiFi, then starts the MQTT connection to the cloud.
  if (!CDcloud.begin(WIFI_SSID, WIFI_PASS, DEVICE_ID, CONNECTION_KEY, API_KEY)) {
    Serial.println("begin() failed - check credentials");
    while (true) delay(1000);
  }
  Serial.println("Connected to CircuitDigest Cloud");
}

void loop() {
  CDcloud.loop();  // keeps WiFi + MQTT alive; call every iteration

  static uint32_t last = 0;
  if (millis() - last < PUBLISH_INTERVAL_MS) return;
  last = millis();

  float t = dht.readTemperature();  // Celsius
  float h = dht.readHumidity();
  if (isnan(t) || isnan(h)) {
    Serial.printf("DHT read failed (t=%s h=%s) - check sensor type, pull-up, pin %d, power\n",
                  isnan(t) ? "nan" : "ok", isnan(h) ? "nan" : "ok", DHT_PIN);
    return;
  }

  // Both readings go out in one message.
  CDcloud.publish({{TEMP_VAR, t}, {HUM_VAR, h}});
  Serial.printf("published temp=%.1f C  hum=%.1f %%\n", t, h);
}
