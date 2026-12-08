# Simulator font data

The device uses M5GFX's built-in `fonts::Font2` and `fonts::Font4`. The simulator uses copies of those same glyph tables so the screenshots reflect the device's typography without depending on fonts installed on the host computer.

| File | Source | Notices |
|---|---|---|
| `Font16.h` | M5GFX 0.3.1, `src/lgfx/Fonts/Font16.h`; Font 2 from the TFT_eSPI lineage | [M5GFX MIT license](M5GFX-LICENSE.txt), [TFT_eSPI notices and FreeBSD license](TFT-ESPI-LICENSE.txt) |
| `Font32rle.h` | M5GFX 0.3.1, `src/lgfx/Fonts/Font32rle.h`; Font 4 from the TFT_eSPI lineage | [M5GFX MIT license](M5GFX-LICENSE.txt), [TFT_eSPI notices and FreeBSD license](TFT-ESPI-LICENSE.txt) |
| `glcdfont.h` | Adafruit GFX 1.10.5, classic 5 x 7 font, retained for the simulator's fallback font | [Adafruit BSD license](FONT-LICENSE.txt) |

Glyph data is unchanged. Whitespace is normalized. These files are used only by the host simulator; the Arduino sketch uses its M5GFX dependency. No commercial fonts or game artwork are bundled.
