# Maps S3 changelog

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
