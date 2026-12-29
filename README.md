# HydroServerArduinoClient
HydroServerArduinoClient is a client wrapper built on top of the [ArduinoMqttClient](https://github.com/arduino-libraries/ArduinoMqttClient) and [ArduinoHttpClient](https://github.com/arduino-libraries/ArduinoHttpClient) libraries. It provides a simple interface for sending sensor observations from Arduino-based field loggers to [HydroServer](https://github.com/hydroserver2) over HTTP(S) or to MQTT broker via MQTT.


- **`HydroServerHTTPClient`** post observation to any running instances of HydroServer.
- **`HydroServerMQTTClient`** publishes to any MQTT broker.

## Installation

1. Clone the library into your Arduino `libraries` folder:

```bash
cd ~/Documents/Arduino/libraries   
git clone https://github.com/S-Panta/HydroServerArduinoClient.git
```

2. Then install `ArduinoJson` (v7 or later), `ArduinoMqttClient` and `ArduinoHttpClient` from the Arduino Library Manager.

If you are using Mayfly datalogger, follow the instruction of step 3. For Arduino Uno, step 3 can be skipped. 
3. Install TinyGSM and StreamDebugger from EnviroDIY Github Repository. You can either download and unzip them in the Arduino libraries folder or git clone.

```bash
cd ~/Documents/Arduino/libraries
git clone https://github.com/EnviroDIY/TinyGSM.git
git clone https://github.com/EnviroDIY/StreamDebugger.git
```

## Quick start
The examples folder contains example sketches showing how to use HydroServerHTTPClient and HydroServerMQTTClient with the Arduino UNO R4 and EnviroDIY Mayfly Data Logger. The Mayfly examples use an ESP32 Bee adapter for Wi-Fi connectivity.
Wi-Fi credentials, API keys, and MQTT login details should not be hardcoded in your sketch. Store them in a separate file named arduino_secrets.h in the same folder as your sketch.

Include this file in your sketch using:
```cpp
  #include "arduino_secrets.h"
```
Make sure to add arduino_secrets.h to your .gitignore file so your credentials are not accidentally committed to GitHub.
`arduino_secrets.h` would look like this:
```cpp
  #define WIFI_SSID "your_wifi_name"
  #define WIFI_PASS "your_wifi_password"
  #define PLAYGROUND_API_KEY "your_api_key"
  #define MQTT_USERNAME "your_mqtt_username"
  #define MQTT_PASSWORD "your_mqtt_password"
```

## Send observation via MQTT
This example describes how to send measurement using Arduino UnoR4 via MQTT to a MQTT broker.
```cpp
#include <WiFiS3.h>
#include <HydroServerMQTTClient.h>
#include "arduino_secrets.h"

const char *MQTT_BROKER = "test.mosquitto.org";   // public test broker

WiFiClient wifiClient;
HydroServerMQTTClient mqttClient(wifiClient, MQTT_BROKER);   // port defaults to 1883

Observation temperature = {"temperature", "<datastream-uuid>", "temp-sensor-1"};

void setup() {
  Serial.begin(115200);
// if your network doesn't need a password, do WiFi.begin(WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  while (WiFi.status() != WL_CONNECTED) delay(500);

  syncRTCFromNTP();                      
  // These are mainly used for topic generation. A single observation is posted at site/clientid/sensorid/observedproperty
  mqttClient.setSiteCode("mysite");        
  mqttClient.setClientID("logger01");  
  mqttClient.setKeepAliveInterval(100);  
  // this sets the last will message that every logger send under disgraceful shutdown of client  
  mqttClient.setLastWill("offline");      
  if (!mqttClient.connectToBroker()) {
    Serial.print("MQTT connect failed, error: ");
    Serial.println(mqttClient.getConnectionError());
    while (true);
  }
}

void loop() {
  // `poll()` has to run on every pass through `loop()` for keeping connection alive
  mqttClient.poll();                       

  static unsigned long last = 0;
  if (millis() - last > 30000) {
    last = millis();
    temperature.value = analogRead(A0) * 0.1;   // replace with a real reading
    mqttClient.publishObservation(temperature, getISO8601Time());
  }
}
```

## Send observation to HydroServer via HTTP
This example describes how to send measurement using Arduino UnoR4 via HTTP to a running instance of HydroServer.

`HydroServerHTTPClient` posts each observation to `/api/sensorthings/v1.1/Observations` on your HydroServer instance, with your API key in the `X-Api-Key` header. The full version is in `examples/UnoR4_Wifi/http_post_hydroserver`.

```cpp
#include <WiFiS3.h>
#include <HydroServerHTTPClient.h>
#include "arduino_secrets.h"

WiFiSSLClient sslClient;   // port 443 needs a TLS client
HydroServerHTTPClient hsClient(sslClient, "playground.hydroserver.org", 443,
                               PLAYGROUND_API_KEY);

Observation temperature = {"<datastream-uuid>"};

void setup() {
  Serial.begin(115200);
// if your network doesn't need a password, do WiFi.begin(WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASS);


  while (WiFi.status() != WL_CONNECTED) delay(500);
  syncRTCFromNTP();                     

  // Catches a mistyped UUID or a key without access before deployment
  if (!hsClient.isDatastreamAvailable(temperature.datastreamId)) {
    Serial.println(hsClient.getLastResponseBody());
  }
}

void loop() {
  temperature.value = analogRead(A0) * 0.1;   // replace with a real reading
  if (!hsClient.publishObservation(temperature, getISO8601Time())) {
    Serial.println(hsClient.getLastResponseBody());
  }
  delay(60000);
}
```

You can pass the API key to the constructor or set it later with `setApiKey()`.

## Payload and other MQTT configuration
### Observations

An `Observation` holds one reading. Observed Property and sensorid are optional while using HydroServerHTTPClient because they are only used by HydroServerMQTTClient to create MQTT publish topic.

```cpp
struct Observation {
  const char *observedProperty;  // what is measured, e.g. "temperature"
  const char *datastreamId;      // HydroServer datastream UUID
  const char *sensorId;          // your name for the physical sensor
  double value;                  // the reading (NAN until you set it)
};

// in the sketch you write
Observation temperature = {"temperature", "<datastream-uuid>", "temp-sensor-1"};
// For HTTP sketch
Observation temperature = {"<datastream-uuid>"};
temperature.value = 21.7;
```

Both clients turn it into this JSON:

```json
{
  "Datastream": { "@iot.id": "<datastreamId>" },
  "result": 21.7,
  "phenomenonTime": "2026-09-23T18:30:00Z"
}
```

### Timestamps

Every Arduino board keeps time differently. Pass the timestamp into each publish call as a UTC string in ISO 8601 format, like `2026-09-23T18:30:00Z`.

On the **Uno R4 WiFi**, set the on-board RTC from an NTP server. The `UnoR4_Wifi` examples have `syncRTCFromNTP()` and `getISO8601Time()` helpers you can copy.

On the **Mayfly**, set the DS3231 clock with `rtc.setDateTime(modem.getNISTTime())`, then format it with the `getISO8601Time()` helper from the `mayfly_esp32` examples. If you use a ModularSensors logger, `Logger::formatDateTime_ISO8601(Logger::markedLocalUnixTime)` does the formatting for you.

### MQTT topics

Observations are published to `<siteCode>/<clientId>/<sensorId>/<observedProperty>`. If you set a last will message, it goes to `<siteCode>/<clientId>/lwt`.

Because the site code and client ID are part of every topic, call `setSiteCode()` and `setClientID()` before connecting. Use your HydroServer site's code (see [managing site metadata](https://hydroserver.org/user-guides/how-to/managing-site-metadata.html#managing-site-metadata)). Topics are case-sensitive, so stick to lowercase IDs and property names.


## Using the Mayfly modem wrappers

On the Mayfly, the Wi-Fi Bee is controlled with AT commands over `Serial1`. See the example on how to work with your Mayfly and ESP32Bee. If you are not sure about the baud rate for Esp32, call `detectBaud()` function. The baud rate for XbeeS6B is always 9600.

```cpp
#include <HydroServerMQTTClient.h>
#include <Sodaq_DS3231.h>
#include <modems/ESP32Bee.h>   // or <modems/DigiXbeeS6B.h>
#include "arduino_secrets.h"

// Bee serial port and Bee power pin (18 on Mayfly v1.x)
ESP32Bee modem(Serial1, 18);
// ESP32Bee modem(Serial1, 18, Serial);   // also echoes AT traffic to Serial

// createClient() allocates a new client, so call it once at global scope
HydroServerMQTTClient mqttClient(*modem.createClient(), "broker.example.org");

void setup() {
  Serial1.begin(57600);                   // ESP32 Bee: 57600 baud; XBee S6B: 9600
  modem.powerUp();
  delay(1000);
  modem.connectToInternet(WIFI_SSID, WIFI_PASS);

  rtc.begin();
  rtc.setDateTime(modem.getNISTTime());   // sets the Mayfly's DS3231 clock (UTC)

  modem.enablePassiveReceiveMode();              // required on the ESP32 before MQTT
  // ...then set up and connect mqttClient as in the MQTT quick start
}
```

For HTTPS on the ESP32, use `*modem.createSecureClient()` and call `modem.extraSetupForHTTPS(host, port)` instead of `enablePassiveReceiveMode()`.

The XBee S6B can't do TLS, so use plain MQTT or HTTP with it.

## SDI-12 sensor drivers for the Mayfly

`extra/sensors/` has [ModularSensors](https://github.com/EnviroDIY/ModularSensors) drivers for two SDI-12 sensors: FTS DTS-12 turbidity sensor (`DTS12.h`, `DTS12.cpp`) and the Campbell Scientific CS451 pressure transducer (`CS451.h`, `CS451.cpp`).

They aren't compiled with this library, because they're built on ModularSensors' own sensor classes. To use them, copy the files into `ModularSensors/src/sensors/`, and include them in your sketch as shown below:

```cpp
#include <sensors/DTS12.h>
#include <sensors/CS451.h>
```

Go to `extras/sensors/README.md` to install and use these sensor drivers.