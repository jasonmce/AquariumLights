#include <cassert>
#include <iostream>
#include <vector>
#include "AquariumLightController.h"
#include "TestTimeManager.h"
#include "LightTestHelpers.h"

Stream Serial;
FakeFastLED FastLED;
const CRGB CRGB::Black(0,0,0);

struct RecordingEffect : Effect {
  mutable int calls=0;
  mutable int32_t elapsed=-1, duration=-1;
  void apply(const EffectContext& ctx) const override {
    ++calls; elapsed=ctx.elapsedSeconds; duration=ctx.durationSeconds;
  }
};
struct Clock : TestTimeManager {
  bool available=true;
  int seconds=0, reads=0;
  bool isTimeAvailable() override { return available; }
  int getSecondsSinceMidnight() override { ++reads; return seconds; }
};

int main() {
  CRGB pixel;
  RecordingEffect morning, evening;
  const ScheduledEffect entries[]={{435,&morning,"morning"},{1260,&evening,"evening"}};
  TransitionController controller(entries,2);
  assert(controller.apply(0,&pixel,1));
  assert(evening.elapsed==10800 && evening.duration==36900);
  assert(controller.activeAt(435*60-1)->effect==&evening);
  assert(controller.apply(435*60,&pixel,1));
  assert(morning.elapsed==0 && morning.duration==49500);
  assert(controller.activeAt(1260*60-1)->effect==&morning);
  assert(controller.activeAt(1260*60)->effect==&evening);
  assert(controller.activeAt(86399)->effect==&evening);
  assert(!controller.apply(-1,&pixel,1));
  assert(!controller.apply(86400,&pixel,1));
  assert(!controller.apply(0,nullptr,1));
  assert(!controller.apply(0,&pixel,0));
  TransitionController empty(nullptr,0);
  assert(!empty.apply(0,&pixel,1));
  const ScheduledEffect bad[]={{435,&morning,"a"},{435,&evening,"b"}};
  TransitionController invalid(bad,2);
  assert(!invalid.apply(500*60,&pixel,1));
  const ScheduledEffect single[]={{435,&morning,"all day"}};
  TransitionController wholeDay(single,1);
  assert(wholeDay.apply(0,&pixel,1) && morning.duration==86400);

  const CRGB gradient[] = {CRGB(40,10,2),CRGB(120,45,10),CRGB(190,110,35),CRGB(60,110,200)};
  GradientTransitionEffect sunrise(gradient,5,140);
  sunrise.apply({&pixel,1,-10,2700});
  assert(pixel==gradient[0] && FastLED.brightness==5);
  sunrise.apply({&pixel,1,2700,2700});
  assert(pixel==gradient[3] && FastLED.brightness==140);
  sunrise.apply({&pixel,1,9999,2700});
  assert(pixel==gradient[3] && FastLED.brightness==140);
  sunrise.apply({&pixel,1,0,0});
  assert(pixel==gradient[3] && FastLED.brightness==140);
  sunrise.apply({&pixel,1,1350,2700});
  assert(pixel==CRGB(155,78,23) && FastLED.brightness==73);
  int previous=0;
  for(int second=0;second<=2700;++second) {
    sunrise.apply({&pixel,1,second,2700});
    assert(FastLED.brightness>=previous && FastLED.brightness<=140);
    previous=FastLED.brightness;
  }
  TransitionEffect moonset(CRGB(0,0,60),CRGB(0,0,60),50,20);
  previous=50;
  for(int second=0;second<=2700;++second) {
    moonset.apply({&pixel,1,second,2700});
    assert(FastLED.brightness<=previous && FastLED.brightness>=20);
    assert(pixel==CRGB(0,0,60)); previous=FastLED.brightness;
  }
  NightDimEffect night(CRGB(0,0,60),20);
  for(int size: {0,1,5,10,78,79,98,99,170,175,180,181,300}) {
    std::vector<CRGB> pixels(size+2,CRGB(255,1,2));
    night.apply({pixels.data()+1,static_cast<uint16_t>(size),0,1});
    assert(pixels.front()==CRGB(255,1,2) && pixels.back()==CRGB(255,1,2));
    for(int i=0;i<size;++i) {
      bool lit=i<10 || (i>=78 && i<99) || (i>=170 && i<180);
      assert(pixels[i+1]==(lit?CRGB(0,0,60):CRGB::Black));
    }
  }
  CRGB pixels[180];
  AquariumLightController aquarium(pixels,180);
  aquarium.begin();
  for (const auto& led : pixels) assert(led==CRGB::Black);
  assert(FastLED.brightness==0);
  assert(std::string(aquarium.stateName())=="Waiting for time");
  Clock clock;
  struct Case {int second; CRGB first, middle; int brightness;};
  const Case cases[]={
    {0,{0,0,60},{0,0,0},20}, {435*60-1,{0,0,60},{0,0,0},20},
    {435*60,{40,10,2},{40,10,2},5}, {480*60-1,{60,110,200},{60,110,200},140},
    {480*60,{60,110,200},{60,110,200},140}, {1260*60-1,{60,110,200},{60,110,200},140},
    {1260*60,{60,110,200},{60,110,200},140}, {1305*60-1,{40,10,2},{40,10,2},50},
    {1305*60,{0,0,60},{0,0,60},50}, {1365*60-1,{0,0,60},{0,0,60},50},
    {1365*60,{0,0,60},{0,0,60},50}, {1410*60-1,{0,0,60},{0,0,60},20},
    {1410*60,{0,0,60},{0,0,0},20}, {86399,{0,0,60},{0,0,0},20}
  };
  for(const auto& c: cases) {
    clock.seconds=c.second; const int reads=clock.reads, frames=FastLED.frames;
    aquarium.updateLights(clock);
    assert(clock.reads==reads+1 && FastLED.frames==frames+1);
    assert(pixels[0]==c.first && pixels[50]==c.middle && FastLED.brightness==c.brightness);
  }
  clock.available=false;
  aquarium.updateLights(clock);
  assert(pixels[0]==CRGB::Black && FastLED.brightness==0);
  clock.available=true; clock.seconds=-1;
  aquarium.updateLights(clock);
  assert(pixels[0]==CRGB::Black);
  aquarium.update(-1,true);
  assert(pixels[0]==CRGB::Black);
  aquarium.update(480,true);
  assert(pixels[0]==CRGB(60,110,200));

  TestTimeManager testClock;
  testClock.setCurrentTimeMins(1439); testClock.setIncrementSeconds(10);
  for(int i=0;i<4;++i) assert(testClock.getSecondsSinceMidnight()==86340);
  testClock.update();
  assert(testClock.getSecondsSinceMidnight()==86350);
  assert(testClock.getFormattedTime()=="23:59:10");
  for(int i=0;i<5;++i) testClock.update();
  assert(testClock.getSecondsSinceMidnight()==0);
  testClock.setIncrementSeconds(10);
  testSunrise(testClock,aquarium);
  assert(testClock.getSecondsSinceMidnight()==435*60+10);
  assert(pixels[0]==gradient[0] && FastLED.brightness==5);
  testClock.setCurrentTimeMins(0);
  testSunset(testClock,aquarium);
  assert(testClock.getSecondsSinceMidnight()==1260*60+10);
  assert(pixels[0]==gradient[3] && FastLED.brightness==140);
  std::cout << "PASS: schedule boundaries, midnight, invalid time, fades, strip bounds, clock and previews\n";
}
