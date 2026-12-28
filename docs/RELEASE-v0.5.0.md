## TurnPilot ESP32 v0.5.0

Maps S3 is now **TurnPilot**. The idle screen reads **TurnPilot v0.5**. Select **TurnPilot** in Chronos after flashing.

### What's new

- Forward Kyiv Digital alerts through **0x13 Weibo** in Chronos. The parser accepts short Ukrainian keywords in any case, with or without emoji. A four-second banner shows the time and event. A yellow or red dot stays beside the music title until an all-clear, disconnect or restart.
- Optional normally open remote button between GPIO5 and GND. It mirrors BOOT during normal operation without sharing the boot strap.
- Internal pull-ups, individual debounce intervals, startup lockout and overlapping press protection.
- ESP32-S3 keeps the original display wiring. ESP32-C3 gets a separate pin profile and full firmware image.
- The indexed display buffer runs in internal SRAM. Both builds use a 4 MB flash layout without PSRAM.

### Enable Kyiv Digital alerts

In Chronos, open **Notification → Notification Icons** and check **0x13 Weibo**. Under **Apps**, enable **Київ Цифровий** and select **Weibo** beside it. Use the [three test messages](https://github.com/bz4work/esp32-turnpilot/blob/v0.5.0/README.md#test-with-chronos) to check the setup. TurnPilot has no alert API or history sync. A missing dot does not indicate safety. Follow official notifications.

### Install one full image

| Chip | Download |
| --- | --- |
| ESP32-S3 including N16R8 | `TurnPilot-v0.5.0-ESP32-S3-full.bin` |
| ESP32-C3 | `TurnPilot-v0.5.0-ESP32-C3-full.bin` |

Back up the device first. This release changes the partition table. Use a **full erase** and flash the matching merged image at **0x0**. Saved brightness and other previous data will be lost. There is no app-only BIN.

On Windows, open [ESP_Flasher](https://github.com/Jason2866/ESP_Flasher/releases). Select the USB-UART port, choose **Connect → Browse**, select the correct full BIN, enable **Advanced → Erase flash** and click **Flash ESP**.

See the [wiring guide](https://github.com/bz4work/esp32-turnpilot/blob/v0.5.0/README.md#wiring) and [remote switch diagram](https://github.com/bz4work/esp32-turnpilot/blob/v0.5.0/README.md#remote-button). The sketch ZIP contains the Arduino project and notices. GitHub's automatic source archive includes the full repository.

**Validation** — both builds passed host simulations. A real all-clear was received on ESP32-S3 during development. Live yellow and red notifications, ESP32-C3 hardware and remote wiring under electrical interference still need testing.
