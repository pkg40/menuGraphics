/**
 * @file ePaper_windowAttributeSetup.h
 * @brief Font and Window area setup for ePaper displays
 * 
 * Optimized for 200x200 monochrome ePaper (GDEY0154D67).
 * All colors are threshold-mapped: <0x8000 = black, >=0x8000 = white
 * 
 * @author Peter K Green
 * @date December 2024
 * @version 2.0.0
 */

#pragma once

#include <menuGraphics.hpp>

//-----------------------------------------------------------------------------
// Font Configuration
//-----------------------------------------------------------------------------
// ePaper uses simple monochrome fonts
// TODO: Integrate Adafruit GFX fonts for proper text rendering

constexpr int8_t STATUSTEXT = 1;
constexpr int8_t STATUSTEXTWIDTH = 6;
constexpr int8_t STATUSTEXTHEIGHT = 8;

constexpr int8_t DISPLAYTEXT = 2;
constexpr int8_t DISPLAYTEXTWIDTH = 12;
constexpr int8_t DISPLAYTEXTHEIGHT = 16;

constexpr int8_t DISPLAYTEXTBIG = 3;
constexpr int8_t DISPLAYTEXTWIDTHBIG = 24;
constexpr int8_t DISPLAYTEXTHEIGHTBIG = 32;

constexpr int8_t MENUTEXT = 1;
constexpr int8_t MENUTEXTWIDTH = 6;
constexpr int8_t MENUTEXTHEIGHT = 8;

constexpr int8_t MENUTEXTBIG = 2;
constexpr int8_t MENUTEXTWIDTHBIG = 12;
constexpr int8_t MENUTEXTHEIGHTBIG = 16;

// Font pointers (nullptr = use built-in)
#define FREEDISPLAYTEXT     nullptr
#define FREEDISPLAYTEXTBIG  nullptr
#define FREEMENUTEXTBIG     nullptr
#define FREEMENUTEXT        nullptr
#define FREESTATUSTEXT      nullptr

//-----------------------------------------------------------------------------
// Layout Constants for 200x200 ePaper
//-----------------------------------------------------------------------------

#ifndef TFT_WIDTH
    #define TFT_WIDTH 200
#endif
#ifndef TFT_HEIGHT
    #define TFT_HEIGHT 200
#endif

// Status port positions
constexpr uint16_t LPOS_X = 0;
constexpr uint16_t UPOS_Y = 0;
constexpr uint16_t LPOS_Y = 100;  // Lower half starts at Y=100

// Status port dimensions
constexpr uint16_t ULDIM_X = TFT_WIDTH / 2;  // 100px
constexpr uint16_t URDIM_X = TFT_WIDTH / 2;
constexpr uint16_t LLDIM_X = TFT_WIDTH / 2;
constexpr uint16_t LRDIM_X = TFT_WIDTH / 2;

constexpr uint16_t UDIM_Y = 20;  // Status bar height
constexpr uint16_t LDIM_Y = 20;

// Display port (main content area)
constexpr uint16_t DDIM_X = TFT_WIDTH;
constexpr uint16_t DDIM_Y = 60;  // Main display height

// Menu port
constexpr uint16_t MNDIM_X = TFT_WIDTH;
constexpr uint16_t MNDIM_Y = TFT_HEIGHT / 2;  // 100px for menu
constexpr uint16_t MNPOS_X = 0;
constexpr uint16_t MNPOS_Y = TFT_HEIGHT / 2;  // Menu in lower half

//-----------------------------------------------------------------------------
// Display Object Attributes
//-----------------------------------------------------------------------------
// ePaper colors: TFT_BLACK (0x0000) and TFT_WHITE (0xFFFF)
// For visibility, using high-contrast black on white

const struct objectAttributes _displayObj[] = {
    // Half Height Menu Layout
    // DisplayPort - main content area
    {   {LPOS_X, UDIM_Y}, 
        {DDIM_X, DDIM_Y}, 
        {TFT_BLACK, TFT_WHITE},  // Black text on white background
        {DISPLAYTEXT, FREEDISPLAYTEXT, DISPLAYTEXTWIDTH, DISPLAYTEXTHEIGHT, TFT_BLACK, 1},
        RECTANGLE
    },
    // Upper Left Status
    {   {LPOS_X, UPOS_Y}, 
        {ULDIM_X, UDIM_Y}, 
        {TFT_BLACK, TFT_WHITE},
        {STATUSTEXT, FREESTATUSTEXT, STATUSTEXTWIDTH, STATUSTEXTHEIGHT, TFT_BLACK, 1},
        RECTANGLE
    },
    // Upper Right Status
    {   {TFT_WIDTH / 2, UPOS_Y}, 
        {URDIM_X, UDIM_Y}, 
        {TFT_BLACK, TFT_WHITE},
        {STATUSTEXT, FREESTATUSTEXT, STATUSTEXTWIDTH, STATUSTEXTHEIGHT, TFT_BLACK, 1},
        RECTANGLE
    },
    // Lower Left Status
    {   {LPOS_X, LPOS_Y}, 
        {LLDIM_X, LDIM_Y}, 
        {TFT_BLACK, TFT_WHITE},
        {STATUSTEXT, FREESTATUSTEXT, STATUSTEXTWIDTH, STATUSTEXTHEIGHT, TFT_BLACK, 1},
        RECTANGLE
    },
    // Lower Right Status
    {   {TFT_WIDTH / 2, LPOS_Y}, 
        {LRDIM_X, LDIM_Y}, 
        {TFT_BLACK, TFT_WHITE},
        {STATUSTEXT, FREESTATUSTEXT, STATUSTEXTWIDTH, STATUSTEXTHEIGHT, TFT_BLACK, 1},
        RECTANGLE
    },
    // Menu Port
    {   {MNPOS_X, MNPOS_Y}, 
        {MNDIM_X, MNDIM_Y}, 
        {TFT_BLACK, TFT_WHITE},
        {MENUTEXT, FREEMENUTEXT, MENUTEXTWIDTH, MENUTEXTHEIGHT, TFT_BLACK, 1},
        RECTANGLE
    },
    
    // Full Height Menu Layout (DISPLAYPORTB, etc.)
    // DisplayPort Big
    {   {LPOS_X, 40}, 
        {DDIM_X, 120}, 
        {TFT_BLACK, TFT_WHITE},
        {DISPLAYTEXT, FREEDISPLAYTEXT, DISPLAYTEXTWIDTH, DISPLAYTEXTHEIGHT, TFT_BLACK, 1},
        RECTANGLE
    },
    // Status ports for big layout - same as above
    {   {LPOS_X, UPOS_Y}, 
        {ULDIM_X, 40}, 
        {TFT_BLACK, TFT_WHITE},
        {STATUSTEXT, FREESTATUSTEXT, STATUSTEXTWIDTH, STATUSTEXTHEIGHT, TFT_BLACK, 1},
        RECTANGLE
    },
    {   {TFT_WIDTH / 2, UPOS_Y}, 
        {URDIM_X, 40}, 
        {TFT_BLACK, TFT_WHITE},
        {STATUSTEXT, FREESTATUSTEXT, STATUSTEXTWIDTH, STATUSTEXTHEIGHT, TFT_BLACK, 1},
        RECTANGLE
    },
    {   {LPOS_X, 160}, 
        {LLDIM_X, 40}, 
        {TFT_BLACK, TFT_WHITE},
        {STATUSTEXT, FREESTATUSTEXT, STATUSTEXTWIDTH, STATUSTEXTHEIGHT, TFT_BLACK, 1},
        RECTANGLE
    },
    {   {TFT_WIDTH / 2, 160}, 
        {LRDIM_X, 40}, 
        {TFT_BLACK, TFT_WHITE},
        {STATUSTEXT, FREESTATUSTEXT, STATUSTEXTWIDTH, STATUSTEXTHEIGHT, TFT_BLACK, 1},
        RECTANGLE
    },
    // Full screen menu
    {   {0, 0}, 
        {TFT_WIDTH, TFT_HEIGHT}, 
        {TFT_BLACK, TFT_WHITE},
        {MENUTEXT, FREEMENUTEXT, MENUTEXTWIDTH, MENUTEXTHEIGHT, TFT_BLACK, 1},
        RECTANGLE
    }
};

//-----------------------------------------------------------------------------
// Display Object Index Enumeration
//-----------------------------------------------------------------------------

typedef enum {
    DISPLAYPORT,
    STATUSPORTUL,
    STATUSPORTUR,
    STATUSPORTLL,
    STATUSPORTLR,
    MENUPORT,
    DISPLAYPORTB,
    STATUSPORTBUL,
    STATUSPORTBUR,
    STATUSPORTBLL,
    STATUSPORTBLR,
    MENUPORTBIG,
    DISPLAYPORTMAX = MENUPORTBIG
} displayObjIndex_t;
