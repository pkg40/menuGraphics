#pragma once

#include <menuGraphics.hpp>
#include <PKG_timers.hpp>
#include <batterySprite.hpp>
#include <colours.h>
#include <unifiedStateMachineTypes.h>

#define _FIVESTATUS
//#define _SIXSTATUS

//---------------------------------------------------------
// Menu Description table - Converted from multiple tables
//	- Useful Strings for messaging 			- shortString, longString
//  - Menu Button Labels 					- menuString
//  - Menu Button associated EEPROM Address	- menuAddress
//--------------------------------------------------------

// Menu tables are application-selected via build flag to avoid coupling
// this library to any specific app.
#ifndef APP_MENU_TABLES_HEADER
  #if defined(USE_TEMPLATE_APP)
    #define APP_MENU_TABLES_HEADER "templateMenuTables.h"
  #else
    #define APP_MENU_TABLES_HEADER "motorControllerMenuTables.h"
  #endif
#endif
#include APP_MENU_TABLES_HEADER

#if DISPLAYDRIVER_SSD1306
    #define FREEFONTWIDTH
    #include <SSD1306Brzo_windowAttributeSetup.h>
    #include <SSD1306Brzo_setup.h>
	#define WINDOWATTRIBUTES_H	<SSD1306Brzo_windowAttributeSetup.h>
	#define DISPLAYSETUP_H		<SSD1306Brzo_setup.h>
//    #include WINDOWATTRIBUTES_H
//    #include DISPLAYSETUP_H

#elif DISPLAYDRIVER_TFTESPI
    #include <TFT_eSPI_windowAttributeSetup.h>
    #include <TFT_eSPI_setup.h>
	#define WINDOWATTRIBUTES_H	<TFT_eSPI_windowAttributeSetup.h>
	#define DISPLAYSETUP_H		<TFT_eSPI_setup.h>
//    #include WINDOWATTRIBUTES_H
//    #include DISPLAYSETUP_H

    #if USE_VLW_FONTS
        #define FREEFONTWIDTH             \
        if (objA.text.freeFont)       \
        {                             \
            objA.text.font = 1;       \
            objA.text.size = 1;       \
            objA.text.fontWidth = 0;  \
            objA.text.fontHeight = 0; \
        }
    #else
        #define FREEFONTWIDTH                                                       \
        if (objA.text.freeFont)                                                 \
        {                                                                       \
            objA.text.font = 1;                                                 \
            objA.text.size = 1;                                                 \
            objA.text.fontWidth = objA.text.freeFont->glyph[ZEROINDEX].width;   \
            objA.text.fontHeight = objA.text.freeFont->glyph[ZEROINDEX].height; \
        }
    #endif
#else	
	#error "Unsupported Display Type"
#endif

static const char DEF_SOFTWARE_VERSION[] = {"V0.0"};
static const char DEF_SSID[]             = {"GREEN???"};
static const char DEF_IP[]               = {"0.0.0.0"};
static const char DEF_OTA_MESSAGE[]      = {"OTA MODE"};
static const char DEF_BOOT_MESSAGE[]     = {"generic"};
constexpr int8_t  STATUSSTRLEN          = 12;

#ifndef DISPLAYMODE
    #define DISPLAYMODE DISPLAY_SETPOINT
#endif

#define MAX_MAXMENUS 64

typedef enum {ROTATE_0, ROTATE_90, ROTATE_180, ROTATE_270} rotate_t;

typedef enum {
    uL_DISP, uR_DISP, lL_DISP, lR_DISP, 
#if defined(_FIVESTATUS) || defined(_SIXSTATUS)
    uM_DISP, 
#endif
#if defined(_SIXSTATUS)
    lM_DISP,
#endif
    uPPER_DISP,lOWER_DISP, MAX_DISPLAYS
} _display_t;


typedef enum {UL, UR, LL, LR, //< Insert here 
#if defined(FIVESTATUS)
              UM, 
#elif defined(SIXSTATUS)
              UM, LM, 
#endif
    STAT_COUNT} statusIndex_t ;

typedef enum {
    DISPLAY_SETPOINT,
    DISPLAY_SENSOR,
    DISPLAY_TOGGLED,
    DISPLAY_TOGGLED_SENS,
    DISPLAY_SETPOINT_AND_STATUS,
    DISPLAY_SETPOINT_AND_STATUS_AND_MENU,
    DISPLAY_SETPOINT_AND_STATUS_AND_MENU_AND_STATUS,
    DISPLAY_SETPOINT_AND_STATUS_AND_MENU_AND_STATUS_AND_MENU,
} DISPLAYMODE_t;

// One registered physical display: display pointer + backpressure predicate.
// TFT example: { tft, []{ return true; } }           (synchronous, always ready)
// WS  example: { dtft, []{ return dtft->wsReady(); } } (queue-gated)
struct screenInstance {
    MYDISPLAY*  display;
    BackpressFn ready;
};

class Menu;

/** Per-target draw progress (one instance per displayScreen / physical or mirror target). */
struct PerScreenDS {
    drawState windowU, windowL;
    drawState status[STAT_COUNT];
    multiDrawState buttonMenu[MENU_TEMPLATE_ARRAY_SIZE]; // indexed by MENUTEMPLATES enum value
    /** Button cells to touch this commit (bits); 0xffff = all. Set in commitRedrawFlags, consumed in drawScreen. */
    uint16_t menuDrawMask = 0xffff;
    void invalidateAll() {
        windowU.invalidate(); windowL.invalidate();
        for (int i = 0; i < STAT_COUNT; i++) status[i].invalidate();
        for (int i = 0; i < MENU_TEMPLATE_ARRAY_SIZE; i++) buttonMenu[i].invalidateAll();
        menuDrawMask = 0xffff;
    }
};

/** Per-window draw-path configuration for one display target.
 *  Each displayScreen owns one of these; drawScreen reads it to pass
 *  the correct MenuDrawSPlusPath argument to each Draw1SPlus / drawPage call.
 *  Default: charSpriteIncremental for all windows (hardware TFT default). */
struct WindowDrawPaths {
    MenuDrawSPlusPath windowU = MenuDrawSPlusPath::charSpriteIncremental;
    MenuDrawSPlusPath status[STAT_COUNT];
    MenuDrawSPlusPath menuButtons = MenuDrawSPlusPath::charSpriteIncremental;

    WindowDrawPaths() {
        for (int i = 0; i < STAT_COUNT; i++)
            status[i] = MenuDrawSPlusPath::charSpriteIncremental;
    }
    /** Set every slot to the same path (e.g. directGlyph for WS_DRAW_CHAR). */
    void setAll(MenuDrawSPlusPath p) {
        windowU = p;
        menuButtons = p;
        for (int i = 0; i < STAT_COUNT; i++) status[i] = p;
    }
};

constexpr uint8_t MAX_MENU_DRAW_TARGETS = 4;

/** One render target: shared Menu model + this target's display pointer and draw state. */
class displayScreen {
private:
    Menu*      _menu = nullptr;
    MYDISPLAY* _display = nullptr;
    PerScreenDS _drawState{};
    WindowDrawPaths _windowPaths{};
    /** When true, draw whenever _display is non-null (primary TFT). Mirrors use menuParallelRenderEnabled(). */
    bool       _alwaysDraw = false;

public:
    displayScreen() = default;
    displayScreen(Menu* menu, MYDISPLAY* display, bool alwaysDraw);

    void       bind(Menu* menu, MYDISPLAY* display, bool alwaysDraw = false);
    void       setDisplay(MYDISPLAY* display) { _display = display; }
    Menu*      menu() const { return _menu; }
    MYDISPLAY* display() const { return _display; }
    PerScreenDS& drawState() { return _drawState; }
    const PerScreenDS& drawState() const { return _drawState; }
    WindowDrawPaths& windowPaths() { return _windowPaths; }
    const WindowDrawPaths& windowPaths() const { return _windowPaths; }

    bool shouldParticipate() const;
    void refresh(uint8_t page, uint8_t button, bool fullScreenMenu);
};

class Menu {

private:
protected:

    class myTimer		       _LLupDateTimer {SECONDS};
    class myTimer		       _URupDateTimer {SECONDS};
    class myTimer		       _ULupDateTimer {SECONDS};
#if defined (_FIVESTATUS) || defined (_SIXSTATUS)
    class myTimer		       _UMupDateTimer {SECONDS};
#endif
#if defined (_SIXSTATUS)
    class myTimer		       _LMupDateTimer {SECONDS};
#endif
    class myTimer		       _upperWindowTimer {SECONDS};
    class myTimer		       _displayToggleTimer {SECONDS};
    class myTimer		       _screenLightStopwatch {0};
    class myTimer		       _loopStopWatch {0};
    class myTimer		       _secondsTimer {SECONDS};
    class myTimer              _wsTimer {50 * MILLISECONDS};  // WS drain loop gate — long enough djust menu is for async task to drain sprite frames
    class myTimer              _displayDiagTimer {1 * SECONDS}; // 1 Hz LOG_DEBUG: redraw commits + WS mirror backlog

    uint8_t                    _diagCommitUpperSlots   = 0;   // printFlags → redraw for title + status slots this tick
    uint8_t                    _diagCommitMenuPrint    = 0;   // lower menu printFlag committed
    uint8_t                    _diagCommitMenuRefresh  = 0;   // menu refresh / invalidateAll committed

    struct menuDescription*   _menuDescription;

    /** Sync button-grid cell counts across all parallel draw-state stores (layout only). */
    void _syncButtonMenuNumCellsForLayout(uint8_t templateIdx, int8_t numCells);

    displayScreen*             _drawTargets[MAX_MENU_DRAW_TARGETS]{};
    uint8_t                    _numDrawTargets = 0;

public:
    menuDescription*       menuDescriptionTable() { return _menuDescription; }
    const menuDescription* menuDescriptionTable() const { return _menuDescription; }
    size_t                 menuDescSize() const { return _menuDescSize; }
    void                   touchBacklightStopwatch() { _screenLightStopwatch.start(); }
    class myTimer&         menuDisplayToggleTimer() { return _displayToggleTimer; }

//  Instantiate Menu Class Objects
    class menuSelector         _Menu[MAX_MAXMENUS];
    class multiButtonObject    _menuPages[MENU_TEMPLATE_ARRAY_SIZE];   // indexed by MENUTEMPLATES enum value
    class multiButtonObject*   _menuPages_p[MENU_TEMPLATE_ARRAY_SIZE]; // indexed by MENUTEMPLATES enum value
    class displayPort          _displayWindowU;
    class displayPort          _displayWindowL;
    class displayPort          _statusSubWindow[STAT_COUNT];
    class displayPort*         _statusSubWindow_p[STAT_COUNT];

    int32_t                     _loopCount;
    /** App input latch for setButtonMask(); copied to each PerScreenDS::menuDrawMask in commitRedrawFlags. */
    uint32_t                    _mask;
    size_t                      _menuDescSize;

    // Track previous button/page state for proper highlighting
    uint8_t                     _lastPage;
    uint8_t                     _lastButton;


    Menu(struct menuDescription*, size_t);

    void registerDrawTarget(displayScreen* target);

    bool handlerDisplayColors(int, int, int);

    // Display refresh pipeline — evaluate/commit on Menu; baseDisplay loops displayScreen::refresh
    void evaluateChanges(bool test);                                        // check text changes + timers, set printFlags
    void commitRedrawFlags(uint8_t page);                                   // printFlag → ds.redraw for all registered targets, clear printFlags
    void drawScreen(PerScreenDS& ds, MYDISPLAY* display, const WindowDrawPaths& paths,  // pure draw: one call per display
                    uint8_t page, uint8_t button, bool fullScreenMenu);

    /** Optional 1 Hz DEBUG line for JSON WS mirror backlog (wsAndroidDisplay = first smart-WS displayScreen, or nullptr). */
    void maybeLogDisplayDiag(uint8_t page, const displayScreen* wsAndroidDisplay);

    void bumpRefreshLoopCount();

    /** When skipMenuPageInit is true, layout/ports init runs but _Menu[y].Init is deferred (e.g. baseDisplay menuSelectorInit). */
    void setupDisplay(MYDISPLAY*, DISPLAYMODE_t, bool , bool = true, rotate_t = ROTATE_0, bool skipMenuPageInit = false);

    void setupOTAScreen (MYDISPLAY* tft, const char* = DEF_OTA_MESSAGE, const char* = DEF_SSID, const char* = DEF_IP, uint32_t = TFT_LightGoldenRodYellow, bool = true) ;
    void setupBootScreen (MYDISPLAY* tft, const char* = DEF_BOOT_MESSAGE, uint8_t = 0, bool = false) ;

    bool putDisplayString(displayPort* disp, const char value[4], bool = false) ;
    bool putDisplayString(displayPort* disp, int, bool = false) ;
    bool putDisplayString(displayPort* disp, float, bool = false) ;

    /** Upper / lower title ports owned by this screen (not the legacy globals in commonObjects). */
    displayPort* portDisplayU() { return &_displayWindowU; }
    displayPort* portDisplayL() { return &_displayWindowL; }
    displayPort* portStatus(size_t idx) {
        if (idx >= STAT_COUNT) return nullptr;
        return &_statusSubWindow[idx];
    }

    void flashMessage(MYDISPLAY*, uint16_t, uint16_t, uint16_t, const char*, uint32_t=1000, bool=true);
    void flashMessage(MYDISPLAY* , uint16_t, uint16_t, uint16_t, uint16_t, const char* , uint32_t=1000, bool=true);

    void setAllStatusFlags(bool = true, const char* reason = "?") ;
    void setAllPrintFlags(bool = true, const char* reason = "?") ;
    virtual void setStaticStatusFlags(bool flag = true);  // UL+LL printFlags (+ backlight timer when flag); mirror DS invalidation in baseDisplay
    virtual void startNewClientRepaint();
    void setButtonMask(uint16_t mask);

// base displayMessage functions
    virtual void displayMessageU(displayPort* disp) {
        char dispStr[]="----";
	    _displayWindowU.putText(dispStr);
    };

    // lastState = last *rendered* menu page/button (caller-maintained). Not SM getLastState().
    void displayMessageL(struct state, struct state, bool = false) ;


// base statusMessage functions
    virtual void statusMessageUL() {
        char dispStr[]="?? V0.0";
	    _statusSubWindow[UL].putText(dispStr);
    };

    virtual void statusMessageUR() {
        char dispStr[]="??UR??";
	    _statusSubWindow[UR].putText(dispStr);
    };

    virtual void statusMessageLL() {
        char dispStr[]="??LL??";
	    _statusSubWindow[LL].putText(dispStr);
    };

    virtual void statusMessageLR()  {
        char dispStr[]="??LR??";
	    _statusSubWindow[LR].putText(dispStr);
    };


#if defined (_FIVESTATUS) || defined (_SIXSTATUS)
    void statusMessageUM(){
        char dispStr[]=" "; 
	    _statusSubWindow[UM].putText(dispStr);
    };
#endif

#if defined (_SIXSTATUS)
    void statusMessageLM(){
        char dispStr[]=" ";
	    _statusSubWindow[LM].putText(dispStr);
    };
#endif

 void printIconVariables(void);

};