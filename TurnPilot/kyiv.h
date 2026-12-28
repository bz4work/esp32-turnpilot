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
// Arduino String::toLowerCase does not fold Ukrainian UTF-8 letters.
// Ukrainian uppercase and lowercase letters occupy two bytes each.
inline void normalizeKyiv(String &s){
  size_t w=0;
  for(size_t i=0;i<s.length();++i){
    unsigned char c=s[i], b=i+1<s.length()?s[i+1]:0;
    if(c==0xd0 && b>=0x80 && b<=0xaf){
      unsigned cp=0x400+b-0x80;
      cp+=cp<0x410?0x50:0x20;
      s[w++]=char(0xc0|(cp>>6));
      s[w++]=char(0x80|(cp&63));
      ++i;continue;
    }
    if(c==0xd2 && b==0x90){s[w++]=char(c);s[w++]=char(0x91);++i;continue;}
    if(c==0xc2 && b==0xa0){c=' ';++i;}
    if(c==' ' || c=='\t' || c=='\n' || c=='\r'){
      if(!w || s[w-1]==' ') continue;
      c=' ';
    }
    if(c>='A' && c<='Z') c+=32;
    s[w++]=char(c);
  }
  while(w<s.length()) s[w++]=' ';
}
inline bool kyivWord(const char *s,const char *word){
  const size_t len=strlen(word);
  for(const char *q=s;(q=strstr(q,word));q+=len){
    if((q==s || (unsigned char)q[-1]<128) && (unsigned char)q[len]<128) return true;
  }
  return false;
}
// Chronos derives app from an icon and may split an HH:MM title at ':'.
// Match only the leading event template, never search arbitrary chat text.
inline bool parseKyiv(const Notification &n, KyivEvent &e){
  if(n.icon!=0x13) return false;
  String line=n.title==n.app || !n.title.length()?n.message:String(n.title+":"+n.message);
  normalizeKyiv(line);
  const char *p=line.c_str();
  skipSpace(p);
  if(!consumeKyiv(p,"київ цифровий")) consumeKyiv(p,"kyiv digital");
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
    if(dot!=K::Clear && dot!=K::None) return false;
    e.kind=K::Clear;
  }else if(consumeKyiv(p,"повітряна тривога")){
    if(dot==K::Clear) return false;
    bool missile=kyivWord(p,"ракетна"), drone=kyivWord(p,"дронова");
    if(missile && drone && dot==K::None) return false;
    if(missile && dot!=K::Drone) e.kind=K::Missile;
    else if(dot==K::Red) e.kind=K::Red;
    else if(dot==K::Drone || drone) e.kind=K::Drone;
    else return false;
  }else return false;
  e.at=millis();
  e.flashing=true;
  return true;
}
