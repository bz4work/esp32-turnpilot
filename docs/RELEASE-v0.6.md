## TurnPilot ESP32 v0.6

The idle screen now shows the TurnPilot helmet logo, with **v0.6** and the connection prompt centered below it. The music row keeps the artist and title together instead of dropping the artist after four seconds. Long lines scroll, leaving space for the Kyiv Digital alert dot.

![TurnPilot v0.6 interface](https://raw.githubusercontent.com/bz4work/esp32-turnpilot/v0.6/docs/images/interface.png)

### Upgrading from v0.5

The wiring, BOOT and GPIO5 button functions, BLE name and Chronos settings are unchanged. The [README](https://github.com/bz4work/esp32-turnpilot/blob/v0.6/README.md) includes updated screenshots, setup instructions and safety precautions.

| Device | Full firmware |
| --- | --- |
| ESP32-S3, including N16R8 | `TurnPilot-v0.6-ESP32-S3-full.bin` |
| ESP32-C3 | `TurnPilot-v0.6-ESP32-C3-full.bin` |

Back up any data you need. A full erase removes saved settings, including brightness. On Windows, open [ESP_Flasher](https://github.com/Jason2866/ESP_Flasher/releases), select the port, connect and browse to the matching BIN. Enable **Advanced → Erase flash**, then click **Flash ESP**. Each full image starts at **0x0**.

The sketch ZIP includes the Arduino sources and notices. Use `SHA256SUMS.txt` to verify the downloads.

### Testing

The maintainer tested RC3 on an ESP32-S3 N16R8 DevKit with a 2.4-inch SPI ILI9341. The final build removes the RC suffix. Both targets compiled and passed host simulations. The ESP32-C3 still needs a hardware test.
