/**
 * @file PublisherUtil.h
 * @author Sabin Panta
 *
 * Part of the HydroServerArduinoClient library
 */

#ifndef SRC_PUBLISHERUTIL_H_
#define SRC_PUBLISHERUTIL_H_

#include <Arduino.h>
#include <ArduinoJson.h>

/**
 * @brief An observation is a struct that defines a single measurement of a
 * sensor.
 *
 * It consists of the observed property, the datastream ID from HydroServer,
 * the ID of the sensor that does the measurement, and a value that quantifies
 * the environmental property.
 *
 * An observation in Sensorthings APi is defined as single sensor reading.
 * https://developers.sensorup.com/docs/#observations
 *
 * The datastream ID tells HydroServer where the measured data belongs to. The
 * observed property and sensor ID are mainly used for MQTT topic construction,
 * so they are not needed for HTTP.
 *
 * @ingroup observations
 */
struct Observation {
  // Variable being measured (used for MQTT topic construction).
  const char *observedProperty;

  // HydroServer Datastream ID.
  const char *datastreamId;

  // Sensor identifier (used for MQTT topic construction).
  const char *sensorId;

  // Measurement value.
  double value;

  /**
   * @brief Creates an observation struct.
   *
   * @param datastreamId HydroServer datastream ID.
   * @param observedProperty Variable being measured (optional for HTTP).
   * @param sensorId Sensor identifier (optional for HTTP).
   * @param value Measurement value.
   */
  Observation(const char *observedProperty, const char *datastreamId,
              const char *sensorId, double value = NAN)
      : observedProperty(observedProperty), datastreamId(datastreamId),
        sensorId(sensorId), value(value) {}

  // For HTTP, there is no need to provide sensor id or observedproperty name
  Observation(const char *datastreamId, double value = NAN)
      : observedProperty(nullptr), datastreamId(datastreamId),
        sensorId(nullptr), value(value) {}
};

/**
 * @brief This build the payload as defined by OGC Sensorthing API for a single
 * observation.
 * https://docs.ogc.org/is/18-088/18-088.html#requirement-observation-properties
 * @ingroup observations
 */
namespace ObservationPayload {
/**
 * @brief Parse observation struct and time to JSON as defined by Sensorthings
 * API.
 *
 * @param observation
 * @param phenomenonTime UTC timestamp of the measurement.
 * @return The JSON payload.
 */
inline String serialize(const Observation &observation,
                        const char *phenomenonTime) {
  JsonDocument doc;
  doc["Datastream"]["@iot.id"] = observation.datastreamId;
  doc["result"] = observation.value;
  doc["phenomenonTime"] = phenomenonTime;
  String payload;
  serializeJson(doc, payload);
  return payload;
}
}; // namespace ObservationPayload

#endif