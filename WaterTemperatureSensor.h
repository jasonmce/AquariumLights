#ifndef WATER_TEMPERATURE_SENSOR_H
#define WATER_TEMPERATURE_SENSOR_H

#include <Arduino.h>
#include <OneWire.h>
#include <DallasTemperature.h>

// One externally powered DS18B20. Conversions run asynchronously; readings are
// cached for the UI. Failed reads invalidate the cache and trigger rediscovery.
class WaterTemperatureSensor {
public:
  enum class Status { Measuring, Ready, Missing, Error, NeedsExternalPower };
  explicit WaterTemperatureSensor(uint8_t pin);
  void begin();
  void update();
  bool hasReading() const { return valid; }
  float celsius() const;
  float fahrenheit() const;
  Status status() const { return state; }
  const char* statusText() const;
private:
  OneWire wire;
  DallasTemperature probe;
  DeviceAddress address = {};
  Status state = Status::Missing;
  bool valid = false;
  bool found = false;
  bool converting = false;
  float temperatureC = 0;
  uint32_t startedAt = 0;
  uint32_t lastSearchAt = 0;
  static constexpr uint32_t CONVERSION_MS = 750;
  static constexpr uint32_t SAMPLE_MS = 2000;
  static constexpr uint32_t MEASURING_AFTER_MS = 5000;
  static constexpr uint32_t RETRY_MS = 5000;
  void discover();
  void requestReading();
  void fail(Status reason);
};
#endif
