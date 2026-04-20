/**
 * @file ST7789_240x240_windowAttributeSetup.h
 * @brief Font and Window area setup for ST7789 240x240 square displays
 * 
 * Optimized layout for 240x240 square TFT displays.
 * Status bars are smaller to maximize content area.
 * 
 * @author Peter K Green
 * @date December 2024
 * @version 2.0.0
 */

#pragma once

#ifndef TFT_WIDTH
    #define TFT_WIDTH 240
#endif
#ifndef TFT_HEIGHT
    #define TFT_HEIGHT 240
#endif

// Verify this is a square display configuration
#if TFT_WIDTH != TFT_HEIGHT
    #warning "This setup is optimized for square displays (240x240)"
#endif

//-----------------------------------------------------------------------------
// Font Configuration (same as TFT_eSPI standard)
//-----------------------------------------------------------------------------

#if USE_VLW_FONTS
    #if USE_SPIFFS_FONTS
        const unsigned char spiffFont[][20] = {
            "iconset224",
            "iconset236",
            "iconset196",
        };
        #define FREEDISPLAYTEXT spiffFont[2]
        #define FREEDISPLAYTEXTBIG spiffFont[2]
        #define FREEMENUTEXTBIG spiffFont[1]
        #define FREEMENUTEXT spiffFont[1]
        #define FREESTATUSTEXT spiffFont[0]
    #else
        #include "vlwfont/digits96.h"
        #include "vlwfont/iconset224.h"
        #include "vlwfont/iconset236.h"
        #define FREEDISPLAYTEXT digits96
        #define FREEDISPLAYTEXTBIG digits96
        #define FREEMENUTEXTBIG iconset196
        #define FREEMENUTEXT iconset236
        #define FREESTATUSTEXT iconset224
    #endif
#else
    #include "fonts/AccidentalPresidency16pt7b.h"
    #include "fonts/FreeSansBold16pt7b.h"
    #include "fonts/FreeSansBold42pt7b.h"
    #include "fonts/FreeSansBold9pt7b.h"
    #define FREEDISPLAYTEXT &FreeSansBold42pt7b
    #define FREEDISPLAYTEXTBIG &FreeSansBold42pt7b
    #define FREEMENUTEXTBIG &FreeSansBold16pt7b
    #define FREEMENUTEXT &AccidentalPresidency16pt7b
    #define FREESTATUSTEXT &FreeSansBold9pt7b
#endif

#include <Fonts/GFXFF/gfxfont.h>
#include <menuGraphics.hpp>

//-----------------------------------------------------------------------------
// Text Size Constants
//-----------------------------------------------------------------------------

constexpr int8_t STATUSTEXT = 1;
constexpr int8_t STATUSTEXTWIDTH = 7;
constexpr int8_t STATUSTEXTHEIGHT = 8;

constexpr int8_t DISPLAYTEXT = 6;
constexpr int8_t DISPLAYTEXTWIDTH = 19;
constexpr int8_t DISPLAYTEXTHEIGHT = 26;

constexpr int8_t DISPLAYTEXTBIG = 7;
constexpr int8_t DISPLAYTEXTWIDTHBIG = 47;
constexpr int8_t DISPLAYTEXTHEIGHTBIG = 48;

constexpr int8_t MENUTEXT = 1;
constexpr int8_t MENUTEXTWIDTH = 7;
constexpr int8_t MENUTEXTHEIGHT = 8;

constexpr int8_t MENUTEXTBIG = 2;
constexpr int8_t MENUTEXTWIDTHBIG = 13;
constexpr int8_t MENUTEXTHEIGHTBIG = 16;

//-----------------------------------------------------------------------------
// Layout Constants for 240x240 Square Display
//-----------------------------------------------------------------------------
// Layout: Compact status bars, larger content/menu area

// Status bar configuration
#define FIVESTATUS  // Use 5 status ports (UL, UM, UR, LL, LR)

constexpr uint16_t LPOS_X = 0;                          // Left edge
constexpr uint16_t URPOS_X = TFT_WIDTH / 2 + 20;        // Upper right status X
constexpr uint16_t UMPOS_X = TFT_WIDTH / 2 - 20;        // Upper middle status X
constexpr uint16_t LRPOS_X = TFT_WIDTH / 2;             // Lower right status X
constexpr uint16_t LMPOS_X = TFT_WIDTH / 2;             // Lower middle status X

constexpr uint16_t UPOS_Y = 0;                          // Top edge
constexpr uint16_t LPOS_Y = 100;                        // Lower status Y (at ~42% height)
constexpr uint16_t FS_LPOS_Y = 195;                     // Full-screen lower status Y

// Status port sizes
constexpr uint16_t ULDIM_X = TFT_WIDTH / 2 - 20;        // Upper left width
constexpr uint16_t URDIM_X = TFT_WIDTH / 2 - 20;        // Upper right width
constexpr uint16_t LLDIM_X = TFT_WIDTH / 2;             // Lower left width
constexpr uint16_t LRDIM_X = TFT_WIDTH / 2;             // Lower right width
constexpr uint16_t MDIM_X = 40;                         // Middle status width

constexpr uint16_t UDIM_Y = 22;                         // Upper status height (~9%)
constexpr uint16_t LDIM_Y = 22;                         // Lower status height
constexpr uint16_t FS_UDIM_Y = 45;                      // Full-screen status height
constexpr uint16_t FS_LDIM_Y = 45;

// Display port (main content area)
constexpr uint16_t DDIM_X = TFT_WIDTH;                  // Full width
constexpr uint16_t DDIM_Y = 78;                         // Content height (~32%)
constexpr uint16_t FS_DDIM_Y = 150;                     // Full-screen content height

// Menu port
constexpr uint16_t MNDIM_X = TFT_WIDTH;
constexpr uint16_t MNDIM_Y = TFT_HEIGHT / 2;            // Half height for menu (120px)
constexpr uint16_t FS_MNDIM_Y = TFT_HEIGHT;             // Full screen for menu
constexpr uint16_t MNPOS_X = 0;
constexpr uint16_t MNPOS_Y = TFT_HEIGHT / 2;            // Menu starts at middle
constexpr uint16_t FS_MNPOS_Y = 0;

//-----------------------------------------------------------------------------
// Display Object Attributes - Half Height Menu Layout
//-----------------------------------------------------------------------------

const struct objectAttributes _displayObj[] = {
    // ===== Half Height Menu Layout =====
    // [0] DisplayPort - main content area
    {   {LPOS_X, UDIM_Y},
        {DDIM_X, DDIM_Y},
        {TFT_YELLOW, TFT_BLACK},
        {DISPLAYTEXT, FREEDISPLAYTEXT, DISPLAYTEXTWIDTH, DISPLAYTEXTHEIGHT, TFT_BLACK, 1},
        RECTANGLE
    },
    // [1] Upper Left Status
    {   {LPOS_X, UPOS_Y},
        {ULDIM_X, UDIM_Y},
        {TFT_YELLOW, TFT_BLACK},
        {1, FREESTATUSTEXT, STATUSTEXTWIDTH, STATUSTEXTHEIGHT, TFT_BLUE, 1},
        RECTANGLE
    },
    // [2] Upper Right Status
    {   {URPOS_X, UPOS_Y},
        {URDIM_X, UDIM_Y},
        {TFT_YELLOW, TFT_BLACK},
        {1, FREESTATUSTEXT, STATUSTEXTWIDTH, STATUSTEXTHEIGHT, TFT_BLUE, 1},
        RECTANGLE
    },
    // [3] Lower Left Status
    {   {LPOS_X, LPOS_Y},
        {LLDIM_X, LDIM_Y + 1},
        {TFT_YELLOW, TFT_BLACK},
        {1, FREESTATUSTEXT, STATUSTEXTWIDTH, STATUSTEXTHEIGHT, TFT_BLUE, 1},
        RECTANGLE
    },
    // [4] Lower Right Status
    {   {LRPOS_X, LPOS_Y},
        {LRDIM_X, LDIM_Y + 1},
        {TFT_YELLOW, TFT_BLACK},
        {1, FREESTATUSTEXT, STATUSTEXTWIDTH, STATUSTEXTHEIGHT, TFT_BLUE, 1},
        RECTANGLE
    },
    // [5] Menu Port
    {   {MNPOS_X, MNPOS_Y},
        {MNDIM_X, MNDIM_Y},
        {TFT_YELLOW, TFT_BLACK},
        {1, FREEMENUTEXT, MENUTEXTWIDTH, MENUTEXTHEIGHT, TFT_BLUE, 1},
        RECTANGLE
    },
    // [6] Upper Middle Status (5-status layout)
    {   {UMPOS_X, UPOS_Y},
        {MDIM_X, UDIM_Y},
        {TFT_YELLOW, TFT_BLACK},
        {1, FREESTATUSTEXT, STATUSTEXTWIDTH, STATUSTEXTHEIGHT, TFT_DARKGREEN, 1},
        RECTANGLE
    },

    // ===== Full Height Menu Layout =====
    // [7] DisplayPort Big
    {   {LPOS_X, FS_UDIM_Y},
        {DDIM_X, FS_DDIM_Y},
        {TFT_YELLOW, TFT_BLACK},
        {DISPLAYTEXT, FREEDISPLAYTEXT, DISPLAYTEXTWIDTH, DISPLAYTEXTHEIGHT, TFT_BLACK, 1},
        RECTANGLE
    },
    // [8] Upper Left Status Big
    {   {LPOS_X, UPOS_Y},
        {ULDIM_X, FS_UDIM_Y},
        {TFT_YELLOW, TFT_BLACK},
        {1, FREESTATUSTEXT, STATUSTEXTWIDTH, STATUSTEXTHEIGHT, TFT_BLUE, 1},
        RECTANGLE
    },
    // [9] Upper Right Status Big
    {   {URPOS_X, UPOS_Y},
        {URDIM_X, FS_UDIM_Y},
        {TFT_YELLOW, TFT_BLACK},
        {1, FREESTATUSTEXT, STATUSTEXTWIDTH, STATUSTEXTHEIGHT, TFT_BLUE, 1},
        RECTANGLE
    },
    // [10] Lower Left Status Big
    {   {LPOS_X, FS_LPOS_Y},
        {LLDIM_X, FS_LDIM_Y},
        {TFT_YELLOW, TFT_BLACK},
        {1, FREESTATUSTEXT, STATUSTEXTWIDTH, STATUSTEXTHEIGHT, TFT_BLUE, 1},
        RECTANGLE
    },
    // [11] Lower Right Status Big
    {   {LRPOS_X, FS_LPOS_Y},
        {LRDIM_X, FS_LDIM_Y},
        {TFT_YELLOW, TFT_BLACK},
        {1, FREESTATUSTEXT, STATUSTEXTWIDTH, STATUSTEXTHEIGHT, TFT_BLUE, 1},
        RECTANGLE
    },
    // [12] Full Screen Menu Port
    {   {LPOS_X, FS_MNPOS_Y},
        {MNDIM_X, FS_MNDIM_Y},
        {TFT_YELLOW, TFT_BLACK},
        {1, FREEMENUTEXT, MENUTEXTWIDTH, MENUTEXTHEIGHT, TFT_BLUE, 1},
        RECTANGLE
    },
    // [13] Upper Middle Status Big (5-status layout)
    {   {UMPOS_X, UPOS_Y},
        {MDIM_X, FS_UDIM_Y},
        {TFT_YELLOW, TFT_BLACK},
        {1, FREESTATUSTEXT, STATUSTEXTWIDTH, STATUSTEXTHEIGHT, TFT_DARKGREEN, 1},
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
    STATUSPORTUM,       // Upper middle (5-status)
    DISPLAYPORTB,
    STATUSPORTBUL,
    STATUSPORTBUR,
    STATUSPORTBLL,
    STATUSPORTBLR,
    MENUPORTBIG,
    STATUSPORTBUM,
    DISPLAYPORTMAX = STATUSPORTBUM
} displayObjIndex_t;
