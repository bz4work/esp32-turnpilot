# Publishing Maps S3 v0.4.1

## Check the repository

The repository root should contain `README.md`, `MapsS3/`, `docs/`, `tests/`, `licenses/` and `CHANGELOG.md`. Keep the relative paths so GitHub can display the images. The outer delivery folder and compiled binaries do not need to be committed.

1. Confirm `FW_VERSION` in `MapsS3/hud.h` matches the tag. Use the exact sketch that produced the binaries.
2. Commit and push the files. Open the rendered README on GitHub and check the three images.
3. In a separate download directory, verify the release assets against `SHA256SUMS.txt`. In PowerShell use `Get-FileHash *.bin, *.zip -Algorithm SHA256`. In a POSIX shell with GNU coreutils use `sha256sum -c SHA256SUMS.txt`.
4. Check the full image on a spare board and the app-only update on a matching app0 installation if possible. Report any checks you did not run in the release notes.

## Run the simulator

From the repository root on Linux or WSL with GCC and libstdc++ installed, run

```sh
mkdir -p build
g++ -std=c++17 -DHUD_HOST tests/simulator.cpp -o build/simulator
(cd build && ./simulator)
```

The program must print `PASS`. It also writes PPM snapshots to the working directory. It uses the actual firmware headers with mock hardware and simplified drawing primitives. It exercises button timing, brightness, call status and demo state. It does not validate a real BLE connection, electrical behavior, display orientation or the physical SPI panel.

## Create the GitHub release

1. Open **Releases → Draft a new release**. If the repository has no releases yet, use **Create a new release**.
2. Open **Choose a tag**. Select the existing `v0.4.1` tag if it points to the intended commit. Otherwise enter `v0.4.1`, choose **Create new tag** and check the target branch or commit. Do not move an already published tag silently.
3. Set the title to **Maps S3 v0.4.1**. Copy the description from [the release notes](RELEASE-v0.4.1.md).
4. Drag the following four files into the release attachment area. The two BIN files have different purposes.

| Asset | Purpose |
| --- | --- |
| `MapsS3-v0.4.1-full.bin` | First install at `0x0` |
| `MapsS3-v0.4.1-app.bin` | Stock app0 upgrade at `0x10000` |
| `MapsS3-v0.4.1-sketch.zip` | Arduino sketch folder with header files and notices |
| `SHA256SUMS.txt` | Integrity checks for the three files above |

5. Save a draft if you want to review the files. When ready, publish and check that the release page displays the four assets plus GitHub's automatic **Source code (zip)** and **Source code (tar.gz)** links.

If the tag already has a release, open it and use **Edit** to attach files instead of making a second tag. GitHub generates source archives from the tagged commit. They include the repository documentation, while the optional sketch ZIP is a smaller Arduino-oriented download.

[GitHub release management](https://docs.github.com/en/repositories/releasing-projects-on-github/managing-releases-in-a-repository) · [About releases and automatic archives](https://docs.github.com/en/repositories/releasing-projects-on-github/about-releases)
