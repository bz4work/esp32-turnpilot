// MapsS3 0.4.1 • based on retweakeverything/esp32-oled-maps-hud (MIT)
#include <ChronosESP32.h>
#include <Adafruit_ILI9341.h>
#include <SPI.h>
#include <atomic>
#include <Preferences.h>
constexpr int BL_PIN=4;
constexpr bool BL_ACTIVE_HIGH=true; // Y1 switch: HIGH turns on the backlight
constexpr int LCD_CS=10, LCD_DC=7, LCD_RST=8, LCD_SCK=12, LCD_MOSI=11;
constexpr int ROTATION=1; // 1 or 3
constexpr uint32_t SPI_HZ=20000000;
#include "hud.h"

void setup(){
  Serial.begin(115200);
  pinMode(0,INPUT_PULLUP);
  SPI.begin(LCD_SCK,-1,LCD_MOSI,LCD_CS);
  lcd.begin(SPI_HZ);
  lcd.setRotation(ROTATION);
  if(!screen.getBuffer()){
    lcd.fillScreen(ILI9341_RED);
    while(true) delay(500);
  }
  render();
  initLight();
  startButton();
  watch.setConfigurationCallback(receiveNav);
  watch.setConnectionCallback(connection);
  watch.setNotificationCallback(onMessage);
  watch.setRingerCallback(onRing);
  watch.begin();
}
void loop(){
  watch.loop();
  tick();
  delay(2);
}
