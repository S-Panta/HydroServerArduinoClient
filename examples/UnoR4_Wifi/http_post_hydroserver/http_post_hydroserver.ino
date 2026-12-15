// ============================================================
// http_post_hydroserver.ino
//
// For a local HydroServer over plain HTTP, use WiFiClient instead of
// WiFiSSLClient, set SERVER_PORT to 80 and SERVER_HOST to the server's
// hostname or IP address
// There are multiple print statement in this sketch those are only for debug
// purposes.
// ============================================================

#include "arduino_secrets.h"
#include <HydroServerHTTPClient.h>
#include <NTPClient.h>
#include <RTC.h>
#include <WiFiS3.h>
#include <WiFiUdp.h>

// For open network with only username, you don't need to define password in
// arduino_secrets.h
const char *wifi = WIFI_SSID;
// const char *pass = WIFI_PASS; //skip this line if your network doesn't need
// password.

const char *apiKey = PLAYGROUND_API_KEY;

const char *SERVER_HOST = "playground.hydroserver.org";
const uint16_t SERVER_PORT = 443;
// These datastream value comes from HydroServer
const char *TEMPERATURE_DATASTREAM_ID = "01a26622-ce71-76c9-a22b-9db47ab1bdaa";
const char *HUMIDITY_DATASTREAM_ID = "01a2662e-9322-7304-ae41-fa78256956b0";

const unsigned long PUBLISH_INTERVAL_MS = 15000;

// Port 443 needs a TLS client
WiFiSSLClient sslClient;
HydroServerHTTPClient hsClient(sslClient, SERVER_HOST, SERVER_PORT,
                               PLAYGROUND_API_KEY);

WiFiUDP ntpUDP;
NTPClient timeClient(ntpUDP, "pool.ntp.org");

Observation temperature = {"temperature", TEMPERATURE_DATASTREAM_ID,
                           "temp-sensor-1"};
Observation humidity = {"humidity", HUMIDITY_DATASTREAM_ID, "humidity_sensor"};
// make array of observation only when you have more than one observation being
// measured at same timestamp
Observation *observations[] = {&temperature, &humidity};
const uint8_t OBSERVATION_COUNT =
    sizeof(observations) / sizeof(observations[0]);

unsigned long lastPublishMs = 0;

// Returns the RTC time as an ISO 8601 UTC string, e.g. 2026-09-23T18:30:00Z.
const char *getISO8601Time() {
  RTCTime t;
  RTC.getTime(t);
  static char buf[25];
  snprintf(buf, sizeof(buf), "%04d-%02d-%02dT%02d:%02d:%02dZ", t.getYear(),
           Month2int(t.getMonth()), t.getDayOfMonth(), t.getHour(),
           t.getMinutes(), t.getSeconds());
  return buf;
}

void connectWiFi() {
  Serial.print("Connecting to Wi-Fi ");
  // WiFi.begin(wifi, pass);
  // if your wifi network doesn't need password,
  WiFi.begin(wifi);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  // You don't need to print IPAddress of your Arduino, this is only for debug
  while (WiFi.localIP() == IPAddress(0, 0, 0, 0)) {
    delay(500);
  }
  Serial.print("Wi-Fi connected, IP address: ");
  Serial.println(WiFi.localIP());
}

void syncRTCFromNTP() {
  timeClient.begin();
  while (!timeClient.update()) {
    delay(500);
  }
  RTC.begin();
  RTCTime now(timeClient.getEpochTime());
  RTC.setTime(now);
  Serial.print("RTC set to ");
  Serial.println(getISO8601Time());
}

// Catches a mistyped UUID or an API key without access before posting
bool checkDatastream(const char *id) {
  if (!hsClient.isDatastreamAvailable(id)) {
    Serial.print("Datastream not found or not readable: ");
    Serial.println(id);
    Serial.println(hsClient.getLastResponseBody());
    return false;
  }
  return true;
}

// ---- Sketch --------------------------------------------------------------
void setup() {
  Serial.begin(115200);
  while (!Serial && millis() < 5000) {
  }

  connectWiFi();
  syncRTCFromNTP();

  // Catches a mistyped UUID or a wrong API key before sending measurements
  if (!hsClient.isDatastreamAvailable(TEMPERATURE_DATASTREAM_ID)) {
    Serial.print("Datastream not found or not readable: ");
    while (true) {
    }
  }
  // If you have multiple datastreams, you can call isDatastreamAvailable() from
  // library multiple time or have a function that does this as shown below
  bool temperatureDatastreamAvailable =
      checkDatastream(TEMPERATURE_DATASTREAM_ID);
  bool humidityDatastreamAvailable = checkDatastream(HUMIDITY_DATASTREAM_ID);

  if (!temperatureDatastreamAvailable || !humidityDatastreamAvailable) {
    Serial.println("Check for datastream id or api key");
    while (true) {
    }
  }
  Serial.println("Datastream found. Ready to post observations");
}

void loop() {
  if (millis() - lastPublishMs >= PUBLISH_INTERVAL_MS) {
    lastPublishMs = millis();

    // Simulated reading: replace with your own sensor code
    temperature.value = random(1500, 3000) / 100.0;
    if (hsClient.publishObservation(temperature, getISO8601Time())) {
      Serial.println("Observation posted");
      Serial.println(temperature.value);
    } else {
      Serial.print("Post failed, server replied: ");
      Serial.println(hsClient.getLastResponseBody());
    }

    // // or if you have multiple sensor measuring multiple observations
    // temperature.value = random(1500, 3000) / 100.0;
    // humidity.value    = random(3000, 8000) / 100.0;
    // if(hsClient.publishAll(observations,OBSERVATION_COUNT,getISO8601Time()))
    // {
    //   Serial.println("Observation posted");
    //   Serial.println(temperature.value);
    //   Serial.println(humidity.value);
    // }
    // else {
    //   Serial.print("Post failed, server replied: ");
    //   Serial.println(hsClient.getLastResponseBody());
    // }
  }
}
