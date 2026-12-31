# ESP32-PathTracer

Explore a small room with a rectangular light, a mirror-polished gold sphere and a glass sphere.

<p align="center"><img src="docs/images/demo.gif" width="480" alt="Path Tracer running in the desktop simulator"></p>

![ESP32](https://img.shields.io/badge/platform-ESP32-orange)
![M5StickC Plus](https://img.shields.io/badge/device-M5StickC%20Plus-E8622A)
![Arduino](https://img.shields.io/badge/framework-Arduino-00979D)
![Apache 2.0](https://img.shields.io/badge/license-Apache%202.0-green)

**Using a StickS3?** [ESP32-StickS3Lab](https://github.com/luisllamasbinaburo/ESP32-StickS3Lab) includes the optimized StickS3 version of PathTracer, six other scenes and on-device benchmarks. This standalone sketch targets the M5StickC Plus.

## Controls

| Action | M5StickC Plus | Windows |
|---|---|---|
| Move the emitter | Tap A | Z |
| Cycle gold and glass, two metals, or diffuse and glass | Tap B | X |
| Change input | Tilt | Arrow keys |
| Pause or resume | Hold A | Space |
| Toggle timing and memory | Hold B | — |

Move the camera by tilting, then hold still to accumulate samples. On Windows hold an arrow key for an offset view. Hold the device in a comfortable starting position at boot. The first valid accelerometer reading defines neutral.

## How it works

The camera traces stochastic paths through a Cornell-style room. Diffuse surfaces sample the area light with shadow rays and send a random ray into the hemisphere. Conductors reflect. Dielectrics use Snell refraction, total internal reflection and Schlick reflectance.

Movement switches to 60 × 34 sampling and three bounces. At rest the two cores accumulate up to 1,023 samples per pixel on a 120 × 68 grid with six bounces. The three 16-bit sums per pixel occupy 48,960 bytes. Clamped radiance and a tone curve keep highlights bounded. Camera, material and lamp changes reset history. The samples-per-pixel counter measures convergence, not display speed.

![Path Tracer detail](docs/images/scene.png)

## Hardware

| Board | Display | Status |
|---|---|---|
| M5StickC Plus | 240 × 135 landscape | Compiled, awaiting hardware test |

The sketch runs offline. The main task advances the scene. The two cores then render separate halves of a 64,800-byte RGB565 frame. The main task waits for both halves before pushing the image to the display. Hold B to see instantaneous FPS, update time (S) and render time (R) in milliseconds, and free heap in KiB. Display transfer is outside the render timer.

## Arduino IDE

1. Add `https://espressif.github.io/arduino-esp32/package_esp32_index.json` in **Preferences → Additional Boards Manager URLs**.
2. Install **esp32 by Espressif Systems** in Boards Manager. The verified build uses 4.0.0.
3. Install **M5Unified** and **M5GFX** in Library Manager. Both were compiled at 0.3.1.
4. Open [PathTracer.ino](PathTracer/PathTracer.ino), select **Tools → Board → esp32 → M5StickCPlus**, choose the port and upload.

~~~sh
arduino-cli compile -b esp32:esp32:m5stack_stickc_plus PathTracer
~~~

## Simulator and checks

The [simulation](PathTracer/Scene.h) and [drawing code](PathTracer/Engine.h) are shared with the board. The Arduino sketch controls brightness, timing and input smoothing. See [Tour.h](tools/simulator/Tour.h) for the scripted inputs. The GIF shows eight seconds at 20 FPS on the desktop. Hardware speed has not been measured.

~~~powershell
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
./build/Release/PathTracer.exe
~~~

The check verifies the nearest sphere intersection and that moving the camera or light discards the old accumulation. A separate test checks the frame buffer guard values and verifies that the rendered sequence changes.

Run [make_images.ps1](tools/simulator/make_images.ps1) with CMake, a C++17 compiler and ImageMagick 7 on PATH to regenerate the GIF and PNG.

## License

Made by [Luis Llamas](https://www.luisllamas.es) · [Apache 2.0](LICENSE)
