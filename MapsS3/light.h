#pragma once
// PWM duty, not measured optical brightness. Keep the first level visible.
constexpr uint8_t duties[]={8,18,36,64,102,161,255};
constexpr uint8_t levels=sizeof(duties);
Preferences prefs;
bool pwmReady=false,storageReady=false;
uint8_t brightness=5,savedLevel=5;
bool showLight=false;
uint32_t lightAt=0;
void applyLight(){
  uint8_t duty=duties[brightness-1];
  if(pwmReady && ledcWrite(BL_PIN,BL_ACTIVE_HIGH?duty:255-duty)) return;
  if(pwmReady) ledcDetach(BL_PIN);
  pwmReady=false;
  pinMode(BL_PIN,OUTPUT);
  digitalWrite(BL_PIN,BL_ACTIVE_HIGH?HIGH:LOW);
  Serial.printf("PWM error, full backlight\n");
}
void initLight(){
  storageReady=prefs.begin("maps-s3",false);
  if(storageReady) brightness=prefs.getUChar("light",5);
  if(!brightness || brightness>levels) brightness=5;
  savedLevel=brightness;
  pwmReady=ledcAttach(BL_PIN,20000,8);
  applyLight();
}
void lightBar(){
  screen.fillRoundRect(6,197,308,42,9,0x19ed);
  if(!pwmReady){label("Помилка PWM",160,218,296,1,amber);return;}
  label("Яскравість",75,218,132,1,white);
  for(int i=0;i<levels;i++)
    screen.fillRoundRect(146+i*16,209,12,18,3,i<brightness?amber:0x432f);
  label(String(brightness)+"/7",282,218,50,1,white);
}
enum Action : uint8_t { NONE_KEY, STEP_KEY, CLEAR_KEY, DEMO_KEY, SHOW_CLEAR, SHOW_DEMO, HIDE_KEY };
Action banner=NONE_KEY;
std::atomic<Action> displayed{NONE_KEY};
struct BootButton {
  bool raw=false,stable=false,expired=false;
  uint32_t edge=0,start=0;
  Action phase=NONE_KEY,atRelease=NONE_KEY;
  Action poll(bool down,uint32_t now){
    if(down!=raw){
      raw=down; edge=now;
      // Sample the visible selection at the release edge, before debouncing.
      if(!down) atRelease=displayed.load();
    }
    if(stable!=raw && now-edge>=12){
      stable=raw;
      if(stable){
        start=edge; expired=false; phase=NONE_KEY;
      }else{
        uint32_t held=edge-start;
        Action previous=phase;
        phase=NONE_KEY;
        if(!expired && held<1000) return STEP_KEY;
        if(!expired && held>=2000 && held<4000 && atRelease==SHOW_CLEAR && previous==SHOW_CLEAR) return CLEAR_KEY;
        if(!expired && held>=6000 && held<8000 && atRelease==SHOW_DEMO && previous==SHOW_DEMO) return DEMO_KEY;
        return HIDE_KEY;
      }
    }
    if(!stable || !raw || expired) return NONE_KEY;
    uint32_t elapsed=now-start;
    if(elapsed>=8000) expired=true;
    Action target=elapsed>=2000 && elapsed<4000 ? SHOW_CLEAR :
                  elapsed>=6000 && elapsed<8000 ? SHOW_DEMO : NONE_KEY;
    if(target==phase) return NONE_KEY;
    phase=target;
    return phase==NONE_KEY?HIDE_KEY:phase;
  }
} bootButton;

// Poll independently of SPI transfers and Chronos. The UI owns all PWM and NVS writes.
#ifndef HUD_HOST
QueueHandle_t buttonEvents=nullptr;
bool buttonRunning=false;
void buttonWorker(void*){
  for(;;){
    Action event=bootButton.poll(digitalRead(0)==LOW,millis());
    if(event!=NONE_KEY) xQueueSend(buttonEvents,&event,portMAX_DELAY);
    vTaskDelay(max<TickType_t>(1,pdMS_TO_TICKS(3)));
  }
}
void startButton(){
  buttonEvents=xQueueCreate(24,sizeof(Action));
  buttonRunning=buttonEvents && xTaskCreate(buttonWorker,"bootKey",3072,nullptr,3,nullptr)==pdPASS;
}
Action nextButton(){
  if(!buttonRunning) return bootButton.poll(digitalRead(0)==LOW,millis());
  Action a;
  return xQueueReceive(buttonEvents,&a,0)==pdTRUE?a:NONE_KEY;
}
#else
Action nextButton(){return bootButton.poll(digitalRead(0)==LOW,millis());}
#endif
