# M5Paper-Starfield

Your ship's power controls, on a dedicated e-ink flight deck. Built with ESP32 and M5Paper.

<p align="center">
  <img src="docs/images/hero.png" alt="Starfield flight deck: a simulated e-ink panel with six power rails, reactor reserve and four profiles" width="100%">
</p>

<p align="center">
  <img src="https://img.shields.io/badge/platform-ESP32-333333" alt="ESP32">
  <img src="https://img.shields.io/badge/display-M5Paper-eeeeee" alt="M5Paper">
  <img src="https://img.shields.io/badge/framework-Arduino-00878f" alt="Arduino">
  <img src="https://img.shields.io/badge/license-MIT-blue" alt="MIT license">
</p>

Give your ship a physical power panel. Choose **Balanced**, **Combat**, **Cruise** or **Escape**, or trim individual systems on the touchscreen. A Windows bridge can turn each allocation into a sequence of game key presses. The panel also runs on its own as an offline desk display.

The images above come from the included simulator running the actual sketch. They illustrate the interface; they do not simulate e-ink latency, flashing or ghosting. This is an unofficial fan project, with no Bethesda artwork, game assets or telemetry integration.

## Features

- Six segmented power rails with system icons, proportional typography, per-system limits and a shared reactor budget.
- Four editable profiles, plus manual adjustments with an explicit send button.
- Automatic demo cycle for an offline display or a short video.
- Event-driven e-ink drawing, with a quality refresh every twelve redraws.
- Wi-Fi and MQTT in a separate FreeRTOS task; disconnected networking does not block the panel loop.
- .NET 10 Windows bridge with preview mode, focus checks, command deduplication and execution status.
- A native simulator, reproducible images and tests for the real model and sketch controls.

<p align="center">
  <img src="docs/images/demo.gif" alt="The actual sketch cycling through Balanced, Combat, Cruise, Escape and a custom allocation in the host simulator" width="850">
</p>

<p align="center"><sub>Four profiles. Six systems. One reactor. Simulator capture, with a schematic device frame.</sub></p>

## How it works

```mermaid
flowchart LR
    Panel["M5Paper: target allocation"] -->|"request ID + six values"| Broker["Local MQTT broker"]
    Broker --> Bridge["Windows bridge"]
    Bridge -->|"key presses"| Game["Starfield in flight"]
    Bridge -->|"working / preview / sent / error"| Broker
    Broker -->|"matching request ID"| Panel
```

The panel tracks **requested power**, not live game values. Its reserve is the reactor budget minus the sum of **all six systems**, including the grav drive. It refuses to exceed the budget or a system's capacity. Increasing one rail does not silently drain another: reduce a rail first to free power.

| Profile | LAS | BAL | MIS | ENG | SHD | GRV | Reserve |
|---|---:|---:|---:|---:|---:|---:|---:|
| Balanced | 6 | 6 | 6 | 5 | 6 | 0 | 0 |
| Combat | 10 | 6 | 0 | 6 | 7 | 0 | 0 |
| Cruise | 0 | 0 | 0 | 12 | 7 | 0 | 10 |
| Escape | 0 | 0 | 0 | 12 | 7 | 10 | 0 |

The bridge starts with LAS selected. It lowers each of the six systems twelve times, moving to the next system after each rail. It then allocates the requested values and completes the cycle back to LAS. Clearing first makes repeated profile selection independent of the previous allocation, **provided the game registers each key and the system selection wraps in the expected order**.

`KEYS SENT` means the input sequence finished. It does not confirm that the game accepted the allocation. There is no game API, memory reading or telemetry feedback. The bridge's preview result is shown separately as `BRIDGE PREVIEW`.

<p align="center">
  <img src="docs/images/combat.png" alt="Combat: weapons and shields powered, grav drive idle" width="48%">
  <img src="docs/images/escape.png" alt="Escape: engines, shields and grav drive powered" width="48%">
</p>

## Hardware and verification

| Component | Status |
|---|---|
| Original M5Paper, ESP32, 960 x 540 touchscreen | Primary target. Full firmware build deferred to the main PC; updated firmware has not been tested on hardware. See [validation](docs/VALIDATION.md). |
| Windows PC running Starfield | Bridge build, model tests and local MQTT preview tested; live game input still needs a hardware/game test. |
| Other M5Unified displays | Drawing scales to the display dimensions; no additional board builds or hardware tests were run. Touch and three buttons are needed for the complete controls. |

No external wiring is required. USB power is useful while demonstrating the panel. Wi-Fi mode stays connected rather than entering deep sleep. Only the original ESP32 M5Paper is a build target here; the PaperS3 is a different device.

## Controls

| Input | Action |
|---|---|
| Tap a profile card | Leave the automatic demo, load the profile and send it if MQTT is connected. Offline, preview it locally. Tap the active profile to reapply it. |
| Tap the upper half of a rail | Add one power unit if reserve and capacity allow. |
| Tap the lower half of a rail | Remove one power unit. |
| Center button B, short click | Leave the demo and send the current allocation, including manual edits. |
| Center button B, hold | Toggle the automatic demo. The demo never sends commands. |
| Button A / C | Previous / next profile, with wraparound. |

A custom allocation shows an asterisk and no selected profile card. Rail edits are local until B is clicked. Controls are locked while waiting for the bridge, with a 30-second timeout. A held or dragged finger does not repeatedly adjust a rail.

## Getting started: Arduino IDE

1. Install the ESP32 board package using this Boards Manager URL:
   ```text
   https://espressif.github.io/arduino-esp32/package_esp32_index.json
   ```
2. Select **esp32 by Espressif Systems 4.0.0**. These are the installed versions used for the build check, not a claim about older minimum versions.
3. Install **M5Unified 0.3.1**, **M5GFX 0.3.1** and **PubSubClient 2.8** using Library Manager. PubSubClient is needed when networking is enabled.
4. Choose **Tools → Board → esp32 → M5Paper**. Keep the board's default PSRAM support enabled.
5. Open [Starfield/Starfield.ino](Starfield/Starfield.ino), then upload.

The default `STARFIELD_NETWORK` value is `0`: the panel boots directly into the automatic offline demo. No Wi-Fi credentials, broker or PC are required.

For network control:

1. Copy `Starfield/secrets.example.h` to `Starfield/secrets.h` and fill in the Wi-Fi and local broker settings. This file is ignored by git.
2. Set `STARFIELD_NETWORK` to `1` in [Config.h](Starfield/Config.h).
3. Run a local MQTT broker reachable by both the panel and PC. Configure a broker user and ACLs for `starfield/paper01/command` and `starfield/paper01/status`. The sketch uses MQTT over plain TCP on a trusted LAN.
4. Start the bridge in preview mode using the instructions below. Tap a profile and check for `BRIDGE PREVIEW` before enabling keyboard input.

Arduino CLI equivalent, from the repository root:

```powershell
arduino-cli compile --fqbn esp32:esp32:m5stack_paper --build-path build/m5paper Starfield
```

To check the network branch while keeping the default offline setting in the source, add `--build-property "compiler.cpp.extra_flags=-DSTARFIELD_NETWORK=1"` after creating `secrets.h`. A first build of the ESP32 core can take a long time; no other board builds are required.

## Windows bridge

Install the [.NET 10 SDK](https://dotnet.microsoft.com/download/dotnet/10.0). From the repository root:

```powershell
Copy-Item pc/StarfieldBridge/bridge.example.json pc/StarfieldBridge/bridge.json
dotnet build pc/StarfieldBridge -c Release
dotnet run --project pc/StarfieldBridge -c Release --no-build -- --config pc/StarfieldBridge/bridge.json
```

Edit `Host`, `Port`, credentials and `TopicRoot` in your private `bridge.json`. The topic root must match the two topics in `Config.h`. Without extra flags the bridge only validates and logs allocations. It sends no keys.

### Enable game input

The original prototype used custom **Z / X / C / V** game bindings. The finished bridge uses these configurable actions:

| Game action | Default binding |
|---|---|
| Select next ship power system | X |
| Decrease selected system power | C |
| Increase selected system power | V |

Bind these actions inside Starfield. Use six populated systems in the order **LAS, BAL, MIS, ENG, SHD, GRV**, with selection wrapping from GRV to LAS. These are required assumptions to verify in your own control setup, not automatic detection. If your ship has different capacities or reactor power, update **both** `Config.h` and `bridge.json` before use.

1. Enter the ship's normal flight view, close menus, and manually select **LAS** in the game's power selector.
2. Start the bridge with both flags below, then return focus to Starfield before tapping a panel profile.
3. Keep the game focused and do not change the selected system manually during a macro. Each default allocation takes roughly 8–12 seconds. Adjust the tap timing if the game misses inputs.

```powershell
dotnet run --project pc/StarfieldBridge -c Release --no-build -- --config pc/StarfieldBridge/bridge.json --send-keys --calibrated
```

The bridge checks the foreground process before every key and releases a held key on cancellation. Focus loss, failed input injection or a mid-command broker disconnect aborts the macro. In live mode, an aborted macro requires selecting LAS again and restarting the bridge. Commands are never replayed automatically after reconnecting, and retained commands are ignored. Duplicate request IDs receive their previous status instead of executing again; the bridge keeps the last 64 IDs in memory.

Use **Ctrl+C** to exit. If Starfield is running elevated, Windows may prevent a normal bridge process from injecting input. The bridge reports an error instead of claiming success.

## Configuration

| Setting | Location | Purpose |
|---|---|---|
| `STARFIELD_NETWORK` | `Starfield/Config.h` | Offline demo (`0`) or Wi-Fi/MQTT (`1`). |
| `ReactorPower`, `Capacity`, `Profiles` | `Starfield/Config.h` | Ship budget, six rail limits and four target allocations. |
| `DemoIntervalMs` | `Starfield/Config.h` | Automatic profile cycle interval. |
| `FullRefreshEvery` | `Starfield/Config.h` | Quality refresh cadence; must be greater than zero. |
| `CommandTopic`, `StatusTopic` | `Starfield/Config.h` | Per-device MQTT topics. Give each panel a unique root. |
| Wi-Fi / broker settings | `Starfield/secrets.h` | Private credentials and broker address. |
| `ReactorPower`, `Capacities` | `pc/StarfieldBridge/bridge.json` | Independent validation of received allocations. Must match the panel. |
| `GameProcess`, key bindings, timing | `pc/StarfieldBridge/bridge.json` | Focus target and keyboard macro behavior. Process name has no `.exe` suffix. |

## Simulator and checks

The simulator compiles `Starfield.ino`, `PowerModel.cpp`, `PanelView.cpp` and the offline networking stub against a small M5Unified substitute. The UI drawing and button/touch handlers are the same ones used on the device. It does not emulate Wi-Fi, touch calibration, physical button orientation, PSRAM, the e-ink waveform or the game.

On Windows, with CMake, Visual Studio C++ tools and ImageMagick installed:

```powershell
./tools/simulator/make_images.ps1
```

This builds the simulator, runs its tests, and regenerates the GIF plus five screenshots. For manual builds or other platforms, see [the simulator guide](tools/simulator/README.md).

```powershell
dotnet run --project pc/StarfieldBridge -c Release -- --self-test
python tools/test_bridge.py
```

The bridge self-test runs 200 reset/allocation simulations. The Python check uses a local MQTT fixture to verify subscriptions, malformed/retained command rejection, status replies, duplicate IDs and reconnection. Neither sends keyboard input. See [validation notes](docs/VALIDATION.md) for what was and was not checked.

[GitHub Actions](.github/workflows/checks.yml) repeats the native and bridge checks on Linux. Firmware builds are kept separate so the quick checks do not rebuild the ESP32 core.

## Project structure

```text
Starfield/                  Arduino sketch, model, renderer and MQTT worker
pc/StarfieldBridge/         .NET 10 console bridge and allocation tests
tools/simulator/            Native sketch runner and image generation
tools/test_bridge.py        Local MQTT integration check, preview mode only
docs/images/               Generated GIF and screenshots
```

## License

[MIT](LICENSE). The original prototype's M5Stack notice is preserved. The simulator's font data retains its own [licenses and attribution](tools/simulator/fake/FONTS.md).

Made by [Luis Llamas](https://www.luisllamas.es). For background on the device, see [M5Paper, a device based on ESP32 with a 4.7-inch e-ink display](https://www.luisllamas.es/en/m5paper-a-device-based-on-esp32-with-eink-display-4-7/).
