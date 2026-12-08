# Validation

Validation date: 2026-12-08.

## Firmware

- Only `esp32:esp32:m5stack_paper` is requested for local compilation.
- Installed toolchain: ESP32 core 4.0.0, M5Unified 0.3.1, M5GFX 0.3.1, PubSubClient 2.8.
- Build check enables `STARFIELD_NETWORK=1` with placeholder credentials to include the full networking branch. No credentials were used to connect to a real network.
- Build result: **not completed**. The user requested stopping the uncached M5Paper build to avoid a long core rebuild on this PC. Final firmware compilation is deferred to the user's main PC; no successful full firmware build is claimed.
- No device was flashed. No physical display, touch orientation, refresh waveform, button mapping or Wi-Fi connection was tested.
- Other boards were not compiled, as requested. Compilation on a related ESP32 board would not validate physical behavior on a different board.

## Native simulator

- Built with MSVC 19.44, C++17, Release configuration.
- Tests passed: 20,000 deterministic model mutations, budget/capacity limits, invalid indices, hit regions, touch/button handling, demo, offline interaction and no idle redraws.
- Five state PNGs, a typographic hero cover and a five-state GIF generated from the real sketch after the flight-deck visual redesign.
- Proportional Font 2 / Font 4 glyphs match the data in M5GFX 0.3.1. The updated rail midpoint is exercised by the touch-control test.
- Simulator frames do not establish hardware or game compatibility.

## Windows bridge

- .NET SDK 10.0.114; MQTTnet 4.3.7.1207.
- Release build passed with zero warnings and zero errors.
- Protocol rejection tests and 200 reset/allocation simulations passed.
- Local MQTT integration passed: subscribe, retained/over-budget rejection, working/preview replies, duplicate command suppression, reconnect and resubscribe without replay.
- Tests used preview mode only. No synthetic keyboard input was sent during validation.
- A Linux GitHub Actions workflow is included; its hosted run has not been executed during local preparation.
- Live Starfield behavior, wraparound selection, configured key bindings, key timing and focus-loss recovery require an on-device/game test.

## Before using live input

1. Check M5Paper landscape orientation, touch targets and side-button order.
2. Use preview mode to confirm a profile produces `BRIDGE PREVIEW` through your actual broker.
3. Match reactor power and capacities in the sketch and bridge configuration to your ship.
4. Configure X/C/V, enter flight view and select LAS. Verify that next-system selection wraps across all six rails.
5. Run one live allocation and compare all six game values to the panel. Tune timing if a key is missed.
6. Confirm focus loss aborts the macro, then select LAS and restart before testing again.
