<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/images/TurnPilot-white.svg">
  <source media="(prefers-color-scheme: light)" srcset="docs/images/TurnPilot-dark.svg">
  <img src="docs/images/TurnPilot-dark.svg" alt="TurnPilot" width="100%">
</picture>

# TurnPilot ESP32 · v0.6

TurnPilot displays turn-by-turn Google Maps directions, calls, notifications and music on a 2.4-inch ILI9341 screen. Your Android phone handles GPS and routing. Chronos forwards updates over Bluetooth Low Energy. No separate GPS receiver, Wi-Fi connection or Google Maps API key is required.

> [!WARNING]
> **Keep your attention on the road.** Set up TurnPilot before you ride or drive. Pull over safely before adjusting the device or reading notifications. Always follow traffic signs and road conditions. Directions and alerts can be delayed, incomplete or wrong.
>
> **Build and use TurnPilot at your own risk.** Check the wiring, supply voltage and mounting before use. Keep the display and cables clear of your view, instruments and controls. To the extent permitted by applicable law, the author and contributors accept no liability for injury, loss or damage arising from assembly, wiring, installation, use or failure of this project.

[Download v0.6](https://github.com/bz4work/esp32-turnpilot/releases/tag/v0.6) · [Hardware](#hardware) · [Wiring](#wiring) · [Remote switch](#remote-button) · [Flash](#flash-the-firmware) · [Pair](#pair-with-chronos) · [Controls](#controls) · [Kyiv Digital](#kyiv-digital-alerts) · [Build](#build-from-source) · [Changelog](CHANGELOG.md)

## Hardware testing

The maintainer tested **v0.6 RC3 on an ESP32-S3 N16R8 DevKit with a 2.4-inch SPI ILI9341**. The final firmware uses the same code with the release candidate suffix turned off. The ESP32-C3 build passed compilation and simulator tests. Physical C3 testing is pending.

## What the display shows

![TurnPilot v0.6 idle screen, navigation, Telegram notification and incoming call](docs/images/interface.png)

*Simulated 320 × 240 frames from the v0.6 renderer. The interface is in Ukrainian. Directions and music metadata come from the phone.*

| Area | During navigation | When something changes |
| --- | --- | --- |
| Top | Bluetooth status, phone battery and separate Telegram and Viber counters | A sender or incoming caller appears for up to four seconds. A ringing handset stays visible if the phone keeps ringing. |
| Center | Maneuver icon, distance to the turn, remaining trip distance and duration, plus two lines of directions | A missing icon appears as a dash. A new maneuver replaces the previous one. |
| Bottom | Scrolling music metadata in white | The artist stays beside the title. Long lines scroll, and the title appears alone if the artist is unavailable. Brightness feedback temporarily uses this row. |

The Bluetooth symbol is white when connected and crossed out in red when disconnected. The battery and percentage turn red at **15% or below**. They stay hidden until Chronos sends a reading.

A turn arrow and distance are enough to use the display. The phone retains the full map, voice guidance and route controls.

## How it works

**Google Maps → Android notification → Chronos → BLE packets → TurnPilot → SPI display**

1. Google Maps updates an ongoing Android notification as you travel.
2. [Chronos by fbiego](https://play.google.com/store/apps/details?id=com.fbiego.chronos) is a companion app for watches and compatible BLE devices. With notification access, it reads the navigation information Android makes available and sends it to the paired device. This is why setup lives under **Watches**.
3. [ChronosESP32](https://github.com/fbiego/chronos-esp32) decodes the packets. Navigation text arrives separately from the 48 × 48 monochrome maneuver icon. TurnPilot waits for three matching icon chunks before drawing it.
4. The firmware renders a color frame and sends changed eight-row strips to the ILI9341 over SPI. The renderer uses a 38,400-byte indexed frame, a 5,120-byte RGB565 transfer strip and a small table of row signatures. Both builds use internal SRAM.

**Distance updates follow the phone.** TurnPilot does not estimate motion between packets. A tilde such as `~150 m` means the latest update omitted the distance and the display is briefly retaining a previous value for the same instruction. That value expires after three seconds. After 30 seconds without navigation data, turn guidance is hidden until the next update. This can happen on a long straight road.

## Hardware

**Already using Maps S3 on a DevKit N16R8?** Keep every existing display connection. Add a normally open switch between **GPIO5 and GND** if you want a remote control. Flash the S3 full image and select **TurnPilot** in Chronos. The idle display reads **TurnPilot v0.6**. The GitHub release tag is **v0.6**.

![ESP32-S3 DevKit and SPI ILI9341 with the S3 signal map](docs/images/hardware.png)

### Which ESP32 should I use?

Each build targets a 4 MB DIO flash layout at 80 MHz and uses no PSRAM. A 16 MB board works with the same 4 MB layout. Extra flash remains outside the firmware partitions. N16R8 means 16 MB flash and 8 MB PSRAM. The smaller **ESP32-S3-WROOM-1-N4** is sufficient for this firmware.

| Module or board | Image | Notes |
| --- | --- | --- |
| ESP32-S3 DevKitC-1 or equivalent N16R8 DevKit | S3 | Original display wiring. Confirm all GPIOs in the table are accessible. |
| ESP32-S3-WROOM-1 / 1U | S3 | N4, N8, N16 and Quad-flash R2/R8 versions including N16R8. Use a carrier or custom PCB. |
| ESP32-C3-DevKitM-1, ESP32-C3-MINI-1 / 1U | C3 | Choose 4 MB or larger, e.g. MINI-1-N4X. Use the C3 column. |
| ESP32-C3-WROOM-02 / 02U | C3 | N4 or H4 with 4 MB flash. Different pad numbers from C3-MINI. |

Check your board schematic for shared peripherals. Avoid Octal-flash variants, 2 MB boards and modules with conflicting pin use. Neither binary targets the original ESP32, S2, C6 or H2.

### Parts

- One board or module from the table, a suitable power supply and a USB data cable or programmer.
- One 2.4″ ILI9341 SPI TFT, 240 × 320 native, mounted horizontally. Touch and SD are unused.
- A PWM-capable backlight driver. The reference breakout already includes the Y1 transistor stage.
- Optional normally open momentary button and two wires. See the [remote circuit](#remote-button) for longer leads.
- An Android phone with Google Maps and Chronos.

## Wiring

Disconnect power first. These are **GPIO numbers**, not header positions or module pads. All logic is 3.3 V. Only SCK, MOSI, TFT reset and BOOT change between profiles.

| Function | ESP32-S3 | ESP32-C3 |
| --- | --- | --- |
| TFT VCC | 3V3 if supported | 3V3 if supported |
| GND | GND | GND |
| SCK / CLK, 20 MHz | GPIO12 | GPIO6 |
| SDI / MOSI / SDA | GPIO11 | GPIO3 |
| TFT CS | GPIO10 | GPIO10 |
| DC / RS / A0 | GPIO7 | GPIO7 |
| TFT RESET / RST | GPIO8 | GPIO1 |
| Backlight control, active high | GPIO4 | GPIO4 |
| SDO / MISO | Leave open | Leave open |
| External button, normally open | GPIO5 to GND | GPIO5 to GND |
| BOOT, active low | GPIO0 | GPIO9 |

Remove a fixed CS-to-ground strap before wiring GPIO10. Do not connect TFT reset to the board's EN. On the C3, GPIO11 and GPIO12 from the S3 map are unavailable on the listed modules. The chosen C3 wiring also avoids the GPIO2 and GPIO8 straps for display signals. Do not use external GPIO JTAG on the same pins as these peripherals.

> **Backlight wiring**  
> TurnPilot uses the stock backlight circuit found on many 2.4″ ILI9341 modules sold on AliExpress. On the reference board, GPIO4 sends a 20 kHz PWM signal through the onboard 1 kΩ resistor to the base of the Y1-marked transistor (typically an [SS8050](https://www.jscj-elec.com/pdf/6f1fd25e24a0de3e7f3974cfea176994.pdf)). The transistor switches the backlight current through the existing 3.9 Ω series resistor.
>
> Check your board before wiring. If it already has this circuit, connect GPIO4 directly to the LED/BL control input without adding a second resistor or transistor. Disconnect any fixed supply tied to that input first. On some boards LED/BL is a power input. Never power the backlight directly from a GPIO.

## Remote button

**Short wires:** solder a normally open, non-latching switch between **GPIO5 and GND**. Use two contacts that become connected only when pressed. On a four-leg tactile switch, check with a continuity meter. No jumper to BOOT is needed. Leaving the switch out is fine. The internal pull-up keeps GPIO5 high while idle.

**Longer cable or electrically noisy installation:** fit the following components at the controller end. The two wires running to the switch are signal and ground. The switch never needs a 5 V or vehicle supply.

![GPIO5 with a 4.7 kΩ pull-up to 3.3 V, a 100 nF capacitor to ground and a 330 Ω series resistor to the remote switch](docs/images/button.png)

- Connect 4.7 kΩ from GPIO5 to 3.3 V, and 100 nF ceramic from GPIO5 to GND.
- Connect GPIO5 through 330 Ω to the switch. Return its other contact to board GND. Twist the pair and route it away from ignition and power wiring.
- Internal pull-ups remain enabled. The remote input must stay stable for 22 ms on each edge. BOOT uses 12 ms. Each input must be open for 35 ms after startup before it can trigger.
- The first press owns the gesture until released. Release both before starting another. A held remote switch does not select the ROM bootloader. A held BOOT button at reset still can.

The filter reduces short spikes. It cannot reject a sustained short to ground or replace surge and ESD protection. Test the installed cable with the engine running while stationary.

### Bare modules and PCB design

A WROOM or MINI module has flash and an RF section, but still needs power regulation, decoupling, EN/reset and programming access. Provide regulated 3.3 V with at least 500 mA available to the module plus headroom for the display and backlight. Place local bypass capacitors and follow the module's reference schematic for EN timing, strapping and antenna clearance. Use the correct external antenna for U variants. Never feed a bare module directly from 5 V or 12 V.

**Physical module pad numbers** below are for PCB layout only. Match the official footprint, including all ground pads.

| Signal | S3-WROOM-1 / 1U | C3-MINI-1 / 1U | C3-WROOM-02 / 02U |
| --- | ---: | ---: | ---: |
| 3V3 | 2 | 3 | 1 |
| EN | 3 | 8 | 2 |
| External button | 5 | 19 | 4 |
| Backlight PWM | 4 | 18 | 3 |
| TFT SCK | 20 | 20 | 5 |
| TFT MOSI | 19 | 6 | 15 |
| TFT CS | 18 | 16 | 10 |
| TFT DC | 7 | 21 | 6 |
| TFT RESET | 12 | 13 | 17 |
| BOOT | 27 | 23 | 8 |

For a 3.3 V USB-UART adapter, cross TX and RX and share ground. UART0 TX/RX are GPIO43/44 on S3 and GPIO21/20 on C3. Bring out EN and BOOT for programming even if you use the remote switch. On C3 ensure GPIO8 is high when GPIO9 is low for download mode. On S3 keep GPIO46 low or floating for download mode.

Reference sheets: [S3-WROOM-1](https://documentation.espressif.com/esp32-s3-wroom-1_wroom-1u_datasheet_en.pdf) · [C3-MINI-1](https://documentation.espressif.com/esp32-c3-mini-1_datasheet_en.pdf) · [C3-WROOM-02](https://documentation.espressif.com/ESP32-C3-Wroom-02_datasheet_en.pdf) · [S3 hardware checklist](https://docs.espressif.com/projects/esp-hardware-design-guidelines/en/latest/esp32s3/schematic-checklist.html) · [C3 hardware checklist](https://docs.espressif.com/projects/esp-hardware-design-guidelines/en/latest/esp32c3/schematic-checklist.html)

## Flash the firmware

Grab **one** full binary from [TurnPilot ESP32 v0.6](https://github.com/bz4work/esp32-turnpilot/releases/tag/v0.6). Verify the chip family on the module shield first.

| Target | Full firmware | Address |
| --- | --- | --- |
| ESP32-S3 including N16R8 | `TurnPilot-v0.6-ESP32-S3-full.bin` | `0x0` |
| ESP32-C3 | `TurnPilot-v0.6-ESP32-C3-full.bin` | `0x0` |

**Back up anything important before erasing.** A full erase removes all previous firmware, settings and other data, including saved brightness. There is no app-only update for this release.

### Windows quick start with ESP_Flasher

1. Download [Jason2866 / ESP_Flasher](https://github.com/Jason2866/ESP_Flasher/releases). Extract the Windows ZIP and run the executable. No Python or Arduino IDE is needed.
2. Connect via USB-UART, close the serial monitor and choose the correct COM port. Click **Connect**.
3. Click **Browse** and select the full BIN for your chip. Check **Advanced → Erase flash**. The merged image starts at zero automatically.
4. Click **Flash ESP**, wait for success and press **RST** with BOOT released. Skip Improv WiFi. The idle screen should read **TurnPilot v0.6**.
5. If the connection fails, hold BOOT, tap RST and release BOOT. Retry at 115200 baud. On a bare module, pull EN low momentarily instead of tapping RST.

### PowerShell alternative

Run from the download folder. Replace `COM5` and select only the block for your chip. Compare the hashes with `SHA256SUMS.txt` before erasing.

```powershell
py -m pip install "esptool==4.8.1"
Get-FileHash .\TurnPilot-v0.6-*.bin -Algorithm SHA256
```

**ESP32-S3**

```powershell
py -m esptool --chip esp32s3 --port COM5 erase_flash
py -m esptool --chip esp32s3 --port COM5 write_flash 0x0 TurnPilot-v0.6-ESP32-S3-full.bin
```

**ESP32-C3**

```powershell
py -m esptool --chip esp32c3 --port COM5 erase_flash
py -m esptool --chip esp32c3 --port COM5 write_flash 0x0 TurnPilot-v0.6-ESP32-C3-full.bin
```

If your carrier has no auto-reset circuit, manually re-enter download mode between commands.

## Pair with Chronos

1. Install [Chronos on Google Play](https://play.google.com/store/apps/details?id=com.fbiego.chronos). Verify that the developer is **fbiego**.
2. Allow nearby device access. Review Android's notification access prompt before granting it. Enable navigation and select only the apps you want forwarded.
3. In Chronos, open **Watches → Watches → Pair New Devices → Search** and select **TurnPilot**. Pair from Chronos. Remove the previous Maps S3 entry and rescan if needed. Menu names may vary by app version.
4. Start actual navigation in Google Maps. A route preview alone does not start guidance. Check that the ongoing notification is present in the Android notification shade.
5. While stationary, lock the phone and verify that updates continue. If they stop, review background battery restrictions for Chronos and Maps.

## Controls

![The two BOOT prompts and a five-of-seven brightness indicator](docs/images/controls.png)

**Release BOOT or the remote button while the desired prompt is visible.** Holding through a prompt skips that action. You can wait until both prompts disappear to cancel.

| Either button | Display | Action on release |
| --- | --- | --- |
| Tap under 1 s | Brightness indicator | Advance one level. Level 7 wraps to 1. |
| Hold 2 to under 4 s | **Скинути лічильники?** (Clear counters?) | Clear both message counters and the missed-call indicator. In demo, clear simulated events only. |
| Hold 6 to under 8 s | **Demo** | Enter or exit the repeating 24-second demo. |
| Release during either gap or after 8 s | No prompt | Cancel without changing anything. |

Brightness uses 20 kHz PWM. The first boot starts at level 5 of 7. After 1.8 seconds without a further change the indicator closes and the firmware saves the level to NVS.

**RST / EN** restarts the board. To enter download mode manually, hold BOOT, press and release RST, then release BOOT. Make changes to wiring and settings while parked.

## Kyiv Digital alerts

TurnPilot reads forwarded notifications over BLE. It needs no API key or network connection of its own. Navigation stays visible during each alert.

### Set up forwarding on Android

1. In Chronos, open **Notification → Notification Icons** and enable **0x13 Weibo**.
2. In **Apps**, enable **Київ Цифровий** (Kyiv Digital).
3. Use the dropdown beside the app to assign **0x13 Weibo**. Reserve this icon for Kyiv Digital. No Weibo app or account is needed.
4. Allow alert notifications in Kyiv Digital and make sure Chronos has Android notification access.

TurnPilot checks the icon code first. A generic **Message** icon will not trigger this feature. The icon identifies a forwarding rule and cannot verify the Android sender.

### Test with Chronos

Select **Weibo** in the Chronos notification test. Paste one line at a time into **Your text here**, tap **Send** and wait at least four seconds. Send the all-clear last to remove the test dot.

```text
01:04 повітряна тривога: Дронова
01:05 повітряна тривога: Ракетна
01:06 відбій тривоги
```

![Simulated bottom rows showing three independent example alerts and the track after each banner](docs/images/kyiv.png)

Each pair shows the first four seconds and the music row afterwards. Times are copied from individual notifications, not a timeline.

| Notification | Four-second banner | After the banner |
| --- | --- | --- |
| Yellow | Time and Дронова атака | Yellow dot beside the track |
| Red | Time and Ракетна загроза when explicitly stated, otherwise Тривога | Red dot replaces the previous dot |
| All clear | Time and Відбій | No dot |

The dot remains visible even without music. Resetting message counters leaves it alone. A restart or BLE disconnect clears the local state. A missing dot does **not** establish that the city is safe. Always follow official alerts.

[The parser](TurnPilot/kyiv.h) expects a 24-hour time in `HH:MM` format and a Ukrainian heading. It handles mixed case, extra spaces, line breaks and times split between title and body. After **повітряна тривога** it looks for **дронова** or **ракетна**. The colon after the heading and the rest of the sentence are optional. A leading 🟡 or 🔴 can supply the level when the cause is missing. An all-clear requires the time and **відбій тривоги**, for example `01:06 відбій тривоги`. The green emoji and the duration of the alert are optional.

If a test fails, open the serial monitor at **115200 baud**. The `Kyiv 0x13` line reports the match result and byte counts without printing the message. For `match=0`, check the time and wording. If no line appears, check the BLE connection, forwarding permissions and icon assignment.

## Notifications and privacy

- **Telegram and Viber** count received events since connection or reset. Reading a message on the phone does not clear the counter. The firmware filters common summaries and checks the last 32 fingerprints for repeats within 15 seconds, or 1.5 seconds for empty bodies. Identical messages can merge and edited notifications can count again.
- **Sender names** come from the notification title when available. ChronosESP32 may infer a title from text before a colon. A chat title or part of a message can look like a name. Set `contactsOnly=true` in [hud.h](TurnPilot/hud.h) and rebuild to restrict displayed names to known contacts or `trustedNames`.
- **Calls** show the caller for up to four seconds, then an animated handset while ringing. When ringing stops, the handset disappears. A crossed handset requires a separate recognized missed-call label during ringing or within 60 seconds afterwards. Android may not forward this signal. A generic notification can also match it. The indicator is a best-effort hint.
- **Data access** extends beyond Maps when Android grants notification access. The firmware uses message bodies for filtering, and ChronosESP32 can retain notifications in RAM. TurnPilot does not render the message body field or log that field to UART. Navigation distances and event diagnostics are logged.

## Build from source

Open [TurnPilot/TurnPilot.ino](TurnPilot/TurnPilot.ino) in Arduino IDE with the other sketch files alongside it. Use **ESP32S3 Dev Module** or **ESP32C3 Dev Module** with the following settings.

| Setting | Value |
| --- | --- |
| ESP32 by Espressif Systems | 3.2.0 |
| Flash | 4 MB, DIO, 80 MHz |
| PSRAM | Disabled |
| Partition scheme | Default 4MB with SPIFFS |
| USB CDC On Boot | Disabled for USB-UART |

Install the following library versions with Arduino Library Manager or Arduino CLI.

```sh
arduino-cli lib install "ChronosESP32@1.9.1" "ESP32Time@2.0.6" "NimBLE-Arduino@2.3.6"
arduino-cli lib install "Adafruit GFX Library@2.0.1" "Adafruit BusIO@1.17.4" "Adafruit ILI9341@1.7.1"
```

[pins.h](TurnPilot/pins.h) selects the GPIO map at compile time. [buttons.h](TurnPilot/buttons.h) arbitrates both switches. [display.h](TurnPilot/display.h) packs two pixels per byte. [light.h](TurnPilot/light.h) handles PWM and button timing. [events.h](TurnPilot/events.h) filters notification events. [hud.h](TurnPilot/hud.h) handles BLE callbacks and rendering. [brand.h](TurnPilot/brand.h) sets the version and centers the 240 × 48 logo.

## Troubleshooting

| Symptom | First check |
| --- | --- |
| Flashing stalls at Connecting | Use the manual download sequence above. Try 115200 baud and a known USB data cable. |
| White screen, backlight on | Check CS, DC, RESET and ground. Try `SPI_HZ=10000000` with shorter wires. |
| Upside-down picture | Change `ROTATION` from 1 to 3 and rebuild. |
| Brightness works backwards | Verify the driver circuit, then set `BL_ACTIVE_HIGH=false` if it is active-low. |
| Connected, no directions | Check the Maps notification, Chronos navigation settings and Android background restrictions. |
| Sender is missing or counts differ | At 115200 baud, look for `nameShown=0`, `skip=repeat` and `skip=summary`. |
| Track title is empty | Switch tracks and check `titleBytes` in the UART log. The player must expose metadata to Chronos. |

See [hardware testing](#hardware-testing) for device results and [testing and release instructions](docs/RELEASING.md) for simulator checks.

## Contributors and credits

- **[bz4work](https://github.com/bz4work)** — hardware integration, feature requirements and prototype testing.
- **ChatGPT (OpenAI)** — AI contributor to firmware development, simulator tests, technical illustrations and documentation.
- [ritwip / retweakeverything](https://github.com/retweakeverything/esp32-oled-maps-hud) — original OLED HUD project that inspired this port.
- [fbiego](https://github.com/fbiego/chronos-esp32) — Chronos and the ChronosESP32 library.

The original project's [MIT notice](TurnPilot/LICENSE.txt), [DejaVu font terms](TurnPilot/Font-license.txt) and [third-party notices](licenses/) are included. TurnPilot is an independent project. Google Maps and Chronos are separate applications.
