#include "arduino_secrets.h"
#include <HydroServerClient.h>
#include <Sodaq_DS3231.h>
#include <modems/ESP32Bee.h>

// ---- Configuration -------------------------------------------------------
const char *MQTT_BROKER = "raspberrypi1.mypc.usu.edu";
const char *mqttUserName = MQTT_USER;
const char *mqttPassword = MQTT_PASSWORD;
const char *SITE_CODE = "uwrl";
const char *CLIENT_ID = "mayfly-publisher";

const uint32_t PUBLISH_INTERVAL = 10;

char ssid[] = WIFI_SSID;
// char pass[] = WIFI_PASS;

// ---- Hardware ------------------------------------------------------------
HardwareSerial &beeSerial = Serial1; // Bee socket serial port
const int8_t BEE_POWER_PIN = 18;     // Bee socket power pin on Mayfly v1.x
const uint32_t BEE_BAUD = 38400;     // ESP32 AT firmware baud rate

ESP32Bee modem(beeSerial, BEE_POWER_PIN);
// To echo all AT commands to the Serial Monitor while debugging, use:
// ESP32Bee modem(beeSerial, BEE_POWER_PIN, Serial);

// createClient() allocates a new client, so call it once, here.
HydroServerMQTTClient mqttClient(*modem.createClient(), MQTT_BROKER);

Observation temperature = {"temperature", "YOUR-TEMPERATURE-DATASTREAM-UUID",
                           "temp-sensor-1"};

uint32_t lastPublishedEpoch = 0;

// ---- Helpers -------------------------------------------------------------
// Formats a DS3231 time as ISO 8601 UTC, e.g. 2026-09-23T18:30:00Z.
const char *getISO8601Time(DateTime &now) {
  static char buf[25];
  snprintf(buf, sizeof(buf), "%04d-%02d-%02dT%02d:%02d:%02dZ", now.year(),
           now.month(), now.date(), now.hour(), now.minute(), now.second());
  return buf;
}

// ---- Sketch --------------------------------------------------------------
void setup() {
  Serial.begin(115200);
  beeSerial.begin(BEE_BAUD);

  modem.powerUp();
  delay(1000); // give the ESP32 time to boot

  Serial.println("Connecting to Wi-Fi");
  if (!modem.connectToInternet(ssid,0)) {
    Serial.println("Wi-Fi connection failed");
    while (true) {
    }
  }
  Serial.println(modem.getLocalIP());
  Serial.println("Wi-Fi connected");

  // getNISTTime() returns seconds since 2000-01-01, the DS3231's epoch
  rtc.begin();
  rtc.setDateTime(modem.getNISTTime());
  DateTime now = rtc.now();
  Serial.print("Clock set to ");
  Serial.println(getISO8601Time(now));

  // Required on the ESP32 before opening an MQTT connection
  modem.enablePassiveReceiveMode();

  mqttClient.setSiteCode(SITE_CODE);
  mqttClient.setClientID(CLIENT_ID);
  mqttClient.setKeepAliveInterval(100);
  mqttClient.setLastWill("this is the end");
    // Optional: uncomment if your broker needs a username and password
  mqttClient.setAuthentication(mqttUserName, mqttPassword);

  Serial.print("Connecting to MQTT broker ");
  Serial.println(MQTT_BROKER);
  mqttClient.setMqttConnectConfig(true);
  if (!mqttClient.connectToBroker()) {
    Serial.print("MQTT connection failed, error code: ");
    Serial.println(mqttClient.getConnectionError());
    while (true) {
    }
  }
  Serial.println("Connected to MQTT broker");
  uint32_t epoch = now.getEpoch();
  temperature.value = random(200, 251) / 10.0;
  Serial.println(
      mqttClient.publishObservation(temperature, getISO8601Time(now)));
  Serial.println(mqttClient.getObservationTopic(temperature));
  Serial.println("message send ");
  delay(10000);
  temperature.value = random(200, 251) / 10.0;
  Serial.println(
      mqttClient.publishObservation(temperature, getISO8601Time(now)));
  Serial.println("message send ");
}

void loop() {
  // // Serial.println("I am in the loop");
  // DateTime now = rtc.now();
  // uint32_t epoch = now.getEpoch();

  // // True only on the clock boundary (e.g. second :00 of every interval)
  // bool onInterval = (epoch % PUBLISH_INTERVAL == 0);

  // // The boundary lasts a whole second; publish only once per boundary
  // if (onInterval && epoch != lastPublishedEpoch) {
  //   lastPublishedEpoch = epoch;

  //   // Simulated reading: replace with your own sensor code
  //   temperature.value = random(200, 251) / 10.0;
  //   if(!mqttClient.isConnected()){
  //     Serial.println("mqtt is not connected");
  //     mqttClient.connectToBroker();
  //   }

  //   if (mqttClient.publishObservation(temperature, getISO8601Time(now))) {
  //     Serial.print("Published to ");
  //     Serial.println(mqttClient.getObservationTopic(temperature));
  //   } else {
  //     Serial.println("Publish failed");
  //   }
  // }
}
