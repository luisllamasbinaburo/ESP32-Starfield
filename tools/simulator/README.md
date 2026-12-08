# Starfield host simulator

Runs the real Arduino sketch with deterministic time, buttons and touch input. The renderer and power model are compiled directly from `Starfield/`. No device, Arduino libraries or network service is needed.

## Build and test

Requires CMake 3.20+ and a C++17 compiler. From the repository root:

```sh
cmake -S tools/simulator -B tools/simulator/build
cmake --build tools/simulator/build --config Release --parallel 2
ctest --test-dir tools/simulator/build -C Release --output-on-failure
```

Run the executable with a frame output directory:

```powershell
./tools/simulator/build/Release/starfield_sim.exe tools/simulator/frames
```

With a single-configuration generator on Linux or macOS:

```sh
./tools/simulator/build/starfield_sim tools/simulator/frames
```

## Regenerate the images

On Windows with ImageMagick installed:

```powershell
./tools/simulator/make_images.ps1
```

Output in `docs/images/`: `hero.png`, `demo.gif`, `balanced.png`, `combat.png`, `cruise.png`, `escape.png` and `custom.png`. The GIF holds each state for 1.6 seconds for a compact preview; the device's default demo interval is 3.5 seconds. The hero combines the first actual sketch frame with a typographic cover.

The executable exports portable PPM frames before conversion. `fake/M5Unified.h` implements a clipped RGB565 canvas, line/circle primitives and the same Font 2 / Font 4 glyph data used by M5GFX on the device. See [font attribution](fake/FONTS.md). The neutral bezel is a schematic frame, not a photograph or a dimensionally accurate case model. No M5Stack logo is used.

## Checks

`--test` checks capacities and reactor invariants over 20,000 deterministic mutations, invalid input, touch hit regions, one-shot taps, custom allocation, profile wraparound, demo toggling, offline sending and absence of idle redraws. Checks remain enabled in Release builds.

The simulator does not model Wi-Fi, MQTT, e-ink refresh waveforms, hardware pin mappings, button orientation or game behavior. The separate `tools/test_bridge.py` checks the Windows bridge's MQTT protocol in preview mode.
