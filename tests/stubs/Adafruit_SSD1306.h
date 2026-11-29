#pragma once
#include "Arduino.h"
#include "Wire.h"
#include <cassert>
#include <vector>
#include <sstream>
#include <iomanip>
#define SSD1306_SWITCHCAPVCC 2
#define SSD1306_WHITE 1
namespace ScreenMock {
extern bool allocationOK;
extern int frames;
extern std::vector<std::string> rows;
}
class Adafruit_SSD1306 {
  int x=0,y=0,size=1;
public:
  Adafruit_SSD1306(uint8_t,uint8_t,TwoWire*,int8_t) {}
  bool begin(uint8_t,uint8_t,bool,bool periphBegin) { assert(!periphBegin); return ScreenMock::allocationOK; }
  void clearDisplay() { ScreenMock::rows.clear(); }
  void setTextColor(uint8_t) {}
  void setTextWrap(bool) {}
  void display() { ++ScreenMock::frames; }
  void setTextSize(int value) { size=value; }
  void setCursor(int a,int b) { x=a; y=b; ScreenMock::rows.push_back(""); }
  void print(const std::string& text) {
    assert(x+static_cast<int>(text.size())*6*size<=128 && y+8*size<=64);
    x+=text.size()*6*size;
    ScreenMock::rows.back()+=text;
  }
  void print(float value,int places) {
    std::ostringstream s; s<<std::fixed<<std::setprecision(places)<<value; print(s.str());
  }
};
