#pragma once
// Ignore a switch held during startup until it has been open for 35 ms.
// Once a press starts, that switch owns the gesture. Overlapping presses are
// ignored until both switches are released. BOOT is still a ROM strap at reset.
struct SwitchPair {
  struct Input {
    bool armed=false, timing=false;
    uint32_t opened=0;
    bool read(bool pressed,uint32_t now){
      if(armed) return pressed;
      if(pressed){timing=false;return false;}
      if(!timing){timing=true;opened=now;}
      if(now-opened>=35) armed=true;
      return false;
    }
  } boot,aux;
  uint8_t owner=0;
  bool waiting=false;
  uint32_t released=0;
  Action poll(bool physicalBoot,bool physicalAux,uint32_t now){
    bool b=boot.read(physicalBoot,now),a=aux.read(physicalAux,now);
    if(waiting){
      if(b||a) released=now;
      else if(now-released>=12) waiting=false;
      return NONE_KEY;
    }
    if(!owner && (b||a)) owner=b?1:2;
    if(!owner) return NONE_KEY;
    bool down=owner==1?b:a;
    Action result=gesture.poll(down,now,owner==1?12:22);
    if(!down && !gesture.stable && now-gesture.edge>=12){
      owner=0;
      if(a||b){waiting=true;released=now;}
    }
    return result;
  }
  BootButton gesture;
};
SwitchPair switches;
Action readButtons(){
  return switches.poll(digitalRead(TP_BOOT_PIN)==LOW,digitalRead(AUX_PIN)==LOW,millis());
}
