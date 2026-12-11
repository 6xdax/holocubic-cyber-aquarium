# HoloCubic Cyber Aquarium

[简体中文](README.md)

HoloCubic Cyber Aquarium is an open-source pixel-art virtual fish tank for HoloCubic and ESP32. The standalone firmware boots directly into the aquarium. Shake the device to feed the fish, tilt it to preview and add species, or watch its screen in a desktop browser through USB.

<img src="docs/images/benthic-reef.png" width="240" alt="Pixel fish above a reef with an emerald crab, cleaner shrimp and trochus snail along the bottom."> <img src="docs/images/fish-picker.png" width="240" alt="Fish picker showing a threadfin butterflyfish sprite, its name and the aquarium population.">

[More runtime screenshots and tests](docs/runtime.md) · [Ecosystem demo (MP4)](https://raw.githubusercontent.com/6xdax/holocubic-cyber-aquarium/main/docs/media/aquarium-demo.mp4)

## Latest GIFs

These GIFs show the standalone pixel firmware running offscreen at 240 × 240. Shake and tilt inputs are simulated.

| Around the reef | Shake to feed | Tilt to pick and add fish |
| :---: | :---: | :---: |
| ![Fish swim around the reef while bottom dwellers forage](docs/media/aquarium-reef-swim.gif) | ![Simulated shaking releases food pellets at the surface](docs/media/aquarium-shake-feeding.gif) | ![The fish picker opens to preview and add a fish](docs/media/aquarium-tilt-picker.gif) |

## Features

- Thirteen fish species with different adult sizes, growth rates and lifespans. Fish feed and breed as the tank runs.
- The Dragon Soul torch coral sways in the current alongside the existing seaweed and soft corals.
- Diets differ by species. Some fish graze on algae, threadfin butterflyfish also browse coral, and some larger fish hunt smaller fish. As the tank empties, algae and coral grow faster. The reef nursery brings back fry once the habitat recovers, starting another cycle.
- Fish smoothly pitch as they swim in front of and behind the reef, usually within 20 degrees of level and up to 45 degrees. Bubbles rise from random spots near the bottom, grow, and fade at the surface.
- Algae and soft corals can be grazed down to a tiny attachment point before regrowing. An emerald crab, a cleaner shrimp and a trochus snail forage along the bottom.
- A fish picker with sprite previews. Holding a right tilt for ten seconds resets the tank with four different randomly selected species. Return the device upright during the countdown to cancel.
- A local browser mirror over USB at the native 240 × 240 resolution with RGB565 color. Wi‑Fi mirroring is optional.

[Species traits and simulation values](docs/ecology.md) lists all fish, algae and soft corals in one table.

## Hardware and firmware

The target is the common HoloCubic AIO board with an **ESP32-PICO-D4**, a **240 × 240 ST7789**, and an **MPU6050**. The tank runs offline and does not require an SD card. Keep the device upright while it calibrates after boot.

Install [PlatformIO](https://platformio.org/install), then build and upload from the repository root.

```sh
pio run -e holocubic
pio run -e holocubic -t upload
```

Set the prism orientation and motion axes in [board_config.h](include/board_config.h). The on-screen fish picker uses Simplified Chinese. Tilt left to open it. Hold a left or right tilt to cycle through the species one at a time. Follow the on-screen tilt hint to add the selected fish. Shake to feed.

## Browser mirror

Close the serial monitor, then install the viewer dependency and run the bridge.

```sh
python -m pip install -r tools/requirements.txt
python tools/screen_mirror_usb.py --port COM3
```

Replace `COM3` with your serial port, such as `/dev/ttyUSB0` on Linux. The bridge opens [the local viewer](http://127.0.0.1:8765/). Press **Ctrl+C** to disconnect.

For Wi‑Fi mirroring, copy [wifi_credentials.example.h](include/wifi_credentials.example.h) to `include/wifi_credentials.h`, set your 2.4 GHz network credentials, and rebuild. Open [cyber-aquarium.local:8082](http://cyber-aquarium.local:8082/) on the same LAN, or use the address next to `Screen mirror` in the serial log.

## Credits and license

The aquarium and mirror were extracted from [6xdax/HoloCubic_AIO](https://github.com/6xdax/HoloCubic_AIO), which builds on [ClimbSnail/HoloCubic_AIO](https://github.com/ClimbSnail/HoloCubic_AIO) and the [original HoloCubic hardware](https://github.com/peng-zhihui/HoloCubic). See the [GPL-3.0 license](LICENSE) and [third-party credits](docs/credits.md).
