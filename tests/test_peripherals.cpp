#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>
#include "WaterTemperatureSensor.h"
#include "AquariumDisplay.h"

Stream Serial;
TwoWire Wire;
uint32_t nowMs=0;
unsigned long millis() { return nowMs; }
namespace ProbeMock {
 bool present=true, parasite=false, complete=true, requestOK=true, resolutionOK=true, wait=true;
 float reading=25;
 int requests=0, reads=0, scans=0;
}
namespace ScreenMock {
 bool allocationOK=true;
 int frames=0;
 std::vector<std::string> rows;
}
int main() {
  WaterTemperatureSensor sensor(14);
  sensor.begin();
  assert(!sensor.hasReading() && !ProbeMock::wait && ProbeMock::requests==1);
  assert(std::isnan(sensor.celsius()));
  nowMs=749; sensor.update(); assert(ProbeMock::reads==0);
  nowMs=750; sensor.update();
  assert(sensor.hasReading() && sensor.celsius()==25 && sensor.fahrenheit()==77);
  nowMs=1999; sensor.update(); assert(ProbeMock::requests==1);
  nowMs=2000; sensor.update(); assert(ProbeMock::requests==2);
  assert(sensor.hasReading() && sensor.status()==WaterTemperatureSensor::Status::Ready);
  ProbeMock::reading=-127; nowMs=2750; sensor.update();
  assert(!sensor.hasReading() && std::isnan(sensor.fahrenheit()));
  ProbeMock::present=false;
  const int scans=ProbeMock::scans;
  nowMs=7749; sensor.update(); assert(ProbeMock::scans==scans);
  nowMs=7750; sensor.update(); assert(sensor.status()==WaterTemperatureSensor::Status::Missing);
  ProbeMock::present=true; ProbeMock::reading=26;
  nowMs=12750; sensor.update(); assert(!sensor.hasReading());
  nowMs=13500; sensor.update(); assert(sensor.hasReading() && sensor.celsius()==26);
  nowMs=14750; sensor.update();
  ProbeMock::reading=85; nowMs=15500; sensor.update(); assert(!sensor.hasReading());
  ProbeMock::parasite=true;
  nowMs=20500; sensor.update(); assert(sensor.status()==WaterTemperatureSensor::Status::NeedsExternalPower);
  ProbeMock::parasite=false; ProbeMock::complete=false;
  nowMs=25500; sensor.update(); nowMs=26250; sensor.update(); assert(!sensor.hasReading());
  ProbeMock::complete=true; ProbeMock::requestOK=false;
  nowMs=31250; sensor.update();
  nowMs=31251; sensor.update(); assert(sensor.status()==WaterTemperatureSensor::Status::Error);
  ProbeMock::requestOK=true; ProbeMock::reading=24;
  nowMs=std::numeric_limits<uint32_t>::max()-500;
  sensor.begin(); nowMs+=750; sensor.update();
  assert(sensor.hasReading() && sensor.celsius()==24);

  // First conversion and delayed subsequent conversions, including rollover.
  nowMs=std::numeric_limits<uint32_t>::max()-3000;
  sensor.begin();
  assert(!sensor.hasReading() && sensor.status()==WaterTemperatureSensor::Status::Measuring);
  nowMs+=750; sensor.update(); assert(sensor.hasReading());
  nowMs+=1250; sensor.update(); // Start the next conversion near rollover.
  const uint32_t conversionStart=nowMs;
  ProbeMock::complete=false;
  nowMs=conversionStart+750; sensor.update();
  assert(sensor.hasReading() && sensor.celsius()==24);
  nowMs=conversionStart+5000; sensor.update();
  assert(sensor.hasReading() && sensor.status()==WaterTemperatureSensor::Status::Ready);
  nowMs=conversionStart+5001; sensor.update();
  assert(!sensor.hasReading() && std::isnan(sensor.celsius()));
  assert(sensor.status()==WaterTemperatureSensor::Status::Measuring);
  ProbeMock::complete=true; ProbeMock::reading=25;
  nowMs+=1; sensor.update();
  assert(sensor.hasReading() && sensor.celsius()==25 && sensor.status()==WaterTemperatureSensor::Status::Ready);

  AquariumDisplay display(4,5,0x3c);
  Wire.present=false; nowMs=0; assert(!display.begin());
  AquariumStatus status={"11:33:14",true,"Daylight",true,25,"Ready"};
  display.update(status); assert(ScreenMock::frames==0);
  Wire.present=true; nowMs=5000; display.update(status);
  assert(display.isAvailable() && Wire.sda==4 && Wire.scl==5 && Wire.address==0x3c);
  assert(ScreenMock::rows[0]=="11:33:14" && ScreenMock::rows[1]=="77.0 F" && ScreenMock::rows[2]=="Daylight");
  int frames=ScreenMock::frames;
  nowMs=5499; display.update(status); assert(ScreenMock::frames==frames);
  nowMs=5500; status.timeAvailable=false; status.lightingState="Waiting for time";
  status.temperatureAvailable=false; status.temperatureStatus="Measuring...";
  display.update(status);
  assert(ScreenMock::rows[0]=="--:--:--" && ScreenMock::rows[1]=="Measuring...");
  for(const char* message:{"No sensor","Check probe","Use 3-wire power"}) {
    nowMs+=500; status.temperatureStatus=message; display.update(status);
    assert(ScreenMock::rows[1]==message);
  }
  Wire.present=false; nowMs+=500; display.update(status); assert(!display.isAvailable());
  Wire.present=true; ScreenMock::allocationOK=false; nowMs+=5000;
  display.update(status); assert(!display.isAvailable());
  ScreenMock::allocationOK=true; nowMs+=5000; display.update(status); assert(display.isAvailable());
  status.temperatureAvailable=true; status.temperatureC=-55; nowMs+=500; display.update(status);
  assert(ScreenMock::rows[1]=="-67.0 F");
  status.temperatureC=125; nowMs+=500; display.update(status);
  assert(ScreenMock::rows[1]=="257.0 F");
  AquariumDisplay celsiusDisplay(4,5,0x3c,false); assert(celsiusDisplay.begin());
  status.temperatureC=25; celsiusDisplay.update(status); assert(ScreenMock::rows[1]=="25.0 C");
  std::cout<<"PASS: asynchronous sensor sampling, failures/reconnect, clock rollover, OLED formatting/bounds and recovery\n";
}
