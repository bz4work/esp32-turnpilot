# Maps S3

**Turn-by-turn Google Maps directions on a 2.4-inch ESP32-S3 display.**

Maps S3 shows the next turn, distance and street name while your Android phone handles GPS and routing. The display connects over Bluetooth Low Energy (BLE) through Chronos. It needs no separate GPS receiver, Wi-Fi connection or Google Maps API key.

![Maps S3 showing a turn, a Telegram sender and an incoming call](docs/images/interface.png)

*Firmware v0.4.1 · ESP32-S3 N16R8 · ILI9341 · 320 × 240 landscape.* These are simulated frames from the firmware renderer. The built-in interface is in Ukrainian. Route text comes from your phone.

[Hardware](#hardware) · [Wiring](#wiring) · [Flash](#flash-the-firmware) · [Pair](#pair-with-chronos) · [Controls](#controls) · [Build](#build-from-source) · [Changelog](CHANGELOG.md)

## What the display shows

| Area | During navigation | When something changes |
| --- | --- | --- |
| Top | Bluetooth status, phone battery and separate Telegram and Viber counters | A sender or incoming caller appears for up to four seconds. A ringing handset stays visible if the phone keeps ringing. |
| Center | Maneuver icon, distance to the turn, remaining trip distance and duration, plus two lines of directions | A missing icon appears as a dash. A new maneuver replaces the previous one. |
| Bottom | Current track title in white, with scrolling for long titles | Artist and title appear together for four seconds when available. Brightness feedback temporarily uses this row. |

The Bluetooth symbol is white when connected and crossed out in red when disconnected. The battery and percentage turn red at **15% or below**. They stay hidden until Chronos sends a reading.

A turn arrow and distance are enough to use the display. The phone retains the full map, voice guidance and route controls.

## How it works

**Google Maps → Android notification → Chronos → BLE packets → Maps S3 → SPI display**

1. Google Maps updates an ongoing Android notification as you travel.
2. [Chronos by fbiego](https://play.google.com/store/apps/details?id=com.fbiego.chronos) is a companion app for watches and compatible BLE devices. With notification access, it reads the navigation information Android makes available and sends it to the paired device. This is why setup lives under **Watches**.
3. [ChronosESP32](https://github.com/fbiego/chronos-esp32) decodes the packets. Navigation text arrives separately from the 48 × 48 monochrome maneuver icon. Maps S3 waits for three matching icon chunks before drawing it.
4. The firmware renders a color frame and sends changed eight-row strips to the ILI9341 over SPI. If a comparison buffer cannot be allocated in PSRAM, it sends the whole frame.

**Distance updates follow the phone.** Maps S3 does not estimate motion between packets. A tilde such as `~150 m` means the latest update omitted the distance and the display is briefly retaining a previous value for the same instruction. That value expires after three seconds. After 30 seconds without navigation data, turn guidance is hidden until the next update. This can happen on a long straight road.

## Hardware

![ESP32-S3 DevKit and ILI9341 module with a signal-by-signal connection guide](docs/images/hardware.png)

*Illustrated modules. Match the printed signal names on your boards. Connector positions vary.*

| Qty | Part | What to check |
| ---: | --- | --- |
| 1 | ESP32-S3 DevKit N16R8, USB-C | 16 MB flash, 8 MB OPI PSRAM, BOOT and EN/RST buttons |
| 1 | 2.4″ ILI9341 TFT, SPI | 240 × 320 native resolution, mounted horizontally. Touch and SD are optional and unused. |
| 1 | Backlight control circuit | The reference build uses a Y1-marked transistor, a 1 kΩ input resistor and 3.9 Ω in the LED current path. Check what is already fitted. |
| 1 set | Hookup wires and USB data cable | Keep the SPI wires short. Use a cable that supports flashing. |
| 1 | Android phone | Google Maps, Chronos and Bluetooth enabled |

## Wiring

Disconnect power before wiring. **GPIO numbers refer to ESP32 signals**, not connector positions. All logic signals use 3.3 V.

| ILI9341 pin | ESP32-S3 | Function |
| --- | --- | --- |
| VCC | 3V3 if supported by the module | Check the breakout's supply requirements first |
| GND | GND | Common ground |
| SCK / CLK | GPIO12 | SPI clock, 20 MHz |
| SDI / MOSI / SDA | GPIO11 | SPI data to display |
| CS / TFT_CS | GPIO10 | Chip select. Remove any direct CS-to-ground strap first. |
| DC / RS / A0 | GPIO7 | Data or command select |
| RESET / RST | GPIO8 | TFT reset, separate from the DevKit EN button |
| Backlight control | GPIO4 through the 1 kΩ input resistor | Active-high PWM to the Y1 transistor stage |
| SDO / MISO | Leave open | Display reads are unused |

> **Backlight wiring**  
> GPIO4 drives the transistor input. Never power the LED string from a GPIO. A pin marked LED or BL may be a power input on some modules. Confirm the circuit before connecting it. Keep the existing 3.9 Ω resistor in the reference LED path and avoid duplicating onboard parts. Disconnect any fixed supply tied to the control input before driving it from GPIO4.

## Flash the firmware

Open **Releases → Maps S3 v0.4.1 → Assets** on GitHub. Download **one** binary for your board and the checksum file. The two binaries use different addresses.

| Situation | File | Flash address |
| --- | --- | --- |
| First installation, different firmware or unknown layout | `MapsS3-v0.4.1-full.bin` | **`0x0`** |
| Upgrade from the stock Maps S3 v0.3 or v0.4 full image, using app0 | `MapsS3-v0.4.1-app.bin` | **`0x10000`** |

The full image replaces the bootloader, partition table, NVS settings and application. Back up any existing firmware first. The app-only update preserves brightness in NVS on the supported layout. Do not erase flash before that update.

### Windows quick start with ESP_Flasher

Use [Jason2866 / ESP_Flasher](https://github.com/Jason2866/ESP_Flasher/releases) for a **full installation** on Windows. The standalone app needs no Arduino IDE or Python installation. These steps follow [ESP_Flasher v4.9.0](https://github.com/Jason2866/ESP_Flasher/releases/tag/v4.9.0).

> **Select only `MapsS3-v0.4.1-full.bin` in ESP_Flasher.** The flasher detects the merged image and writes it at `0x0` automatically. Its separate handling of application binaries assumes a different partition layout. To keep saved brightness, use the [app-only PowerShell update](#windows-powershell) instead.

1. Download `ESP-Flasher-Windows.zip` for an Intel or AMD PC, or `ESP-Flasher-Windows-arm.zip` for Windows on ARM. Extract the ZIP and run the included executable.
2. Connect the DevKit to its **USB-UART** port using a data cable. Close any serial monitor using that port.
3. Choose the board's COM port under **Serial Port** and click **Connect**. If the port is missing, enable **Advanced** and refresh the port list.
4. Click **Browse** next to **Select Firmware**. Choose `MapsS3-v0.4.1-full.bin` from the Maps S3 release. Leave the baud rate at its default for the first attempt.
5. Before writing, open **Advanced** and check **Erase flash**. In v4.9.0 the default is a whole-chip erase, including when Advanced is hidden. Back up anything important first. To skip the whole-chip erase, leave Advanced open and clear the checkbox. **The full image still overwrites NVS**, including saved brightness.
6. Click **Flash ESP** and leave the cable connected until the success message appears. If the board does not restart, press **RST** with BOOT released.
7. Confirm **Maps S3 v0.4.1** appears. Skip Improv WiFi setup. Maps S3 uses Bluetooth. [Pair with Chronos](#pair-with-chronos) or [try the demo](#controls).

If connecting fails, hold BOOT, press and release RST, then release BOOT. Retry flashing. Check the selected COM port again if Windows reassigns it.

### Windows PowerShell

Use this method for an **app-only upgrade**, a flash backup or a full installation from the command line.

Connect the USB-UART port, close the serial monitor and replace `COM5` with your port. Run these commands from the download folder.

```powershell
py -m pip install "esptool==4.8.1"
Get-FileHash .\MapsS3-v0.4.1-*.bin -Algorithm SHA256
```

Compare the result with `SHA256SUMS.txt`. To back up the entire 16 MB flash, use a new output filename.

```powershell
py -m esptool --chip esp32s3 --port COM5 read_flash 0x0 0x1000000 backup-before-maps.bin
```

**First installation**

```powershell
py -m esptool --chip esp32s3 --port COM5 --baud 460800 write_flash 0x0 MapsS3-v0.4.1-full.bin
```

**App-only upgrade from stock v0.3 or v0.4**

```powershell
py -m esptool --chip esp32s3 --port COM5 --baud 460800 write_flash 0x10000 MapsS3-v0.4.1-app.bin
```

Press **RST** with BOOT released. The idle screen should show **Maps S3 v0.4.1**. To test without a phone, hold BOOT through the first prompt and release when **Demo** appears. Repeat to exit.

## Pair with Chronos

1. Install [Chronos on Google Play](https://play.google.com/store/apps/details?id=com.fbiego.chronos). Verify that the developer is **fbiego**.
2. Allow nearby device access. Review Android's notification access prompt before granting it. Enable navigation and select only the apps you want forwarded.
3. In Chronos, open **Watches → Watches → Pair New Devices → Search** and select **Maps S3**. Pair from Chronos. Menu names may vary by app version.
4. Start actual navigation in Google Maps. A route preview alone does not start guidance. Check that the ongoing notification is present in the Android notification shade.
5. While stationary, lock the phone and verify that updates continue. If they stop, review background battery restrictions for Chronos and Maps.

## Controls

![The two BOOT prompts and a five-of-seven brightness indicator](docs/images/controls.png)

**Release BOOT while the desired prompt is visible.** Holding through a prompt skips that action. You can wait until both prompts disappear to cancel.

| BOOT gesture | Display | Action on release |
| --- | --- | --- |
| Tap under 1 s | Brightness indicator | Advance one level. Level 7 wraps to 1. |
| Hold 2 to under 4 s | **Скинути лічильники?** (Clear counters?) | Clear both message counters and the missed-call indicator. In demo, clear simulated events only. |
| Hold 6 to under 8 s | **Demo** | Enter or exit the repeating 24-second demo. |
| Release during either gap or after 8 s | No prompt | Cancel without changing anything. |

Brightness uses 20 kHz PWM. The first boot starts at level 5 of 7. After 1.8 seconds without a further change the indicator closes and the firmware saves the level to NVS.

**RST / EN** restarts the board. To enter download mode manually, hold BOOT, press and release RST, then release BOOT. Make changes to wiring and settings while parked.

## Notifications and privacy

- **Telegram and Viber** count received events since connection or reset. Reading a message on the phone does not clear the counter. The firmware filters common summaries and checks the last 32 fingerprints for repeats within 15 seconds, or 1.5 seconds for empty bodies. Identical messages can merge and edited notifications can count again.
- **Sender names** come from the notification title when available. ChronosESP32 may infer a title from text before a colon. A chat title or part of a message can look like a name. Set `contactsOnly=true` in [hud.h](MapsS3/hud.h) and rebuild to restrict displayed names to known contacts or `trustedNames`.
- **Calls** show the caller for up to four seconds, then an animated handset while ringing. When ringing stops, the handset disappears. A crossed handset requires a separate recognized missed-call label during ringing or within 60 seconds afterwards. Android may not forward this signal. A generic notification can also match it. The indicator is a best-effort hint.
- **Data access** extends beyond Maps when Android grants notification access. The firmware uses message bodies for filtering, and ChronosESP32 can retain notifications in RAM. Maps S3 does not render the message body field or log that field to UART. Navigation distances and event diagnostics are logged.

## Build from source

Open [MapsS3/MapsS3.ino](MapsS3/MapsS3.ino) in Arduino IDE with the other sketch files alongside it. Use **ESP32S3 Dev Module** with the following settings.

| Setting | Value |
| --- | --- |
| ESP32 by Espressif Systems | 3.2.0 |
| Flash | 16 MB, QIO, 80 MHz |
| PSRAM | OPI PSRAM |
| Partition scheme | 16M Flash (3MB APP/9.9MB FATFS) |
| USB CDC On Boot | Disabled for USB-UART |

Install the following library versions with Arduino Library Manager or Arduino CLI.

```sh
arduino-cli lib install "ChronosESP32@1.9.1" "ESP32Time@2.0.6" "NimBLE-Arduino@2.3.6"
arduino-cli lib install "Adafruit GFX Library@2.0.1" "Adafruit BusIO@1.17.4" "Adafruit ILI9341@1.7.1"
```

The [main sketch](MapsS3/MapsS3.ino) defines pins, rotation and SPI speed. [light.h](MapsS3/light.h) handles PWM and button timing. [events.h](MapsS3/events.h) filters notification events. [hud.h](MapsS3/hud.h) handles BLE callbacks, rendering and the displayed version.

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

See [testing and release instructions](docs/RELEASING.md) for the host simulator and release checklist. The v0.4.1 build and simulated button and call behavior were checked. Physical validation of this version on the target board and phone remains open.

## Contributors and credits

- **Project maintainer** — hardware integration, feature requirements and prototype testing.
- **ChatGPT (OpenAI)** — AI contributor to firmware development, simulator tests, technical illustrations and documentation.
- [ritwip / retweakeverything](https://github.com/retweakeverything/esp32-oled-maps-hud) — original OLED HUD project that inspired this port.
- [fbiego](https://github.com/fbiego/chronos-esp32) — Chronos and the ChronosESP32 library.

The original project's [MIT notice](MapsS3/LICENSE.txt), [DejaVu font terms](MapsS3/Font-license.txt) and [third-party notices](licenses/) are included. Maps S3 is an independent project. Google Maps and Chronos are separate applications.
