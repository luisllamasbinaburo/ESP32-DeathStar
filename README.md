# ESP32-DeathStar

A pocket Death Star for the M5StickC Plus. Twist your wrist to start the green superlaser sequence.

<p align="center"><img src="docs/images/demo.gif" width="432" alt="The station drifts in space, eight rays meet above its dish and a green beam lights up the screen"></p>

![ESP32](https://img.shields.io/badge/platform-ESP32-blue)
![M5StickC Plus](https://img.shields.io/badge/device-M5StickC%20Plus-orange)
![Arduino](https://img.shields.io/badge/framework-Arduino-00979D)
![License](https://img.shields.io/badge/license-Apache--2.0-blue)

## Controls

| Input | Action |
|---|---|
| Button A | Start a sequence |
| Quick wrist twist around the screen normal | Same as A |
| Button B | Cycle green, blue and red, even during the sequence |

The station starts in orbit. Eight rays rise from the dish over 1.8 seconds. The main beam extends across the display for 0.9 seconds, then the glow fades over 1.1 seconds. Further triggers are ignored until the station returns to idle. The speaker plays a rising tone followed by a descending sweep.

![All three colours](docs/images/themes.png)

## Hardware and setup

| Board | Render size | Display |
|---|---|---|
| M5StickC Plus | 240 × 135 | Native |
| M5Stack Core2 | 160 × 120 | 320 × 240, doubled |

1. Install the [M5Stack board package](https://docs.m5stack.com/en/arduino/arduino_ide) in Arduino IDE and select your board.
2. Install [M5Unified](https://github.com/m5stack/M5Unified) and [M5GFX](https://github.com/m5stack/M5GFX) together. Use version 0.3.1 of both libraries. Older mismatched versions can fail to compile.
3. Open [DeathStar.ino](DeathStar/DeathStar.ino), select the serial port and upload.
4. Open the serial monitor at 115200 baud for memory usage and frame timing.

Both targets compiled with m5stack:esp32 2.0.8, M5Unified 0.3.1 and M5GFX 0.3.1. Physical display, IMU and audio behaviour still need verification on a device.

To reproduce the build with Arduino CLI and Git while keeping your global libraries unchanged, install the M5Stack board package first, then run these commands from a fresh checkout.

~~~sh
git clone --depth 1 -b 0.3.1 https://github.com/m5stack/M5GFX.git build/M5GFX
git clone --depth 1 -b 0.3.1 https://github.com/m5stack/M5Unified.git build/M5Unified
arduino-cli compile --fqbn m5stack:esp32:stickc_plus --library build/M5GFX --library build/M5Unified DeathStar
arduino-cli compile --fqbn m5stack:esp32:core2 --library build/M5GFX --library build/M5Unified DeathStar
~~~

## How it works

![Station at rest](docs/images/station.png)

At startup the renderer projects a hemisphere into a square RGB565 texture. It uses latitude and longitude to wrap rows of metal panels around the hull. A directional light, a thin rim and scattered windows keep the shadow side visible. A tilted equator cuts the trench across the sphere. The concave dish reverses the lighting and adds concentric rings.

Each frame moves the station against 144 drifting stars. The rays and their halos accumulate in an 8-bit light map. The colour pass adds a white core where rays overlap. The ESP32 generates all the artwork locally.

| Charging | Beam | Afterglow |
|---|---|---|
| ![Charge](docs/images/charge.png) | ![Beam](docs/images/beam.png) | ![Fade](docs/images/fade.png) |

On the StickC Plus the hull takes 26,450 bytes and the light map takes 32,400 bytes. Two eight-row DMA buffers use another 7,680 bytes. While one strip travels to the display the next is composed in the other buffer.

## Tuning

Edit [Config.h](DeathStar/Config.h) and rebuild.

| Setting | Default | Effect |
|---|---|---|
| Radius | 0.425 | Sphere radius as a fraction of screen height |
| ChargeMs, BeamMs, FadeMs | 1800, 900, 1100 | Phase durations in milliseconds |
| SpinDeg, SpinMinDps | 220, 140 | Accumulated rotation and minimum angular speed |
| SoundEnabled, SoundVolume | true, 96 | Audio and volume |
| MinFrameMs | 25 | Caps the refresh rate at 40 FPS |
| Brightness | 200 | Backlight level from 0 to 255 |

## Desktop simulator

The [simulator](tools/simulator/README.md) runs the same C++ renderer and gesture detector as the sketch. With CMake, a C++17 compiler and ImageMagick 7 on PATH, run the following in PowerShell.

~~~powershell
./tools/simulator/make_images.ps1
ctest --test-dir build -C Release --output-on-failure
~~~

## Project structure

~~~text
DeathStar/
├── DeathStar.ino       M5Unified setup, controls, DMA and FPS reporting
├── Config.h            Shared settings
├── Station.h / .cpp    Procedural scene and animation
├── SpinGesture.h       Gyroscope integration
└── StationSound.h      Device audio
tools/simulator/        Desktop demo and image generation
tests/                  CTest renderer and gesture checks
docs/images/            Generated GIF and stills
~~~

## Credits and license

[Apache License 2.0](LICENSE). Based on the display, gesture and simulation code from [ESP32-DrStrangePortal](https://github.com/luisllamasbinaburo/ESP32-DrStrangePortal) by [Luis Llamas](https://www.luisllamas.es). See also [ESP32-Sauron](https://github.com/luisllamasbinaburo/ESP32-Sauron).

Unofficial Star Wars fan project. All graphics are generated procedurally.
