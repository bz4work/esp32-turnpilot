# TurnPilot ESP32 changelog

## v0.6 · 2026-12-29

- Center the TurnPilot helmet logo above the version and connection prompt on the idle screen.
- Keep the artist and track title together while music plays. Scroll longer lines and reserve space for the Kyiv Digital indicator.
- Add a theme-aware README banner, riding and wiring precautions, updated simulator frames and the ESP32-S3 hardware test status.
- Keep the v0.5 pin assignments, BLE name and controls. See the [release notes](docs/RELEASE-v0.6.md).

## v0.5.0 · 2026-12-29

- Forward Kyiv Digital alerts through **0x13 Weibo** in Chronos. The parser accepts short Ukrainian keywords in any case, with or without emoji. A four-second banner shows the time and event. A yellow or red dot stays beside the music title until an all-clear, disconnect or restart.
- Rename Maps S3 to TurnPilot ESP32, advertise as TurnPilot and display TurnPilot v0.5.
- Add an optional active-low GPIO5 button with pull-up, 22 ms debounce and a 35 ms startup release check. BOOT retains 12 ms debounce. Overlapping presses cannot trigger two gestures.
- Keep the S3 display pins and add a C3 profile. Document bare-module pad numbers and the remote switch circuit.
- Replace the full RGB565 framebuffer and PSRAM comparison buffer with a 4-bit indexed framebuffer and a single RGB565 transfer strip.
- Switch to 4 MB DIO full installs only. Erase flash before installing. Previous NVS data will be lost.
- Add switch and display tests. See [release notes](docs/RELEASE-v0.5.0.md).

## Maps S3 history

## v0.4.1 · 2026-12-28

### BOOT controls

- Show a clear-counters prompt from 2 to 4 seconds and a Demo prompt from 6 to 8 seconds.
- Trigger the selection on release while the prompt is visible. Holding past both prompts cancels. Short taps still change brightness.
- Keep live counters separate from simulated events when clearing in demo mode.

### Calls

- Remove the persistent handset that previously appeared after every ring ended, including answered calls.
- Keep a crossed handset only when a separate, recognized missed-call notification arrives during ringing or within 60 seconds afterwards. The phone may not forward that notification.

## v0.4 · 2026-12-28

### Interface and notifications

- Add the version beside Maps S3. Replace the BLE text with connection icons. Show the phone battery in red at 15% or lower.
- Show artist and title together for four seconds, then keep the title in white at the same size.
- Accept name-like notification titles without mandatory contact synchronization. Retain a contacts-only option.
- Filter common notification summaries and repeated Telegram and Viber events using a 32-entry cache.
- Add a recent-call marker and missed-call detection. The general recent-call marker was removed in v0.4.1.

### Performance and updates

- Poll BOOT separately from display transfers, debounce for 12 ms and refresh only changed eight-row strips when PSRAM is available.
- Add an app-only update path for the stock v0.3 layout.

## v0.3 · 2026-12-28

- Add GPIO4 PWM backlight control with seven levels and a temporary brightness bar.
- Save brightness in NVS and restore it after restarting.
- Add BOOT shortcuts for demo mode and notification counter reset. See the [current controls](README.md#controls) for the revised timing.
