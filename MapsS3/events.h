#pragma once
uint32_t lastEnd=0;
bool missedLabel(const String& s){
  const char* const labels[]={"Пропущений виклик","Пропущений дзвінок",
    "Пропущений голосовий виклик","Missed call","Missed voice call",
    "Пропущенный вызов","Пропущенный звонок"};
  for(auto label:labels) if(s==label) return true;
  return false;
}
bool countLabel(const String& s){
  const char *p=s.c_str();
  if(*p<'0' || *p>'9') return false;
  while(*p>='0' && *p<='9') ++p;
  while(*p==' ') ++p;
  const char* const flags[]={"повідомлен","нових повідомлен","нові повідомлен",
    "нове повідомлен","messages","new messages","новых сообщен","сообщен","новых уведомлен"};
  for(auto flag:flags) if(strncmp(p,flag,strlen(flag))==0) return true;
  return false;
}
bool summaryEvent(const Notification& n){
  if(countLabel(n.title)) return true;
  if(n.title.length() && n.title!=n.app) return false;
  const String& s=n.message;
  return countLabel(s) || s=="Checking for new messages" || s=="Перевірка нових повідомлень"
    || s=="Проверка новых сообщений" || s=="Connecting…" || s=="Connecting...";
}
// Only short-lived fingerprints in RAM. No message content or signature in Serial.
struct RepeatFilter{
  struct Entry {uint64_t tag; uint32_t when;};
  Entry entries[32]{};
  int size=0,cursor=0;
  void reset(){size=cursor=0;}
  bool seen(const Notification& n,uint32_t now){
    uint64_t tag=14695981039346656037ULL ^ n.icon;
    for(const String* part:{&n.title,&n.message}){
      for(const char* p=part->c_str();*p;p++){
        if(*p=='\r') continue;
        tag=(tag^(uint8_t)*p)*1099511628211ULL;
      }
      tag=(tag^0xff)*1099511628211ULL;
    }
    uint32_t window=n.message.length()?15000:1500;
    for(int i=0;i<size;i++)
      if(entries[i].tag==tag && now-entries[i].when<window) return true;
    entries[cursor]={tag,now};
    cursor=(cursor+1)%32;
    if(size<32) ++size;
    return false;
  }
} repeats;
