# menuGraphics — User Guide

## Overview

`menuGraphics` renders bordered grid menus, status overlays, and title bands onto embedded TFT or OLED displays.  It abstracts the underlying display driver behind a `MYDISPLAY` type alias and supports three distinct draw paths that can be switched at runtime to balance latency against SPI traffic.

---

## Build Configuration

All driver and feature selection is done via `build_flags` in `platformio.ini`:

```ini
[env:esp32tft]
build_flags =
    -DDISPLAYDRIVER_TFTESPI=1        ; select TFT_eSPI driver
    -DUSE_VLW_FONTS=1                ; enable smooth VLW fonts
    -DAPP_MENU_TABLES_HEADER="motorControllerMenuTables.h"  ; app string tables
```

For OLED:
```ini
build_flags =
    -DDISPLAYDRIVER_SSD1306=1
    -DAPP_MENU_TABLES_HEADER="myMenuTables.h"
```

---

## Menu Tables Header

Menu labels, EEPROM addresses, short/long display strings, and button descriptions are **not** hard-coded in the library.  Your application supplies them in a header:

```cpp
// myMenuTables.h — included by menuGraphics via APP_MENU_TABLES_HEADER

enum PAGE_IDS : uint8_t { PAGE_MAIN = 0, PAGE_SETTINGS, PAGE_COUNT };

const char* menuLabels[][6] = {
    { "Run", "Stop", "Settings", "", "", "" },    // PAGE_MAIN
    { "Speed", "Dir",  "Back",    "", "", "" },   // PAGE_SETTINGS
};
```

---

## Initialisation

```cpp
#include <menuGraphics.hpp>
#include <exampleMenu.hpp>   // or your own glue file

MYDISPLAY display;           // TFT_eSPI or SSD1306Brzo, depending on flag
menuSelector myMenu;

void setup() {
    display.begin();
    myMenu.Init(&display);
    myMenu.setTemplate(MENUTEMPLATES::TWOxTHREE);  // 2 rows × 3 buttons
}
```

---

## Drawing a Page

```cpp
myMenu.drawPage(PAGE_MAIN);   // clears and redraws the full page
```

Internally `drawPage()`:
1. Fills the background.
2. Draws the title band (if configured).
3. Iterates the button grid, calling `displayObject::Draw()` for each cell.
4. Overlays any registered status windows.

---

## Handling Touch / Button Input

```cpp
int16_t touchX, touchY;

if (tft.getTouch(&touchX, &touchY)) {
    int btn = myMenu.getButtonIndex(touchX, touchY);
    if (btn >= 0) {
        handleButton(btn);
    }
}
```

`getButtonIndex()` returns the 0-based button index within the current template, or `-1` for a miss.

---

## Updating a Single Button

For efficient partial updates (avoids redrawing the whole page):

```cpp
myMenu.updateButton(btn_index, "New Label");   // redraws just that cell
```

---

## Status Windows

Status windows are fixed overlays drawn on top of the button grid (e.g. battery indicator, connection state):

```cpp
myMenu.setStatusWindow(STATUS_BATTERY, 200, 0, 45, 30);  // x, y, w, h
myMenu.drawStatusWindows();                               // call after drawPage()
```

---

## Draw Path Selection

The draw path controls how text is composited onto the display:

| Path | Method | Use when |
|------|--------|----------|
| `fontText` (direct) | Fill then draw text | Fast SPI TFT, no mirroring |
| `spriteByWindow` | Off-screen whole-cell sprite | Buffered displays, large cells |
| `spriteByChar` | One sprite per glyph | WebSocket mirror (wsTftMirror), minimal traffic |

Switch at runtime:

```cpp
myMenu.setMenuDrawSPlusPath(textDrawingStyle::spriteByChar);
```

---

## Border Flags

Each `displayObject` can have any combination of cell borders:

```cpp
obj.setBorders(ALLBORDERS);           // all four sides
obj.setBorders(ULBORDER);             // upper-left corner only (top + left)
obj.setBorders(LEFTBORDER | BOTTOMBORDER);   // = LLBORDER
```

Constants: `LEFTBORDER`, `RIGHTBORDER`, `TOPBORDER`, `BOTTOMBORDER`, and the corner aliases `ULBORDER`, `LLBORDER`, `LRBORDER`, `URBORDER`, `ALLBORDERS`.

---

## Font Selection

Each cell's text style is set via a `textStyle` struct:

```cpp
obj.text.font      = 2;        // GFX font index (2 = Courier New 9)
obj.text.freeFont  = false;    // false = built-in GFX font, true = loaded TTF
obj.text.size      = 1;        // text scale multiplier
obj.text.fontWidth = 6;        // advance width (px) — 0 = auto
```

For VLW fonts (requires `USE_VLW_FONTS=1`):

```cpp
display.loadFont(myFont24);    // load VLW font data from PROGMEM
obj.text.freeFont = true;
```

---

## Sprite Pool Tuning (`spriteByChar`)

The character-incremental sprite path allocates one scratch sprite per glyph.  Default pool limits can be overridden per build:

| Flag | Default | Meaning |
|------|---------|---------|
| `MENU_CHAR_GLYPH_SPRITE_POOL_FLOOR_W` | 28 | Min sprite width (px) |
| `MENU_CHAR_GLYPH_SPRITE_POOL_CEIL_W` | 40 | Max sprite width (px) |
| `MENU_CHAR_GLYPH_SPRITE_USE_FIXED_HEIGHT` | 1 | Use fixed height instead of font height |
| `MENU_CHAR_GLYPH_SPRITE_FIXED_H` | 24 | Fixed sprite height when above flag = 1 |

Full rationale in [src/menuGraphics.cpp](src/menuGraphics.cpp) ("Char-incremental sprite architecture" section).

---

## Troubleshooting

| Symptom | Cause | Fix |
|---------|-------|-----|
| Compile error `MYDISPLAY not defined` | Driver flag missing | Add `-DDISPLAYDRIVER_TFTESPI=1` to `build_flags` |
| Blank screen after `drawPage()` | Menu tables header not found | Check `APP_MENU_TABLES_HEADER` path |
| Text clipped at top of cell | `spriteByChar` height too small | Increase `MENU_CHAR_GLYPH_SPRITE_FIXED_H` |
| Glyphs overlap adjacent cells | `POOL_FLOOR_W` too narrow | Increase `MENU_CHAR_GLYPH_SPRITE_POOL_FLOOR_W` |
| ePaper not supported | ePaper adapter removed in April 2026 | Provide your own wrapper defining `MYDISPLAY` |
