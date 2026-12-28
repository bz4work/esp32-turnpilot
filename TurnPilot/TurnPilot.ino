// TurnPilot ESP32 0.5.0 • based on retweakeverything/esp32-oled-maps-hud (MIT)
#include <ChronosESP32.h>
#include <Adafruit_ILI9341.h>
#include <SPI.h>
#include <atomic>
#include <Preferences.h>
#include "pins.h"
#include "hud.h"

void setup(){
  Serial.begin(115200);
  pinMode(TP_BOOT_PIN,INPUT_PULLUP);
  pinMode(AUX_PIN,INPUT_PULLUP);
  SPI.begin(LCD_SCK,-1,LCD_MOSI,LCD_CS);
  lcd.begin(SPI_HZ);
  lcd.setRotation(ROTATION);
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
