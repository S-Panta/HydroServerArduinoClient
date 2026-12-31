# HydroServerClient

HydroServerClient is an Arduino library for sending sensor observations to [HydroServer](https://github.com/hydroserver2) over HTTP(S) or MQTT.

The library has been tested on:

- Arduino UNO R4 WiFi
- [EnviroDIY Mayfly Data Logger v1.1](https://www.envirodiy.org/hardware/boards/mayfly/v1-1/)

## Installation

Open the Arduino IDE Library Manager, search for `HydroServerClient`, and install the library with its dependencies.

Dependencies:

- ArduinoJson
- ArduinoMqttClient
- ArduinoHttpClient

### Arduino UNO R4 WiFi

If you have not used this board before:

1. Go to Tools and select Board and then Boards Manager in your Arduino IDE.
2. Search for `UNO R4`.
3. Install Arduino UNO R4 Boards and select them.

The board package includes the Wi-Fi and clock libraries required by the examples.

### EnviroDIY Mayfly

Follow the installation instructions on the [EnviroDIY website](https://www.envirodiy.org/) to set up the Mayfly board support package.

Install the following libraries through Arduino IDE Library Manager:

- `EnviroDIY_DS3231` - required for the real-time clock. Do not install `Sodaq_DS3231` alongside it.
- `Adafruit SHT4x Library` - required only for the XBee example.

The Mayfly examples also require the following EnviroDIY libraries:

- [TinyGSM](https://github.com/EnviroDIY/TinyGSM)
- [StreamDebugger](https://github.com/EnviroDIY/StreamDebugger)

You can install these by cloning the repositories directly into your Arduino libraries folder.

Using Git:

```bash
cd ~/Documents/Arduino/libraries

git clone https://github.com/EnviroDIY/TinyGSM.git
git clone https://github.com/EnviroDIY/StreamDebugger.git
```
Restart the Arduino IDE after installation.

## Preparing your sketch

Create an `arduino_secrets.h` file in your sketch directory:

```cpp
#define WIFI_SSID "your_wifi_name"
#define WIFI_PASS "your_wifi_password"

#define PLAYGROUND_API_KEY "your_api_key"

#define MQTT_USERNAME "your_mqtt_username"
#define MQTT_PASSWORD "your_mqtt_password"
```

Include it in your sketch:

```cpp
#include "arduino_secrets.h"
```

Add `arduino_secrets.h` to `.gitignore` to prevent credentials from being committed to Github.

Replace the example broker address, HydroServer hostname, datastream UUIDs, and site information with your own values before uploading.

## Observations

An `Observation` represents a sensor reading.

For MQTT, initialize it with the observed property, datastream UUID, and sensor ID:

```cpp
Observation temperature = {
    "temperature",
    "<datastream-uuid>",
    "temp-sensor-1"
};
```

For HTTP, only the datastream UUID is required:

```cpp
Observation temperature = {
    "<datastream-uuid>"
};
```

Set the measurement using:

```cpp
temperature.value = 21.7;
```

Each publishing call requires an ISO 8601 UTC timestamp, for example:

```text
2026-09-23T18:30:00Z
```

The UNO R4 examples synchronize the clock using an NTP server. The Mayfly examples initialize the DS3231 clock using network time from the communication module.

Use the `getISO8601Time()` function from the corresponding board example.

## Sending over MQTT

MQTT observations are published to topics following this structure:

```text
<siteCode>/<clientId>/<sensorId>/<observedProperty>
```

For example:

```text
mysite/logger01/temp-sensor-1/temperature
```

Configure the site code and client ID before connecting to the broker.

```cpp
WiFiClient wifiClient;

HydroServerMQTTClient mqttClient(
    wifiClient,
    "test.mosquitto.org"
);

// In setup(), after connecting to Wi-Fi and setting the clock:

mqttClient.setSiteCode("mysite");
mqttClient.setClientID("logger01");
mqttClient.setLastWill("offline");

mqttClient.connectToBroker();

// In loop():

mqttClient.poll();

temperature.value = 21.7;

mqttClient.publishObservation(
    temperature,
    getISO8601Time()
);
```

For brokers that requires authentication, provide the username and password when configuring the MQTT client.

MQTT messages are published to the broker. A separate subscriber or integration is required to forward them to HydroServer.

## Sending over HTTP

HTTP observations are sent directly to the HydroServer SensorThings API.

For HTTPS on the UNO R4 WiFi, use `WiFiSSLClient`:

```cpp
WiFiSSLClient sslClient;

HydroServerHTTPClient hsClient(
    sslClient,
    "playground.hydroserver.org",
    443,
    PLAYGROUND_API_KEY
);
```

Publish an observation using:

```cpp
temperature.value = 21.7;

if (!hsClient.publishObservation(
        temperature,
        getISO8601Time())) {

    Serial.println(hsClient.getLastResponseBody());
}
```

The HTTP client accepts a network client, HydroServer hostname, port, and API key.

For HTTP, use port `80`. For HTTPS, use port `443` and a TLS-capable network client.

To check whether a datastream is accessible:

```cpp
if (!hsClient.isDatastreamAvailable(
        temperature.datastreamId)) {

    Serial.println(hsClient.getLastResponseBody());
}
```

## Wi-Fi modules for the Mayfly

The Mayfly requires an ESP32 Bee or Digi XBee S6B communication module for Internet Connection.

### ESP32 Bee

Supports HTTP, HTTPS, and MQTT.

The baud rate varies between modules. Use `detectBaud()` to identify the correct rate.

See `examples/mayfly_esp32` for complete sketches.

### Digi XBee S6B

Supports HTTP and MQTT, but not HTTPS.

The default baud rate is 9600.

See `examples/mayfly_xbee` for complete sketches.

## CS451 and DTS12 sensors

Drivers for the Campbell Scientific CS451 and FTS DTS-12 SDI-12 sensors are provided in `extras/sensors`.

Before compiling their examples, copy the driver files into:

```text
ModularSensors/src/sensors/
```

The required files are:

- `CS451.h`
- `CS451.cpp`
- `DTS12.h`
- `DTS12.cpp`

See [`extras/sensors/README.md`](extras/sensors/README.md) for additional instructions.

## License

See [LICENSE](LICENSE).