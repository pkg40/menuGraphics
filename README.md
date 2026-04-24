# menuGraphics

A TFT/OLED menu-rendering engine for ESP32 embedded UI systems.  It provides bordered cell grids, touch/button zones, VLW and GFX smooth-font text, status windows, title bands, and a sprite-based character-incremental draw path for displays driven over slow transports.

## Features

- **Template layouts**: `ONExONE`, `ONExTWO`, `ONExTHREE`, `TWOxTWO`, `TWOxTHREE` button grids
- **Multi-driver support**: TFT_eSPI (ILI9341, ST7789, …) and SSD1306 OLED via compile-time driver flag
- **Three draw paths** (runtime-selectable via `setMenuDrawSPlusPath()`):
  - `direct` — full cell fill then text, lowest latency on SPI TFT
  - `spriteByWindow` — whole-cell off-screen sprite, used for buffered redraws
  - `spriteByChar` — one thin sprite per glyph, minimal SPI traffic for WebSocket mirrors
- **VLW smooth-font** and **GFX freefont** support; font selected per window
- **Touch zone management** — map screen regions to menu button indices
- **Status windows** — fixed-position overlays for battery, title, auxiliary data
- **Zero hard-coded app strings** — menu labels, addresses, and descriptions loaded from an app-supplied header via `APP_MENU_TABLES_HEADER`

## Dependencies

| Library | Notes |
|---------|-------|
| `TFT_eSPI` or `SSD1306Brzo` | Display driver (pick one) |
| `PKG_TFT_eSPI_displayWrapper` | Wrapper needed for TFT path |
| `textDrawingStyle` | Draw-path enum (`menuDisplayCaps.h`) |
| `logger` | Optional diagnostic output |
| `PKG_timers` | Used by `exampleMenu` |
| `batterySprite` | Used by `exampleMenu` |

## Quick Start

### 1. Set the driver flag in `platformio.ini`

```ini
build_flags =
    -DDISPLAYDRIVER_TFTESPI=1
    -DUSE_VLW_FONTS=1
```

### 2. Provide an app menu tables header

```ini
build_flags =
    -DAPP_MENU_TABLES_HEADER="myMenuTables.h"
```

or define `USE_TEMPLATE_APP` to use the bundled template tables.

### 3. Include and use

```cpp
#include <menuGraphics.hpp>
#include <exampleMenu.hpp>   // reference application glue

// In setup():
myMenu.Init(&tft);
myMenu.drawPage(PAGE_MAIN);

// In loop():
int btn = myMenu.getButtonIndex(touchX, touchY);
```

## Layout Templates

| Enum | Grid | Buttons |
|------|------|---------|
| `ONExONE` | 1 row × 1 col | 1 |
| `ONExTWO` | 1 row × 2 col | 2 |
| `ONExTHREE` | 1 row × 3 col | 3 |
| `TWOxTWO` | 2 rows × 2 col | 4 |
| `TWOxTHREE` | 2 rows × 3 col | 6 |

## Border Flags

Borders on each cell side are controlled by bit-flags:

```cpp
LEFTBORDER | TOPBORDER   // = ULBORDER
ALLBORDERS               // all four sides
```

## Sprite Pool Tuning

The `spriteByChar` path uses a shared scratch sprite.  Tune it in `platformio.ini`:

```ini
build_flags =
    -DMENU_CHAR_GLYPH_SPRITE_POOL_FLOOR_W=28
    -DMENU_CHAR_GLYPH_SPRITE_POOL_CEIL_W=40
    -DMENU_CHAR_GLYPH_SPRITE_USE_FIXED_HEIGHT=1
    -DMENU_CHAR_GLYPH_SPRITE_FIXED_H=24
```

See [src/menuGraphics.cpp](src/menuGraphics.cpp) file header ("Char-incremental sprite architecture") for the full rationale.

## Licence

MIT — see library.json
