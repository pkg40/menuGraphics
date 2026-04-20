/********************************************************************************
 * menuGraphics.cpp — PKG_menuGraphicsRG
 *
 * drawable UI primitives wired from screen:: (menus.cpp): status windows, title band,
 * and button grid.  One displayObject is one bordered cell + text; multiButtonObject
 * owns a rows×cols array of them; menuSelector attaches menuDescription and calls
 * drawPage() for a state-machine page.
 *
 * Drawing stacks
 * --------------
 *  • Direct: Draw / Draw1 / DrawS / Draw1S → drawDirect(MYDISPLAY*) — fills inset
 *    rect, borders, then drawMenuStringInCell (VLW or GFXfont).  Used for TFT and
 *    wsDisplay “glyph” path when menuDrawSPlusPath() == directGlyph.
 *  • Stateful sprite: DrawSPlus / Draw1SPlus(drawState&, …) — updates per-target
 *    drawState (charPos, lastString, redraw) for WS backpressure and incremental
 *    char sends.  Dispatch: display->menuDrawSPlusPath() + resolveMenuDrawPath().
 *  • _drawCharSpriteBody — one thin sprite per glyph, fixed cell widths from
 *    MYDISPLAY::getFontSlotWidth(ch, sprite); borders after chars.
 *
 * Globals: s_sprite / s_sprW / s_sprH — shared by DrawSPlus paths; deleteSprite in
 * releaseDrawSprite() each tick (see baseApp) so heap returns before more WS data.
 ********************************************************************************/

#include <stdint.h>
#include <cstring>
#include "menuGraphics.hpp"
#include "commonConstants.hpp"
#ifndef APP_MENU_TABLES_HEADER
  #if defined(USE_TEMPLATE_APP)
    #define APP_MENU_TABLES_HEADER "templateMenuTables.h"
  #else
    #define APP_MENU_TABLES_HEADER "motorControllerMenuTables.h"
  #endif
#endif
#include APP_MENU_TABLES_HEADER

// ---------------------------------------------------------------------------
// Global sprite — one persistent MENU_GRAPHICS_SPRITE_T shared by all DrawSPlus calls.
// Type comes from display wrapper when DISPLAYDRIVER_TFTESPI (see MENU_GRAPHICS_SPRITE_T).
// ---------------------------------------------------------------------------
static MENU_GRAPHICS_SPRITE_T* s_sprite = nullptr;
static int32_t      s_sprW   = 0;
static int32_t      s_sprH   = 0;

// Minimum per-character pixel advance used when textWidth measurement returns zero
// or negative (e.g. unsupported glyph, font not loaded).  GFX font default is 6 px.
// NOTE: VLW glyph slot width/height sizing is now consolidated in
// PKG_TFT_eSPI_displayWrapper (see getFontSlotWidth / getSpriteMaxAscent).
// All constants live as constexpr in the wrapper header.

// ESP32 pointer range check — reject addresses outside DRAM/IRAM/flash-cache
// that would LoadProhibited in strncpy.  Returns "" for bad pointers.
#if defined(ARDUINO_ARCH_ESP32) || defined(ESP32)
static inline const char* safeCStr(const char* p) {
    if (!p) return "";
    const uintptr_t a = reinterpret_cast<uintptr_t>(p);
    // DRAM  0x3FF8_0000 – 0x3FFF_FFFF  (also covers .rodata in DROM 0x3F40_0000+)
    if (a >= 0x3F400000u && a < 0x40000000u) return p;
    // IRAM / flash cache  0x4007_0000 – 0x400C_2000 (PROGMEM strings)
    if (a >= 0x40070000u && a <= 0x400C2000u) return p;
    // Anything outside these ranges (e.g. 0xe63bc000) is bogus
    return "";
}
#else
static inline const char* safeCStr(const char* p) { return p ? p : ""; }
#endif


//=============================================================================
// displayPort — lightweight “window” facet: print flag + display mode
//
// screen::commitRedrawFlags() consumes getPrintFlag() and sets PerScreenDS::redraw.
// Does not own geometry; the embedded displayObject side holds origin/size/text.
//=============================================================================
displayPort::displayPort(void) {
	LOG_DEBUG(LOG_CAT_SYSTEM, "displayPort::displayPort -");
};

displayPort::displayPort(MYDISPLAY* ptr) { 
	_displayPtr = ptr;
	LOG_DEBUG(LOG_CAT_SYSTEM, "displayPort::displayPort -");
};

void displayPort::putPrintFlag(bool flag) 	{ _redrawFlag=flag; };
bool displayPort::getPrintFlag() 			{ return(_redrawFlag); }
uint8_t displayPort::getMode() 			{ return(_mode); }
void displayPort::putMode(uint8_t mode) { _mode=mode; }

//=============================================================================
// displayObject — one labeled rectangle (attributes + _drawStr) on a MYDISPLAY*
//
// Geometry: _attribute.origin / size / color / text (font pointer, colors).
// Label: _drawStr.str; putText copies previous string to lastStr for change detection.
//=============================================================================

displayObject::displayObject() { 
	_displayPtr = nullptr;
	std::memset(&_drawStr, 0, sizeof(_drawStr));
};

// Pack 8/8/8 RGB into TFT_eSPI RGB565 (5-6-5).
uint16_t displayObject::makeColor(uint16_t red, uint16_t green, uint16_t blue)
{
	uint16_t	r=red, g=green, b=blue;
	return (((r>>3)<<11) + ((g>>2)<<5) + ((b>>3)<<0));
}

// Split RGB565 into approximated 8-bit components (inverse of makeColor).
void displayObject::decomposeColor (uint16_t& red, uint16_t& green, uint16_t& blue, uint16_t color)
{
	blue = (color & 0x1f)<< 3;
	green = (color & 0x7e0) >> 3;
	red = (color & 0xF800) >> 8;
}

// Lighten/darken by bumping non-zero channels (increment scaled per channel).
uint16_t displayObject::shadeColor(uint16_t color,  uint16_t increment)
{
	uint16_t red, green, blue;
	decomposeColor(red, green, blue, color);
	if (red) {red = red +  (increment<<3);}
	if (green) { green = green + (increment<<4);}
	if (blue) {blue = blue + (increment<<3);}
	return ( makeColor( red, green, blue));
}

// --- Font name hooks (stubs): reserved for future font-by-name selection ---
    char* displayObject::getFont() {				//TODO Presently does nothing
			char* tmp = nullptr;
//			tmp = &_drawStr.fontName[0]; 
			return tmp;
	}

    char* displayObject::getFont2() {				//TODO Presently does nothing
			char* tmp = nullptr;
//			tmp = &_drawStr.fontName[0]; 
			return tmp;
	}

    void displayObject::putFont(char* name) {				//TODO presently does nothing
			char tmpStr[MAXFONTNAMELEN];
		strncpy(tmpStr, name, MAXFONTNAMELEN); 
	}

    void displayObject::putFont2(char* name) {				//TODO presently does nothing
			char tmpStr[MAXFONTNAMELEN];
		strncpy(tmpStr, name, MAXFONTNAMELEN); 
	}

// --- Geometry / color / text attribute accessors (stored in _attribute, _drawStr) ---
	MYDISPLAY* displayObject::getDisplayPtr() { return(_displayPtr); }

	dimension displayObject::getDrawPosition() { return(_drawStr.origin); }
	just displayObject::getDrawJustification() { return(_drawStr.justify); }
	uint8_t displayObject::getDrawBorder() { return(_drawStr.border); }
	uint8_t displayObject::getDrawInvert() { return(_drawStr.invert); }

	dimension displayObject::getPosition() { return(_attribute.origin); }
	dimension displayObject::getSize()		{ return(_attribute.size); }
	objectColor displayObject::getColor()	{ return(_attribute.color); }
	
	void displayObject::putPosition(uint16_t x, uint16_t y)	{
		_attribute.origin.x = x;
		_attribute.origin.y = y;
	}
	void displayObject::putColor(uint16_t fg, uint16_t bg)		{ _attribute.color.fg = fg; _attribute.color.bg = bg; }
	void displayObject::putColor(uint16_t textColor, uint16_t fillColor, uint16_t borderColor) {
		_attribute.text.color   = textColor;
		_attribute.color.fg 	= borderColor;
		_attribute.color.bg 	= fillColor;
	}

	void displayObject::putBorder(int8_t x) { _thickBorder = x; }

// Full textAttributes snapshot (font pointer, size, colors) for this object.
	struct textAttributes displayObject::getTextAttributes() { return(_attribute.text); }

	void displayObject::putTextAttributes(struct textAttributes tA) {
		_attribute.text.size       = tA.size;
		_attribute.text.font       = tA.font;
		_attribute.text.freeFont   = tA.freeFont;
		_attribute.text.fontWidth  = tA.fontWidth;
		_attribute.text.fontHeight = tA.fontHeight;
		_attribute.text.color      = tA.color;
	}

	struct objectAttributes displayObject::getObjectAttribute() { return(_attribute); }

	void displayObject::putObjectAttribute(dimension origin, dimension size, objectColor color, textAttributes text, objectShape_t shape ) {
		_attribute.origin.x		= origin.x;
		_attribute.origin.y		= origin.y;
		_attribute.size.x		= size.x;
		_attribute.size.y		= size.y;
		_attribute.color.fg		= color.fg;
		_attribute.color.bg		= color.bg;
		_attribute.text			= text;
		_attribute.shape		= shape;
	}

// Replace entire objectAttributes (origin, size, colors, nested text, shape).
	void displayObject::putObjectAttribute(struct objectAttributes oA) {
		_attribute.origin.x = oA.origin.x;
		_attribute.origin.y = oA.origin.y;
		_attribute.size.x = oA.size.x;
		_attribute.size.y = oA.size.y;
		_attribute.color.fg = oA.color.fg;
		_attribute.color.bg = oA.color.bg;
		_attribute.text = oA.text;
		_attribute.shape = oA.shape;
	}


	uint16_t displayObject::getColor(int8_t Type) {
		if (Type == BGCOLOR)      return _attribute.color.bg;
		else if (Type == FGCOLOR) return _attribute.color.fg;
		else if (Type == BORDERCOLOR) return _attribute.color.fg;
		else if (Type == TEXTCOLOR) return _attribute.text.color;
		else                return -1;
	}

	uint16_t displayObject::getTextAttributes(menu_flags_t Type) {
		if (Type == TEXTCOLOR)     return _attribute.text.color;
		if (Type == TEXTSIZE)     return _attribute.text.size;
		return static_cast<uint16_t>(-1);
	}

// Debug: Serial dump of textAttributes (development aid).
void displayObject::printtextAttribute(textAttributes txt) {
		Serial.printf("font = "); Serial.println(txt.font);
		Serial.printf("freeFont = %x\n", reinterpret_cast<int>(txt.freeFont));
		Serial.printf("fontWidth = "); Serial.println(txt.fontWidth);
		Serial.printf("fontHeight = "); Serial.println(txt.fontHeight);
		Serial.printf("color = "); Serial.println(txt.color);
	};

void displayObject::printobjectAttributes(objectAttributes txt) {
		Serial.printf("origin = %d/%d\n", txt.origin.x, txt.origin.y);
		Serial.printf("size = %d/%d\n", txt.size.x, txt.size.y);
		Serial.printf("color = %x/%x\n", txt.color.fg, txt.color.bg);
		printtextAttribute(txt.text);
		Serial.printf("shape = "); Serial.println(static_cast<int>(txt.shape));
};

// Current label buffer (NUL-terminated within MAXDISPLAYSTR).
const char* displayObject::getLabel() { return _drawStr.str; }

// Copy current label to rtnStr (truncated to MAXDISPLAYSTR).
void displayObject::getLabel(char* rtnStr, bool verbose) { 
	if (verbose) Serial.printf("getLabel - %s\n", _drawStr.str);
	strncpy(rtnStr, _drawStr.str, MAXDISPLAYSTR);
}

void displayObject::getLastLabel(char* rtnStr, bool verbose) { 
	if (verbose) Serial.printf("getLabel - %s\n", _drawStr.lastStr);
	strncpy(rtnStr, _drawStr.lastStr, MAXDISPLAYSTR);
}

// Initialize from full objectAttributes + label; sets _displayPtr and copies attr/text.
	void displayObject::Init(MYDISPLAY* gfx, objectAttributes	 attr, const char* label) {
		_displayPtr = gfx;
//		for (int i=0; i<sizeof(mySprite); i++){
//			mySprite[i] = gfx;
//			mySprite[i] = gfx;
//		}
		this->putObjectAttribute(attr);
		this->putPosition(attr.origin.x, attr.origin.y);
		this->putTextAttributes(attr.text);
		this->putText(label);
	};

// Initialize at explicit (x,y) with separate object + text attributes and label.
	void displayObject::Init(MYDISPLAY* gfx, uint16_t		 x, uint16_t y,
				objectAttributes objA, textAttributes	textA,
				const char* label)
	{
		_displayPtr = gfx;
		this->putPosition(x, y);
		putObjectAttribute(objA);
		this->putTextAttributes(textA);
		this->putText(label);
	}

	void displayObject::putShape(objectShape_t shape)	{_attribute.shape = shape;}
	void displayObject::putSize(uint16_t x, uint16_t y) {_attribute.size.x = x; _attribute.size.y = y;}

// Copy label into _drawStr.str (via safeCStr); stash previous in lastStr.
// Return value is non-zero if new label differs from previous (strncmp).
	bool displayObject::putText(const char* label)		{
		label = safeCStr(label);
		strncpy(_drawStr.lastStr, _drawStr.str, MAXDISPLAYSTR);
		strncpy(_drawStr.str, label, MAXDISPLAYSTR);
		_drawStr.str2[0] = '\0';
		return (strncmp(_drawStr.lastStr, _drawStr.str, MAXDISPLAYSTR));
	};

// Compare str vs str2 pair to lastStr/lastStr2; optionally copy forward when changed.
// Used by screen::evaluateChanges for status windows (blink, timers, etc.).
	bool displayObject::textIsChanged( bool updateLast, bool verbose)	{ 
//		if (verbose) Serial.printf("\nIsTextChanged - old=%s, new=%s\n", _drawStr.lastStr, _drawStr.str);
		int flag = strncmp(_drawStr.lastStr, _drawStr.str, MAXDISPLAYSTR);
		flag += strncmp(_drawStr.lastStr2, _drawStr.str2, MAXDISPLAYSTR);
		if (flag != 0 && verbose && updateLast) {
			LOG_DEBUG(LOG_CAT_DISPLAY, "textIsChanged? old=%s new=%s flag=%d", _drawStr.lastStr, _drawStr.str, flag);
		}
		if (flag != 0 && updateLast) {
			strncpy(_drawStr.lastStr, _drawStr.str, MAXDISPLAYSTR);
			strncpy(_drawStr.lastStr2, _drawStr.str2, MAXDISPLAYSTR);
		}
		return (flag == 0 ? false : true);
	};

	void displayObject::putlabelFromFlash(bool x)		{ _labelFromFlash = x; }

	// DrawS — direct full-cell paint to _displayPtr only (no drawState, no WS batching).
	// Fills inner rect, draws borders, loads VLW/GFX font, one drawString centered in cell.
	void displayObject::DrawS(uint16_t x, uint16_t y, uint8_t* fontName, bool inverted, just justify, uint8_t border, bool verbose)
	{
		uint16_t fillColor, textColor;
		int32_t ox = _attribute.origin.x;
		int32_t oy = _attribute.origin.y;
		int32_t sx = _attribute.size.x;
		int32_t sy = _attribute.size.y;

		if (!inverted) 	{ fillColor = _attribute.color.bg; textColor = _attribute.text.color; }
		else 			{ textColor = _attribute.color.bg; fillColor = _attribute.text.color; }

		// Fill background directly on TFT — inset by BORDERWIDTH so fill stays inside the border
		_displayPtr->fillRect(ox + BORDERWIDTH, oy + BORDERWIDTH, sx - 2*BORDERWIDTH, sy - 2*BORDERWIDTH, fillColor);

		// Draw borders directly on TFT (screen-absolute coordinates)
		uint16_t borderColor = _attribute.color.fg;
		for (int x=0; x<BORDERWIDTH; x++) {
			if ( border & TOPBORDER ) 	{ _displayPtr->drawFastHLine(ox, oy+x, sx, borderColor); }
			if ( border & LEFTBORDER ) 	{ _displayPtr->drawFastVLine(ox+x, oy, sy, borderColor); }
			if ( border & BOTTOMBORDER ){ _displayPtr->drawFastHLine(ox, oy+sy-x, sx, borderColor); }
			if ( border & RIGHTBORDER ) { _displayPtr->drawFastVLine(ox+sx-x, oy, sy, borderColor); }
		}

		char tmpc[MAXDISPLAYSTR+1];
		if (_labelFromFlash) { strncpy_P(tmpc, _drawStr.str, MAXDISPLAYSTR); }
		else {
			strncpy(tmpc, _drawStr.str, MAXDISPLAYSTR);
		    if (verbose) Serial.printf("\nDrawS - tmpc-%s, _drawStr-%s\n", tmpc, _drawStr.str);
		}

		// Set font on TFT
#if USE_VLW_FONTS
	#if USE_SPIFFS_FONTS
			char tmpStr[MAXFONTNAMELEN];
			snprintf(tmpStr,MAXFONTNAMELEN,"/%s.vlw",(unsigned char*)_attribute.text.freeFont);
			if (SPIFFS.exists(tmpStr)) {
		 		_displayPtr->loadFont(tmpStr);
			}
			else {
 				_displayPtr->loadFont(_attribute.text.freeFont);
			}
	#else
 		_displayPtr->loadFont(_attribute.text.freeFont);
	#endif
#else
 		_displayPtr->setFreeFont(_attribute.text.freeFont);
#endif

		if (justify==jLEFT) 		{_displayPtr->setTextDatum(CR_DATUM);}			//* Left Justify
		else if (justify==jRIGHT) 	{_displayPtr->setTextDatum(CL_DATUM);}			//* Right Justify
		else  						{_displayPtr->setTextDatum(CC_DATUM);}			//* Center Justify

  		_displayPtr->setTextColor(textColor, fillColor);
#if USE_VLW_FONTS
  		_displayPtr->drawString(tmpc, ox + sx/2, oy + sy/2 + sy/16);
#else
  		_displayPtr->drawString(tmpc, ox + sx/2, oy + sy/2);
#endif
		if (verbose) Serial.printf("DrawS - %s\n", tmpc);

#if USE_VLW_FONTS
  		_displayPtr->unloadFont();
#endif
	} //DrawS

	// Draw1S(x,y,…) — forwards to DrawS; x/y arguments are currently unused (origin from attributes).
	void displayObject::Draw1S(uint16_t x, uint16_t y, uint8_t* fontName, bool inv, just just, uint8_t border, bool verbose)
	{
		DrawS(0, 0, fontName, inv, just, border, verbose);
//		DrawS(x, y, fontName, inv, just, border, verbose);
	} //* End Draw1

	// Draw1S(invert,…) — same as Draw1S with explicit coordinates but uses _attribute.origin.
	void displayObject::Draw1S(bool inverted, just justify, uint8_t border, bool verbose) {
		this->Draw1S(_attribute.origin.x, _attribute.origin.y, nullptr, inverted, justify, border, verbose);
	}

	// drawDirect — render this object’s label onto arbitrary MYDISPLAY* (TFT or wsDisplay).
	// Applies inset fill, borders (ALLBORDERS draws closed rect per ring), then
	// applyMenuFont + drawMenuStringInCell + releaseMenuFont when freeFont is set.
	void displayObject::drawDirect(MYDISPLAY* d, uint16_t x, uint16_t y, uint8_t* fontName, bool inverted, just justify, uint8_t border, bool verbose, const char* ev)
	{
		if (!d) return;

		uint16_t fillColor, textColor;

		if (!inverted) 	{ fillColor = _attribute.color.bg; textColor = _attribute.text.color; }
		else 			{ textColor = _attribute.color.bg; fillColor = _attribute.text.color; }

		const int32_t ox = (int32_t)_attribute.origin.x;
		const int32_t oy = (int32_t)_attribute.origin.y;
		const int32_t sx = (int32_t)_attribute.size.x;
		const int32_t sy = (int32_t)_attribute.size.y;
		const int32_t innerW = sx - 2 * (int32_t)BORDERWIDTH;
		const int32_t innerH = sy - 2 * (int32_t)BORDERWIDTH;

		// Fill background — inset by BORDERWIDTH (clamp so w/h never go negative)
		if (innerW > 0 && innerH > 0) {
			d->fillRect(ox + BORDERWIDTH, oy + BORDERWIDTH, innerW, innerH, fillColor, ev);
		}

		// Draw borders
		uint16_t borderColor = _attribute.color.fg;
		if (border == ALLBORDERS) {
			for (int i = 0; i < BORDERWIDTH; i++) {
				int32_t x0 = ox + i;
				int32_t y0 = oy + i;
				int32_t w0 = sx - 2 * i;
				int32_t h0 = sy - 2 * i;
				if (w0 > 0 && h0 > 0) {
					d->drawFastHLine(x0, y0, w0, borderColor);
					d->drawFastHLine(x0, y0 + h0 - 1, w0, borderColor);
					d->drawFastVLine(x0, y0, h0, borderColor);
					d->drawFastVLine(x0 + w0 - 1, y0, h0, borderColor);
				}
			}
		} else {
			for (int i = 0; i < BORDERWIDTH; i++) {
				if (border & TOPBORDER)    { d->drawFastHLine(ox, oy + i, sx, borderColor); }
				if (border & LEFTBORDER)   { d->drawFastVLine(ox + i, oy, sy, borderColor); }
				if (border & BOTTOMBORDER) { d->drawFastHLine(ox, oy + sy - 1 - i, sx, borderColor); }
				if (border & RIGHTBORDER)  { d->drawFastVLine(ox + sx - 1 - i, oy, sy, borderColor); }
			}
		}

		// Get text
		char tmpc[MAXDISPLAYSTR+1];
		if (_labelFromFlash) { strncpy_P(tmpc, _drawStr.str, MAXDISPLAYSTR); }
		else {
			strncpy(tmpc, _drawStr.str, MAXDISPLAYSTR);
			if (verbose) Serial.printf("\nDraw - tmpc-%s, _drawStr-%s\n", tmpc, _drawStr.str);
		}
		tmpc[MAXDISPLAYSTR] = '\0';

		const int32_t ix = ox + (int32_t)BORDERWIDTH;
		const int32_t iy = oy + (int32_t)BORDERWIDTH;
		const int32_t iw = innerW;
		const int32_t ih = innerH;

		if (iw > 0 && ih > 0 && _attribute.text.freeFont) {
#if USE_VLW_FONTS
	#if USE_SPIFFS_FONTS
			char tmpStr[MAXFONTNAMELEN];
			snprintf(tmpStr, MAXFONTNAMELEN, "/%s.vlw", (unsigned char*)_attribute.text.freeFont);
			if (SPIFFS.exists(tmpStr)) {
				d->applyMenuFontFromVlwPath(tmpStr);
			} else {
				d->applyMenuFont(_attribute.text.freeFont);
			}
	#else
			d->applyMenuFont(_attribute.text.freeFont);
	#endif
#else
			d->applyMenuFont(_attribute.text.freeFont);
#endif
			d->drawMenuStringInCell(ix, iy, iw, ih, tmpc, textColor, fillColor, (uint8_t)justify);
			if (verbose) Serial.printf("Draw - %s\n", tmpc);
			d->releaseMenuFont();
		}
	} // drawDirect

	// Draw — drawDirect to the object’s bound _displayPtr.
	void displayObject::Draw(uint16_t x, uint16_t y, uint8_t* fontName, bool inverted, just justify, uint8_t border, bool verbose)
	{
		drawDirect(_displayPtr, x, y, fontName, inverted, justify, border, verbose);
	} //Draw

	// After a one-shot direct draw, mark drawState consistent (no incremental charPos path).
	void displayObject::_finishDirectDrawState(drawState& ds, bool inverted)
	{
		char tmpc[MAXDISPLAYSTR+1];
		if (_labelFromFlash) { strncpy_P(tmpc, _drawStr.str, MAXDISPLAYSTR); }
		else                 { strncpy(tmpc, _drawStr.str, MAXDISPLAYSTR); }
		tmpc[MAXDISPLAYSTR] = '\0';
		strncpy(ds.lastString, tmpc, MAXDISPLAYSTR);
		ds.lastString[MAXDISPLAYSTR] = '\0';
		ds.lastInverted   = inverted;
		ds.lastTotalWidth = 0;
		ds.redraw  = false;
		ds.charPos = 0;
	}

	// Draw1 / Draw1(bool) — non-sprite wrappers; coordinates passed to Draw are ignored (see Draw1S).
	void displayObject::Draw1(uint16_t x, uint16_t y, uint8_t* fontName, bool inv, just just, uint8_t border, bool verbose)
	{
		Draw(0, 0, fontName, inv, just, border, verbose);
	} //* End Draw1

	void displayObject::Draw1(bool inverted, just justify, uint8_t border, bool verbose) {
		this->Draw1(_attribute.origin.x, _attribute.origin.y, nullptr, inverted, justify, border, verbose);
	}

	/*
	 * === Archived reference: DrawSPlusOlde (not compiled) ===
	 * Earlier hybrid / render-state experiment; kept for comparison.  Do not enable without
	 * reconciling with current menuDrawSPlusPath + drawState / wsDisplay batching.
	// Hybrid Draw — direct TFT for bg+borders (web mirror JSON), sprite for text (fast on physical TFT)
	// pushImage is NOT mirrored to WS — web sees background rects + border lines only.
	//--------------------------
	void displayObject::DrawSPlusOlde(uint16_t x, uint16_t y, uint8_t* fontName, bool inverted, just justify, uint8_t border, bool verbose)
	{
#if DRAW_MODE == DRAW_NONSPRITE
		// All draws direct to TFT — wsDisplay (wsTftMirror) drawChar overrides stream text as JSON to the browser.
		Draw(x, y, fontName, inverted, justify, border, verbose);
		return;

#elif DRAW_MODE == DRAW_CHARSPRITE

		// Invert text and bg colors if invert flag is set
		// WHy so many different color storage places? CLean it up.
		uint16_t fillColor = inverted ? _attribute.text.color : _attribute.color.bg;
		uint16_t textColor = inverted ? _attribute.color.bg   : _attribute.text.color;

		// Get origin and size from object attributes
		int32_t ox = _attribute.origin.x;
		int32_t oy = _attribute.origin.y;
		int32_t sx = _attribute.size.x;
		int32_t sy = _attribute.size.y;
		uint16_t borderColor = _attribute.color.fg;

		// ---- Get text string and measure it length -
		char tmpc[MAXDISPLAYSTR+1];
		if (_labelFromFlash) { strncpy_P(tmpc, _drawStr.str, MAXDISPLAYSTR); }
		else                 { strncpy(tmpc, _drawStr.str, MAXDISPLAYSTR); }
		tmpc[MAXDISPLAYSTR] = '\0';
		int len = strlen(tmpc);

		// Detect actual content/state changes for targeted WS arming.
		// TODO I think this is all not needed
		bool textChanged   = _rs.hasDrawn && (strncmp(tmpc, _rs.renderedStr, MAXDISPLAYSTR) != 0);
		bool invertChanged = (inverted != _rs.lastInverted);

		// Base fullRedraw: first draw, text content change, or invert-state change.
		// totalWidth-change (proportional font reflow) is checked inside if(len>0) below.
		bool fullRedraw = !_rs.hasDrawn || textChanged || invertChanged;

		// WS snapshot accumulators — populated inside len>0 block if render succeeds
		int wsTextX = 0, wsSprH = 0, wsMaxAdvW = 0;
		int wsCharAdv[MAXDISPLAYSTR + 1] = {};
		bool charRenderOk = true;

		if (len == 0) {
			// Empty string: clear background if this is a forced repaint.
			if (fullRedraw) {
				Serial.printf("[T-F] %d,%d empty fill=%04X\n", (int)ox, (int)oy, fillColor);
				_displayPtr->fillRect(ox + BORDERWIDTH, oy + BORDERWIDTH, sx - 2*BORDERWIDTH, sy - 2*BORDERWIDTH, fillColor);
			}
			_rs.lastTotalWidth = 0;
		} else {  // len > 0
			// ---- Set font on _displayPtr for measurement ----------------------
#if USE_VLW_FONTS
		#if USE_SPIFFS_FONTS
			char tmpStr[MAXFONTNAMELEN];
			snprintf(tmpStr, MAXFONTNAMELEN, "/%s.vlw", (unsigned char*)_attribute.text.freeFont);
			if (SPIFFS.exists(tmpStr))  _displayPtr->loadFont(tmpStr);
			else                        _displayPtr->loadFont(_attribute.text.freeFont);
		#else
			_displayPtr->loadFont(_attribute.text.freeFont);
		#endif
#else
			_displayPtr->setFreeFont(_attribute.text.freeFont);
#endif
			// ---- Compute per-char xAdvance via textWidth trick ----------------
			// textWidth("XX") - textWidth("X") = xAdvance for char 'X'
			// (avoids last-char-path truncation in textWidth of a single char)
			int charAdv[MAXDISPLAYSTR + 1];
			int maxAdvW = 0, totalWidth = 0;
			for (int i = 0; i < len; i++) {
				char sc[2]   = { tmpc[i], '\0' };
				char pair[3] = { tmpc[i], tmpc[i], '\0' };
				int adv = _displayPtr->textWidth(pair) - _displayPtr->textWidth(sc);
				if (adv <= 0) adv = _displayPtr->textWidth(sc);
				if (adv <= 0) adv = VLW_GLYPH_SLOT_MIN_W;
				charAdv[i] = adv;
				if (adv > maxAdvW) maxAdvW = adv;
				totalWidth += adv;
			}
			if (maxAdvW <= 0) maxAdvW = 8;

			// Sprite height = inside-border height; pushed offset by border
			int sprH = sy - 2 * BORDERWIDTH;
			if (sprH < 4) sprH = 4;

			// ---- Horizontal text start for justification ----------------------
			int textX;
			if (justify == jLEFT)        { textX = ox + BORDERWIDTH + 2; }
			else if (justify == jRIGHT)  { textX = ox + sx - BORDERWIDTH - 2 - totalWidth; }
			else            { textX = ox + (sx - totalWidth) / 2; }

			// --- Proportional font reflow check --------------------------------
			// With a proportional font + jCENTER/jRIGHT, if any character's advance
			// width changes, ALL character X positions shift. Force a full repaint.
			fullRedraw = fullRedraw || (totalWidth != _rs.lastTotalWidth);
			_rs.lastTotalWidth = totalWidth;

			// ---- Background fill (conditional on fullRedraw) ------------------
			if (fullRedraw) {
				Serial.printf("[T-F] %d,%d '%s' fill=%04X txt=%04X\n", (int)ox, (int)oy, tmpc, fillColor, textColor);
				_displayPtr->fillRect(ox + BORDERWIDTH, oy + BORDERWIDTH, sx - 2*BORDERWIDTH, sy - 2*BORDERWIDTH, fillColor);
			}

			// ---- Acquire / resize global sprite (maxAdvW × sprH) --------------
			if (!s_sprite) {
				s_sprite = new MENU_GRAPHICS_SPRITE_T(_displayPtr);
				s_sprW = charAdv;  s_sprH = sprH;
			}
//			if (maxAdvW != s_sprW || sprH != s_sprH) {
//				s_sprite->deleteSprite();
//				if (!s_sprite->createSprite(maxAdvW, sprH)) {
//					s_sprW = 0;  s_sprH = 0;
//#if USE_VLW_FONTS
//					_displayPtr->unloadFont();
//#endif
//					_rs.lastString[0] = '\0';   // force full redraw on next call
//					charRenderOk = false;
//					goto draw_borders;
//				}
//				s_sprW = maxAdvW;  s_sprH = sprH;
			}

			// ---- Set font on sprite -------------------------------------------
#if USE_VLW_FONTS
		#if USE_SPIFFS_FONTS
			if (SPIFFS.exists(tmpStr))  s_sprite->loadFont(tmpStr);
			else                        s_sprite->loadFont(_attribute.text.freeFont);
		#else
			s_sprite->loadFont(_attribute.text.freeFont);
		#endif
#else
			s_sprite->setFreeFont(_attribute.text.freeFont);
#endif
			s_sprite->setTextColor(text, fillColor);
			s_sprite->setTextDatum(CL_DATUM);

			// ---- Render each character to TFT via sprite (WS suppressed) ------
			// sendSpriteBitmap calls are deferred to stepWsUpdate() for throttled WS delivery.
			{
			    // initialize the character X position to the sprite position
				curX = charPos*charAdv;
				for (int i = 0; i < len; i++) {
					char sc[2] = { tmpc[i], '\0' };
					if (tmpc[i] != lastString[i]) {
						s_sprite->fillSprite(fillColor);
						s_sprite->drawString(sc, 0, sprH / 2);
						s_sprite->pushSprite(curX, oy + BORDERWIDTH);  // TFT only (WS suppressed)
						charPos++;
					}
					else {
						break;
					}
	//TODO left off here need to add backpressure gate to sprite generation and push.
				}
			}

#if USE_VLW_FONTS
			s_sprite->unloadFont();
			_displayPtr->unloadFont();
#endif

			// ---- Capture layout snapshot for the WS pass ---------------------
			wsTextX   = textX;
			wsSprH    = sprH;
			wsMaxAdvW = maxAdvW;
			for (int i = 0; i < len; i++) wsCharAdv[i] = charAdv[i];
		}  // end len > 0

		// Update TFT render cache (tracks what TFT currently shows for next diff check)
		strncpy(_rs.renderedStr, tmpc, MAXDISPLAYSTR);
		_rs.renderedStr[MAXDISPLAYSTR] = '\0';
		_rs.lastInverted = inverted;
		_rs.hasDrawn = true;

		// ---- Borders drawn LAST — overwrite any sprite edge bleed ------------
		draw_borders:
		for (int i = 0; i < BORDERWIDTH; i++) {
			if (border & TOPBORDER)    { _displayPtr->drawFastHLine(ox, oy + i, sx, borderColor); }
			if (border & LEFTBORDER)   { _displayPtr->drawFastVLine(ox + i, oy, sy, borderColor); }
			if (border & BOTTOMBORDER) { _displayPtr->drawFastHLine(ox, oy + sy - 1 - i, sx, borderColor); }
			if (border & RIGHTBORDER)  { _displayPtr->drawFastVLine(ox + sx - 1 - i, oy, sy, borderColor); }
		}

		// ---- Arm WS state machine for throttled mirror of TFT pass ----------
		if (!charRenderOk) {
			_rs.phase = RenderState::Phase::IDLE;   // sprite failure: WS deferred until next repaint
		} else if (fullRedraw) {
			// Content or state changed — arm WS with fresh snapshot.
			// Re-arms even if WS is mid-delivery: the latest TFT content takes priority.
			Serial.printf("[ARM] %d,%d '%s' inv=%d len=%d\n", (int)ox, (int)oy, tmpc, inverted, len);
			_rs.inverted   = inverted;
			_rs.border     = border;
			_rs.fullRedraw = true;
			_rs.len        = (int8_t)len;
			_rs.textX      = wsTextX;
			_rs.sprH       = wsSprH;
			_rs.maxAdvW    = wsMaxAdvW;
			for (int i = 0; i < len; i++) _rs.charAdv[i] = wsCharAdv[i];
			strncpy(_rs.str, tmpc, MAXDISPLAYSTR);
			_rs.str[MAXDISPLAYSTR] = '\0';
			_rs.charIdx = 0;
			_rs.phase = RenderState::Phase::FILL;
		}
		// else: nothing changed — leave _rs.phase as-is
		//       (in-progress WS delivery continues undisturbed; idle stays idle)

#else  // DRAW_FULLSPRITE
		uint16_t fillColor = inverted ? _attribute.text.color : _attribute.color.bg;
		uint16_t textColor = inverted ? _attribute.color.bg   : _attribute.text.color;

		int32_t ox = _attribute.origin.x;
		int32_t oy = _attribute.origin.y;
		int32_t sx = _attribute.size.x;
		int32_t sy = _attribute.size.y;
		uint16_t borderColor = _attribute.color.fg;

		// ---- Acquire (or resize) global sprite --------------------------------
		// Full-window sprite: bg + borders + text all rendered atomically via
		// pushSprite for flicker-free TFT display.
		if (!s_sprite) {
			s_sprite = new MENU_GRAPHICS_SPRITE_T(_displayPtr);
			s_sprW = 0;  s_sprH = 0;
		}

			// ---- Set font on sprite -------------------------------------------
#if USE_VLW_FONTS
		#if USE_SPIFFS_FONTS
			if (SPIFFS.exists(tmpStr))  s_sprite->loadFont(tmpStr);
			else                        s_sprite->loadFont(_attribute.text.freeFont);
		#else
			s_sprite->loadFont(_attribute.text.freeFont);
		#endif
#else
			s_sprite->setFreeFont(_attribute.text.freeFont);
#endif
			s_sprite->setTextColor(text, fillColor);
			s_sprite->setTextDatum(CL_DATUM);

			// ---- Render each character  to sprite
			// initialize the character X position to the sprite position
			curX = charPos*charAdv;
			for (int i = 0; i < len; i++) {
				char sc[2] = { tmpc[i], '\0' };
				if (tmpc[i] != lastString[i] && displayPtr->displayReady()) {
					s_sprite->fillSprite(fillColor);
					s_sprite->drawString(sc, 0, sprH / 2);
					s_sprite->pushSprite(curX, oy + BORDERWIDTH);  // TFT only (WS suppressed)
					charPos++;
				}
				else {
					break;
				}
			}
			if (charPos >= len) {
				// All chars rendered: We can reset the redraw flag and put charPos back to 0 for next time.
				_s->putRedraw(false);
				charPos = 0;
			}
	//TODO left off here need to add backpressure gate to sprite generation and push.
#if USE_VLW_FONTS
	#if USE_SPIFFS_FONTS
		char tmpStr[MAXFONTNAMELEN];
		snprintf(tmpStr, MAXFONTNAMELEN, "/%s.vlw", (unsigned char*)_attribute.text.freeFont);
		if (SPIFFS.exists(tmpStr))  s_sprite->loadFont(tmpStr);
		else                        s_sprite->loadFont(_attribute.text.freeFont);
	#else
		s_sprite->loadFont(_attribute.text.freeFont);
	#endif
#else
		s_sprite->setFreeFont(_attribute.text.freeFont);
#endif

		// ---- Borders inside sprite --------------------------------------------
		for (int i = 0; i < BORDERWIDTH; i++) {
			if (border & TOPBORDER)    { s_sprite->drawFastHLine(0,      i,       sx, borderColor); }
			if (border & LEFTBORDER)   { s_sprite->drawFastVLine(i,      0,       sy, borderColor); }
			if (border & BOTTOMBORDER) { s_sprite->drawFastHLine(0,      sy-1-i,  sx, borderColor); }
			if (border & RIGHTBORDER)  { s_sprite->drawFastVLine(sx-1-i, 0,       sy, borderColor); }
		}

		// ---- Text inside sprite -----------------------------------------------
		char tmpc[MAXDISPLAYSTR+1];
		if (_labelFromFlash) { strncpy_P(tmpc, _drawStr.str, MAXDISPLAYSTR); }
		else {
			strncpy(tmpc, _drawStr.str, MAXDISPLAYSTR);
			if (verbose) {
				LOG_DEBUG(LOG_CAT_DISPLAY, "DrawSPlus tmpc=%s _drawStr=%s", tmpc, _drawStr.str);
			}
		}

		if (justify == jLEFT)       { s_sprite->setTextDatum(CR_DATUM); }
		else if (justify == jRIGHT) { s_sprite->setTextDatum(CL_DATUM); }
		else                        { s_sprite->setTextDatum(CC_DATUM); }

		s_sprite->setTextColor(textColor, fillColor);
#if USE_VLW_FONTS
		s_sprite->drawString(tmpc, sx/2, sy/2 + sy/16);
#else
		s_sprite->drawString(tmpc, sx/2, sy/2);
#endif

		// ---- Push sprite to physical TFT -------------------------------------
		s_sprite->pushSprite(ox, oy);

#if USE_VLW_FONTS
		s_sprite->unloadFont();
#endif

		// ---- WS mirror path (DISABLED — get TFT right first) -----------------
		// TODO: re-enable with optimized small-sprite or JSON-only WS path
		// _displayPtr->sendSpriteBitmap(ox, oy, sx, sy,
		//     reinterpret_cast<const uint16_t*>(s_sprite->getPointer()));

		if (verbose) Serial.printf("DrawSPlus - %s\n", tmpc);
#endif // DRAW_MODE
	} //DrawSPlusOlde
	*/

	//---------------------------------------------------------------------------------
	// _drawCharSpriteBody — incremental per-glyph sprite path (TFT + WS mirror)
	//
	// ds: per-(object×displayTarget) progress.  charPos advances each pushed glyph;
	// if displayReady() is false (WS queue), returns early with ds.redraw true so
	// screen::drawScreen retries next tick without marking the string “complete”.
	//
	// Redraw policy: first draw / invert / length change / text change mid-stream →
	// fullRedraw (background fill).  Otherwise only columns whose character differs
	// from prevString (snapshot at entry) are pushed.
	//
	// Layout: per-index charW[i] from MYDISPLAY::getFontSlotWidth(ch, sprite);
	// totalWidth = sum(charW); sprite width = max(charW) for this string.  Borders
	// drawn last via beginBatch/endBatch on display.
	//---------------------------------------------------------------------------------
	void displayObject::_drawCharSpriteBody(drawState& ds, MYDISPLAY* display, bool inverted, just justify, uint8_t border, bool verbose)
	{
		(void)verbose;
		uint16_t fillColor = inverted ? _attribute.text.color : _attribute.color.bg;
		uint16_t textColor = inverted ? _attribute.color.bg   : _attribute.text.color;

		int32_t ox = _attribute.origin.x;
		int32_t oy = _attribute.origin.y;
		int32_t sx = _attribute.size.x;
		int32_t sy = _attribute.size.y;
		uint16_t borderColor = _attribute.color.fg;

		// ---- Get text string and measure its length ---------------------------
		char tmpc[MAXDISPLAYSTR+1];
		if (_labelFromFlash) { strncpy_P(tmpc, _drawStr.str, MAXDISPLAYSTR); }
		else                 { strncpy(tmpc, _drawStr.str, MAXDISPLAYSTR); }
		tmpc[MAXDISPLAYSTR] = '\0';
		int len = strlen(tmpc);

		// Save previous screen content for per-char diff comparison
		char prevString[MAXDISPLAYSTR+1];
		strncpy(prevString, ds.lastString, MAXDISPLAYSTR);
		prevString[MAXDISPLAYSTR] = '\0';

		// Detect content/state changes using DrawState's per-screen cache.
		bool textChanged   = (strncmp(tmpc, ds.lastString, MAXDISPLAYSTR) != 0);
		bool invertChanged = (inverted != ds.lastInverted);

		// Full redraw: first draw (lastTotalWidth == -1 sentinel), or invert-state change.
		bool firstDraw  = (ds.lastTotalWidth < 0);
		bool fullRedraw = firstDraw || invertChanged;

		// String length changed vs last completed paint (prevString = ds.lastString at entry).
		// Column positions and totalWidth depend on len; require a full background pass so
		// leftover glyphs from a longer string are erased (incremental char loop alone skips them).
		const int prevLen = (int)strnlen(prevString, MAXDISPLAYSTR);
		if (!firstDraw && prevLen != len) {
			fullRedraw = true;
		}

		// Empty string: if previously also empty and no state change, nothing to do
		if (len == 0 && !fullRedraw && ds.lastString[0] == '\0') {
			ds.redraw = false;
			ds.charPos = 0;
			return;
		}

		//TODO - This should be fixed to force full background draw only if that is not already the behavior for empty string.
		// Non-empty → empty: force full redraw to erase old text
		if (len == 0 && ds.lastString[0] != '\0') {
			fullRedraw = true;
		}

		//TODO - is there a corner case where the first character is being drawn
		//  If text changed while a partial draw was in progress, restart
		if (textChanged && ds.charPos > 0) {
			LOG_TRACE(LOG_CAT_DISPLAY, "WS mid-draw text change pos=%d '%s'->'%s' @(%d,%d)", ds.charPos,
			          ds.lastString, tmpc, (int)ox, (int)oy);
			ds.charPos = 0;
		//TODO - shouldn't we just et char position and eturn whenever there is a text change?
			fullRedraw = true;
		}

		// Fast exit: nothing changed and no partial draw in progress
		if (!textChanged && !fullRedraw && ds.charPos == 0) {
			ds.redraw = false;
			strncpy(ds.lastString, tmpc, MAXDISPLAYSTR);
			ds.lastString[MAXDISPLAYSTR] = '\0';
			ds.lastInverted = inverted;
			return;
		}

		// Background fill on full redraw — must happen even when text is empty.
		// Skip on resume (charPos > 0) so we don't wipe already-sent characters.
		if ((fullRedraw || ds.lastInverted != inverted ) && (ds.charPos == 0)) {
			display->fillRect(ox + BORDERWIDTH, oy + BORDERWIDTH, sx - 2*BORDERWIDTH, sy - 2*BORDERWIDTH, fillColor);
		}

		// Snapshot lastString/lastInverted early so backpressure re-entries
		// don't falsely detect a text change and trigger AGE resets.
		// NOTE: lastTotalWidth is NOT updated here — it stays at -1 (sentinel)
		// until completion, so firstDraw remains true across BP retries.
		strncpy(ds.lastString, tmpc, MAXDISPLAYSTR);
		ds.lastString[MAXDISPLAYSTR] = '\0';

		//NOTE - putting a charPos  test in fillrect. 
		//    ds.lastInverted = inverted;

		bool bpBreak = false;   // set true when displayReady() stops the char loop
		int  totalWidth = 0;    // computed below for len>0; stays 0 for empty strings
		int  charW[MAXDISPLAYSTR];

		if (len > 0) {



			// ---- Create sprite (dummy 1×1) and load font on it first --------
			// We need the sprite's font data to compute slot widths and height.
			if (!s_sprite) {
				s_sprite = new MENU_GRAPHICS_SPRITE_T(display);
				s_sprW = 0;  s_sprH = 0;
			}
			if (!s_sprite) {
				ds.redraw = true;
				return;
			}
			if (!s_sprite->created()) {
				if (!s_sprite->createSprite(1, 1)) {
					ds.redraw = true;
					return;
				}
				s_sprW = 1; s_sprH = 1;
			}

			// Load font on display (used by non-sprite drawing modes)
#if USE_VLW_FONTS
		#if USE_SPIFFS_FONTS
			char tmpStr[MAXFONTNAMELEN];
			snprintf(tmpStr, MAXFONTNAMELEN, "/%s.vlw", (unsigned char*)_attribute.text.freeFont);
			if (SPIFFS.exists(tmpStr))  display->loadFont(tmpStr);
			else                        display->loadFont(_attribute.text.freeFont);
		#else
			display->loadFont(_attribute.text.freeFont);
		#endif
#else
			display->setFreeFont(_attribute.text.freeFont);
#endif

			// Load font on sprite — this is the authoritative source for metrics
#if USE_VLW_FONTS
		#if USE_SPIFFS_FONTS
			if (SPIFFS.exists(tmpStr))  s_sprite->loadFont(tmpStr);
			else                        s_sprite->loadFont(_attribute.text.freeFont);
		#else
			s_sprite->loadFont(_attribute.text.freeFont);
		#endif
			s_sprite->setTextDatum(TC_DATUM);
#else
			s_sprite->setFreeFont(_attribute.text.freeFont);
			s_sprite->setTextDatum(MC_DATUM);
#endif
			s_sprite->setTextColor(textColor, fillColor);
			s_sprite->setTextWrap(false);
			bool spriteMenuFontReady = true;

			// ---- Per-slot width from sprite's gxAdvance[] ---------------------
			totalWidth = 0;
			for (int i = 0; i < len; i++) {
				charW[i] = MYDISPLAY::getFontSlotWidth(tmpc[i], s_sprite);
				totalWidth += charW[i];
			}

			// Sprite height from sprite's own maxAscent + HEIGHT_ADDER.
			// Cap at cell inner height so sprite never overflows cell boundary.
			const int sprH = max(4, (int)sy - 2 * BORDERWIDTH);
#if USE_VLW_FONTS
			const int effH = MYDISPLAY::getSpriteMaxAscent(s_sprite) + VLW_GLYPH_SPRITE_HEIGHT_ADDER;
			int targetH = min(sprH, effH);
#else
			int targetH = sprH;
#endif
			int pushY   = (int)oy + BORDERWIDTH + (sprH - targetH) / 2;
			const int innerLeft = (int)ox + BORDERWIDTH;
			const int innerW    = (int)sx - 2 * BORDERWIDTH;

			// ---- Horizontal text start for justification ----------------------
			int textX;
			if (justify == jLEFT)        { textX = ox + BORDERWIDTH + 2; }
			else if (justify == jRIGHT)  { textX = ox + sx - BORDERWIDTH - 2 - totalWidth; }
			else if (justify == jCENTER) { textX = ox + (sx - totalWidth) / 2; }

			// ---- Compute curX for resume (sum widths up to charPos) -----------
			// Ref-glyph table bins chars into a small stable set of widths, so
			// charW[] is deterministic across ticks — no cache needed.
			int curX = textX;
			for (int i = 0; i < ds.charPos; i++) curX += charW[i];

			int vlwDrawY = VLW_GLYPH_SPRITE_HEIGHT_ADDER / 2;  // nudge glyphs down to center in sprite

			// ---- Render each character via sprite, gated by displayReady() ----
			int charsDrawn = 0, charsSkipped = 0;
			for (int i = ds.charPos; i < len; i++) {
				// Per-char diff: only draw if character changed or full redraw
				if (fullRedraw || tmpc[i] != prevString[i]) {
					if (!display->displayReady()) {
						bpBreak = true;
						break;  // backpressure: resume next tick
					}
					// charW[i] already includes the width adder and clamp.
					const int slotW = charW[i];
					const bool needResize = !s_sprite->created() || s_sprW != slotW || s_sprH != targetH;
					if (needResize) {
						s_sprite->deleteSprite();
						if (!s_sprite->createSprite(slotW, targetH)) {
							s_sprW = 0;
							s_sprH = 0;
							ds.redraw = true;
							return;
						}
						s_sprW = slotW;
						s_sprH = targetH;
						// Reload font on sprite after resize (createSprite resets it)
						spriteMenuFontReady = false;
					}
					if (!spriteMenuFontReady) {
#if USE_VLW_FONTS
		#if USE_SPIFFS_FONTS
						if (SPIFFS.exists(tmpStr))  s_sprite->loadFont(tmpStr);
						else                        s_sprite->loadFont(_attribute.text.freeFont);
		#else
						s_sprite->loadFont(_attribute.text.freeFont);
		#endif
						s_sprite->setTextDatum(TC_DATUM);
#else
						s_sprite->setFreeFont(_attribute.text.freeFont);
						s_sprite->setTextDatum(MC_DATUM);
#endif
						s_sprite->setTextColor(textColor, fillColor);
						s_sprite->setTextWrap(false);
						spriteMenuFontReady = true;
					}
					char ch[2] = { tmpc[i], '\0' };
					s_sprite->fillSprite(fillColor);
#if USE_VLW_FONTS
					s_sprite->drawString(ch, slotW / 2, vlwDrawY);
#else
					s_sprite->drawString(ch, slotW / 2, targetH / 2);
#endif
					// Single-char icon: center in full cell width
					int pushX;
					if (len == 1) {
						pushX = innerLeft + (innerW - slotW) / 2;
					} else {
						pushX = curX;
					}
					display->pushSprite(s_sprite, pushX, pushY);
					ds.charPos = i + 1;
					charsDrawn++;
				} else {
					charsSkipped++;
				}
				curX += charW[i];
			}

#if USE_VLW_FONTS
			s_sprite->unloadFont();
			display->unloadFont();
#endif
		}

		// If backpressure stopped us (even at char 0), return early so we
		// retry on the next tick WITHOUT updating lastString — otherwise
		// undrawn characters would be marked as "done" and never sent.
		if (bpBreak || (ds.charPos > 0 && ds.charPos < len)) {
			ds.redraw = true;   // keep done()==false so caller re-enters
			LOG_TRACE(LOG_CAT_DISPLAY, "WS backpressure early-ret pos=%d/%d '%s' @(%d,%d) free=%u maxAlloc=%u",
			          ds.charPos, len, tmpc, (int)ox, (int)oy, (unsigned)ESP.getFreeHeap(),
			          (unsigned)ESP.getMaxAllocHeap());
			return;
		}


		LOG_TRACE(LOG_CAT_DISPLAY, "WS draw done %d chars '%s' @(%d,%d) full=%d", len, tmpc, (int)ox, (int)oy,
		          fullRedraw);

		// ---- Borders drawn LAST — overwrite any sprite edge bleed ------------
		display->beginBatch();
		for (int i = 0; i < BORDERWIDTH; i++) {
			if (border & TOPBORDER)    { display->drawFastHLine(ox, oy + i, sx, borderColor); }
			if (border & LEFTBORDER)   { display->drawFastVLine(ox + i, oy, sy, borderColor); }
			if (border & BOTTOMBORDER) { display->drawFastHLine(ox, oy + sy - 1 - i, sx, borderColor); }
			if (border & RIGHTBORDER)  { display->drawFastVLine(ox + sx - 1 - i, oy, sy, borderColor); }
		}
		display->flushBatch();
		display->endBatch();

		// ---- Update DrawState cache — this screen is now current --------------
		strncpy(ds.lastString, tmpc, MAXDISPLAYSTR);
		ds.lastString[MAXDISPLAYSTR] = '\0';
		ds.lastInverted   = inverted;
		ds.lastTotalWidth  = totalWidth;
		ds.redraw  = false;
		ds.charPos = 0;
	}

	//---------------------------------------------------------------------------------
	// DrawSPlus — main draw entry: caller supplies the draw path explicitly.
	//
	// noRender                -> no-op (mirror disabled or suppressed).
	// directGlyph             -> single-shot drawDirect + _finishDirectDrawState.
	// charSpriteIncremental   -> _drawCharSpriteBody (per-char sprite + backpressure).
	// fullSprite              -> full-window sprite rendered atomically via pushSprite.
	//
	// display->resolveMenuDrawPath() vetoes paths the display cannot support.
	//---------------------------------------------------------------------------------
	void displayObject::DrawSPlus(drawState& ds, MYDISPLAY* display, MenuDrawSPlusPath path, uint16_t x, uint16_t y, uint8_t* fontName, bool inverted, just justify, uint8_t border, bool verbose, const char* ev)
	{
		if (!display) {
			return;
		}

		// Let the display veto paths it cannot support
		// (e.g. wsDisplay redirects fullSprite → charSpriteIncremental,
		//        WS_DRAW_CHAR redirects charSpriteIncremental → directGlyph).
		MenuDrawSPlusPath effectivePath = display->resolveMenuDrawPath(path);
		if (effectivePath != path) {
			LOG_WARN(LOG_CAT_DISPLAY, "DrawSPlus: display vetoed %s -> %s",
			            menuDrawSPlusPathName(path),
			            menuDrawSPlusPathName(effectivePath));
		}

		// ---- Dispatch by resolved draw path ----
		switch (effectivePath) {
		case MenuDrawSPlusPath::noRender:
			(void)x; (void)y; (void)fontName; (void)verbose;
			return;
		case MenuDrawSPlusPath::directGlyph:
			if (!display->displayReady()) {
				return;
			}
			drawDirect(display, x, y, fontName, inverted, justify, border, verbose, ev);
			_finishDirectDrawState(ds, inverted);
			return;
		case MenuDrawSPlusPath::charSpriteIncremental:
			_drawCharSpriteBody(ds, display, inverted, justify, border, verbose);
			return;
		case MenuDrawSPlusPath::fullSprite:
		default:
			break;  // fall through to fullSprite code below
		}

		// ---- fullSprite: full-window sprite rendered atomically ----
		// Only reached when the display explicitly accepts fullSprite
		// (hardware TFT). wsDisplay vetoes this via resolveMenuDrawPath().
		uint16_t fillColor  = inverted ? _attribute.text.color : _attribute.color.bg;
		uint16_t textColor = inverted ? _attribute.color.bg   : _attribute.text.color;

		int32_t ox = _attribute.origin.x;
		int32_t oy = _attribute.origin.y;
		int32_t sx = _attribute.size.x;
		int32_t sy = _attribute.size.y;
		uint16_t borderColor = _attribute.color.fg;

		// ---- Acquire (or resize) global sprite --------------------------------
		// Full-window sprite: bg + borders + text all rendered atomically via
		// pushSprite for flicker-free TFT display.
		if (!s_sprite) {
			s_sprite = new MENU_GRAPHICS_SPRITE_T(display);
			s_sprW = 0;  s_sprH = 0;
		}
		if (sx != s_sprW || sy != s_sprH) {
			s_sprite->deleteSprite();
			if (!s_sprite->createSprite(sx, sy)) {
				s_sprW = 0; s_sprH = 0;
				return;
			}
			s_sprW = sx;  s_sprH = sy;
		}
		s_sprite->fillSprite(fillColor);

		// ---- Load font --------------------------------------------------------
#if USE_VLW_FONTS
	#if USE_SPIFFS_FONTS
		char tmpStr[MAXFONTNAMELEN];
		snprintf(tmpStr, MAXFONTNAMELEN, "/%s.vlw", (unsigned char*)_attribute.text.freeFont);
		if (SPIFFS.exists(tmpStr))  s_sprite->loadFont(tmpStr);
		else                        s_sprite->loadFont(_attribute.text.freeFont);
	#else
		s_sprite->loadFont(_attribute.text.freeFont);
	#endif
#else
		s_sprite->setFreeFont(_attribute.text.freeFont);
#endif

		// ---- Borders inside sprite --------------------------------------------
		for (int i = 0; i < BORDERWIDTH; i++) {
			if (border & TOPBORDER)    { s_sprite->drawFastHLine(0,      i,       sx, borderColor); }
			if (border & LEFTBORDER)   { s_sprite->drawFastVLine(i,      0,       sy, borderColor); }
			if (border & BOTTOMBORDER) { s_sprite->drawFastHLine(0,      sy-1-i,  sx, borderColor); }
			if (border & RIGHTBORDER)  { s_sprite->drawFastVLine(sx-1-i, 0,       sy, borderColor); }
		}

		// ---- Text inside sprite -----------------------------------------------
		char tmpc[MAXDISPLAYSTR+1];
		if (_labelFromFlash) { strncpy_P(tmpc, _drawStr.str, MAXDISPLAYSTR); }
		else {
			strncpy(tmpc, _drawStr.str, MAXDISPLAYSTR);
			if (verbose) {
				LOG_DEBUG(LOG_CAT_DISPLAY, "DrawSPlus tmpc=%s _drawStr=%s", tmpc, _drawStr.str);
			}
		}

		if (justify == jLEFT)       { s_sprite->setTextDatum(CR_DATUM); }
		else if (justify == jRIGHT) { s_sprite->setTextDatum(CL_DATUM); }
		else                        { s_sprite->setTextDatum(CC_DATUM); }

		s_sprite->setTextColor(textColor, fillColor);
#if USE_VLW_FONTS
		s_sprite->drawString(tmpc, sx/2, sy/2 + sy/16);
#else
		s_sprite->drawString(tmpc, sx/2, sy/2);
#endif

		// ---- Push sprite to display via virtual dispatch ---------------------
		display->pushSprite(s_sprite, ox, oy);

#if USE_VLW_FONTS
		s_sprite->unloadFont();
#endif

	} //DrawSPlus

	// Draw1SPlus — thin wrappers: pass origin from _attribute or (0,0) into DrawSPlus.
	void displayObject::Draw1SPlus(drawState& ds, MYDISPLAY* display, MenuDrawSPlusPath path, uint16_t x, uint16_t y, uint8_t* fontName, bool inv, just just, uint8_t border, bool verbose, const char* ev)
	{
		DrawSPlus(ds, display, path, 0, 0, fontName, inv, just, border, verbose, ev);
	}

	// Convenience overload using _attribute.origin for x/y (typical menu cell).
	void displayObject::Draw1SPlus(drawState& ds, MYDISPLAY* display, MenuDrawSPlusPath path, bool inverted, just justify, uint8_t border, bool verbose, const char* ev) {
		this->Draw1SPlus(ds, display, path, _attribute.origin.x, _attribute.origin.y, nullptr, inverted, justify, border, verbose, ev);
	}

//=============================================================================
// multiButtonObject — grid of displayObject cells (menu template layout)
//
// putPrintFlag / putRefreshFlag / putMenuFocus coordinate with screen::commitRedrawFlags.
// Draw() walks cells covered by mask; selected index gets inverted highlight (inv flip).
//=============================================================================
multiButtonObject::multiButtonObject() {
	_displayPtr = 0;
	LOG_DEBUG(LOG_CAT_SYSTEM, "multiButtonObject::multiButtonObject -");
};

// Delegates to Init with layout origin from objA and shared text from txtStr.
void multiButtonObject::Init(MYDISPLAY* gfx, objectAttributes objA, int8_t rows, int8_t cols, const char* txtStr, bool buttonMenu) {
	this->Init(gfx, txtStr, objA.origin.x, objA.origin.y, objA, objA.text, rows, cols, buttonMenu);
}

// Latch: request lower-menu redraw (consumed in commitRedrawFlags → multiDrawState.redraw).
void multiButtonObject::putPrintFlag(bool flag) 	{ _redrawFlag=flag; };
bool multiButtonObject::getPrintFlag() 				{ return(_redrawFlag); }
void multiButtonObject::putRefreshFlag(bool flag) 	{ _refreshFlag=flag; };
bool multiButtonObject::getRefreshFlag() 			{ return(_refreshFlag); }
void multiButtonObject::putMenuFocus(bool flag) 	{ _menuFocus=flag; };
bool multiButtonObject::getMenuFocus() 				{ return(_menuFocus); }

// Allocate _Button[r*c] displayObjects, partition parent rect when _buttonMenu is true.
void multiButtonObject::Init(MYDISPLAY* gfx, const char* txtstrings, uint16_t x, uint16_t y, objectAttributes objA, textAttributes textA,
				int8_t rows, int8_t cols, bool buttonMenu) {
	putTextAttributes(textA);
	putObjectAttribute(objA);
	putPosition(x, y);
	putButtonMenu(buttonMenu);
	_displayPtr=gfx;
	_txtStringPtr = txtstrings;
	_rows = rows; _cols = cols;
	while (_rows >= MAXBUTTONS) _rows--;
	while (_cols >= MAXBUTTONS) _cols--;
	while ((_cols * _rows) >= MAXBUTTONS) _rows--;
	_mask = 0xffff;
	for (int16_t x = 0; x < _rows; x++) {
		for (int16_t y = 0; y < _cols; y++) {
			if (_mask & 0x1) {
				_Button[_cols * x + y] = new displayObject;
				_Button[_cols * x + y]->putlabelFromFlash(true);

				struct objectAttributes objA;
				objA.shape		= _attribute.shape;
				objA.color.bg	= _attribute.color.bg; objA.color.fg = _attribute.color.fg;
				objA.origin.x	= _attribute.origin.x; objA.origin.y = _attribute.origin.y;
				objA.text		= _attribute.text;

				if (_buttonMenu) {
					objA.size.x		= _attribute.size.x / _cols;
					objA.size.y		= _attribute.size.y / _rows;
					objA.origin.x	= _attribute.origin.x + (_attribute.size.x / _cols) * y;
					objA.origin.y	= _attribute.origin.y + (_attribute.size.y / _rows) * x;
				}
				else {
					objA.size.x = _attribute.size.x;		objA.size.y = _attribute.size.y;
					objA.origin.x = _attribute.origin.x;	objA.origin.y = _attribute.origin.y;
				}

				_Button[_cols * x + y]->Init(_displayPtr, objA,  _txtStringPtr + (_cols * x + y) * MAX_MENU_CHAR);
			}
			_mask >>= 1;
		}
	}
};

// Push per-button icon strings from menuDescription (safeCStr each icon pointer).
void multiButtonObject::putButtonTexts(const struct menuDescription* desc) {
	if (!desc) return;
	int buttonCount = _rows * _cols;
	if (buttonCount > 6) buttonCount = 6;
	for (int x = 0; x < buttonCount; x++) {
		if (!_Button[x]) continue;
		const char* text = safeCStr(desc->buttonDesc[x].icon);
		_Button[x]->putText(text);
		LOG_DEBUG(LOG_CAT_SYSTEM, "multiButtonObject::putText - %s", text);
	}
};

// Legacy flat buffer: label for cell k at text + k*_labelLEN.
void multiButtonObject::putButtonTexts(const char* text) {
	int buttonCount = _rows * _cols;
	for (int x = 0; x < buttonCount; x++) {
		_Button[x]->putText(text + x * _labelLEN);
		LOG_DEBUG(LOG_CAT_SYSTEM, "multiButtonObject::putText - %s", text + x * _labelLEN);
	}
};

// Draw — for each cell in mask (or all if drawAll), call child Draw1SPlus with that
// cell’s drawState.  Selection toggles invert for the highlighted cell only.
//
// NOTE: The block that invalidated cellDS on mask XOR / selection change is
// currently commented out below; re-enable if per-cell drawState must be reset
// when mask or focus moves (see XOR / lastSelected logic in the comment).
void multiButtonObject::Draw(multiDrawState& mds, MYDISPLAY* display, MenuDrawSPlusPath path, bool invert, int8_t selected, bool drawAll) {

	uint16_t mask = _mask;
	bool inv = invert;

	// Compare only bits that correspond to real cells. After a menu refresh, commitRedrawFlags
	// uses _mask 0xFFFF while setButtonMask() passes CV::mask (e.g. 0x003F); a raw mismatch
	// would invalidate every cell on each button move — bad for WS throughput and breaks the
	// "only invert-changed pair" fast path.
	uint16_t effCur  = mask;
	uint16_t effLast = mds.lastDrawMask;
	if (mds.numCells > 0 && mds.numCells < 16) {
		const uint16_t cellBits = (uint16_t)((1u << (uint8_t)mds.numCells) - 1u);
		effCur  = (uint16_t)(mask & cellBits);
		effLast = (uint16_t)(mds.lastDrawMask & cellBits);
	}
	/*
	// Never invalidate cells we are not about to draw in this pass: drawState::done() stays false
	// for invalidated cells, so multiDrawState::anyPending() never clears, menu redraw sticks on,
	// and the two mask-selected cells repaint every tick (TFT flicker).
	if (effCur != effLast) {
		// Always XOR: any bit that toggled must invalidate (on *or* off). The old
		// effLast==cellBits && effCur!=cellBits branch used invBits=effCur only, which
		// skipped cells that dropped out of the mask — they never redrew to the dimmed
		// state and could keep getting partial/menu passes, which reads as button flicker.
		const uint16_t invBits = (uint16_t)(effCur ^ effLast);
		for (int i = 0; i < mds.numCells && i < MAXBUTTONS; i++) {
			if (invBits & (1u << i)) {
				mds.cellDS[i].invalidate();
			}
		}
		mds.lastDrawMask = effCur;
	}

	if (selected != mds.lastSelected) {
		const int prevSel = static_cast<int>(mds.lastSelected);
		const int newSel  = static_cast<int>(selected);
		if (prevSel >= 0 && prevSel < mds.numCells && prevSel < MAXBUTTONS) {
			mds.cellDS[prevSel].invalidate();
		}
		if (newSel >= 0 && newSel < mds.numCells && newSel < MAXBUTTONS) {
			mds.cellDS[newSel].invalidate();
		}
		mds.lastSelected = selected;
	}
	*/

	bool stoppedEarly = false;

	// Determine if touch regions need (re-)registration via fillRect ev
	bool needsTouchReg = false;
	uint16_t regMask = 0;
	if (mds.numCells > 0 && mds.numCells < 16) {
		const uint16_t cellBits = (uint16_t)((1u << (uint8_t)mds.numCells) - 1u);
		regMask = (uint16_t)(mask & cellBits);
		if (!mds.touchRegionsSent || mds.lastTouchRegMask != regMask) {
			needsTouchReg = true;
		}
	}

	for (int16_t x = 0; x < _rows && !stoppedEarly; x++) {
		for (int16_t y = 0; y < _cols && !stoppedEarly; y++) {
			int tmp = _cols * x + y;
			if ((tmp) == selected) {
				inv = !invert;
			} else {
				inv = invert;
			}

			if (((mask & (1u << tmp))) || drawAll) {
				if (!display->displayReady()) {
					stoppedEarly = true;
				}
				else {
					const char* cellEv = nullptr;
					char evBuf[16];
					if (needsTouchReg) {
						snprintf(evBuf, sizeof(evBuf), "cell:%d", tmp);
						cellEv = evBuf;
					}
					LOG_DEBUG(LOG_CAT_SYSTEM, "multiButtonObject::Draw1SPlus(%s, %s, %d) - %d",
				          _Button[tmp]->getLabel(), inv ? "true" : "false", jCENTER, tmp);
					_Button[tmp]->Draw1SPlus(mds.cellDS[tmp], display, path, inv, jCENTER, 0xf, false, cellEv);
					mask = mask & (~ (1u << tmp));
					if (mask == 0) {
						stoppedEarly = true;
						// Do NOT putPrintFlag(true) here — mask==0 means this pass finished
						// drawing all cells. Re-arming creates an infinite redraw loop.
					}
				}
				/*
				// Per-cell invalidate() removed from here — use mask/selection invalidation above
				// plus invalidateAll() on menu refresh so WS can resume charPos without full-grid reset.
				LOG_DEBUG(LOG_CAT_SYSTEM, "multiButtonObject::Draw1SPlus(%s, %s, %d) - %d",
				          _Button[tmp]->getLabel(), inv ? "true" : "false", jCENTER, tmp);
				_Button[tmp]->Draw1SPlus(mds.cellDS[tmp], display, inv, jCENTER);
				*/
			}
		}
	}

	// Update touch registration tracking state
	if (needsTouchReg && !stoppedEarly) {
		mds.lastTouchRegMask = regMask;
		mds.touchRegionsSent = true;
	}
};

// Propagate colors to every child displayObject in the grid.
void multiButtonObject::putColor(uint16_t textcolor, uint16_t fillcolor, uint16_t outlinecolor) {
	_attribute.color.bg=fillcolor;
	_attribute.color.fg=outlinecolor;
	_attribute.text.color=textcolor;
	for (int16_t x = 0; x < _rows; x++) {
		for (int16_t y = 0; y < _cols; y++) {
			int tmp = _cols * x + y;
//			if (_buttonMenu) {
				_Button[tmp]->putColor(textcolor, fillcolor, outlinecolor);
//			}
		}
		}
};

// Bitmask of enabled/visible cells (ANDed with draw mask from screen::menuDrawMask).
void multiButtonObject::putMask(uint16_t mask) { _mask = mask; };
//void multiButtonObject::putMask(uint16_t mask) { Serial.println("putMask");Serial.println("putMask");};
void multiButtonObject::putButtonMenu(bool flag) { _buttonMenu = flag; };

//=============================================================================
// menuSelector — binds a menuDescription page to a multiButtonObject instance
//
// drawPage() is invoked from screen::_Menu[page] with PerScreenDS::multiDrawState,
// current mask, and highlighted button index.
//=============================================================================
menuSelector::menuSelector() { _pagePtr = 0; };

// Init with explicit title string + menu table pointer.
void menuSelector::Init(class multiButtonObject* page, const char* str, const struct menuDescription* ptr,  uint16_t bg, uint16_t fg, uint16_t txt) {
	_pagePtr = page;
	_strPtr = safeCStr(str);
	_menuDescPtr = ptr;
};

// Init from description only; _strPtr defaults to first button’s string field (if any).
void menuSelector::Init(class multiButtonObject* page, struct menuDescription* ptr,  uint16_t bg, uint16_t fg, uint16_t txt) {
	_pagePtr = page;
	_menuDescPtr = ptr;
	_strPtr = safeCStr(ptr ? ptr->buttonDesc[0].string : nullptr);
};

//void menuSelector::putText(const char* str)			{ Serial.println("putText"); _strPtr = str; };
//void menuSelector::putPage(class multiButtonObject* page) { _pagePtr = page; };

/*
void menuSelector::drawPage(uint16_t mask, uint16_t button, uint16_t bgColor, uint16_t fgColor, uint16_t txtColor, bool drawAll) {
	char tmpStr[MAXDISPLAYSTR];
	multiButtonObject* buttonPtr = getPage();
	this->getStr(tmpStr);
LOG_DEBUG(LOG_CAT_SYSTEM, "Mask    %d", mask);
LOG_DEBUG(LOG_CAT_SYSTEM, "Text    %s", tmpStr);
LOG_DEBUG(LOG_CAT_SYSTEM, "Button    %d", button);
	buttonPtr->putText(tmpStr);
	buttonPtr->Draw(false, button, drawAll);
};
*/

const char*	menuSelector::getStr() { return _strPtr; };

// Active draw: apply mask + refresh all button labels from _menuDescPtr, then grid Draw.
void menuSelector::drawPage(multiDrawState& mds, MYDISPLAY* display, MenuDrawSPlusPath path, uint16_t mask, uint16_t button, uint16_t bgColor, uint16_t fgColor, uint16_t txtColor, bool drawAll) {
	multiButtonObject* pagePtr = getPage();
	char tmpStr[MAXDISPLAYSTR];
	strncpy(tmpStr, safeCStr(_strPtr), MAXDISPLAYSTR);
	pagePtr->putMask(mask);
	pagePtr->putButtonTexts(_menuDescPtr);
	LOG_DEBUG(LOG_CAT_SYSTEM, "Draw(%s, %d, %s) , button %d", 
		false ? "true" : "false", button, drawAll ? "true" : "false");
	pagePtr->Draw(mds, display, path, false, button, drawAll);
};

// Debug / legacy: fill entire page rect with outline color; includes long delay.
void menuSelector::drawBackground() {
	objectColor tmpCol = this->getPage()->getColor();
	objectAttributes tmpOA = this->getPage()->getObjectAttribute();
	dimension tmpPos = this->getPage()->getPosition();
	this->getPage()->getDisplayPtr()->fillRect1(tmpPos.x, tmpPos.y, tmpOA.size.x, tmpOA.size.y, tmpCol.fg);
	delay(5000);
};

// Copy selector title / string pointer into caller buffer (truncated).
void menuSelector::getStr( char* str) {
	strncpy(str, safeCStr(_strPtr), MAXDISPLAYSTR);
}

// Backing multiButtonObject* for this menu page (grid target for drawPage).
class multiButtonObject*	menuSelector::getPage() {return _pagePtr; };

//---------------------------------------------------------------------------------
// releaseDrawSprite — global teardown for s_sprite between display ticks
//
// Called from baseApp::updateDisplay after loopRefreshDisplay.  Frees the largest
// off-screen buffer so WS/TCP stacks have headroom; next DrawSPlus recreates sprite.
//---------------------------------------------------------------------------------
void releaseDrawSprite() {
    if (s_sprite) {
        s_sprite->deleteSprite();
        s_sprW = 0;
        s_sprH = 0;
    }
}

