# ESP32-FlappyBirds

Fly a turquoise hummingbird through a mountain valley with layered scenery and hanging rock formations.

<p align="center"><img src="docs/images/demo.gif" width="432" alt="FLAPPY BIRDS running on the M5StickC Plus simulator"></p>

![ESP32](https://img.shields.io/badge/platform-ESP32-blue)
![M5StickC Plus](https://img.shields.io/badge/device-M5StickC%20Plus-orange)
![Arduino](https://img.shields.io/badge/framework-Arduino-00979D)
![License](https://img.shields.io/badge/license-Apache--2.0-blue)

## How to play

Each gap earns one point. The scenery speeds up after ten gaps. Pass 25 gaps to win. Touching a rock, the upper boundary or the ground ends the run.

Tap either button for a wingbeat. Release between taps. The bird falls under gravity between wingbeats.

| State | Device | Windows simulator |
|---|---|---|
| Demo | Press A or B to start | Z or X |
| Playing | A and B | Z and X |
| Pause or resume | Press both buttons together | Space |
| Game over | A to retry, B for demo | Z to retry, X for demo |

The game boots into an automatic demonstration. Starting a game resets the score. The first press starts the run. Tap again to flap.

![Gameplay](docs/images/action.png)

## How it works

A vertical velocity and a constant downward acceleration drive the bird. Three recycled gates scroll over the landscape. Clouds and two mountain layers move at different rates for parallax. The bird and all scenery are drawn in code.

The ESP32 draws a 240 × 135 RGB565 canvas. A fixed 20 ms simulation step keeps gameplay independent of the display refresh rate. Two eight-row DMA buffers transfer the frame to the screen. The serial monitor reports memory use and frame timing at 115200 baud.

## Hardware

| Board | Landscape output |
|---|---|
| M5StickC Plus | Native 240 × 135 |
| M5Stack Core2 | 320 × 180 centred on 320 × 240 |

1. Select the board from the M5Stack package in Arduino IDE.
2. Install [M5Unified](https://github.com/m5stack/M5Unified) and [M5GFX](https://github.com/m5stack/M5GFX), both version 0.3.1.
3. Open [FlappyBirds.ino](FlappyBirds/FlappyBirds.ino), select the serial port and upload.

For an isolated build with Git and Arduino CLI, install m5stack:esp32 2.0.8 first. Then run these commands from a fresh checkout.

~~~sh
git clone --depth 1 -b 0.3.1 https://github.com/m5stack/M5GFX.git build/M5GFX
git clone --depth 1 -b 0.3.1 https://github.com/m5stack/M5Unified.git build/M5Unified
arduino-cli compile --fqbn m5stack:esp32:stickc_plus --library build/M5GFX --library build/M5Unified FlappyBirds
arduino-cli compile --fqbn m5stack:esp32:core2 --library build/M5GFX --library build/M5Unified FlappyBirds
~~~

[Config.h](FlappyBirds/Config.h) contains display settings. Device controls and display timing still need testing on physical hardware.

## Play on Windows

Build with CMake and a C++17 compiler. The Windows target is a native keyboard player. The automatic renderer and tests are portable.

~~~powershell
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
~~~

Launch **arcade_play.exe** from build/tools/simulator or its Release folder. Press Escape to close the window. To regenerate the screenshots and GIF, install ImageMagick 7 and run ./tools/simulator/make_images.ps1. See the [simulator notes](tools/simulator/README.md).

## Project structure

~~~text
FlappyBirds/
├── FlappyBirds.ino    Device controls and display
├── Config.h          Settings
└── Game.h / .cpp     Rules, demo player and rendering
tools/simulator/      Windows player and portable demo exporter
tests/                CTest checks
docs/images/          Generated GIF and PNGs
~~~

## License

[Apache License 2.0](LICENSE). Original arcade artwork drawn in C++. The display and simulator code builds on [ESP32-Kaleidoscope](https://github.com/luisllamasbinaburo/ESP32-Kaleidoscope). The bitmap alphabet comes from [ESP32-EnterpriseD](https://github.com/luisllamasbinaburo/ESP32-EnterpriseD) by [Luis Llamas](https://www.luisllamas.es).
