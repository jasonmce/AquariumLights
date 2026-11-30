#include "WaterTemperatureSensor.h"
#include <math.h>

WaterTemperatureSensor::WaterTemperatureSensor(uint8_t pin) : wire(pin), probe(&wire) {}

void WaterTemperatureSensor::begin() {
  valid = false;
  discover();
}

void WaterTemperatureSensor::fail(Status reason) {
  valid = false;
  found = false;
  converting = false;
  state = reason;
  lastSearchAt = millis();
}

void WaterTemperatureSensor::discover() {
  lastSearchAt = millis();
  probe.begin();
  if (!probe.getAddress(address, 0) || address[0] != 0x28) {
    fail(Status::Missing);
    return;
  }
  if (probe.isParasitePowerMode()) {
    fail(Status::NeedsExternalPower);
    return;
  }
  probe.setWaitForConversion(false);
  probe.setAutoSaveScratchPad(false);
  if (!probe.setResolution(address, 12)) {
    fail(Status::Error);
    return;
  }
  found = true;
  requestReading();
}

void WaterTemperatureSensor::requestReading() {
  if (!probe.requestTemperaturesByAddress(address)) {
    fail(Status::Error);
    return;
  }
  startedAt = millis();
  converting = true;
  if (!valid) state = Status::Measuring;
}

void WaterTemperatureSensor::update() {
  const uint32_t now = millis();
  if (!found) {
    if (static_cast<uint32_t>(now - lastSearchAt) >= RETRY_MS) discover();
    return;
  }
  if (converting) {
    if (static_cast<uint32_t>(now - startedAt) < CONVERSION_MS) return;
    if (!probe.isConversionComplete()) {
      // Keep the previous value during normal conversions. Only hide it when
      // this conversion has taken more than five seconds; keep polling so a
      // late result can recover without restarting the sensor.
      if (static_cast<uint32_t>(now - startedAt) > MEASURING_AFTER_MS) {
        valid = false;
        state = Status::Measuring;
      }
      return;
    }
    const float reading = probe.getTempC(address);
    // 85 C is the DS18B20 reset value. Treat it as suspect for this water
    // monitor and retry instead of displaying it as a confirmed temperature.
    if (!isfinite(reading) || reading < -55.0f || reading > 125.0f || reading == 85.0f) {
      fail(Status::Error);
      return;
    }
    temperatureC = reading;
    valid = true;
    converting = false;
    state = Status::Ready;
  } else if (static_cast<uint32_t>(now - startedAt) >= SAMPLE_MS) {
    requestReading();
  }
}

float WaterTemperatureSensor::celsius() const { return valid ? temperatureC : NAN; }
float WaterTemperatureSensor::fahrenheit() const { return valid ? temperatureC * 1.8f + 32.0f : NAN; }

const char* WaterTemperatureSensor::statusText() const {
  switch (state) {
    case Status::Ready: return "Ready";
    case Status::Measuring: return "Measuring...";
    case Status::Missing: return "No sensor";
    case Status::NeedsExternalPower: return "Use 3-wire power";
    default: return "Check probe";
  }
}
