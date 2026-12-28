#pragma once
#include <cstring>

enum class SignalKyiv { None, Drone, Missile, Red, Clear };
struct KyivEvent {
  SignalKyiv kind=SignalKyiv::None;
  char time[6]{};
  uint32_t at=0;
  bool flashing=false;
};

inline void skipSpace(const char *&p){
  while(*p==' ' || *p=='\n' || *p=='\r' || *p=='\t' || *p==':') ++p;
}
inline bool consumeKyiv(const char *&p,const char *word){
  size_t n=strlen(word);
  if(strncmp(p,word,n)) return false;
  p+=n;
  skipSpace(p);
  return true;
}
// Chronos derives app from an icon and may split an HH:MM title at ':'.
// Match only the leading event template, never search arbitrary chat text.
inline bool parseKyiv(const Notification &n, KyivEvent &e){
  if(n.app!="Message" && n.app!="Київ Цифровий" && n.app!="Kyiv Digital") return false;
  String line=n.title==n.app || !n.title.length()?n.message:String(n.title+":"+n.message);
  const char *p=line.c_str();
  skipSpace(p);
  if(!consumeKyiv(p,"Київ Цифровий")) consumeKyiv(p,"Kyiv Digital");
  using K=SignalKyiv;
  K dot=consumeKyiv(p,"🟡")?K::Drone:consumeKyiv(p,"🔴")?K::Red:
        consumeKyiv(p,"🟢")?K::Clear:K::None;
  consumeKyiv(p,"\xef\xb8\x8f");
  if(strlen(p)<6 || p[0]<'0'||p[0]>'2'||p[1]<'0'||p[1]>'9'||
     (p[0]=='2' && p[1]>'3')||p[2]!=':'||p[3]<'0'||p[3]>'5'||
     p[4]<'0'||p[4]>'9'||p[5]!=' ') return false;
  memcpy(e.time,p,5);
  p+=5;
  skipSpace(p);
  if(consumeKyiv(p,"відбій тривоги")){
    if(dot!=K::Clear && (dot!=K::None || !consumeKyiv(p,"Небезпека тривала "))) return false;
    e.kind=K::Clear;
  }else if(consumeKyiv(p,"повітряна тривога")){
    if(dot==K::Clear) return false;
    if(consumeKyiv(p,"Ракетна загроза") && dot!=K::Drone) e.kind=K::Missile;
    else if(dot==K::Red) e.kind=K::Red;
    else if(dot==K::Drone || consumeKyiv(p,"Дронова атака на місто")) e.kind=K::Drone;
    else return false;
  }else return false;
  e.at=millis();
  e.flashing=true;
  return true;
}
