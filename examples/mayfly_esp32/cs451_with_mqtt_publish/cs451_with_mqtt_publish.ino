#include <ModularSensors.h>

#include "arduino_secrets.h"
#include <HydroServerMQTTClient.h>
#include <Sodaq_DS3231.h>
#include <modems/ESP32Bee.h>

const char *wifi = WIFI_SSID;
const char *pass = WIFI_PASS; // skip this line if your network doesn't need
// password.

const char *MQTT_BROKER = "test.mosquitto.org";
// site code and logger id would be part of MQTT publish topic
const char *SITE_CODE = "uwrl";
const char *LOGGER_ID = "mayfly-cs451";

// An averaged CS451 reading takes close to a minute, so use at least 2
const int8_t LOGGING_INTERVAL_MINUTES = 2;
const int8_t TIME_ZONE = 0; // keep the logger in UTC

const int32_t SERIAL_BAUD = 115200;
const int8_t GREEN_LED = 8;
const int8_t RED_LED = 9;
const int8_t BUTTON_PIN = 21;
const int8_t WAKE_PIN = 31;
const int8_t SD_CARD_POWER_PIN = -1;
const int8_t SD_CARD_SS_PIN = 12;
const int8_t SENSOR_POWER_PIN = 22; // switched 12 V sensor power

HardwareSerial &beeSerial = Serial1; // Bee socket serial port
const int8_t BEE_POWER_PIN = 18;     // Bee socket power pin on Mayfly v1.x
const uint32_t BEE_BAUD = 57600;     // ESP32 AT firmware baud rate

ESP32Bee modem(beeSerial, BEE_POWER_PIN);
HydroServerMQTTClient mqttClient(*modem.createClient(), MQTT_BROKER);

#include <sensors/ProcessorStats.h>
ProcessorStats mcuBoard("v1.1"); // Mayfly board version

#include <sensors/MaximDS3231.h>
MaximDS3231 ds3231(1);

#include <sensors/CS451.h>
const char CS451_SDI12_ADDRESS = '2';
const int8_t SDI12_DATA_PIN = 7;
const uint8_t CS451_READINGS_TO_AVERAGE = 1;
CS451 cs451(CS451_SDI12_ADDRESS, SENSOR_POWER_PIN, SDI12_DATA_PIN,
            CS451_READINGS_TO_AVERAGE);

Variable *gageHeight = new CS451_GageHeight(&cs451);
Variable *waterTemperature = new CS451_Temp(&cs451);

Variable *variableList[] = {
    new ProcessorStats_SampleNumber(&mcuBoard),
    new ProcessorStats_Battery(&mcuBoard),
    new MaximDS3231_Temp(&ds3231),
    gageHeight,
    waterTemperature,
};
const int VARIABLE_COUNT = sizeof(variableList) / sizeof(variableList[0]);

VariableArray varArray;
Logger dataLogger;

// make struct for each observation
Observation gageHeightObs = {"gage_height", "YOUR-GAGE-HEIGHT-DATASTREAM-UUID",
                             "cs451"};
Observation waterTemperatureObs = {
    "water_temperature", "YOUR-WATER-TEMPERATURE-DATASTREAM-UUID", "cs451"};

Observation *observations[] = {&gageHeightObs, &waterTemperatureObs};
const uint8_t OBSERVATION_COUNT =
    sizeof(observations) / sizeof(observations[0]);

// function to test and reconect MQTT connection
void ensureConnected() {
  if (mqttClient.isConnected()) {
    return;
  }
  Serial.println(F("MQTT disconnected, reconnecting"));
  if (!modem.isInternetAvailable()) {
    Serial.println(modem.connectToInternet(WIFI_SSID, WIFI_PASS)
                       ? F("Wi-Fi reconnected")
                       : F("Wi-Fi reconnect failed"));
  }
  if (!mqttClient.connectToBroker()) {
    Serial.print(F("MQTT connection failed, error code: "));
    Serial.println(mqttClient.getConnectionError());
  }
}

void publishCycle() {
  // Timestamp of this logging interval, in ISO 8601 UTC
  String timestamp =
      Logger::formatDateTime_ISO8601(Logger::markedLocalUnixTime);

  gageHeightObs.value = gageHeight->getValue();
  waterTemperatureObs.value = waterTemperature->getValue();

  uint8_t published =
      mqttClient.publishAll(observations, OBSERVATION_COUNT, timestamp.c_str());
  if (published == OBSERVATION_COUNT) {
    Serial.println(F("Published to MQTT broker"));
  } else {
    Serial.println(F("Publish failed, will retry next interval"));
  }
}

void setup() {
  Serial.begin(SERIAL_BAUD);
  Serial.print(F("Running on logger "));
  Serial.println(LOGGER_ID);

  pinMode(GREEN_LED, OUTPUT);
  digitalWrite(GREEN_LED, LOW);
  pinMode(RED_LED, OUTPUT);
  digitalWrite(RED_LED, LOW);

  beeSerial.begin(BEE_BAUD);
  modem.powerUp();
  delay(1000);

  if (modem.connectToInternet(WIFI_SSID, WIFI_PASS)) {
    Serial.println(F("Wi-Fi connected"));
    // setup rtc clock from nist time server
    rtc.begin();
    rtc.setDateTime(modem.getNISTTime());
    Serial.println(F("Clock set from NTP"));
  } else {
    Serial.println(F("Wi-Fi connection failed, will retry each interval"));
  }

  // for esp32, this function is needed before opening mqtt connection
  modem.enablePassiveReceiveMode();

  mqttClient.setSiteCode(SITE_CODE);
  mqttClient.setClientID(LOGGER_ID);
  mqttClient.setLastWill("offline");

  mqttClient.setKeepAliveInterval(LOGGING_INTERVAL_MINUTES * 60 + 60);

  if (mqttClient.connectToBroker()) {
    Serial.println(F("Connected to MQTT broker"));
  } else {
    Serial.print(F("MQTT connection failed, error code: "));
    Serial.println(mqttClient.getConnectionError());
  }

  Logger::setLoggerTimeZone(TIME_ZONE);
  loggerClock::setRTCOffset(0);
  dataLogger.setLoggerPins(WAKE_PIN, SD_CARD_SS_PIN, SD_CARD_POWER_PIN,
                           BUTTON_PIN, GREEN_LED);

  varArray.begin(VARIABLE_COUNT, variableList);

  // Set the number of startup measurements taken before following the
  // configured measurement frequency.
  dataLogger.setStartupMeasurements(5);
  dataLogger.begin(LOGGER_ID, LOGGING_INTERVAL_MINUTES, &varArray);

  Serial.println(F("Setting up sensors"));
  varArray.setupSensors();

  Serial.println(F("Logger ready"));
  dataLogger.systemSleep();
}

void loop() {
  if (dataLogger.checkInterval()) {
    Serial.println(F("Taking measurements"));
    varArray.completeUpdate();

    ensureConnected();
    publishCycle();
  }
  mqttClient.poll();
  dataLogger.systemSleep();
}
