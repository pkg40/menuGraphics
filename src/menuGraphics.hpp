/* ************************************************************************************
 * menuGraphics.hpp - Menu System Graphics and Layout Engine
 ************************************************************************************
 * Provides flexible menu rendering with template-based layouts, display driver
 * abstraction, and touch/button zone management for embedded UI systems.
 ************************************************************************************
 * Copyright (c)       2019-2025 Peter K Green            - pkg40@yahoo.com
 ************************************************************************************
 * Permission is hereby granted, free of charge, to any person obtaining a copy of
 * this software and associated documentation files (the "Software"), to deal in
 * the Software without restriction, including without limitation the rights to use,
 * copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the
 * Software, and to permit persons to whom the Software is furnished to do so,
 * subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A
 * PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT
 * HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF
 * CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE
 * OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 ************************************************************************************/
#pragma once

#include <Arduino.h>
#include <textDrawingStyle.h>   // moved 2026-04-22: was menuDisplayCaps.h in lib/displayInterface/

#define MAXFONTNAMELEN 	80

struct pair {
	int16_t rows;
	int16_t cols;
};

// MENUTEMPLATES enum values are used DIRECTLY as array indices into _menuPages[],
// _menuPages_p[], buttonMenu[], etc.  Arrays are sized MENU_TEMPLATE_ARRAY_SIZE
// (MAX_TEMPLATES + 1) so the highest enum value (TWOxTHREE=6) is a valid index.
// Index 0 (NON_MENU) and index 5 (gap) are unused but allocated.
enum class MENUTEMPLATES : uint8_t {
    ONExONE = 1, ONExTWO = 2,    ONExTHREE = 3, 
	TWOxTWO = 4, TWOxTHREE = 6,  MAX_TEMPLATES = TWOxTHREE, NON_MENU = 0
};

// Array size for all menu-template-indexed arrays.  Enum values [0..MAX_TEMPLATES]
// are used directly as indices, so size must be MAX_TEMPLATES + 1.
constexpr uint8_t MENU_TEMPLATE_ARRAY_SIZE = static_cast<uint8_t>(MENUTEMPLATES::MAX_TEMPLATES) + 1;

typedef enum : uint8_t {RECTANGLE, ROUNDRECTANGLE, CIRCLE, ELLIPSE, TRIANGLE, BITMAP, LINE} objectShape_t;

// menuTypes[] uses menuTypeToIndex() for lookup (0-based, dense).
// menuTypeToIndex maps enum value → dense index for this specific table.
const struct pair menuTypes[] 
{
	{1,1},  // 0: ONExONE (enum=1)
	{1,2},  // 1: ONExTWO (enum=2)
	{1,3},  // 2: ONExTHREE (enum=3)
	{2,2},  // 3: TWOxTWO (enum=4)
	{1,1},  // 4: placeholder (enum=5 unused)
	{2,3}   // 5: TWOxTHREE (enum=6)
};

// Convert MENUTEMPLATES enum value to dense menuTypes[] index.
// Only needed for menuTypes[] which is packed 0-5.  All other arrays
// use the enum value directly as the index (sized MENU_TEMPLATE_ARRAY_SIZE).
inline int menuTypeToIndex(uint8_t menuType) {
	return menuType - 1;
}

//-----------------------------------------------------------------------------
// Display Driver Selection
//-----------------------------------------------------------------------------
// Supported drivers:
//   DISPLAYDRIVER_SSD1306  - SSD1306 OLED (I2C, 128x64)
//   DISPLAYDRIVER_TFTESPI  - Any TFT_eSPI-compatible display (ILI9341, ST7789, etc.)
//   DISPLAYDRIVER_EPAPER   - ePaper/eInk displays (GDEY0154D67, etc.) [BUFFERED]
//
// For new displays, see docs/DISPLAY_INTERFACE_SPEC.md
// TFT_eSPI displays only require changing User_Setup.h - no code changes!
//-----------------------------------------------------------------------------

#if DISPLAYDRIVER_SSD1306
	#define MYDISPLAY SSD1306Brzo_displayWrapper
	#include <PKG_SSD1306Brzo_displayWrapper.hpp>
	#include <SSD1306Brzo.h>
	#define DISPLAY_IS_BUFFERED 0

#elif DISPLAYDRIVER_TFTESPI
	// TFT_eSPI wrapper - supports ILI9341, ST7789, ILI9488, ST7735, etc.
	// Change display by editing lib/TFT_eSPI/User_Setup.h only
	#include <PKG_TFT_eSPI_displayWrapper.h>
	#include <TFT_eSPI.h>
	#define DISPLAY_IS_BUFFERED 0

/* REMOVED 2026-04-22: ePaper adapter archived to lib/core/display/archives/.
   menuGraphics must remain display-stack agnostic; any ePaper port should
   provide its own wrapper defining MYDISPLAY, not pull a concrete adapter here.
#elif DISPLAYDRIVER_EPAPER
	// ePaper/eInk displays - BUFFERED mode
	// IMPORTANT: Must call flush() after drawing, then sleep() for display health
	#define MYDISPLAY ePaperDisplayAdapter
	#include <ePaperDisplayAdapter.hpp>
	#define DISPLAY_IS_BUFFERED 1
	// Override TFT dimensions for ePaper
	#ifndef TFT_WIDTH
		#define TFT_WIDTH 200
	#endif
	#ifndef TFT_HEIGHT
		#define TFT_HEIGHT 200
	#endif
*/
#else
	#error "Must choose display wrapper type: DISPLAYDRIVER_SSD1306, DISPLAYDRIVER_TFTESPI, or DISPLAYDRIVER_EPAPER"
#endif

// Sprite type for DrawSPlus: TFT wrapper may define MENU_GRAPHICS_SPRITE_T (VLW line-height hook); else plain TFT_eSprite.
#ifndef MENU_GRAPHICS_SPRITE_T
class TFT_eSprite;
typedef TFT_eSprite MENU_GRAPHICS_SPRITE_T;
#endif

// Helper macro for code that needs to handle buffered displays differently
#ifndef DISPLAY_IS_BUFFERED
	#define DISPLAY_IS_BUFFERED 0
#endif

// Draw paths are now runtime-selectable via textDrawingStyle enum
// (see menuDisplayCaps.h).  Hardware TFT defaults to
// spriteByChar.  Override with setMenuDrawSPlusPath().

#include <logger.hpp>

#define LEFTBORDER 0b1000
#define RIGHTBORDER 0b0010
#define TOPBORDER 0b0001
#define BOTTOMBORDER 0b0100
#define ULBORDER LEFTBORDER | TOPBORDER
#define LLBORDER LEFTBORDER | BOTTOMBORDER
#define LRBORDER RIGHTBORDER | BOTTOMBORDER
#define URBORDER RIGHTBORDER | TOPBORDER
#define ALLBORDERS LLBORDER|URBORDER

#ifndef MAX_MENU_CHAR
	#define MAX_MENU_CHAR 12
#endif

#define MAXBUTTONS	8
#define ZEROINDEX	16
#define MAXDISPLAYSTR 12

// Shared spriteByChar scratch (see menuGraphics.cpp s_sprite). Full rationale lives in
// menuGraphics.cpp file header (“Char-incremental sprite architecture”): per-glyph scratch width =
// column charAdv (clamped MIN..CEIL_W); height — MENU_CHAR_GLYPH_SPRITE_USE_FIXED_HEIGHT (not
// monotonic in H).
#ifndef MENU_CHAR_GLYPH_SPRITE_POOL_FLOOR_W
	#define MENU_CHAR_GLYPH_SPRITE_POOL_FLOOR_W 28
#endif
#ifndef MENU_CHAR_GLYPH_SPRITE_POOL_FLOOR_H
	#define MENU_CHAR_GLYPH_SPRITE_POOL_FLOOR_H 24
#endif
#ifndef MENU_CHAR_GLYPH_SPRITE_POOL_CEIL_W
	#define MENU_CHAR_GLYPH_SPRITE_POOL_CEIL_W 60
#endif
#ifndef MENU_CHAR_GLYPH_SPRITE_POOL_CEIL_H
	#define MENU_CHAR_GLYPH_SPRITE_POOL_CEIL_H 60
#endif

// Approach 2 (fixed canvas height): targetH uses FIXED_H clamped by POOL_* and sprH; penY from
// sprite fontHeight + nudge (see menuGraphics.cpp).  Set USE_FIXED_HEIGHT to 0 for measured only.
#ifndef MENU_CHAR_GLYPH_SPRITE_USE_FIXED_HEIGHT
	#define MENU_CHAR_GLYPH_SPRITE_USE_FIXED_HEIGHT 1
#endif
#ifndef MENU_CHAR_GLYPH_SPRITE_FIXED_H
	#define MENU_CHAR_GLYPH_SPRITE_FIXED_H 40
#endif

#ifndef SPLASHCOLOR
	#define SPLASHCOLOR       TFT_YELLOW      /*   0,   0,   0 */
#endif
#ifndef TFT_BLACK
	#define TFT_BLACK       0x0082      /*   0,   0,   0 */
#endif
#ifndef TFT_NAVY
	#define TFT_NAVY        0x000F      /*   0,   0, 128 */
#endif
#ifndef TFT_DARKGREEN
	#define TFT_DARKGREEN   0x03E0      /*   0, 128,   0 */
#endif
#ifndef TFT_DARKCYAN
	#define TFT_DARKCYAN    0x03EF      /*   0, 128, 128 */
#endif
#ifndef TFT_MAROON
	#define TFT_MAROON      0x7800      /* 128,   0,   0 */
#endif
#ifndef TFT_PURPLE
	#define TFT_PURPLE      0x780F      /* 128,   0, 128 */
#endif
#ifndef TFT_OLIVE
	#define TFT_OLIVE       0x7BE0      /* 128, 128,   0 */
#endif
#ifndef TFT_LIGHTGREY
	#define TFT_LIGHTGREY   0xC618      /* 192, 192, 192 */
#endif
#ifndef TFT_DARKGREY
	#define TFT_DARKGREY    0x7BEF      /* 128, 128, 128 */
#endif
#ifndef TFT_BLUE
	#define TFT_BLUE        0x001F      /*   0,   0, 255 */
#endif
#ifndef TFT_GREEN
	#define TFT_GREEN       0x07E0      /*   0, 255,   0 */
#endif
#ifndef TFT_CYAN
	#define TFT_CYAN        0x07FF      /*   0, 255, 255 */
#endif
#ifndef TFT_RED
	#define TFT_RED         0xF800      /* 255,   0,   0 */
#endif
#ifndef TFT_MAGENTA
	#define TFT_MAGENTA     0xF81F      /* 255,   0, 255 */
#endif
#ifndef TFT_YELLOW
	#define TFT_YELLOW      0xFFE0      /* 255, 255,   0 */
#endif
#ifndef TFT_WHITE
	#define TFT_WHITE       0xFFFF      /* 255, 255, 255 */
#endif
#ifndef TFT_ORANGE
	#define TFT_ORANGE      0xFDA0      /* 255, 180,   0 */
#endif
#ifndef TFT_GREENYELLOW
	#define TFT_GREENYELLOW 0xB7E0      /* 180, 255,   0 */
#endif
#ifndef TFT_PINK
	#define TFT_PINK        0xFC9F
#endif
//#ifndef TFT_DARKRED
//	#define TFT_DARKRED        0x3800
//#endif
#ifndef TFT_DARKERRED
	#define TFT_DARKERRED        0x1800
#endif

// Next is a special 16 bit colour value that encodes to 8 bits
// and will then decode back to the same 16 bit value.
// Convenient for 8 bit and 16 bit transparent sprites.
#ifndef TFT_TRANSPARENT
	#define TFT_TRANSPARENT 0x0120
#endif

//Selectors for overloaded put and get functions, should probably replace with tuple semantcs - another day
//---------------------------------------------------------------
//enum flags : uint16_t { TEXTPOSITIONX, TEXTPOSITIONY, XDIM, YDIM, FGCOLOR, BGCOLOR, BORDERCOLOR, TEXTCOLOR, TEXTSIZE, TEXTFONT, TEXTLABEL };
typedef enum : uint16_t { TEXTPOSITIONX, TEXTPOSITIONY, XDIM, YDIM, FGCOLOR, BGCOLOR, BORDERCOLOR, TEXTCOLOR, TEXTSIZE, TEXTFONT, TEXTLABEL } menu_flags_t;

typedef enum { jLEFT, jRIGHT, jCENTER } just;

struct dimension { uint16_t x; uint16_t y; }; // 2d Cartesian coordinates
struct objectColor { uint16_t bg; uint16_t fg; };

struct textAttributes {
	uint8_t				font;
#if DISPLAYDRIVER_SSD1306
	const uint8_t*			freeFont;
#elif DISPLAYDRIVER_TFTESPI
	#if USE_VLW_FONTS
		const uint8_t*		freeFont;
	#else
		const GFXfont*		freeFont;
	#endif
/* REMOVED 2026-04-22: ePaper branch archived (see lib/core/display/archives/).
#elif DISPLAYDRIVER_EPAPER
	// ePaper uses simple bitmap fonts or nullptr
	const uint8_t*			freeFont;
*/
#else
	#error "PKG_menuGraphics Library: Unsupported display driver"	
#endif
	int8_t				fontWidth;
	int8_t				fontHeight;
	uint16_t			color;
	uint8_t				size;
};
struct objectAttributes {
	dimension			origin;
	dimension			size;
	objectColor			color;
	textAttributes		text;
	objectShape_t       shape;
};

struct drawString {
	char		str[MAXDISPLAYSTR+1];
	char		str2[MAXDISPLAYSTR+1];
	char		lastStr[MAXDISPLAYSTR+1];
	char		lastStr2[MAXDISPLAYSTR+1];
	dimension	origin;
	just		justify;
	uint8_t		border;
	bool		invert;
	uint8_t*    fontName;
	uint8_t*    fontName2;
};

// Per-screen draw progress — one per (displayObject × screen) pair.
// Separated from displayObject so the same content can be rendered to N displays independently.
//
// Three-phase draw: fill → chars → borders.  Each phase executes once;
// backpressure can stall between any two phases or mid-char and the next
// entry resumes exactly where it left off.
struct drawState {
	int8_t   charPos      = 0;              // next character to process (phase 1)
	uint8_t  drawPhase    = 0;              // 0=fill, 1=chars, 2=borders
	bool     redraw       = false;          // set by invalidate(); unused cells start done
	char     lastString[MAXDISPLAYSTR + 1]; // what this screen last drew (for per-char diff)
	bool     lastInverted = false;

	drawState() { lastString[0] = '\0'; }
	void invalidate() { lastString[0] = '\0'; redraw = true; charPos = 0; drawPhase = 0; }
	bool done() const  { return drawPhase == 0 && charPos == 0 && !redraw; }
};

// Per-screen draw progress for a multiButtonObject — one per (multiButtonObject × screen) pair.
struct multiDrawState {
	drawState cellDS[MAXBUTTONS];    // per-cell char render progress
	int8_t    numCells     = 0;      // actual button count (rows*cols); 0 = uninitialised
	int8_t    lastSelected = -1;     // detect selection changes per-screen
	uint16_t  lastDrawMask = 0xFFFF; // last _mask applied; mismatch → invalidate all cells (WS/TFT)
	bool      redraw       = true;
	/** After clear+register, true until invalidateAll() or mask-driven re-register (see lastTouchRegMask). */
	bool      touchRegionsSent = false;
	/** Bitmask last pushed to wsDisplay::registerTouchRegion for this (screen, template) pair.
	 *  When draw mask changes (e.g. two-button focus) without invalidateAll, this != regMask
	 *  forces clearTouch + fresh {ev:cell:N} rects so the browser hit-test list matches the TFT. */
	uint16_t  lastTouchRegMask = 0xFFFF;
	void invalidateAll() {
		for (int i = 0; i < numCells; i++) cellDS[i].invalidate();
		lastSelected = -1;
		lastDrawMask = 0xFFFF;
		redraw = true;
		touchRegionsSent = false;
		lastTouchRegMask = 0xFFFF;
	}
	bool anyPending() const {
		for (int i = 0; i < numCells; i++) { if (!cellDS[i].done()) return true; }
		return false;
	}
};

// Backpressure predicate: returns true when the display is ready for another work unit.
// TFT: always true.  WS: display->displayReady() (queue-gated).
using BackpressFn = bool(*)();

//#error "displayObject  - menuGraphics.hpp"

class displayObject {
protected:
	class MYDISPLAY*		      _displayPtr;
	/** Set true only after Init(..., gfx, ...) with non-null gfx — single contract for all draw paths. */
	bool                          _displayContextBound{ false };

	/** Non-null only when _displayContextBound; otherwise rate-limited LOG_ERROR and nullptr. */
	MYDISPLAY* requireBoundDisplay(const char* operationTag);

	class MENU_GRAPHICS_SPRITE_T* mySprite[2];
	struct objectAttributes		_attribute;

	char				_displayStr[MAXDISPLAYSTR+1];

	const char*			_labelPtr;
	char				_statusStrLeft[MAXDISPLAYSTR+1];
	char				_statusStrRight[MAXDISPLAYSTR+1];
	bool				_labelFromFlash{ false };
	int8_t				_thickBorder{ 2 };

	// Following to be retired as redundant
	//textAttributes		_text;
	//dimension			_position;

	// Non-sprite: shared by Draw() and DrawSPlus — same drawDirect() for TFT and wsDisplay (wrapper differs).
	void drawDirect(MYDISPLAY* d, uint16_t x, uint16_t y, uint8_t* fontName, bool invert,
	                just jst, uint8_t border, bool verbose);
	void _finishDirectDrawState(drawState& ds, bool inverted);
	void _drawCharSpriteBody(drawState& ds, MYDISPLAY* display, bool inverted, just justify,
	                         uint8_t border, bool verbose);

public:

	struct drawString		_drawStr;

	const struct menuDescription* _menuDescPtr;

	displayObject(void);
	displayObject(MYDISPLAY*);

	class MYDISPLAY* getDisplayPtr() ;

	dimension getPosition() ;
	dimension getDrawPosition() ;
	just	  getDrawJustification() ;
	uint8_t	getDrawBorder() ;
	uint8_t	getDrawInvert() ;
	dimension getSize()		;
	objectColor getColor()	;
	
	void putPosition(uint16_t x, uint16_t y)	;
	void putColor(uint16_t fg, uint16_t bg)		;
	void putColor(uint16_t textcolor, uint16_t fillcolor, uint16_t outlinecolor) ;

	void putBorder(int8_t x) ;

	void putTextAttributes(struct textAttributes tA) ;
	void putObjectAttribute(struct objectAttributes oA) ;
	void putObjectAttribute(dimension origin, dimension size, objectColor color, textAttributes text, objectShape_t shape ) ;

	struct textAttributes getTextAttributes() ;
	struct objectAttributes getObjectAttribute() ;

	uint16_t getColor(int8_t Type) ;
	uint16_t getTextAttributes(menu_flags_t Type) ;

static	void		printtextAttribute(textAttributes txt) ;
static	void		printobjectAttributes(objectAttributes txt) ;
static  uint16_t	makeColor(uint16_t red, uint16_t green, uint16_t blue);
static	void		decomposeColor (uint16_t& red, uint16_t& green, uint16_t& blue, uint16_t color);
static  uint16_t	shadeColor(uint16_t color,  uint16_t percent);

		void Init(MYDISPLAY* gfx, objectAttributes	 attr, const char* label) ;
		void Init(MYDISPLAY* gfx, uint16_t		 x, uint16_t y, objectAttributes objA, textAttributes	textA, const char* label) ;

    	char* getFont() ;
    	char* getFont2() ;
    	void putFont(char*) ;
    	void putFont2(char*) ;

		void putShape(objectShape_t shape) ;
		void putSize(uint16_t x, uint16_t y) ;
		bool putText(const char* label) ;
		void putlabelFromFlash(bool x) ;
		bool textIsChanged(bool, bool=false);

		void Draw1S(uint16_t x, uint16_t y, uint8_t* fontName=nullptr, bool inv=false, just jst=jCENTER, uint8_t Border=0xf, bool verbose=false) ;
		void Draw1S(bool inverted = false, just justify=jCENTER, uint8_t border=0xf, bool verbose=false) ;

		void DrawS(uint16_t x, uint16_t y, uint8_t* fontName=nullptr, bool invert=false,
		           just jst=jCENTER, uint8_t border=0xf, bool verbose=false);

		// Non-sprite versions — draw directly to TFT (see drawDirect for arbitrary target).
		void Draw(uint16_t x, uint16_t y, uint8_t* fontName=nullptr, bool invert=false,
		           just jst=jCENTER, uint8_t border=0xf, bool verbose=false);
		void Draw1(uint16_t x, uint16_t y, uint8_t* fontName=nullptr, bool inv=false, just jst=jCENTER, uint8_t Border=0xf, bool verbose=false) ;
		void Draw1(bool inverted = false, just justify=jCENTER, uint8_t border=0xf, bool verbose=false) ;

		// Hybrid — per-char sprite draw with backpressure.  DrawState tracks per-screen progress.
		void DrawSPlus(drawState& ds, MYDISPLAY* display, textDrawingStyle, uint16_t x, uint16_t y, uint8_t* fontName=nullptr, bool invert=false,
		           just jst=jCENTER, uint8_t border=0xf, bool verbose=false);
		void Draw1SPlus(drawState& ds, MYDISPLAY* display, textDrawingStyle, uint16_t x, uint16_t y, uint8_t* fontName=nullptr, bool inv=false, just jst=jCENTER, uint8_t Border=0xf, bool verbose=false) ;
		void Draw1SPlus(drawState& ds, MYDISPLAY* display, textDrawingStyle, bool inverted=false, just justify=jCENTER, uint8_t border=0xf, bool verbose=false) ;

		uint8_t getShape() ;
		uint16_t getSize(int8_t Type) ;
		uint16_t getPosition(int8_t Type) ;
		const char* getLabel() ;
		void getLabel(char*, bool = false) ;
		void getLastLabel(char*, bool = false) ;

}; // displayObject Class

// Writable Window
//------------------
class displayPort : public displayObject {
protected:
	bool _redrawFlag;
	uint8_t _mode = {0};					//* generic flag container to enable toggle mode etc.

public:
		displayPort(void);
		displayPort(MYDISPLAY*);
		void putPrintFlag(bool);
		bool getPrintFlag();
		void putMode(uint8_t);
		uint8_t getMode();

};

// Window with multiple buttons
//-----------------------------------
class multiButtonObject : public displayObject {
protected:
	uint16_t			_mask{ 0xffff };
	int8_t				_rows = { 0 };  // 0 until Init(); safe for un-Init'd slots in MENU_TEMPLATE_ARRAY_SIZE arrays
	int8_t				_cols = { 0 };  // 0 until Init(); set by Init() to actual grid dimensions
	displayObject*		_Button[MAXBUTTONS] {};
	const char*			_txtStringPtr;
	bool				_buttonMenu{ true };
	bool				_redrawFlag{true};
	bool				_refreshFlag {true};
	bool				_menuFocus	{true};

public:
	multiButtonObject();

	void Init(MYDISPLAY* gfx, objectAttributes objA, int8_t rows, int8_t cols, const char* txtStr, bool buttonMenu = true) ;
	void Init(MYDISPLAY* gfx, const char* txtstrings, uint16_t x, uint16_t y, objectAttributes objA, textAttributes textA, int8_t rows, int8_t cols, bool buttonMenu = true) ;
	void Draw(multiDrawState& mds, MYDISPLAY* display, textDrawingStyle style, bool invert, int8_t selected, bool drawAll = false) ;

	void putColor (uint16_t textcolor, uint16_t fillcolor, uint16_t outlinecolor) ;

	void putButtonTexts(const char* text) ;
	void putButtonTexts(const struct menuDescription*) ;
	void putMask(uint16_t mask) ;
	void putButtonMenu(bool flag) ;

	void putPrintFlag(bool);
	bool getPrintFlag();
	void putRefreshFlag(bool);
	bool getRefreshFlag();
	void putMenuFocus(bool);
	bool getMenuFocus();

	void getStr( char*);

	// WS state-machine helpers — step the per-button WS machines from the drain loop.
	bool wsAllIdle() const;   // true when all button cells' _wsPhase == IDLE
	bool stepButtonsWs(MYDISPLAY* wsDisp = nullptr); // advance one pending button cell; returns true while any remain
	void invalidateAllRenderCaches();  // invalidate all button cells' WS render caches

};

constexpr int8_t _labelLEN=16;

struct menuDesc
{
	int pageType;
	char shortString[_labelLEN];
	char longString[_labelLEN];
	char menuString[6][_labelLEN];
	int menuAddress[6];
	//	int	menuLabel[6];
 };

class menuSelector {
protected:
	const struct menuDescription* _menuDescPtr;
	multiButtonObject* _pagePtr = nullptr;
	const char* _strPtr;
public:
	menuSelector();
	void getStr(char*);
	void Init(class multiButtonObject*, const char*, const struct menuDescription*, uint16_t, uint16_t, uint16_t) ;
	void Init(class multiButtonObject*, struct menuDescription*,  uint16_t, uint16_t, uint16_t) ;
	void putText(const char* str) ;
	void putPage(multiButtonObject* page) ;
	void drawPage(multiDrawState& mds, MYDISPLAY* display, textDrawingStyle style, uint16_t mask, uint16_t button, uint16_t bgColor = TFT_BLACK, uint16_t fgColor = TFT_BLACK, uint16_t txtColor = TFT_WHITE, bool drawAll=false) ;
	void drawBackground() ;
	const char* getStr();
	multiButtonObject* getPage() ;
};

// Free the static sprite cache used by DrawSPlus (reclaims up to 76.8 KB).
// Call after each display tick to keep the heap available between ticks.
void releaseDrawSprite();
/** Drop shared sprite + reset glyph pool (call from Menu::setupDisplay / display re-init). */
void releaseDrawSpriteHardReset();
