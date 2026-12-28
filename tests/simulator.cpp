#include <bits/stdc++.h>
using namespace std;
struct String:string{
 using string::string;
 String(string s):string(s){}
 String(int n):string(to_string(n)){}
 void trim(){while(size()&&back()==' ')pop_back();while(size()&&front()==' ')erase(begin());}
 String substring(int a,int b=99999){return substr(a,b-a);}
};
uint32_t tm1=0;
#if !defined(CONFIG_IDF_TARGET_ESP32C3) && !defined(CONFIG_IDF_TARGET_ESP32S3)
#define CONFIG_IDF_TARGET_ESP32S3
#endif
#include "../TurnPilot/pins.h"
int pin=1,auxPin=1;
int digitalRead(int gpio){assert(gpio==TP_BOOT_PIN||gpio==AUX_PIN);return gpio==TP_BOOT_PIN?pin:auxPin;}
uint32_t millis(){return tm1;}
enum Config{CF_PBAT,CF_MUSIC,CF_NAV_ICON,CF_NAV_DATA};
struct Navigation{bool active=false,hasIcon=false; String title,directions,distance,duration;uint32_t iconCRC=0;uint8_t icon[288]={};};
struct Notification{int icon;String title,app,message;};
struct ChronosESP32{
 ChronosESP32(const char*){}
 String name="Ірина",title,artist;
 int getContactCount(){return 1;}
 ChronosESP32& getContact(int){return *this;}
 ChronosESP32& getMusicInfo(){return *this;}
 Navigation getNavigation(){return {};}
};
struct GFXcanvas16{
 GFXcanvas16(int,int){}
 uint16_t buf[240][320];
 auto getBuffer(){return buf;}
 void drawPixel(int x,int y,int c){if(x>=0&&y>=0&&x<320&&y<240)buf[y][x]=c;}
 void fillRect(int x,int y,int w,int h,int c){for(int j=0;j<h;j++)for(int i=0;i<w;i++)drawPixel(x+i,y+j,c);}
 void drawRect(int x,int y,int w,int h,int c){fillRect(x,y,w,1,c);fillRect(x,y+h-1,w,1,c);fillRect(x,y,1,h,c);fillRect(x+w-1,y,1,h,c);}
 void fillScreen(int c){fillRect(0,0,320,240,c);}
 void fillCircle(int x,int y,int r,int c){for(int i=-r;i<=r;i++)for(int j=-r;j<=r;j++)if(i*i+j*j<=r*r)drawPixel(x+i,y+j,c);}
 void fillRoundRect(int x,int y,int w,int h,int r,int c){fillRect(x+r,y,w-2*r,h,c);fillRect(x,y+r,w,h-2*r,c);for(int i:{x+r,x+w-r-1})for(int j:{y+r,y+h-r-1})fillCircle(i,j,r,c);}
 void drawLine(int x,int y,int a,int b,int c){for(int k=0;k<=100;k++)drawPixel(x+(a-x)*k/100,y+(b-y)*k/100,c);}
 void fillTriangle(int x,int y,int a,int b,int u,int v,int c){for(int k=0;k<=100;k++)drawLine(x+(a-x)*k/100,y+(b-y)*k/100,u,v,c);}
 void save(int n){ofstream f(to_string(n)+".ppm");f<<"P6\n320 240\n255\n";for(auto&r:buf)for(int c:r){f.put(c>>8&248);f.put(c>>3&252);f.put(c<<3&248);}}
};
struct Adafruit_ILI9341{Adafruit_ILI9341(int,int,int){}void drawRGBBitmap(...){}};struct Log{void printf(...){}} Serial;
using SemaphoreHandle_t=int;
int LOW=0,CS_CONTACTS_SIZE=255,portMAX_DELAY;
int xSemaphoreCreateMutex(){return 0;}
void xSemaphoreTake(int,int){}
void xSemaphoreGive(int){}
constexpr int OUTPUT=1,HIGH=1;

int duty=-1,writes=0;
struct Preferences{
 int val=5;
 bool begin(const char*,bool){return true;}
 int getUChar(const char*,int){return val;}
 int putUChar(const char*,int b){writes++;val=b;return 1;}
};
bool ledcAttach(int p,int f,int r){return p==4&&f==20000&&r==8;}
bool ledcWrite(int p,int d){duty=d;return p==4;}
void ledcDetach(int){}
void pinMode(int,int){}
void digitalWrite(int,int){}
#include  "../TurnPilot/hud.h"
void step(int ms,int state){pin=state;tm1+=ms;tick();}
void click(int duration){step(100,0);step(30,0);step(duration-30,1);step(30,1);}
void beginHold(){step(40,0);step(15,0);}
void releaseNow(int ms=0){step(ms,1);step(15,1);}
void holdFor(int t){
 beginHold();
 int prev=15;
 for(int k:{2000,4000,6000,8000})if(k<t){step(k-prev,0);prev=k;}
 releaseNow(t-prev);
 assert(displayed.load()==NONE_KEY);
}
void remote(int ms,int level){
  auxPin=level;step(ms,1);
}
void checkSwitches(){
  // A grounded auxiliary input during reset must not become a long press.
  remote(0,0);remote(40,0);remote(8300,0);remote(30,1);remote(50,1);
  assert(!demo && brightness==5 && banner==NONE_KEY);
  // Short noise and bounce on both edges.
  remote(40,0);remote(18,1);remote(40,1);assert(brightness==5);
  remote(40,0);remote(6,1);remote(6,0);remote(24,0);
  remote(35,1);remote(6,0);remote(5,1);remote(24,1);
  assert(brightness==6);
  // BOOT joining a remote press must not start a second action.
  remote(60,0);remote(25,0);step(30,0);auxPin=1;step(10,0);step(26,0);
  assert(brightness==7);
  step(30,1);step(30,1);assert(brightness==7);
  onMessage({TG,"Tom","Telegram","test"});
  remote(60,0);remote(25,0);remote(2000,0);
  assert(banner==SHOW_CLEAR && phone.tg);
  remote(300,1);remote(25,1);assert(!phone.tg&&!demo);
  for(int k=0;k<2;k++){
    remote(60,0);remote(25,0);remote(2000,0);remote(2000,0);remote(2000,0);
    assert(banner==SHOW_DEMO);
    remote(300,1);remote(25,1);assert(demo==(k==0));
  }
  remote(60,0);remote(25,0);remote(8100,0);remote(80,1);remote(30,1);
  assert(!demo&&brightness==7);
  for(int k=0;k<5;k++)click(70);
  assert(brightness==5);step(1900,1);
}
int main(){
 connection(true);tick();initLight();checkSwitches();
 for(int i=0;i<14;i++){click(60);assert(brightness==(5+i)%7+1);}
 step(1900,1);assert(!showLight);
 onMessage({TG,"Олена","Telegram","a"});
 onMessage({VB,"Віра","Viber","b"}); tick();
 onRing("Caller",true);tick();assert(phone.ring);step(4500,1);assert(phone.ring);
 onRing("",false);tick();assert(!phone.ring&&!phone.missed);
 render();for(int x=214;x<242;x++)for(int y=5;y<31;y++)assert(screen.buf[y][x]!=green);
 onMessage({3,"Пропущений виклик","Message","number"});tick();assert(phone.missed);
 for(int t:{1000,1900,4000,5100,5999,8000,14000}){
  holdFor(t);assert(!demo&&phone.missed&&phone.tg&&phone.vb&&brightness==5);
 }
 beginHold();step(1985,0);assert(displayed.load()==SHOW_CLEAR);screen.save(11);
 step(2000,0);assert(displayed.load()==NONE_KEY&&phone.tg);
 step(2000,0);assert(displayed.load()==SHOW_DEMO&&!demo);screen.save(12);
 step(2000,0);assert(displayed.load()==NONE_KEY&&!demo);step(14000,0);releaseNow();assert(!demo&&phone.missed);
 holdFor(6250);assert(demo&&phone.tg&&phone.vb&&phone.missed);
 holdFor(2500);assert(demo&&phone.tg&&phone.missed);
 holdFor(7999);assert(!demo&&phone.tg&&phone.missed);
 holdFor(3999);assert(!phone.missed&&!phone.tg&&!phone.vb);
 onRing("Caller",true);onRing("",false);step(61000,1);
 onMessage({3,"Missed call","Message",""});tick();assert(!phone.missed);
 onRing("Caller",true);onMessage({3,"Missed call","Message",""});onRing("",false);tick();assert(phone.missed);render();screen.save(13);
 tm1=0xffffff00;holdFor(2230);assert(!phone.missed);
 connection(false);tick();render();screen.save(14);
 connection(true);tick();demo=true;demoAt=0;demoClearedAt=0;showLight=false;int frame=20;
 for(int ms:{600,7200,15600,17200,21000}){tm1=ms;render();screen.save(frame++);}
 showLight=true;brightness=5;tm1=4900;render();screen.save(25);
 demo=false;showLight=false;tm1=30000;
 incoming.track="Дорога додому";
 KyivEvent tmp;
 auto checkKyiv=[](String text,SignalKyiv kind){
   KyivEvent parsed;
   auto i=text.find(':');
   Notification n{0x13,text.substr(0,i),"Weibo",text.substr(i+1)};
   assert(parseKyiv(n,parsed)==(kind!=SignalKyiv::None));
   assert(parsed.kind==kind);
   if(kind!=SignalKyiv::None) assert(text.substr(0,5)==parsed.time);
 };
 using K=SignalKyiv;
 checkKyiv("01:05 повітряна тривога: Ракетна",K::Missile);
 checkKyiv("01:04 повітряна тривога: Дронова",K::Drone);
 checkKyiv("01:06 відбій тривоги",K::Clear);
 checkKyiv("01:05 ПОВІТРЯНА ТРИВОГА: загроза РАКЕТНА!",K::Missile);
 checkKyiv("01:04 ПоВіТрЯнА   триВОга\nДрОнОвА атака",K::Drone);
 checkKyiv("01:06 ВІДБІЙ ТРИВОГИ",K::Clear);
 checkKyiv("01:06 відбій тривоги: Небезпека тривала 41 хвилину.",K::Clear);
 checkKyiv("01:04 повітряна тривога: протидронова",K::None);
 checkKyiv("01:04 Дронова атака на місто",K::None);
 checkKyiv("01:04 повітряна тривога: навчання",K::None);
 assert(!parseKyiv({3,"🔴 19","Message","40 повітряна тривога: Ракетна загроза в місті."},tmp));
 assert(parseKyiv({0x13,"Weibo","Weibo","🟢 17:40 відбій тривоги"},tmp));
 assert(parseKyiv({0x13,"🔴 19","Weibo","40 повітряна тривога: Ракетна загроза в місті."},tmp));
 assert(!parseKyiv({TG,"🔴 19:40 повітряна тривога","Telegram","Ракетна загроза в місті."},tmp));
 assert(!parseKyiv({0x13,"Київ Цифровий","Weibo","Новини міста"},tmp));
 assert(!parseKyiv({0x13,"🟢 25","Weibo","59 відбій тривоги"},tmp));
 onMessage({0x13,"🟡 16","Weibo","59 повітряна тривога: Дронова атака на місто."});
 tick();render();assert(screen.buf[221][21]==0xffe0);screen.save(31);
 assert(!strcmp(phone.alert.time,"16:59"));
 tm1+=4000;tick();render();screen.save(32);assert(screen.buf[221][21]==0xffe0);
 onMessage({0x13,"Київ Цифровий","Weibo","🔴 19:40 повітряна тривога\nРакетна загроза в місті."});
 tick();render();assert(screen.buf[221][21]==0xf800);screen.save(33);
 assert(phone.alert.kind==SignalKyiv::Missile);
 assert(widthOf("19:40 Ракетна загроза")<=270);
 assert(widthOf("19:40 Тривога")<=270);
 holdFor(2500);assert(phone.alert.kind==SignalKyiv::Missile);
 tm1+=6000;tick();render();screen.save(34);
 onMessage({0x13,"🟢 17","Weibo","40 відбій тривоги: Небезпека тривала 41 хвилину."});
 tick();render();assert(screen.buf[221][21]==green);screen.save(35);
 tm1+=3999;tick();render();assert(screen.buf[221][21]==green);
 tm1++;tick();render();assert(screen.buf[221][21]==panel);screen.save(36);
 assert(parseKyiv({0x13,"16","Weibo","59 повітряна тривога: Дронова атака на місто."},tmp));
 puts("PASS");
}
