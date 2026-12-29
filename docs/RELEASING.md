# Preparing a TurnPilot ESP32 release

## Verification

Keep the BLE name, abbreviated idle label, release tag, README, asset names and changelog in sync. In [brand.h](../TurnPilot/brand.h), use a four-character version such as `v0.6`. Set `TP_RC` to the candidate number for test builds and to `0` before building both final images. Keep the old release notes as history.

From the repository root, use GCC on Linux or WSL with libstdc++ to run the tests.

```sh
set -e
mkdir -p build
for chip in ESP32S3 ESP32C3; do
  g++ -O2 -std=c++17 -DHUD_HOST -DCONFIG_IDF_TARGET_$chip tests/simulator.cpp -o build/$chip
  (cd build && ./$chip)
done
g++ -O2 -std=c++17 tests/display.cpp -o build/display
./build/display
```

The simulator uses mock GPIO, BLE, time, drawing and storage. It checks startup inhibition, bounce, overlapping presses, timing windows, wraparound and call status. The simulator also covers the Weibo icon filter, Ukrainian case handling, short alert messages and the four-second all-clear timeout. The display test checks color packing and changed strips. These tests do not exercise the hardware scheduler or electrical noise.

Use the Arduino core and libraries in the [README](../README.md#build-from-source). With the Espressif core installed through Boards Manager, build both targets.

```sh
arduino-cli compile --fqbn esp32:esp32:esp32s3:FlashSize=4M,FlashMode=dio,PartitionScheme=default,PSRAM=disabled --output-dir build/s3 TurnPilot
arduino-cli compile --fqbn esp32:esp32:esp32c3:FlashSize=4M,FlashMode=dio,PartitionScheme=default --output-dir build/c3 TurnPilot
```

For each target use the merged image, never the bare sketch BIN. Retain the bootloader at zero, partition table at 0x8000, OTA data at 0xe000 and application at 0x10000. A merged file may omit trailing erased bytes after the end of the application. Require chip erase. Do not publish an app-only image.

## Phone check

On a connected unit, run the [Chronos notification test](../README.md#test-with-chronos). Confirm yellow, red and then green. Check that the track returns after four seconds and no dot remains after the all-clear. Use a different icon to confirm that unrelated messages do not change the alert state.

## Publish

1. Commit the repository files and push. Keep the compiled assets outside the repository.
2. Go to **Releases → Draft a new release** and select or create tag `v0.6` on the correct commit.
3. Use **TurnPilot ESP32 v0.6** as the title. Paste [the release notes](RELEASE-v0.6.md).
4. Verify the files with `sha256sum -c SHA256SUMS.txt` in the assets folder or compare PowerShell `Get-FileHash *.bin, *.zip` output with that file.
5. Attach both target-specific full images, the sketch ZIP and SHA256SUMS.txt. Check the correct device names before publishing. GitHub generates the full source archives automatically.

[GitHub release documentation](https://docs.github.com/en/repositories/releasing-projects-on-github/managing-releases-in-a-repository)
