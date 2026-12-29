// g++ -std=c++17 tests/display.cpp -o build/display
#include <cstdint>
#include <cstring>
#include <cassert>
#include <cstdio>
struct Adafruit_GFX{
  Adafruit_GFX(int,int){}
  virtual void drawPixel(int16_t,int16_t,uint16_t)=0;
  virtual void fillScreen(uint16_t)=0;
};
#include "../TurnPilot/display.h"
struct Sink {
  uint16_t image[240][320]{};
  int writes=0;
  void drawRGBBitmap(int x,int y,uint16_t* buf,int w,int h){
    assert(x==0&&y>=0&&y<240&&y%8==0&&w==320&&h==8);
    memcpy(&image[y][0],buf,w*h*2);
    ++writes;
  }
};
int main(){
  static PilotDisplay screen;
  static Sink sink;
  constexpr uint16_t colors[]={0x0863,0xffff,0x47d5,0xfd65,0x9dfb,0x47ec,
    0x1126,0x0225,0x053d,0x19ed,0x432f,0x821c,0xf800};
  screen.fillScreen(0x0863);
  screen.flush(sink);
  screen.flush(sink);
  assert(sink.writes==30);
  screen.drawPixel(319,239,0xffff);
  screen.drawPixel(320,239,0xffff);
  screen.drawPixel(-1,240,0xffff);
  screen.flush(sink);
  assert(sink.writes==31&&sink.image[239][319]==0xffff&&sink.image[239][318]==0x0863);
  for(int i=0;i<76800;i++) screen.drawPixel(i%320,i/320,colors[i%13]);
  screen.flush(sink);
  for(int i=0;i<76800;i++) assert(sink.image[i/320][i%320]==colors[i%13]);
  screen.fillScreen(0x0863);screen.showLogo();screen.flush(sink);
  for(int i=0;i<11520;i++) assert(sink.image[logoTop+i/240][logoLeft+i%240]==(tp_logo_240[i]?tp_logo_240[i]:0x0863));
  int count=sink.writes;
  screen.flush(sink);assert(sink.writes==count);
  screen.fillScreen(0x0863);screen.flush(sink);
  for(int i=0;i<11520;i++)assert(sink.image[logoTop+i/240][logoLeft+i%240]==0x0863);
  puts("Display PASS");
}
