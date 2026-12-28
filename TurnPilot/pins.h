#pragma once
// GPIO numbers, not module pad numbers. Only the BOOT strap differs for the buttons.
constexpr int AUX_PIN=5, BL_PIN=4, LCD_CS=10, LCD_DC=7;
#if defined(CONFIG_IDF_TARGET_ESP32S3)
constexpr int TP_BOOT_PIN=0, LCD_SCK=12, LCD_MOSI=11, LCD_RST=8;
#elif defined(CONFIG_IDF_TARGET_ESP32C3)
constexpr int TP_BOOT_PIN=9, LCD_SCK=6, LCD_MOSI=3, LCD_RST=1;
#else
#error Select ESP32S3 Dev Module or ESP32C3 Dev Module.
#endif
constexpr bool BL_ACTIVE_HIGH=true;
constexpr int ROTATION=1;
constexpr uint32_t SPI_HZ=20000000;
constexpr int signals[]={AUX_PIN,BL_PIN,LCD_CS,LCD_DC,TP_BOOT_PIN,LCD_SCK,LCD_MOSI,LCD_RST};
constexpr bool distinctPins(){
  for(unsigned i=0;i<sizeof(signals)/sizeof(int);++i)
    for(unsigned j=0;j<i;++j) if(signals[i]==signals[j]) return false;
  return true;
}
static_assert(distinctPins(),"Duplicate GPIO assignment");
