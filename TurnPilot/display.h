#pragma once
#include "brand.h"
// Preserve the HUD's RGB565 colors with 4 bits per pixel. One conversion strip
// at a time keeps the frame and transfer buffers in internal SRAM on both MCUs.
class PilotDisplay : public Adafruit_GFX {
  static constexpr int W=320,H=240,Rows=8,Bytes=W*Rows/2;
  uint8_t frame[W*H/2]{};
  uint16_t strip[W*Rows]{};
  uint32_t previous[H/Rows]{};
  bool first=true, logo=false;
  uint16_t palette[16]={0x0863,0xffff,0x47d5,0xfd65,0x9dfb,0x47ec,0x1126,
    0x0225,0x053d,0x19ed,0x432f,0x821c,0xf800,0xffe0};
  uint8_t last=0;
  uint8_t indexOf(uint16_t c){
    if(palette[last]==c) return last;
    for(uint8_t i=0;i<16;++i) if(palette[i]==c) return last=i;
    return 1;
  }
 public:
  PilotDisplay():Adafruit_GFX(W,H){}
  void drawPixel(int16_t x,int16_t y,uint16_t c) override {
    if((unsigned)x>=W || (unsigned)y>=H) return;
    uint8_t &pair=frame[(y*W+x)/2];
    uint8_t ix=indexOf(c);
    pair=x&1 ? (pair&0xf0)|ix : (pair&15)|(ix<<4);
  }
  void showLogo(){logo=true;}
  void fillScreen(uint16_t c) override {logo=false;memset(frame,indexOf(c)*17,sizeof(frame));}
  template<class TFT> void flush(TFT &tft){
    for(int i=0;i<H/Rows;++i){
      const uint8_t* data=frame+i*Bytes;
      uint32_t stamp=2166136261u;
      for(int j=0;j<Bytes;++j) stamp=(stamp^data[j])*16777619u;
      bool overlay=logo && i*Rows<logoTop+tp_logo_240_h && (i+1)*Rows>logoTop;
      if(overlay) stamp^=0x80000000u;
      if(!first && previous[i]==stamp) continue;
      previous[i]=stamp;
      for(int j=0;j<Bytes;++j){
        strip[2*j]=palette[data[j]>>4];
        strip[2*j+1]=palette[data[j]&15];
      }
      if(overlay) for(int r=0;r<Rows;r++)
        logoRow(i*Rows+r,[&](int x,uint16_t color){strip[r*W+x]=color;});
      tft.drawRGBBitmap(0,i*Rows,strip,W,Rows);
    }
    first=false;
  }
};
