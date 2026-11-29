#pragma once
#include "OneWire.h"
typedef uint8_t DeviceAddress[8];
namespace ProbeMock {
extern bool present, parasite, complete, requestOK, resolutionOK, wait;
extern float reading;
extern int requests, reads, scans;
}
class DallasTemperature {
public:
  explicit DallasTemperature(OneWire*) {}
  void begin() { ++ProbeMock::scans; }
  bool getAddress(uint8_t* address, uint8_t) { address[0]=0x28; return ProbeMock::present; }
  bool isParasitePowerMode() { return ProbeMock::parasite; }
  void setWaitForConversion(bool value) { ProbeMock::wait=value; }
  void setAutoSaveScratchPad(bool) {}
  bool setResolution(const uint8_t*, uint8_t) { return ProbeMock::resolutionOK; }
  bool requestTemperaturesByAddress(const uint8_t*) { ++ProbeMock::requests; return ProbeMock::requestOK; }
  bool isConversionComplete() { return ProbeMock::complete; }
  float getTempC(const uint8_t*) { ++ProbeMock::reads; return ProbeMock::reading; }
};
