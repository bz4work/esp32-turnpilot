#pragma once
#include "font.h"
Adafruit_ILI9341 lcd(LCD_CS,LCD_DC,LCD_RST);
#ifdef HUD_HOST
GFXcanvas16 screen(320,240);
#else
#include "display.h"
PilotDisplay screen;
#endif
constexpr char FW_VERSION[]="v0.5";
ChronosESP32 watch("TurnPilot");
constexpr uint16_t mint=0x47d5, white=0xffff, amber=0xfd65, muted=0x9dfb, bg=0x0863;
SemaphoreHandle_t lockNav=xSemaphoreCreateMutex();
Navigation pending{},nav{};
bool linked=false,online=false,dirty=false,dataReady=false,demo=false;
uint32_t lastData=0,lastValue=0,iconId=0;
uint8_t parts=0;
String held;
bool complete=false;
constexpr bool contactsOnly=false; // true restores the v0.3 privacy filter.
// Optionally add names, e.g. {"Олена","Андрій",nullptr}.
const char* const trustedNames[]={nullptr};
constexpr int TG=0x18, VB=0x16;
#include "kyiv.h"
struct Phone {
  KyivEvent alert;
  int tg=0,vb=0,level=-1,app=0;
  bool charging=false,ring=false,awaitingMissed=false,missed=false;
  String caller,sender,track,artist;
  uint32_t ringAt=0,msgAt=0,songAt=0,artistAt=0;
} incoming,phone;
uint32_t demoAt=0, demoClearedAt=0;
bool phoneDirty=false;
// Only inspect the title. Never use the notification body as the display name.
bool nameLike(const String& s){
  if(!s.length() || s.length()>64 || s=="Telegram" || s=="Viber" ||
     s=="Message" || s=="New message" || s=="Нове повідомлення") return false;
  int words=1,letters=0;
  const unsigned char *q=(const unsigned char*)s.c_str();
  while(*q){
    unsigned ch=*q++;
    if(ch>=0xc0 && ch<0xe0 && (*q&192)==128) ch=((ch&31)<<6)|(*q++&63);
    else if(ch==0xe2 && q[0]==0x80 && q[1]==0x99){q+=2;continue;}
    if((ch>='A'&&ch<='Z')||(ch>='a'&&ch<='z')||
       (ch>=0x400&&ch<=0x4ff)||(ch>=0xc0&&ch<=0x24f)) ++letters;
    else if(ch==' '){if(++words>4) return false;}
    else if(ch!='-' && ch!='.' && ch!=39 && ch!='_' && ch!='@' &&
          !(ch>='0'&&ch<='9')) return false;
  }
  return letters>=2;
}
#include "events.h"
void onMessage(Notification n){
  n.title.trim();
  n.message.trim();
  if(n.icon!=TG && n.icon!=VB){
    KyivEvent event;
    bool matched=parseKyiv(n,event);
    if(n.icon==0x13) Serial.printf("Kyiv 0x13: match=%d titleBytes=%u bodyBytes=%u\n",int(matched),(unsigned)n.title.length(),(unsigned)n.message.length());
    if(matched){
      xSemaphoreTake(lockNav,portMAX_DELAY);
      auto &last=incoming.alert;
      if(last.kind!=event.kind || strcmp(last.time,event.time) || event.at-last.at>60000){
        last=event;
        phoneDirty=true;
      }
      xSemaphoreGive(lockNav);
      return;
    }
    // Generic phone notifications only. Never interpret chat text as call status.
    if(n.icon==3 && (missedLabel(n.title) || missedLabel(n.message))){
      xSemaphoreTake(lockNav,portMAX_DELAY);
      if(incoming.ring || (incoming.awaitingMissed && millis()-lastEnd<60000)){
        incoming.missed=true;
        phoneDirty=true;
        Serial.printf("call: missed label received\n");
      }
      xSemaphoreGive(lockNav);
    }
    return;
  }
  if(summaryEvent(n)){
    Serial.printf("app=%02x skip=summary\n",n.icon);
    return;
  }
  String name;
  if(n.title.length() && n.title!=n.app){
    if(!contactsOnly && nameLike(n.title)) name=n.title;
    for(int i=0;trustedNames[i];i++)
      if(n.title==trustedNames[i]) name=trustedNames[i];
    for(int i=0;i<min((int)CS_CONTACTS_SIZE,watch.getContactCount());i++)
      if(n.title==watch.getContact(i).name) name=watch.getContact(i).name;
  }
  xSemaphoreTake(lockNav,portMAX_DELAY);
  if(repeats.seen(n,millis())){
    xSemaphoreGive(lockNav);
    Serial.printf("app=%02x skip=repeat\n",n.icon);
    return;
  }
  Serial.printf("app=%02x titleBytes=%u nameShown=%d\n",n.icon,(unsigned)n.title.length(),name.length()>0);
  int &count=n.icon==TG?incoming.tg:incoming.vb;
  if(count<100) ++count;
  incoming.app=n.icon;
  incoming.sender=name;
  incoming.msgAt=millis();
  phoneDirty=true;
  xSemaphoreGive(lockNav);
}
void onRing(String caller,bool ringing){
  xSemaphoreTake(lockNav,portMAX_DELAY);
  if(ringing && (!incoming.ring || incoming.caller!=caller)) incoming.ringAt=millis();
  if(ringing) incoming.awaitingMissed=false;
  if(!ringing && incoming.ring){
    incoming.awaitingMissed=true;
    lastEnd=millis();
  }
  incoming.ring=ringing;
  incoming.caller=ringing?caller:String();
  phoneDirty=true;
  xSemaphoreGive(lockNav);
}
void connection(bool state){
  xSemaphoreTake(lockNav,portMAX_DELAY);
  linked=state;
  repeats.reset();
  incoming=Phone{}; phoneDirty=true;
  pending=Navigation{};
  parts=0;
  dirty=dataReady=true;
  xSemaphoreGive(lockNav);
}
void receiveNav(Config event,uint32_t pos,uint32_t crc){
  if(event==CF_PBAT || (event==CF_MUSIC && (pos==1 || pos==2))){
    xSemaphoreTake(lockNav,portMAX_DELAY);
    if(event==CF_PBAT){
      incoming.level=crc<=100?(int)crc:-1; incoming.charging=pos==1;
    }else if(pos==2){
      String artist=watch.getMusicInfo().artist; artist.trim();
      if(artist!=incoming.artist){
        incoming.artist=artist;
        if(incoming.track.length() && millis()-incoming.songAt>=4000) incoming.songAt=millis();
      }
      incoming.artistAt=millis();
    }else{
      String title=watch.getMusicInfo().title; title.trim();
      if(title!=incoming.track){
        incoming.track=title; incoming.songAt=millis();
        if(!title.length() || incoming.songAt-incoming.artistAt>800) incoming.artist="";
      }
    }
    phoneDirty=true; xSemaphoreGive(lockNav); return;
  }
  if(event!=CF_NAV_DATA && event!=CF_NAV_ICON) return;
  xSemaphoreTake(lockNav,portMAX_DELAY);
  pending=watch.getNavigation();
  if(event==CF_NAV_DATA){
    dataReady=true;
    if(!pending.active) parts=0;
  }else if(pos<3){
    if(iconId!=crc){ iconId=crc; parts=0; }
    parts|=1<<pos;
  }
  dirty=true;
  xSemaphoreGive(lockNav);
}

// UTF-8 decoder for the bundled Latin and Ukrainian bitmap font.
const Glyph& nextChar(const char*& p){
  unsigned c=(uint8_t)*p++;
  if(c>=128){
    int n=c>=240?3:c>=224?2:1;
    c&=127>>(n+1);
    while(n-- && (*p&192)==128) c=(c<<6)|(*p++&63);
  }
  if(c==160 || c==8239 || c<32) c=32;
  if(c<127) return glyphs[c-32];
  for(auto &g:glyphs) if(g.code==c) return g;
  return glyphs['?'-32];
}
int widthOf(const String &s){
  int w=0; const char *p=s.c_str();
  while(*p) w+=nextChar(p).advance;
  return w;
}
void label(String s,int cx,int cy,int limit,int scale,uint16_t color){
  int w=widthOf(s);
  while(scale>1 && w*scale>limit) --scale;
  int x=cx-min(w*scale,limit)/2;
  const char *p=s.c_str();
  while(*p){
    auto &g=nextChar(p);
    if(x+g.advance*scale>cx+limit/2) break;
    for(int y=0;y<24;y++)
      for(unsigned bits=g.rows[y];bits;bits&=bits-1)
        screen.fillRect(x+__builtin_ctz(bits)*scale,cy+(y-12)*scale,scale,scale,color);
    x+=g.advance*scale;
  }
}
void instruction(String s){
  s.trim();
  for(int row=0;row<2 && s.length();row++){
    const char *start=s.c_str(),*p=start;
    int end=0,space=0,w=0;
    bool cut=row==1 && widthOf(s)>300;
    while(*p){
      if(*p==' ') space=p-start;
      w+=nextChar(p).advance;
      if(w>(cut?276:300)) break;
      end=p-start;
    }
    if(!row && end<(int)s.length() && space) end=space;
    label(s.substring(0,end)+(cut?"…":""),160,159+row*21,304,1,white);
    s=s.substring(end); s.trim();
  }
}
constexpr uint16_t green=0x47ec, panel=0x1126;
void handset(int x,int y,uint16_t c){
  for(int k=-2;k<=2;k++) screen.drawLine(x+5,y+7+k,x+16,y+18+k,c);
  screen.fillRoundRect(x+2,y+2,8,10,3,c);
  screen.fillRoundRect(x+13,y+14,10,8,3,c);
}
void appIcon(int app,int x,int y){
  if(app==TG){
    screen.fillCircle(x+13,y+13,13,0x053d);
    screen.fillTriangle(x+3,y+13,x+21,y+6,x+18,y+20,white);
    screen.fillTriangle(x+8,y+15,x+18,y+9,x+12,y+17,0x053d);
  }else{
    screen.fillRoundRect(x,y,26,25,8,0x821c);
    screen.fillTriangle(x+5,y+21,x+5,y+28,x+12,y+21,0x821c);
    handset(x,y,white);
    screen.drawLine(x+14,y+4,x+20,y+10,white);
    screen.drawLine(x+14,y+8,x+16,y+10,white);
  }
}
void statusBar(const Phone &p,uint32_t now){
  screen.fillRect(0,0,320,36,panel);
  bool call=p.ring && now-p.ringAt<4000;
  bool msg=p.app && now-p.msgAt<4000;
  if(call || msg){
    screen.fillRoundRect(3,1,314,34,8,call?0x0225:0x19ed);
    if(call) handset(9,6,green);
    else appIcon(p.app,8,5);
    String who=call?p.caller:p.sender;
    if(!who.length()) who=call?"Вхідний дзвінок":p.app==TG?"Telegram":"Viber";
    label(who,162,18,244,1,white);
    if(!call && p.ring) handset(288,6,green);
    return;
  }
  uint16_t bt=online?white:0xf800;
  for(int d=-1;d<=1;d++){
    screen.drawLine(29+d,4,29+d,31,bt);
    screen.drawLine(29,4+d,40,12+d,bt);
    screen.drawLine(40,12+d,18,26+d,bt);
    screen.drawLine(18,10+d,40,24+d,bt);
    screen.drawLine(40,24+d,29,31+d,bt);
  }
  if(!online){
    for(int d=-3;d<=3;d++) screen.drawLine(14,3+d,44,32+d,panel);
    for(int d=-1;d<=1;d++) screen.drawLine(14,3+d,44,32+d,bt);
  }
  if(p.tg){appIcon(TG,69,5);label(p.tg>99?"99+":String(p.tg),118,18,45,1,white);}
  if(p.vb){appIcon(VB,142,5);label(p.vb>99?"99+":String(p.vb),191,18,45,1,white);}
  if(p.ring){
    handset(216,6,green);
    if(now/400%2){
      screen.drawLine(231,9,238,16,green);
      screen.drawLine(233,5,242,14,green);
    }
  }
  if(!p.ring && p.missed){
    handset(215,6,green);
    for(int k=-2;k<=2;k++) screen.drawLine(215,30+k,240,5+k,panel);
    for(int k=0;k<=1;k++) screen.drawLine(215,30+k,240,5+k,green);
  }
  if(p.level>=0){
    uint16_t c=p.level<=15?0xf800:white;
    label(String(p.level)+"%",273,18,57,1,c);
    screen.drawRect(303,9,13,20,c);
    screen.fillRect(307,6,5,3,c);
    int h=p.level*16/100;
    if(h) screen.fillRect(305,27-h,9,h,c);
  }
}
String musicLine(const Phone& p,uint32_t now){
  if(!p.track.length()) return "";
  if(now-p.songAt<4000 && p.artist.length()) return p.artist+" — "+p.track;
  return p.track;
}
void song(const Phone &p,uint32_t now){
  String text=musicLine(p,now);
  screen.fillRect(0,202,320,38,panel);
  using K=SignalKyiv;
  const auto &a=p.alert;
  bool banner=a.flashing && now-a.at<4000;
  bool dot=a.kind!=K::None && (a.kind!=K::Clear || banner);
  int inset=dot?34:0;
  if(dot) screen.fillCircle(21,221,13,a.kind==K::Drone?0xffe0:a.kind==K::Clear?green:0xf800);
  if(banner){
    String caption=String(a.time)+" "+(a.kind==K::Drone?"Дронова атака":
      a.kind==K::Missile?"Ракетна загроза":a.kind==K::Clear?"Відбій":"Тривога");
    label(caption,177,221,270,1,white);
    return;
  }
  int span=widthOf(text)-300+inset;
  if(span<=0){label(text,160+inset/2,221,304-inset,1,white);return;}
  uint32_t age=now-p.songAt;
  bool intro=age<4000 && p.artist.length();
  uint32_t t=intro?age:(age-(p.artist.length()?4000:0))%(2400u+span*28u);
  int offset=intro?min(span,int((t>500?t-500:0)*span/3000)):min(span,int(t>800?(t-800)/28:0));
  int x=10+inset-offset;
  const char *s=text.c_str();
  while(*s && x<310){
    auto &g=nextChar(s);
    for(int j=0;j<24;j++)
      for(unsigned b=g.rows[j];b;b&=b-1){
        int col=x+__builtin_ctz(b);
        if(col>=8+inset && col<311) screen.drawPixel(col,209+j,white);
      }
    x+=g.advance;
  }
}
void flushScreen(){
#ifndef HUD_HOST
  screen.flush(lcd);
#endif
}
#include "light.h"
void render(){
  uint32_t now=millis();
  Phone p=phone;
  if(demo){
    uint32_t t=(now-demoAt)%24000;
    p=Phone{}; p.level=t>=15000?15:78; p.charging=true;
    p.artist="Обрій";p.track="Дорога додому"; p.songAt=now-t;
    if(t>=6000){p.tg=2;p.app=TG;p.sender="Олена";p.msgAt=now-(t-6000);}
    if(t>=11000){p.vb=1;p.app=VB;p.sender="Максим";p.msgAt=now-(t-11000);}
    // Reset only simulated events in demo, leaving real notifications intact.
    uint32_t cycleStart=(now-demoAt)-t;
    if(demoClearedAt>=cycleStart+6000){p.tg=0;if(p.app==TG)p.app=0;}
    if(demoClearedAt>=cycleStart+11000){p.vb=0;if(p.app==VB)p.app=0;}
    if(t>=16000 && t<23000){p.ring=true;p.caller="Андрій";p.ringAt=now-(t-16000);}
  }
  screen.fillScreen(bg);
  if(!demo && (!online || !nav.active)){
    label("TurnPilot",124,93,220,2,mint);
    label(FW_VERSION,258,100,78,1,muted);
    label(online?"Запусти маршрут у Maps":"Очікую на Chronos",160,139,312,1,white);

  }else{
    bool stale=!demo && now-lastData>=30000;
    bool old=!demo && !nav.title.length() && held.length() && now-lastValue<3000;
    String title=demo?String(350-50*(((now-demoAt)/1300)%7))+" м":old?"~"+held:nav.title;
    if(!title.length() || stale) title="—";
    if(demo){
      screen.fillRect(30,69,16,69,mint);screen.fillRect(30,65,57,16,mint);
      screen.fillTriangle(78,45,78,101,109,73,mint);
    }else if(!stale && complete && nav.hasIcon){
      for(int y=0;y<112;y++) for(int x=0;x<112;x++){
        int sx=x*48/112,sy=y*48/112;
        if(nav.icon[sy*6+sx/8] & (128>>(sx%8))) screen.drawPixel(5+x,39+y,mint);
      }
    }else label("—",60,95,110,2,muted);
    label(demo?"ДЕМО":stale?"НЕМАЄ ДАНИХ":old?"ПОПЕРЕДНЄ":"МАНЕВР",220,51,194,1,demo||stale||old?amber:mint);
    label(title,220,95,194,3,old?amber:white);
    label(demo?"12 км  •  24 хв":stale?"":nav.distance+"  "+nav.duration,220,134,194,1,muted);
    instruction(demo?"вулиця Хрещатик":stale?"Перевір зв’язок":nav.directions);
  }
  if(banner==SHOW_CLEAR || banner==SHOW_DEMO){
    screen.fillRect(0,0,320,36,panel);
    label(banner==SHOW_CLEAR?"Скинути лічильники?":"Demo",160,18,310,1,white);
  }else statusBar(p,now);
  if(showLight) lightBar(); else song(p,now);
  flushScreen();
  displayed.store(banner);
}
void tick(){
  static uint32_t drawn=0;
  uint32_t now=millis();
  bool repaint=false;
  bool clear=false;
  for(Action action=nextButton();action!=NONE_KEY;action=nextButton()){
    banner=(action==SHOW_CLEAR || action==SHOW_DEMO)?action:NONE_KEY;
    repaint=true;
    if(action==CLEAR_KEY){
      if(demo) demoClearedAt=now-demoAt;
      else clear=true;
    }
    if(action==DEMO_KEY){demo=!demo;demoAt=now;demoClearedAt=0;}
    if(action!=STEP_KEY) continue;

    brightness=brightness%levels+1;
    applyLight();
    lightAt=now;
    showLight=repaint=true;
  }
  if(showLight && now-lightAt>=1800){
    showLight=false; repaint=true;
    if(storageReady && brightness!=savedLevel && prefs.putUChar("light",brightness)==1)
      savedLevel=brightness;
  }

  xSemaphoreTake(lockNav,portMAX_DELAY);
  if(clear){
    incoming.tg=incoming.vb=incoming.app=0;
    incoming.sender="";
    incoming.awaitingMissed=incoming.missed=false;
    repeats.reset();
    phoneDirty=true;
  }
  if(incoming.alert.flashing && millis()-incoming.alert.at>=4000){
    incoming.alert.flashing=false; phoneDirty=true;
  }
  if(phoneDirty){
    phone=incoming;
    phoneDirty=false; repaint=true;
    Serial.printf("BLE events: tg=%d vb=%d ring=%d bat=%d titleBytes=%u\n",
      phone.tg,phone.vb,phone.ring,phone.level,(unsigned)phone.track.length());
  }
  if(dirty){
    online=linked;
    if(!pending.active || pending.directions!=nav.directions || pending.iconCRC!=nav.iconCRC) held="";
    nav=pending;
    nav.title.trim();
    complete=parts==7 && iconId==nav.iconCRC;
    if(dataReady){
      lastData=now;
      if(nav.active && nav.title.length()){held=nav.title;lastValue=now;}
      Serial.printf("[%lu] BLE=%d active=%d next=[%s] remaining=[%s]\n",
        (unsigned long)now,online,nav.active,nav.title.c_str(),nav.distance.c_str());
    }
    dirty=dataReady=false;
    repaint=true;
  }
  xSemaphoreGive(lockNav);
  if(repaint || now-drawn>=(demo || phone.track.length()?45u:90u)){
    render(); drawn=now;
  }
}
