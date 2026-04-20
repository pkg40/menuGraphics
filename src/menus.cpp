/* ************************************************************************************
 * commonDisplayFunctions.cpp
 ************************************************************************************
 * Display section functions
 ************************************************************************************
 *   - Version 1.0                                         March 2020
 ************************************************************************************
 * Copyright (c)       2019-2020 Peter K  Green            - pkg40@yahoo.com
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

#include <menus.hpp>
#include <logger.hpp>
#ifndef APP_MENU_TABLES_HEADER
  #if defined(USE_TEMPLATE_APP)
    #define APP_MENU_TABLES_HEADER "templateMenuTables.h"
  #else
    #define APP_MENU_TABLES_HEADER "motorControllerMenuTables.h"
  #endif
#endif
#include APP_MENU_TABLES_HEADER

displayScreen::displayScreen(Menu* menu, MYDISPLAY* display, bool alwaysDraw)
    : _menu(menu), _display(display), _alwaysDraw(alwaysDraw) {}

void displayScreen::bind(Menu* menu, MYDISPLAY* display, bool alwaysDraw) {
    _menu       = menu;
    _display    = display;
    _alwaysDraw = alwaysDraw;
}

bool displayScreen::shouldParticipate() const {
    if (!_display) {
        return false;
    }
    if (_alwaysDraw) {
        return true;
    }
    return _display->menuParallelRenderEnabled();
}

void displayScreen::refresh(uint8_t page, uint8_t button, bool fullScreenMenu) {
    if (!_menu || !_display || !shouldParticipate()) {
        return;
    }
    const bool batch = _display->menuFrameBeginEndBatchPreferred();
    if (batch) {
        _display->beginBatch();
    }
    _menu->drawScreen(_drawState, _display, _windowPaths, page, button, fullScreenMenu);
    if (batch) {
        _display->endBatch();
    }
}

void Menu::registerDrawTarget(displayScreen* target) {
    if (!target || _numDrawTargets >= MAX_MENU_DRAW_TARGETS) {
        return;
    }
    _drawTargets[_numDrawTargets++] = target;
}

Menu::Menu(struct menuDescription* menuDescriptor, size_t menuDescSize) {
    for (int x = 0; x < STAT_COUNT; x++) { _statusSubWindow_p[x] = &_statusSubWindow[x]; }
    _loopCount = 0;
    _mask      = 0xffff; // Initialize to draw all buttons
    _menuDescSize = menuDescSize;
    _menuDescription = const_cast<menuDescription*>(menuDescriptor);

    // Initialize button tracking variables
    _lastPage   = 255; // Invalid value to force initial update
    _lastButton = 255;
}

void Menu::setupDisplay(MYDISPLAY* tft, DISPLAYMODE_t mode, bool fullScreenMenu, bool useDisplay, rotate_t rotation,
                        bool skipMenuPageInit) {
	Serial.printf("  [DBG] Menu::setupDisplay() ENTER - tft=%p, this=%p\n", tft, this);
	Serial.flush();
	
	// Guard: Check for null pointer
	if (tft == nullptr) {
		LOG_ERROR(LOG_CAT_SYSTEM, "Menu::setupDisplay() called with null tft pointer!");
		return;
	}

	releaseDrawSprite();

	//- Startup the Display
	//----------------------
	if (useDisplay) {
		#if DISPLAYDRIVER_SSD1306
		tft->init();
		#else
		tft->begin();										// Display
		tft->setRotation(0);
		pinMode(DISPLAY_BACKLIGHT, OUTPUT);
		digitalWrite(DISPLAY_BACKLIGHT, HIGH);
		#endif
	}
//	else {

	//- Setup Screen Rotation
	//- ----------------------
		tft->setRotation(rotation);

#if DISPLAYDRIVER_TFTESPI
		tft->fillScreen(SPLASHCOLOR); delay(2);
		tft->fillScreen(TFT_BLACK); delay(2);
		tft->setTextColor(TFT_PINK); delay(2);
		tft->setTextFont(1); delay(2);
#endif

		//- Select the Object Attributes
		struct objectAttributes	objA;
		if (fullScreenMenu) { objA = _displayObj[MENUPORTBIG]; }
		else 				{ objA = _displayObj[MENUPORT]; }
		FREEFONTWIDTH

		_displayWindowL.Init(tft, objA, "");

		bool buttonMenu=true;
		// Point every slot to its backing object (unused slots stay default-constructed).
		for (int x = 0; x < MENU_TEMPLATE_ARRAY_SIZE; x++) {
			_menuPages_p[x] = &_menuPages[x];
		}
		// Initialize active template layouts.  Enum values are used directly
		// as array indices; menuTypeToIndex() maps to the dense menuTypes[] table.
		static const uint8_t templateEnums[] = {
			static_cast<uint8_t>(ONExONE),  static_cast<uint8_t>(ONExTWO),
			static_cast<uint8_t>(ONExTHREE), static_cast<uint8_t>(TWOxTWO),
			static_cast<uint8_t>(TWOxTHREE)
		};
		for (int i = 0; i < (int)(sizeof(templateEnums)/sizeof(templateEnums[0])); i++) {
			uint8_t idx = templateEnums[i];
			int mtIdx = menuTypeToIndex(idx);
			_menuPages_p[idx]->putButtonMenu(buttonMenu);
			_menuPages[idx].Init(tft, objA, menuTypes[mtIdx].rows, menuTypes[mtIdx].cols,
								"poo", buttonMenu);
			int8_t nc = menuTypes[mtIdx].rows * menuTypes[mtIdx].cols;
			_syncButtonMenuNumCellsForLayout(idx, nc);
		}
		//- Initialize Virtual Menu Pages description table
		//--------------------------------------------------
		LOG_INFO(LOG_CAT_SYSTEM, "Initializing Menu Pages");
		// Guard: Check _menuDescription pointer before accessing
		if (_menuDescription == nullptr && _menuDescSize > 0) {
			LOG_ERROR(LOG_CAT_SYSTEM, "Menu::setupDisplay() _menuDescription is null but _menuDescSize=%d!", _menuDescSize);
			return;
		}
		if (!skipMenuPageInit) {
			for (int y = 0; y < _menuDescSize; y++) {
				LOG_DEBUG(LOG_CAT_SYSTEM, "Menu\[%d].Init(%d, %s)", y, _menuDescription[y].menuType, _menuDescription[y].buttonDesc[0].string);
				// Guard: menuType is used directly as array index (sized MENU_TEMPLATE_ARRAY_SIZE)
				uint8_t menuType = _menuDescription[y].menuType;
				if (menuType == 0 || menuType >= MENU_TEMPLATE_ARRAY_SIZE) {
					LOG_ERROR(LOG_CAT_SYSTEM, "Menu::setupDisplay() Menu[%d] has invalid menuType=%d (max=%d)", y, menuType, static_cast<int>(TWOxTHREE));
					continue;
				}
				if (_menuPages_p[menuType] == nullptr) {
					LOG_ERROR(LOG_CAT_SYSTEM, "Menu::setupDisplay() _menuPages_p[%d] is null for Menu[%d]!", menuType, y);
					continue;
				}
				_Menu[y].Init(_menuPages_p[menuType], &_menuDescription[y],
				              TFT_BLACK, TFT_BLACK, TFT_WHITE);
			}
		}

		if (fullScreenMenu) {
			objA = _displayObj[DISPLAYPORTB];  FREEFONTWIDTH	_displayWindowU.Init(tft, objA, "000");
			objA = _displayObj[STATUSPORTBUL]; FREEFONTWIDTH	_statusSubWindow[UL].Init(tft, objA, "IDLE");
			objA = _displayObj[STATUSPORTBUR]; FREEFONTWIDTH	_statusSubWindow[UR].Init(tft, objA, "");
			objA = _displayObj[STATUSPORTBLL]; FREEFONTWIDTH	_statusSubWindow[LL].Init(tft, objA, "");
			objA = _displayObj[STATUSPORTBLR]; FREEFONTWIDTH	_statusSubWindow[LR].Init(tft, objA, "");
#if defined (_FIVESTATUS) || defined (_SIXSTATUS)
			objA = _displayObj[STATUSPORTBUM]; FREEFONTWIDTH	_statusSubWindow[UM].Init(tft, objA, "");
#endif
#if defined (_SIXSTATUS)
			objA = _displayObj[STATUSPORTBLM]; FREEFONTWIDTH	_statusSubWindow[LM].Init(tft, objA, "");
#endif
		}
		else 	{
			objA = _displayObj[DISPLAYPORT];	 FREEFONTWIDTH	_displayWindowU.Init(tft, objA, "000");
			objA = _displayObj[STATUSPORTUL]; FREEFONTWIDTH	_statusSubWindow[UL].Init(tft, objA, "z");
			objA = _displayObj[STATUSPORTUR]; FREEFONTWIDTH	_statusSubWindow[UR].Init(tft, objA, "");
			objA = _displayObj[STATUSPORTLL]; FREEFONTWIDTH	_statusSubWindow[LL].Init(tft, objA, "");
			objA = _displayObj[STATUSPORTLR]; FREEFONTWIDTH	_statusSubWindow[LR].Init(tft, objA, "");
#if defined(_FIVESTATUS) || defined(_SIXSTATUS)
			objA = _displayObj[STATUSPORTUM]; FREEFONTWIDTH	_statusSubWindow[UM].Init(tft, objA, "--");
#endif
#if defined(_SIXSTATUS)
			objA = _displayObj[STATUSPORTLM]; FREEFONTWIDTH	_statusSubWindow[LM].Init(tft, objA, "");
#endif
		}

		_displayWindowU.putMode(mode);

//!		EE1.getUser(eeDISPMODE*EESIZE,eepromRecord, false); 		// Read Display Color
//!		handlerFn[HANDLER_DISPLAY](eepromRecord.value,0,0);
//	}
};

/** Configure the hybrid rendering model for the /tftSprite WS endpoint.
 *
 *  Windows that display text labels (title bar, lower band, status
 *  subwindows except UR) are redirected from charSpriteIncremental
 *  to directGlyph.  This makes them send lightweight JSON drawTextInBox
 *  commands instead of pixel-rendered RGB565 sprites, because:
 *
 *    - JSON text is ~300 bytes vs ~6 KB per sprite band, reducing WS
 *      throughput and heap allocation pressure.
 *    - The browser client renders text via its own font engine, which
 *      is visually adequate for status text.
 *
 *  UR (upper-right status) is excluded because it typically carries a
 *  small graphical indicator that benefits from pixel-perfect sprites.
 *  Menu cells are not touched — they keep charSpriteIncremental for
 *  pixel-perfect button rendering with custom fonts.
/**-------------------------------------------
*\brief  Display Mode Handler
*-------------------------------------------*/
bool Menu::handlerDisplayColors(int op1, int, int)
{
    bool result = true;
    const int windowColors[][4]{
        //  Display MODE Colors
        {TFT_BLUE, TFT_YELLOW, TFT_BLACK, TFT_BLACK},           //Daytime (0)
        {TFT_BLACK, TFT_YELLOW, TFT_BLACK, TFT_BLACK},          //??
        {TFT_DARKRED, TFT_BLACK, TFT_DARKERRED, TFT_DARKRED},   //Nighttime (2)
        {TFT_BLACK, TFT_WHITE, TFT_BLACK, TFT_BLACK},           //Contrast (3)
    };
    int c[4];

    for (int x = 0; x < 4; x++)
    {
        c[x] = (int)(windowColors[op1][x]);
    }
    for (int x = 0; x < STAT_COUNT; x++)
    {
        _statusSubWindow[x].putColor(c[0], c[1], c[2]);
    }
    _displayWindowU.putColor(c[3], c[1], c[2]);
    _displayWindowL.putColor(c[0], c[1], c[2]);
    for (int x = 0; x < MENU_TEMPLATE_ARRAY_SIZE; x++) // enum values as indices
    {
        _menuPages_p[x]->putColor(c[0], c[1], c[2]);
    }
    setAllPrintFlags(true, "handlerDisplayColors");
    _menuPages_p[static_cast<int>(ONExONE)]->putRefreshFlag(true);
    return (result);
};



//  Welcome Boot Screen
void Menu::setupOTAScreen (MYDISPLAY* tft, const char* flashStringText, const char* ssid, const char* ip, uint32_t color, bool apmode) {
	if (!tft) return;
	tft->fillScreen(color);
	delay(100);
	tft->setTextFont(2);
	tft->setCursor(0,10);
	tft->setTextColor(TFT_BLACK);
	tft->print(flashStringText);
	tft->setTextFont(2);
	tft->println("   "); tft->print("          ");
	tft->println("Webserver Started");
	tft->println(); tft->print("  ");
    tft->println(ssid);
	tft->println(); tft->print("            ");
    tft->println(ip);
	tft->println();
};

//-  Welcome Boot Screen
//-----------------------
//void Menu::setupBootScreen (MYDISPLAY* tft, uint8_t tflag, char* flashStringText, bool verbose) {
void Menu::setupBootScreen (MYDISPLAY* tft, const char* flashStringText, uint8_t tflag, bool verbose) {
	(void)tflag;
	if (!tft) return;
	tft->fillScreen(SPLASHCOLOR);
	delay(100);
	tft->fillScreen(TFT_BLACK);
	tft->setTextFont(2);
	tft->setCursor(0,10);
	tft->setTextColor(TFT_RED);
	tft->print(flashStringText);
		tft->setTextColor(TFT_GREEN); tft->println();
		tft->printf("SDK version %s\n",ESP.getSdkVersion());
		tft->printf("Chip version %d %d MHz\n",ESP.getChipRevision(),ESP.getCpuFreqMHz());
		tft->printf("Flash Size %d %dMHz m=%d\n",ESP.getFlashChipSize(), ESP.getFlashChipSpeed()/1000000, ESP.getFlashChipMode());

		tft->setTextColor(TFT_BLUE);
		tft->println(F("---------------------------------------"));
		tft->printf("Code Size=%d Free=%d\n",ESP.getSketchSize(), ESP.getFreeSketchSpace());
		tft->printf("Heap Size=%d Free=%d\n",ESP.getHeapSize(), ESP.getFreeHeap());
#if defined(ESP32)
		tft->printf("PSRAM Size=%d Free=%d\n", ESP.getPsramSize(), ESP.getFreePsram());
#endif

if (verbose) {
	tft->setTextColor(TFT_SKYBLUE);
	tft->printf("D0 = %d  ", PIN_D0); tft->printf("D1 = %d  ", PIN_D1); tft->printf("D2 = %d\n", PIN_D2);
	tft->printf("D3 = %d  ", PIN_D3); tft->printf("D4 = %d  ", PIN_D4); tft->printf("D5 = %d\n", PIN_D5);
	tft->printf("D6 = %d  ", PIN_D6); tft->printf("D7 = %d  ", PIN_D7); tft->printf("D8 = %d\n\n", PIN_D8);
}

	tft->setTextColor(TFT_PINK);
	tft->printf(" tflag = %d", tflag);
	tft->println();
};

bool Menu::putDisplayString(displayPort* disp, float value, bool verbose) {
	char displayStr[STATUSSTRLEN+4];
	snprintf(displayStr, STATUSSTRLEN-1, "%03f", value);
	if (verbose) Serial.println(displayStr);
	disp->putText(displayStr);
	return (disp->textIsChanged(false, true));
};

bool Menu::putDisplayString(displayPort* disp, int value, bool verbose) {
	bool ret;
	char displayStr[STATUSSTRLEN];
	snprintf(displayStr, STATUSSTRLEN-1, "%03i", value);
	disp->putText(displayStr);
	if (verbose) {
		disp->getLabel(displayStr);
		Serial.printf("displayStr %s   ", displayStr);
		disp->getLastLabel(displayStr);
		Serial.printf("lastDisplayStr %s   ", displayStr);
	}
	if (disp->textIsChanged(false, true)) { ret= true;}
	else { ret = false;
//			_displayWindowU.Draw1S(false, jCENTER, ALLBORDERS, verbose);
	};
	if (verbose) { Serial.printf(" changed  %s	\n", ret ? "true" : "false"); }
	return ret;
};

bool Menu::putDisplayString(displayPort* disp, const char value[4], bool verbose) {
	char displayStr[STATUSSTRLEN];
	snprintf(displayStr, STATUSSTRLEN-1, "%3s", value);
	if (verbose) Serial.println(displayStr);
	disp->putText(displayStr);
	return (disp->textIsChanged(false, true));
};

void Menu::setAllPrintFlags(bool flag, const char* reason)
{
    if (flag) {
        LOG_INFO(LOG_CAT_DISPLAY, "DIAG winU: setAllPrintFlags(true) [%s] loop %lu caller=0x%08x",
                 reason ? reason : "?", _loopCount,
                 (unsigned)__builtin_return_address(0));
    }
    // Content windows — always included in a forced redraw.
    _displayWindowU.putPrintFlag(flag);
    _displayWindowL.putPrintFlag(flag);
    // Dynamic status corners: UR (blink icons), LR, UM, LM — included.
    _statusSubWindow[UR].putPrintFlag(flag);
    _statusSubWindow[LR].putPrintFlag(flag);
#if defined (_FIVESTATUS) || defined(_SIXSTATUS)
    _statusSubWindow[UM].putPrintFlag(flag);
#endif
#if defined (_SIXSTATUS)
    _statusSubWindow[LM].putPrintFlag(flag);
#endif
    // NOTE: do NOT call invalidateRenderCache() here — setAllPrintFlags fires on
    // every button press and page event; nuking the WS char cache every time would
    // force all characters to be re-sent on every tick, breaking per-char optimization.
    // Parallel mirror draw-state invalidation is handled only by startNewClientRepaint()
    // (app screen class override; throttled,
	// one window per tick) and by DrawSPlus itself when layout changes (totalWidth, invert).
    // UL and LL are intentionally excluded; call setStaticStatusFlags() for those.
    _screenLightStopwatch.start();
};

void Menu::setStaticStatusFlags(bool flag)
{
    _statusSubWindow[UL].putPrintFlag(flag);
    _statusSubWindow[LL].putPrintFlag(flag);
    if (flag) {
        _screenLightStopwatch.start();
    }
}

void Menu::setButtonMask(uint16_t mask) {
    _mask = mask;
    // Mask alone does not change state.page/button; still force a lower-menu commit or WS/TFT
    // can miss dimmed/enabled button updates and stay inconsistent with the panel.
    if (_menuPages_p[static_cast<int>(ONExONE)] != nullptr) {
        _menuPages_p[static_cast<int>(ONExONE)]->putPrintFlag(true);
    }
}

void Menu::_syncButtonMenuNumCellsForLayout(uint8_t templateIdx, int8_t numCells) {
	for (uint8_t i = 0; i < _numDrawTargets; ++i) {
		displayScreen* t = _drawTargets[i];
		if (!t) {
			continue;
		}
		t->drawState().buttonMenu[templateIdx].numCells = numCells;
	}
}

void Menu::startNewClientRepaint()
{
    LOG_INFO(LOG_CAT_DISPLAY, "DIAG startNewClientRepaint() — setting all print+refresh flags");
    // Set all window print flags so the main draw loop redraws every window.
    _displayWindowU.putPrintFlag(true);
    _displayWindowL.putPrintFlag(true);
    for (int i = 0; i < static_cast<int>(STAT_COUNT); i++) {
        _statusSubWindow[i].putPrintFlag(true);
    }

    // Force the lower window (button pages) to redraw.
    for (int i = 0; i < MENU_TEMPLATE_ARRAY_SIZE; i++) { // enum values as indices
        if (_menuPages_p[i]) {
            _menuPages_p[i]->putPrintFlag(true);
            _menuPages_p[i]->putRefreshFlag(true);
        }
    }

    _screenLightStopwatch.start();
}

void Menu::displayMessageL(struct state state, struct state lastState, bool verbose) {
    // *  Set print flags if changes occurred
    //  Caller passes the *last rendered* menu snapshot (page/button). Redraw scope for buttons
    //  is driven separately by the state-machine redraw mask (CV::mask) + setButtonMask() —
    //  do not pass unifiedStateMachine::getLastState(); that value is the pre-transition
    //  snapshot and never converges to getState() after a transition.
    (void)verbose;
    if (_menuPages_p[static_cast<int>(ONExONE)] == nullptr) {
        static bool logged = false;
        if (!logged) {
            LOG_ERROR(LOG_CAT_DISPLAY, "Menu::displayMessageL - menu page pointers not initialized (did you call setupDisplay?)");
            logged = true;
        }
        return;
    }

    bool tmpFlag = _menuPages_p[static_cast<int>(ONExONE)]->getPrintFlag() || lastState.page != state.page;
    tmpFlag = tmpFlag || lastState.button != state.button;
    _menuPages[static_cast<int>(ONExONE)].putPrintFlag(tmpFlag);
    if (state.page != lastState.page || state.button != lastState.button) {
        if (state.page != lastState.page) {
            LOG_INFO(LOG_CAT_STATE, "Menu page changed from %d to %d\n", lastState.page, state.page);
            // New page → new template/layout/icons: need invalidateAll + fillRect on the grid
            // (WS mirror was missing lower-panel clears without this).
            _menuPages_p[static_cast<int>(ONExONE)]->putRefreshFlag(true);
        } else if (state.button != lastState.button) {
            LOG_DEBUG(LOG_CAT_STATE, "Menu button changed from %d to %d on page %d\n", lastState.button, state.button, state.page);
        }
        _menuPages_p[static_cast<int>(ONExONE)]->putMenuFocus(true);
        _menuPages_p[static_cast<int>(ONExONE)]->putPrintFlag(true);
        _screenLightStopwatch.start();
    }
};

// ** Run once every loop iteration to update display {

//=============================================================================
// evaluateChanges — check text changes + timers, set printFlags
//   App-level decision: which windows need redrawing?
//=============================================================================
void Menu::evaluateChanges(bool test) {
	// Startup: force all windows for the first few ticks
	if (_loopCount <= 1) {
		LOG_DEBUG(LOG_CAT_DISPLAY, "DIAG evaluateChanges: startup tick %lu — setAllPrintFlags", _loopCount);
		setAllPrintFlags(true, "evaluateChanges_startup");
	}

	// Upper window
	if (_displayWindowU.textIsChanged(true, true) && test) {
		_displayWindowU.putPrintFlag(true);
		_screenLightStopwatch.start();
		LOG_INFO(LOG_CAT_DISPLAY, "DIAG winU: evaluateChanges SET printFlag (text changed)");
	}

	// Status windows
	if (_statusSubWindow[UL].textIsChanged(true) && test) {
		_statusSubWindow[UL].putPrintFlag(true);
		_screenLightStopwatch.start();
	}
	if (_statusSubWindow[UR].textIsChanged(true) && test) {
		_statusSubWindow[UR].putPrintFlag(true);
		_screenLightStopwatch.start();
	}
	if (_statusSubWindow[LL].textIsChanged(true) && test) {
		_statusSubWindow[LL].putPrintFlag(true);
		_screenLightStopwatch.start();
	}
	if (_statusSubWindow[LR].textIsChanged(true) && test) {
		_statusSubWindow[LR].putPrintFlag(true);
		_screenLightStopwatch.start();
	}

#if defined(_FIVESTATUS) || defined(_SIXSTATUS)
	if (_statusSubWindow[UM].textIsChanged(true) && test) {
		_statusSubWindow[UM].putPrintFlag(true);
		_screenLightStopwatch.start();
	}
#endif
#if defined(_SIXSTATUS)
	if ((_statusSubWindow[LM].textIsChanged(true) && test) || _LMupDateTimer.test(false)) {
		_statusSubWindow[LM].putPrintFlag(true);
		if (test) _screenLightStopwatch.start();
	}
#endif
}

//=============================================================================
// commitRedrawFlags — convert printFlags to ds.redraw for every display,
//   then clear the printFlags (one-shot consumed).
//   This is the bridge: app-layer flags → graphics-layer draw state.
//=============================================================================
void Menu::commitRedrawFlags(uint8_t page) {
	_diagCommitUpperSlots  = 0;
	_diagCommitMenuPrint   = 0;
	_diagCommitMenuRefresh = 0;

	auto commitWindowU = [this]() {
		if (!_displayWindowU.getPrintFlag()) {
			return;
		}
		_diagCommitUpperSlots++;
		uint8_t targetCount = 0;
		for (uint8_t i = 0; i < _numDrawTargets; ++i) {
			displayScreen* t = _drawTargets[i];
			if (!t || !t->shouldParticipate()) {
				continue;
			}
			t->drawState().windowU.redraw = true;
			targetCount++;
		}
		LOG_INFO(LOG_CAT_DISPLAY, "DIAG winU: commitRedraw → %u targets armed", (unsigned)targetCount);
		_displayWindowU.putPrintFlag(false);
	};
	auto commitStatusSlot = [this](displayPort& port, statusIndex_t idx) {
		if (!port.getPrintFlag()) {
			return;
		}
		_diagCommitUpperSlots++;
		for (uint8_t i = 0; i < _numDrawTargets; ++i) {
			displayScreen* t = _drawTargets[i];
			if (!t || !t->shouldParticipate()) {
				continue;
			}
			t->drawState().status[idx].redraw = true;
		}
		port.putPrintFlag(false);
	};

	commitWindowU();
	commitStatusSlot(_statusSubWindow[UL], UL);
	commitStatusSlot(_statusSubWindow[UR], UR);
	commitStatusSlot(_statusSubWindow[LL], LL);
	commitStatusSlot(_statusSubWindow[LR], LR);
#if defined(_FIVESTATUS) || defined(_SIXSTATUS)
	commitStatusSlot(_statusSubWindow[UM], UM);
#endif
#if defined(_SIXSTATUS)
	commitStatusSlot(_statusSubWindow[LM], LM);
#endif

	// Menu / lower window — latch mask into each PerScreenDS (same semantics as printFlag → redraw).
	uint8_t templateIdx = _menuDescription[page].menuType;
	bool menuRedrawCommitted = false;
	uint16_t menuMaskForDraw = static_cast<uint16_t>(_mask);

	if (_menuPages_p[static_cast<int>(ONExONE)]->getRefreshFlag()) {
		LOG_INFO(LOG_CAT_DISPLAY, "DIAG commitRedraw: refreshFlag → invalidateAll on %d targets (tmpl %d)",
		         _numDrawTargets, templateIdx);
		_diagCommitMenuRefresh = 1;
		menuMaskForDraw = 0xffff;
		_mask = 0xffff;
		for (uint8_t i = 0; i < _numDrawTargets; ++i) {
			displayScreen* t = _drawTargets[i];
			if (!t || !t->shouldParticipate()) {
				continue;
			}
			t->drawState().buttonMenu[templateIdx].invalidateAll();
		}
		_menuPages_p[static_cast<int>(ONExONE)]->putRefreshFlag(false);
		menuRedrawCommitted = true;
	}
	if (_menuPages_p[static_cast<int>(ONExONE)]->getPrintFlag()) {
		LOG_INFO(LOG_CAT_DISPLAY, "DIAG commitRedraw: printFlag → redraw on %d targets (tmpl %d, mask 0x%04X)",
		         _numDrawTargets, templateIdx, (unsigned)_mask);
		_diagCommitMenuPrint = 1;
		if (!menuRedrawCommitted) {
			menuMaskForDraw = static_cast<uint16_t>(_mask);
		}
		for (uint8_t i = 0; i < _numDrawTargets; ++i) {
			displayScreen* t = _drawTargets[i];
			if (!t || !t->shouldParticipate()) {
				continue;
			}
			t->drawState().buttonMenu[templateIdx].redraw = true;
		}
		_menuPages_p[static_cast<int>(ONExONE)]->putPrintFlag(false);
		menuRedrawCommitted = true;
	}
	if (menuRedrawCommitted) {
		for (uint8_t i = 0; i < _numDrawTargets; ++i) {
			displayScreen* t = _drawTargets[i];
			if (!t || !t->shouldParticipate()) {
				continue;
			}
			t->drawState().menuDrawMask = menuMaskForDraw;
		}
		_mask = 0xffff;
	}
}

//=============================================================================
// drawScreen — pure draw loop for ONE display.  Called once per target.
//   No knowledge of how many displays exist or what they are.
//=============================================================================
static uint32_t s_winUDrawSeq = 0;  // global draw sequence counter for windowU instrumentation

void Menu::drawScreen(PerScreenDS& ds, MYDISPLAY* display, const WindowDrawPaths& paths,
                        uint8_t page, uint8_t button, bool fullScreenMenu) {

	//--- Upper section: title window + status windows -----------------------
	// Full-screen menu + focus: hide the main title band but still draw status corners
	// (browser refresh arms LR/UR/etc.; skipping this block left LR stale on the mirror).
	{
		const bool hideTitleOnly =
		    _menuPages_p[static_cast<int>(ONExONE)]->getMenuFocus() && fullScreenMenu;
		struct winEntry { displayPort* port; drawState* state; MenuDrawSPlusPath path; };
		// Draw status corners before the large title band. With WS backpressure, windowU first
		// starved LL/LR/UR on early frames (blank LR, half-drawn upper, delayed button grid).
		winEntry upperWindows[] = {
			{ &_statusSubWindow[UL],   &ds.status[UL],   paths.status[UL] },
			{ &_statusSubWindow[UR],   &ds.status[UR],   paths.status[UR] },
			{ &_statusSubWindow[LL],   &ds.status[LL],   paths.status[LL] },
			{ &_statusSubWindow[LR],   &ds.status[LR],   paths.status[LR] },
#if defined(_FIVESTATUS) || defined(_SIXSTATUS)
			{ &_statusSubWindow[UM],   &ds.status[UM],   paths.status[UM] },
#endif
#if defined(_SIXSTATUS)
			{ &_statusSubWindow[LM],   &ds.status[LM],   paths.status[LM] },
#endif
			{ &_displayWindowU,        &ds.windowU,       paths.windowU    },
		};

		for (auto& w : upperWindows) {
			if (hideTitleOnly && w.port == &_displayWindowU) {
				continue;
			}
			if (w.state->redraw) {
				if (w.port == &_displayWindowU) {
					s_winUDrawSeq++;
					LOG_INFO(LOG_CAT_DISPLAY,
					         "DIAG winU: DRAW #%lu on display=%p path=%s charPos=%d",
					         (unsigned long)s_winUDrawSeq, (void*)display,
					         menuDrawSPlusPathName(w.path), (int)w.state->charPos);
				}
				if (w.state->charPos > 0 && !display->displayReady()) {
					yield();
					continue;
				}
				w.port->Draw1SPlus(*w.state, display, w.path, false, jCENTER, ALLBORDERS, false);
				if (!display->displayReady()) {
					yield();
					continue;
				}
			}
		}

#if DISPLAYDRIVER_SSD1306
		if (!hideTitleOnly) {
			DISPLAYLOOPSTART
			printAllFields();
			DISPLAYLOOPEND
		}
#endif
	}

	//--- Lower section: button menu -----------------------------------------
	if (_menuPages_p[static_cast<int>(ONExONE)]->getMenuFocus() || !fullScreenMenu) {
		uint8_t templateIdx = _menuDescription[page].menuType;
		if (ds.buttonMenu[templateIdx].redraw) {
			uint16_t drawMask = ds.menuDrawMask;
#if DISPLAYDRIVER_SSD1306
			drawMask = 0xff;
#endif
			_lastPage   = page;
			_lastButton = button;

			DISPLAYLOOPSTART
			_Menu[page].drawPage(ds.buttonMenu[templateIdx], display, paths.menuButtons, drawMask, button);
			DISPLAYLOOPEND
			// Keep menu-level redraw until every cell has finished (WS may stop mid-draw).
			if (!ds.buttonMenu[templateIdx].anyPending()) {
				ds.buttonMenu[templateIdx].redraw = false;
			}
		}
	}
}

void Menu::bumpRefreshLoopCount() {
	_loopStopWatch.start();
	_loopCount++;
}

//=============================================================================
// maybeLogDisplayDiag — 1 Hz DEBUG line for JSON WS mirror backlog
//=============================================================================
void Menu::maybeLogDisplayDiag(uint8_t page, const displayScreen* wsAndroidDisplay) {
	if (!_displayDiagTimer.test() || !_isLogEnabled(LOG_LEVEL_DEBUG, LOG_CAT_DISPLAY)) {
		return;
	}
	uint8_t templateIdx = _menuDescription[page].menuType;
	MYDISPLAY* wsDisp = (wsAndroidDisplay && wsAndroidDisplay->display()) ? wsAndroidDisplay->display() : nullptr;
	if (wsAndroidDisplay && wsAndroidDisplay->shouldParticipate()) {
		unsigned wsSlotsPending = 0;
		const PerScreenDS& wsDs = wsAndroidDisplay->drawState();
		if (!wsDs.windowU.done()) wsSlotsPending++;
		for (int i = 0; i < static_cast<int>(STAT_COUNT); i++) {
			if (!wsDs.status[i].done()) wsSlotsPending++;
		}
		const multiDrawState& bm = wsDs.buttonMenu[templateIdx];
		for (int c = 0; c < bm.numCells; c++) {
			if (!bm.cellDS[c].done()) wsSlotsPending++;
		}
		if (wsDisp) {
			LOG_DEBUG(LOG_CAT_DISPLAY,
			          "display diag: upperCommits=%u menuPrint=%u menuRefresh=%u wsPendingSlots=%u "
			          "wsDrops/s=%lu wsBatch/s=%lu wsImmed/s=%lu clients=%u heapSnap=%lu loop=%lu",
			          (unsigned)_diagCommitUpperSlots, (unsigned)_diagCommitMenuPrint,
			          (unsigned)_diagCommitMenuRefresh, (unsigned)wsSlotsPending,
			          (unsigned long)wsDisp->menuStreamDiagDroppedPerSec(),
			          (unsigned long)wsDisp->menuStreamDiagBatchesPerSec(),
			          (unsigned long)wsDisp->menuStreamDiagImmediatePerSec(),
			          (unsigned)wsDisp->menuStreamDiagClientCount(),
			          (unsigned long)wsDisp->menuStreamDiagHeapSample(),
			          (unsigned long)_loopCount);
			return;
		}
	}
	LOG_DEBUG(LOG_CAT_DISPLAY,
	          "display diag: upperCommits=%u menuPrint=%u menuRefresh=%u (no wsDisplay) loop=%lu",
	          (unsigned)_diagCommitUpperSlots, (unsigned)_diagCommitMenuPrint,
	          (unsigned)_diagCommitMenuRefresh, (unsigned long)_loopCount);
}

//- Flash a n x/y debug message on the TFT
//------------------------------------
void Menu::flashMessage(MYDISPLAY* tft, uint16_t x, uint16_t y, uint16_t color, uint16_t colorText, const char* str, uint32_t del, bool enable){
	if (!tft) return;
	if (enable) {
 		tft->setCursor(x,y);
 		tft->fillScreen(color);
		tft->setTextFont(2);
		tft->setTextColor(colorText);
 		tft->print(str);
 		tft->print(" x= "); tft->print(x);
 		tft->print(" y= "); tft->print(y);
 		tft->println();
 		delay(del);
 		setAllStatusFlags(true);
	}
};

//- Flash a n string debug message on the TFT
//--------------------------------------------
void Menu::flashMessage(MYDISPLAY* tft, uint16_t cmd, uint16_t payload, uint16_t color, const char* str, uint32_t del, bool enable){
	if (!tft) return;
	if (enable) {
 		tft->setCursor(10,70);
 		tft->fillScreen(color);
		tft->setTextFont(2);
		tft->setTextColor(TFT_GREEN);
 		tft->print(str);
 		tft->println(cmd);
 		tft->println();
 		tft->print("payload         - "); tft->println(payload);
 		delay(del);
 		setAllStatusFlags(true);
	}
};

void Menu::setAllStatusFlags(bool flag, const char* reason)
{
    setAllPrintFlags(flag, reason);
    _menuPages_p[static_cast<int>(ONExONE)]->putPrintFlag(flag);
    _menuPages_p[static_cast<int>(ONExONE)]->putRefreshFlag(flag);
    _screenLightStopwatch.start();
}
