## Maps S3 v0.4.1

This release changes BOOT handling and removes the persistent handset after answered calls. Wiring and the seven brightness levels are unchanged.

- Tap BOOT to change brightness.
- Hold until **Скинути лічильники?** appears, then release to clear notification counters and the missed-call indicator.
- Keep holding through the first prompt and release on **Demo** to enter or exit demo mode.
- Hold past eight seconds to cancel.
- The handset now disappears when ringing stops. A separate missed-call notification is required to display a crossed handset. Availability depends on Android and Chronos.

### Downloads

| File | Use |
| --- | --- |
| `MapsS3-v0.4.1-full.bin` | ESP32-S3 N16R8 first installation at **0x0**. Replaces NVS settings. |
| `MapsS3-v0.4.1-app.bin` | Upgrade from stock v0.3 or v0.4 using app0 at **0x10000**. Preserves NVS. |
| `MapsS3-v0.4.1-sketch.zip` | Extract and open `MapsS3/MapsS3.ino` in Arduino IDE. Dependencies are listed in the repository README. |
| `SHA256SUMS.txt` | SHA-256 verification for the downloads |

Use only one binary. Back up existing flash first. The full repository is available in the automatic source archives below.

**Verification** — ESP32-S3 build, firmware checksums and host simulation passed. This build has not been verified on the physical board and phone.
