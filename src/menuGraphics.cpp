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
 *    wsDisplay “glyph” path when menuDrawSPlusPath() == fontText.
 *  • Stateful sprite: DrawSPlus / Draw1SPlus(drawState&, …) — updates per-target
 *    drawState (charPos, lastString, redraw) for WS backpressure and incremental
 *    char sends.  Dispatch: menuDrawSPlusPath() (runtime, no compile-time switches).
 *  • _drawCharSpriteBody — one thin sprite per glyph, cell widths read directly
 *    from the loaded font via MYDISPLAY::getFontSlotWidth(c, s_sprite); borders
 *    drawn after all chars.
 *
 * Char-incremental sprite architecture (_drawCharSpriteBody) — do not change silently
 * ---------------------------------------------------------------------------
 *  Goal: few heap reallocations, no glyph bleed into adjacent widgets, stable vertical metrics.
 *  • Width: column advance charW[i] = display->getFontSlotWidth(c, s_sprite),
 *    which reads the loaded VLW font's gxAdvance table (per-class bucketed in
 *    getFontSlotWidth itself — digits/space/'-' → '9', lowercase → 'z', caps →
 *    'M', etc.).  Scratch sprite width for each glyph = that advance (clamped
 *    MIN_CHAR_ADVANCE_PX..POOL_CEIL_W).  Do not apply POOL_FLOOR_W to width —
 *    it widens past charAdv and overlaps neighbors.  Sprite is recreated when
 *    slotW or targetH changes (same string can use several widths).
 *  • Height: MENU_CHAR_GLYPH_SPRITE_USE_FIXED_HEIGHT (menuGraphics.hpp) — if 1, targetH uses
 *    MENU_CHAR_GLYPH_SPRITE_FIXED_H clamped by POOL_FLOOR/CEIL and sprH (fixed canvas, approach 2).
 *    If 0, glyphSpriteFontLineHeight(display) (fontHeight / GFX fallback).  Always min(sprH, …)
 *    so a tall bitmap is never pushed into a shorter row.
 *  • Draw: VLW → MC_DATUM at (slotW/2, targetH/2) — smooth-font ink vs fontHeight()+TL penY often
 *    sat too low (top-clipped sliver).  GFX freefont → TL_DATUM + penX from textWidth + penY from
 *    fontHeight + nudge.  Deep descenders can still clip if targetH hits sprH in a short row.
 *  • Push position: pushY centers the scratch bitmap in the inner cell height.  pushX: len==1 →
 *    innerLeft + (innerW−slotW)/2; len>1 → curX (sprite width equals charW[i], so column origin
 *    matches bitmap left edge).
 *  • Why some glyphs look “too low” or clip: charW[] comes from *reference* class width, not each
 *    glyph’s bitmap bounds.  VLW embeds per-glyph yOffset/height; comma, semicolon, underscore,
 *    and descenders (g j p q y etc.) extend below the nominal line box.  targetH caps at sprH.
 *  • MENU_CHAR_GLYPH_SPRITE_POOL_* caps + releaseDrawSprite() retention policy: menuGraphics.hpp.
 *  • releaseDrawSpriteHardReset() tears down the scratch sprite.
 *
 * Globals: s_sprite / s_sprW / s_sprH — shared by DrawSPlus paths.
 * Large spriteByWindow buffers are still released each tick.
 ********************************************************************************/

#include <stdint.h>
#include <cstring>
#include "menuGraphics.hpp"
#include <commonConstants.hpp>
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
static inline bool _spriteBufferFitsGlyphPoolRetention() {
	return s_sprW > 0 && s_sprH > 0
	    && s_sprW <= MENU_CHAR_GLYPH_SPRITE_POOL_CEIL_W
	    && s_sprH <= MENU_CHAR_GLYPH_SPRITE_POOL_CEIL_H;
}

// Minimum per-character pixel advance used when getFontSlotWidth returns 0
// (e.g. font not loaded on the sprite, or glyph not in the VLW index table).
static constexpr int MIN_CHAR_ADVANCE_PX = 6;

// Nominal line height for the menu font on `display` (already loadFont/setFreeFont).
static int glyphSpriteFontLineHeight(MYDISPLAY* display) {
	if (!display) {
		return MENU_CHAR_GLYPH_SPRITE_POOL_FLOOR_H;
	}
	int h = display->fontHeight();
#if !USE_VLW_FONTS
	if (h < 2) {
		h = display->getGlyphHeight();
	}
#endif
	if (h < 2) {
		h = MENU_CHAR_GLYPH_SPRITE_POOL_FLOOR_H;
	}
	return h;
}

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
	_displayPtr           = ptr;
	_displayContextBound = (ptr != nullptr);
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
	_displayPtr           = nullptr;
	_displayContextBound = false;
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
		_displayPtr           = gfx;
		_displayContextBound = (gfx != nullptr);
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
		_displayPtr           = gfx;
		_displayContextBound = (gfx != nullptr);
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

MYDISPLAY* displayObject::requireBoundDisplay(const char* operationTag) {
	if (_displayPtr != nullptr && _displayContextBound) {
		return _displayPtr;
	}
	static uint32_t s_lastUnboundLogMs = 0;
	const uint32_t  now                = millis();
	if (now - s_lastUnboundLogMs > 2500u) {
		s_lastUnboundLogMs = now;
		LOG_ERROR(LOG_CAT_DISPLAY,
		          "displayObject used without bound MYDISPLAY (op=%s ptr=%p bound=%d)",
		          operationTag ? operationTag : "?",
		          static_cast<void*>(_displayPtr),
		          _displayContextBound ? 1 : 0);
	}
	return nullptr;
}

	// DrawS — direct full-cell paint to _displayPtr only (no drawState, no WS batching).
	// Fills inner rect, draws borders, loads VLW/GFX font, one drawString centered in cell.
	void displayObject::DrawS(uint16_t x, uint16_t y, uint8_t* fontName, bool inverted, just justify, uint8_t border, bool verbose)
	{
		MYDISPLAY* const d = requireBoundDisplay("DrawS");
		if (!d) {
			return;
		}
		uint16_t fillColor, textColor;
		int32_t ox = _attribute.origin.x;
		int32_t oy = _attribute.origin.y;
		int32_t sx = _attribute.size.x;
		int32_t sy = _attribute.size.y;

		if (!inverted) 	{ fillColor = _attribute.color.bg; textColor = _attribute.text.color; }
		else 			{ textColor = _attribute.color.bg; fillColor = _attribute.text.color; }

		// Fill background directly on TFT — inset by BORDERWIDTH so fill stays inside the border
		d->fillRect(ox + BORDERWIDTH, oy + BORDERWIDTH, sx - 2*BORDERWIDTH, sy - 2*BORDERWIDTH, fillColor);

		// Draw borders directly on TFT (screen-absolute coordinates)
		uint16_t borderColor = _attribute.color.fg;
		for (int x=0; x<BORDERWIDTH; x++) {
			if ( border & TOPBORDER ) 	{ d->drawFastHLine(ox, oy+x, sx, borderColor); }
			if ( border & LEFTBORDER ) 	{ d->drawFastVLine(ox+x, oy, sy, borderColor); }
			if ( border & BOTTOMBORDER ){ d->drawFastHLine(ox, oy+sy-x, sx, borderColor); }
			if ( border & RIGHTBORDER ) { d->drawFastVLine(ox+sx-x, oy, sy, borderColor); }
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
		 		d->loadFont(tmpStr);
			}
			else {
 				d->loadFont(_attribute.text.freeFont);
			}
	#else
 		d->loadFont(_attribute.text.freeFont);
	#endif
#else
 		d->setFreeFont(_attribute.text.freeFont);
#endif

		if (justify==jLEFT) 		{d->setTextDatum(CR_DATUM);}			//* Left Justify
		else if (justify==jRIGHT) 	{d->setTextDatum(CL_DATUM);}			//* Right Justify
		else  						{d->setTextDatum(CC_DATUM);}			//* Center Justify

  		d->setTextColor(textColor, fillColor);
#if USE_VLW_FONTS
  		d->drawString(tmpc, ox + sx/2, oy + sy/2 + sy/16);
#else
  		d->drawString(tmpc, ox + sx/2, oy + sy/2);
#endif
		if (verbose) Serial.printf("DrawS - %s\n", tmpc);

#if USE_VLW_FONTS
  		d->unloadFont();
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
	/** Render a displayObject as fillRect + borders + drawMenuStringInCell.
	 *
	 *  For hardware TFT this hits the SPI bus directly (no flicker-free
	 *  sprite).  For wsDisplay it emits JSON commands.
	 *
	 *  IMPORTANT: on WS targets the caller MUST wrap this in
	 *  beginBatch()/endBatch() so the multiple JSON messages are sent as
	 *  one atomic WS frame.  Without batching, the WS queue can fill
	 *  between fillRect and drawMenuStringInCell, causing the client to
	 *  see background-without-text permanently (partial draw, no retry).
	 */
	void displayObject::drawDirect(MYDISPLAY* d, uint16_t x, uint16_t y, uint8_t* fontName, bool inverted, just justify, uint8_t border, bool verbose)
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
			d->fillRect(ox + BORDERWIDTH, oy + BORDERWIDTH, innerW, innerH, fillColor);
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
		drawDirect(requireBoundDisplay("Draw"), x, y, fontName, inverted, justify, border, verbose);
	} //Draw

	// After a one-shot direct draw, mark drawState consistent (no incremental charPos path).
	/** Record the draw as complete so the display loop won't redraw this
	 *  window on the next frame unless the underlying value changes.
	 *
	 *  Called unconditionally after drawDirect returns — even if one or
	 *  more JSON fragments were silently dropped by _emitCore (queue full
	 *  mid-batch).  This is intentional: with atomic batching the entire
	 *  draw either reaches the client or is dropped as a unit, so there
	 *  is no partial-draw state to repair.  Forcing a retry here would
	 *  cause an infinite redraw storm (the bug that existed before
	 *  batching was added).
	 */
	void displayObject::_finishDirectDrawState(drawState& ds, bool inverted)
	{
		char tmpc[MAXDISPLAYSTR+1];
		if (_labelFromFlash) { strncpy_P(tmpc, _drawStr.str, MAXDISPLAYSTR); }
		else                 { strncpy(tmpc, _drawStr.str, MAXDISPLAYSTR); }
		tmpc[MAXDISPLAYSTR] = '\0';
		strncpy(ds.lastString, tmpc, MAXDISPLAYSTR);
		ds.lastString[MAXDISPLAYSTR] = '\0';
		ds.lastInverted   = inverted;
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
				if (adv <= 0) adv = MIN_CHAR_ADVANCE_PX;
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
	// _drawCharSpriteBody — incremental per-glyph sprite path (TFT + optional mirror)
	//
	// Pooling / bucketing / height rules: see file header “Char-incremental sprite architecture”.
	//
	// On TFT_eSPI, display->pushSprite is normal TFT compositing (not binary WS payload).
	//
	// ds: per-(object×displayTarget) progress.  charPos advances each pushed glyph;
	// if displayReady() is false (WS queue), returns early with ds.redraw true so
	// screen::drawScreen retries next tick without marking the string “complete”.
	//
	// Redraw policy: first draw / invert / length change / text change mid-stream →
	// fullRedraw (background fill).  Otherwise only columns whose character differs
	// from prevString (snapshot at entry) are pushed.
	//
	// Layout: per-index charW[i] from cellWidthReferenceGlyphFor + cached advances;
	// totalWidth = sum(charW); per-glyph scratch width = charW[i] (see file header).
	// Borders drawn last via beginBatch/endBatch on display.
	//---------------------------------------------------------------------------------
	void displayObject::_drawCharSpriteBody(drawState& ds, MYDISPLAY* display, bool inverted, just justify, uint8_t border, bool verbose)
	{
		(void)verbose;
		if (!display) {
			return;
		}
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

		// Full redraw when invert flipped or string length changed (column
		// positions shift; stale glyphs must be erased).  First draw after
		// invalidate() is covered naturally: lastString="" → prevLen=0, len>0.
		const int prevLen = (int)strnlen(prevString, MAXDISPLAYSTR);
		bool fullRedraw = invertChanged || (prevLen != len);

		// Non-empty → empty: force full redraw to erase old text
		if (len == 0 && ds.lastString[0] != '\0') {
			fullRedraw = true;
		}

		// Text changed while a partial draw was in progress: restart all phases
		if (textChanged && ds.drawPhase > 0) {
			LOG_TRACE(LOG_CAT_DISPLAY, "mid-draw text change phase=%d pos=%d '%s'->'%s' @(%d,%d)",
			          ds.drawPhase, ds.charPos, ds.lastString, tmpc, (int)ox, (int)oy);
			ds.drawPhase = 0;
			ds.charPos   = 0;
			fullRedraw   = true;
		}

		// Empty→empty with no state change: nothing to do
		if (len == 0 && !fullRedraw && ds.lastString[0] == '\0') {
			ds.redraw    = false;
			ds.charPos   = 0;
			ds.drawPhase = 0;
			return;
		}

		// Fast exit: nothing changed and no draw in progress
		if (!textChanged && !fullRedraw && ds.drawPhase == 0) {
			ds.redraw = false;
			strncpy(ds.lastString, tmpc, MAXDISPLAYSTR);
			ds.lastString[MAXDISPLAYSTR] = '\0';
			ds.lastInverted = inverted;
			return;
		}

		if (fullRedraw) {
			LOG_INFO(LOG_CAT_DISPLAY, "DIAG _drawCSBody fullRedraw @(%d,%d) inv=%d lenChg=%d txtChg=%d phase=%d pos=%d '%s'",
			         (int)ox, (int)oy, invertChanged,
			         (prevLen != len), textChanged,
			         ds.drawPhase, ds.charPos, tmpc);
		}

		// Snapshot lastString early so backpressure re-entries see unchanged
		// text and fast-exit instead of repeating completed phases.
		strncpy(ds.lastString, tmpc, MAXDISPLAYSTR);
		ds.lastString[MAXDISPLAYSTR] = '\0';

		//=== PHASE 0: Background fill (once) ==================================
		if (ds.drawPhase == 0) {
			if (fullRedraw) {
				display->fillRect(ox + BORDERWIDTH, oy + BORDERWIDTH,
				                  sx - 2*BORDERWIDTH, sy - 2*BORDERWIDTH, fillColor);
			}
			ds.drawPhase = 1;
			ds.charPos   = 0;
		}

		//=== PHASE 1: Character sprites (incremental) =========================
		if (ds.drawPhase == 1 && len > 0) {
			// Load font on the display once so glyphSpriteFontLineHeight() and
			// GFX-font height queries see a configured font.  The per-glyph
			// loop below also loads the font onto s_sprite (where gxAdvance
			// tables live) after every resize; we do an initial sprite-load
			// here too so getFontSlotWidth() can measure per-char advance.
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

			int sprH = sy - 2 * BORDERWIDTH;
			if (sprH < 4) sprH = 4;

			if (!s_sprite) {
				s_sprite = new MENU_GRAPHICS_SPRITE_T(display);
				s_sprW = 0;  s_sprH = 0;
			}
			if (!s_sprite) {
				ds.redraw = true;
				return;
			}
			const int spriteLineH =
#if MENU_CHAR_GLYPH_SPRITE_USE_FIXED_HEIGHT
			    MENU_CHAR_GLYPH_SPRITE_FIXED_H
#else
			    glyphSpriteFontLineHeight(display)
#endif
			    ;
			// Never taller than this cell's inner height (avoids painting into the row above).
			const int targetH = min(sprH,
			                        min(MENU_CHAR_GLYPH_SPRITE_POOL_CEIL_H,
			                            max(MENU_CHAR_GLYPH_SPRITE_POOL_FLOOR_H, spriteLineH)));

			// Ensure the scratch sprite is created (any size) so the font can
			// be loaded onto it — getFontSlotWidth() reads gxAdvance from the
			// sprite's font tables, so the sprite must exist even if we plan
			// to resize it for the first glyph push.  The per-glyph loop below
			// will resize to slotW×targetH as needed.
			if (!s_sprite->created()) {
				const int32_t initialW = MIN_CHAR_ADVANCE_PX;
				if (!s_sprite->createSprite(initialW, targetH)) {
					s_sprW = 0;  s_sprH = 0;
					ds.redraw = true;
					return;
				}
				s_sprite->setTextWrap(false, false);
				s_sprW = initialW;
				s_sprH = targetH;
			}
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

			// Per-char advance straight from the loaded font.  VLW: reads
			// gxAdvance[] via getFontSlotWidth's class buckets.  GFX: falls
			// back to sprite textWidth() (one byte at a time).
			int charW[MAXDISPLAYSTR + 1];
			int totalWidth = 0;
			for (int i = 0; i < len; i++) {
#if USE_VLW_FONTS
				int w = static_cast<int>(display->getFontSlotWidth(tmpc[i], s_sprite));
#else
				const char sc[2] = { tmpc[i], '\0' };
				int w = s_sprite->textWidth(sc);
#endif
				if (w < MIN_CHAR_ADVANCE_PX) w = MIN_CHAR_ADVANCE_PX;
				charW[i]    = w;
				totalWidth += w;
			}

			int textX;
			if (justify == jLEFT)        { textX = ox + BORDERWIDTH + 2; }
			else if (justify == jRIGHT)  { textX = ox + sx - BORDERWIDTH - 2 - totalWidth; }
			else                         { textX = ox + (sx - totalWidth) / 2; }

			const int innerLeft = (int)ox + BORDERWIDTH;
			const int innerW    = (int)sx - 2 * BORDERWIDTH;

			int curX = textX;
			for (int i = 0; i < ds.charPos; i++) curX += charW[i];

			const int pushY = (int)oy + BORDERWIDTH + (sprH - targetH) / 2;

#if !USE_VLW_FONTS
			int fhSprite = 0;
			int penY     = 0;
#endif
			bool spriteMenuFontReady = false;

			bool bpBreak = false;
			for (int i = ds.charPos; i < len; i++) {
				if (fullRedraw || tmpc[i] != prevString[i]) {
					if (!display->displayReady()) {
						bpBreak = true;
						break;
					}
					const int slotW = min(MENU_CHAR_GLYPH_SPRITE_POOL_CEIL_W,
					                      max(MIN_CHAR_ADVANCE_PX, charW[i]));
					const bool needResize = !s_sprite->created() || s_sprW != slotW || s_sprH != targetH;
					if (needResize) {
						s_sprite->deleteSprite();
						if (!s_sprite->createSprite(slotW, targetH)) {
							s_sprW = 0;
							s_sprH = 0;
							ds.redraw = true;
							return;
						}
						// TFT_eSPI defaults wrap to true — in a 1-glyph sprite any
						// overflow wraps to the next line and looks clipped.  Disable
						// so oversize glyphs clip horizontally instead.
						s_sprite->setTextWrap(false, false);
						s_sprW = slotW;
						s_sprH = targetH;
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
#else
						s_sprite->setFreeFont(_attribute.text.freeFont);
#endif
						s_sprite->setTextColor(textColor, fillColor);
#if USE_VLW_FONTS
						s_sprite->setTextDatum(MC_DATUM);
#else
						fhSprite = s_sprite->fontHeight();
						if (fhSprite < 2) {
							fhSprite = spriteLineH;
						}
						if (fhSprite < 2) {
							fhSprite = s_sprite->getGlyphHeight();
						}
						if (fhSprite < 2) {
							fhSprite = targetH;
						}
						const int vertNudge = max(1, fhSprite / 14);
						penY = (targetH - fhSprite) / 2 + vertNudge;
						if (penY < 0) {
							penY = 0;
						}
						if (penY + fhSprite > targetH) {
							penY = max(0, targetH - fhSprite);
						}
						s_sprite->setTextDatum(TL_DATUM);
#endif
						spriteMenuFontReady = true;
					}
					char ch[2] = { tmpc[i], '\0' };
					s_sprite->fillSprite(fillColor);
#if USE_VLW_FONTS
					s_sprite->drawString(ch, slotW / 2, targetH / 2);
#else
					int inkW = s_sprite->textWidth(ch);
					if (inkW < 1) {
						inkW = charW[i];
					}
					if (inkW < 1) {
						inkW = MIN_CHAR_ADVANCE_PX;
					}
					const int penX = max(0, (slotW - inkW) / 2);
					s_sprite->drawString(ch, penX, penY);
#endif
					int pushX;
					if (len == 1) {
						pushX = innerLeft + (innerW - slotW) / 2;
					} else {
						pushX = curX;
					}
					display->pushSprite(s_sprite, pushX, pushY);
					ds.charPos = i + 1;
				}
				curX += charW[i];
			}

#if USE_VLW_FONTS
			s_sprite->unloadFont();
			display->unloadFont();
#endif
			if (bpBreak) {
				ds.redraw = true;
				return;     // resume phase 1 from ds.charPos next tick
			}

			ds.drawPhase = 2;   // all chars done → borders
		} else if (ds.drawPhase == 1 && len == 0) {
			ds.drawPhase = 2;   // empty string → skip chars, go to borders
		}

		//=== PHASE 2: Borders (once, after all chars) =========================
		if (ds.drawPhase == 2) {
			display->beginBatch();
			for (int i = 0; i < BORDERWIDTH; i++) {
				if (border & TOPBORDER)    { display->drawFastHLine(ox, oy + i, sx, borderColor); }
				if (border & LEFTBORDER)   { display->drawFastVLine(ox + i, oy, sy, borderColor); }
				if (border & BOTTOMBORDER) { display->drawFastHLine(ox, oy + sy - 1 - i, sx, borderColor); }
				if (border & RIGHTBORDER)  { display->drawFastVLine(ox + sx - 1 - i, oy, sy, borderColor); }
			}
			display->flushBatch();
			display->endBatch();

			// ---- Draw complete — update cache ----
			ds.lastInverted = inverted;
			ds.redraw       = false;
			ds.charPos      = 0;
			ds.drawPhase    = 0;
		}
	}

	//---------------------------------------------------------------------------------
	// DrawSPlus — unified render entry point per displayObject.
	//
	// The caller (menu draw loop) selects which textDrawingStyle this window
	// should use on this target and passes it in. DrawSPlus is display-agnostic:
	// it dispatches purely on the argument.
	//
	//   noText         — no-op (window suppressed on this target).
	//   fontText       — fillRect + borders + drawMenuStringInCell; atomic JSON
	//                    batch on displays that support it (beginBatch/endBatch),
	//                    direct drawing otherwise.
	//   spriteByChar   — per-glyph sprite pushes, gated on displayReady().
	//   spriteByWindow — full-window sprite blit (bg + borders + text rendered
	//                    into one sprite, pushed atomically via pushSprite).
	//---------------------------------------------------------------------------------
	void displayObject::DrawSPlus(drawState& ds, MYDISPLAY* display, textDrawingStyle drawStyle, uint16_t x, uint16_t y, uint8_t* fontName, bool inverted, just justify, uint8_t border, bool verbose)
	{
		if (!display) {
			return;
		}
		switch (drawStyle) {
		case textDrawingStyle::noText:
			(void)x; (void)y; (void)fontName; (void)verbose;
			return;

		case textDrawingStyle::fontText:
			if (!display->displayJsonReady()) {
				return;
			}
			display->beginBatch();
			drawDirect(display, x, y, fontName, inverted, justify, border, verbose);
			display->endBatch();
			_finishDirectDrawState(ds, inverted);
			return;

		case textDrawingStyle::spriteByChar:
			_drawCharSpriteBody(ds, display, inverted, justify, border, verbose);
			return;

		case textDrawingStyle::spriteByWindow:
		default:
			break;
		}

		// ---- spriteByWindow path: render into a window-sized sprite, push atomically ----
		{
			uint16_t fillColor  = inverted ? _attribute.text.color : _attribute.color.bg;
			uint16_t textColor  = inverted ? _attribute.color.bg   : _attribute.text.color;

			int32_t ox = _attribute.origin.x;
			int32_t oy = _attribute.origin.y;
			int32_t sx = _attribute.size.x;
			int32_t sy = _attribute.size.y;
			uint16_t borderColor = _attribute.color.fg;

			if (!s_sprite) {
				s_sprite = new MENU_GRAPHICS_SPRITE_T(display);
				s_sprW = 0;  s_sprH = 0;
			}
			if (!s_sprite) {
				return;
			}
			if (sx != s_sprW || sy != s_sprH) {
				s_sprite->deleteSprite();
				if (!s_sprite->createSprite(sx, sy)) {
					s_sprW = 0; s_sprH = 0;
					return;
				}
				// Disable text wrap so glyphs that exceed the sprite clip
				// horizontally instead of wrapping to a second line.
				s_sprite->setTextWrap(false, false);
				s_sprW = sx;  s_sprH = sy;
			}
			s_sprite->fillSprite(fillColor);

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

			for (int i = 0; i < BORDERWIDTH; i++) {
				if (border & TOPBORDER)    { s_sprite->drawFastHLine(0,      i,       sx, borderColor); }
				if (border & LEFTBORDER)   { s_sprite->drawFastVLine(i,      0,       sy, borderColor); }
				if (border & BOTTOMBORDER) { s_sprite->drawFastHLine(0,      sy-1-i,  sx, borderColor); }
				if (border & RIGHTBORDER)  { s_sprite->drawFastVLine(sx-1-i, 0,       sy, borderColor); }
			}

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

			display->pushSprite(s_sprite, ox, oy);

#if USE_VLW_FONTS
			s_sprite->unloadFont();
#endif
		}

	} //DrawSPlus

	// Draw1SPlus — thin wrappers: pass origin from _attribute or (0,0) into DrawSPlus.
	void displayObject::Draw1SPlus(drawState& ds, MYDISPLAY* display, textDrawingStyle drawStyle, uint16_t x, uint16_t y, uint8_t* fontName, bool inv, just just, uint8_t border, bool verbose)
	{
		DrawSPlus(ds, display, drawStyle, 0, 0, fontName, inv, just, border, verbose);
	}

	// Convenience overload using _attribute.origin for x/y (typical menu cell).
	void displayObject::Draw1SPlus(drawState& ds, MYDISPLAY* display, textDrawingStyle drawStyle, bool inverted, just justify, uint8_t border, bool verbose) {
		this->Draw1SPlus(ds, display, drawStyle, _attribute.origin.x, _attribute.origin.y, nullptr, inverted, justify, border, verbose);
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
	if (!gfx) {
		LOG_ERROR(LOG_CAT_SYSTEM, "multiButtonObject::Init null MYDISPLAY");
		_rows = 0;
		_cols = 0;
		_displayContextBound = false;
		return;
	}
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
				displayObject* cellObj = new displayObject;
				if (!cellObj) {
					LOG_ERROR(LOG_CAT_SYSTEM, "multiButtonObject::Init cell alloc failed");
					_mask >>= 1;
					continue;
				}
				_Button[_cols * x + y] = cellObj;
				cellObj->putlabelFromFlash(true);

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

				cellObj->Init(_displayPtr, objA,  _txtStringPtr + (_cols * x + y) * MAX_MENU_CHAR);
			}
			_mask >>= 1;
		}
	}
	_displayContextBound = true;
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
		if (!_Button[x]) {
			continue;
		}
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
void multiButtonObject::Draw(multiDrawState& mds, MYDISPLAY* display, textDrawingStyle style, bool invert, int8_t selected, bool drawAll) {
	if (!display) {
		return;
	}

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

	// ---- Web mirror: register { ev:"cell:idx", x,y,w,h } for JSON /tft clients -----------------
	// Hardware TFT ignores these virtuals; wsDisplay batches JSON.  Client stores rects in
	// touchWindows[] and maps clicks to device coordinates before sending {cmd:btn, btn:"cell:N"}.
	//
	// Re-register when:
	//   - First draw after invalidateAll (touchRegionsSent cleared there), or
	//   - Visible mask changes (lastTouchRegMask != regMask) e.g. highlight moves without full refresh.
	//
	// Geometry: if _buttonMenu, each child displayObject already has a sub-rect; else all children
	// share the parent rect for drawing but touch must still be a grid — derive rx/ry/rw/rh from
	// this multiButtonObject::_attribute so overlapping regions do not all resolve to cell 0.
	//
	// regMask clamps to real cell count (mds.numCells from Menu::_syncButtonMenuNumCellsForLayout).
	const int layoutCells = (mds.numCells > 0) ? static_cast<int>(mds.numCells)
	                                            : (static_cast<int>(_rows) * static_cast<int>(_cols));
	if (layoutCells > 0) {
		uint16_t cellBits = 0xFFFF;
		if (layoutCells < 16) {
			cellBits = (uint16_t)((1u << static_cast<uint8_t>(layoutCells)) - 1u);
		}
		const uint16_t regMask = (uint16_t)(mask & cellBits);
		if (!mds.touchRegionsSent || mds.lastTouchRegMask != regMask) {
			display->clearTouchRegions();
			for (int16_t r = 0; r < _rows; r++) {
				for (int16_t c = 0; c < _cols; c++) {
					const int idx = _cols * r + c;
					if (!(regMask & (1u << idx))) continue;
					int32_t rx, ry, rw, rh;
					if (_buttonMenu) {
						if (!_Button[idx]) {
							continue;
						}
						objectAttributes oa = _Button[idx]->getObjectAttribute();
						rx = oa.origin.x;
						ry = oa.origin.y;
						rw = oa.size.x;
						rh = oa.size.y;
					} else {
						rw = _attribute.size.x / _cols;
						rh = _attribute.size.y / _rows;
						rx = _attribute.origin.x + rw * c;
						ry = _attribute.origin.y + rh * r;
					}
					char evBuf[16];
					snprintf(evBuf, sizeof(evBuf), "cell:%d", idx);
					display->registerTouchRegion(rx, ry, rw, rh, evBuf);
				}
			}
			mds.lastTouchRegMask = regMask;
			mds.touchRegionsSent = true;
		}
	}

	bool stoppedEarly = false;
	for (int16_t x = 0; x < _rows && !stoppedEarly; x++) {
		for (int16_t y = 0; y < _cols && !stoppedEarly; y++) {
			int tmp = _cols * x + y;
			if ((tmp) == selected) {
				inv = !invert;
			} else {
				inv = invert;
			}

			if (((mask & (1u << tmp))) || drawAll) {
				if (!_Button[tmp]) {
					continue;
				}
				if (!display->displayReady()) {
					stoppedEarly = true;
				}
				else {
					LOG_DEBUG(LOG_CAT_SYSTEM, "multiButtonObject::Draw1SPlus(%s, %s, %d) - %d",
				          _Button[tmp]->getLabel(), inv ? "true" : "false", jCENTER, tmp);
					_Button[tmp]->Draw1SPlus(mds.cellDS[tmp], display, style, inv, jCENTER);
					mask = mask & (~ (1u << tmp));
					if (mask == 0) {
						stoppedEarly = true;
						// Do not putPrintFlag(true) here — mask==0 means this pass finished
						// all bits; re-arming print caused a perpetual redraw/WS storm.
					}
				}
			}
		}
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
			if (!_Button[tmp]) {
				continue;
			}
			_Button[tmp]->putColor(textcolor, fillcolor, outlinecolor);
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
void menuSelector::drawPage(multiDrawState& mds, MYDISPLAY* display, textDrawingStyle style, uint16_t mask, uint16_t button, uint16_t bgColor, uint16_t fgColor, uint16_t txtColor, bool drawAll) {
	multiButtonObject* pagePtr = getPage();
	if (!pagePtr || !display) {
		return;
	}
	char tmpStr[MAXDISPLAYSTR];
	strncpy(tmpStr, safeCStr(_strPtr), MAXDISPLAYSTR);
	pagePtr->putMask(mask);
	pagePtr->putButtonTexts(_menuDescPtr);
	LOG_DEBUG(LOG_CAT_SYSTEM, "Draw(%s, %d, %s) , button %d", 
		false ? "true" : "false", button, drawAll ? "true" : "false");
	pagePtr->Draw(mds, display, style, false, button, drawAll);
};

// Debug / legacy: fill entire page rect with outline color; includes long delay.
void menuSelector::drawBackground() {
	multiButtonObject* page = getPage();
	if (!page) {
		return;
	}
	MYDISPLAY* d = page->getDisplayPtr();
	if (!d) {
		return;
	}
	objectColor tmpCol = page->getColor();
	objectAttributes tmpOA = page->getObjectAttribute();
	dimension tmpPos = page->getPosition();
	d->fillRect1(tmpPos.x, tmpPos.y, tmpOA.size.x, tmpOA.size.y, tmpCol.fg);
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
// Called from baseApp::updateDisplay after loopRefreshDisplay.  Large full-window
// sprites are freed for heap headroom.  Char-glyph scratch within POOL_CEIL_* is
// retained so menu charSprite path does not realloc every frame.
//---------------------------------------------------------------------------------
void releaseDrawSprite() {
	if (!s_sprite) {
		return;
	}
	if (_spriteBufferFitsGlyphPoolRetention()) {
		return;
	}
	s_sprite->deleteSprite();
	s_sprW = 0;
	s_sprH = 0;
}

void releaseDrawSpriteHardReset() {
	if (!s_sprite) {
		return;
	}
	s_sprite->deleteSprite();
	s_sprW = 0;
	s_sprH = 0;
}

