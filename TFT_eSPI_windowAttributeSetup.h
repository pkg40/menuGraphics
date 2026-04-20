/* ************************************************************************************
 * TFT_eSPI_windowAttributeSetup.h
 ************************************************************************************
 * Font and Window area setup for TFT_eSPI LIbrary Displays
 ************************************************************************************
 *   - Version 1.0                                         March 2020
 ************************************************************************************
 * Copyright (c)       2018-2020 Peter K  Green            - pkg40@yahoo.com
 ************************************************************************************
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 ************************************************************************************/
#pragma once

// #define SIXSTATUS
#define FIVESTATUS
// #define FOURSTATUS

// Define STATUS_WINDOW_ANIMATION to enable time-based blink/animation
// in all status windows (e.g. UR link icon blink).  Comment out to freeze
// all status window content to its current static value.
// #define STATUS_WINDOW_ANIMATION

#if USE_VLW_FONTS
//	#include "vlwfont/FreeSansBold18.h"
//	#include "vlwfont/FreeSansBold22.h"
//	#include "vlwfont/FreeSansBold68.h"
#include "vlwfont/digits96.h"
// #include "vlwfont/iconset124.h"  // OLD: 124pt icon font
#include "vlwfont/iconset224.h"     // NEW: 224pt icon font for status windows
#include "vlwfont/iconset220.h"     // NEW: 224pt icon font for status windows
// #include "vlwfont/iconset136.h"  // OLD: 136pt icon font for menu buttons
#include "vlwfont/iconset236.h"     // NEW: 236pt icon font for menu buttons

//	#include "vlwfont/numbers20.h"
//	#include "vlwfont/numbers18.h"
//	#include "vlwfont/battery24.h"
//	#include "vlwfont/battery26.h"
//	#include "vlwfont/battery28.h"
#else
#include "fonts/AccidentalPresidency16pt7b.h"
#include "fonts/FreeSansBold16pt7b.h"
#include "fonts/FreeSansBold42pt7b.h"
#include "fonts/FreeSansBold9pt7b.h"
#include "fonts/FreeSansBold8pt7b.h"
#endif

#include <Fonts/GFXFF/gfxfont.h>
#include <menuGraphics.hpp>

constexpr int8_t STATUSTEXT = 1;
constexpr int8_t STATUSTEXTWIDTH = 7;
constexpr int8_t STATUSTEXTHEIGHT = 8;
//
constexpr int8_t DISPLAYTEXT = 6;
constexpr int8_t DISPLAYTEXTWIDTH = 19;
constexpr int8_t DISPLAYTEXTHEIGHT = 26;
//
constexpr int8_t DISPLAYTEXTBIG = 7;
constexpr int8_t DISPLAYTEXTWIDTHBIG = 47;
constexpr int8_t DISPLAYTEXTHEIGHTBIG = 48;
//
constexpr int8_t MENUTEXT = 1;
constexpr int8_t MENUTEXTWIDTH = 7;
constexpr int8_t MENUTEXTHEIGHT = 8;
//
constexpr int8_t MENUTEXTBIG = 2;
constexpr int8_t MENUTEXTWIDTHBIG = 13;
constexpr int8_t MENUTEXTHEIGHTBIG = 16;

#if USE_VLW_FONTS
#if USE_SPIFFS_FONTS
const unsigned char spiffFont[][20] = {
    // "iconset124",  // OLD: 124pt icon font
    //"iconset224",     // NEW: 224pt icon font for status windows
    "iconset220",     // NEW: 224pt icon font for status windows
    // "iconset136",  // OLD: 136pt icon font for menu buttons
    "iconset236",     // NEW: 236pt icon font for menu buttons
    "iconset196",
};
#define FREEDISPLAYTEXT spiffFont[2]
#define FREEDISPLAYTEXTBIG spiffFont[2]
//
#define FREEMENUTEXTBIG spiffFont[1]
#define FREEMENUTEXT spiffFont[1]  // Uses iconset236
//
#define FREESTATUSTEXT spiffFont[0]  // Uses iconset224
#else
//		#define FREEDISPLAYTEXT			iconset196
//		#define FREEDISPLAYTEXTBIG		iconset196
#define FREEDISPLAYTEXT digits96
#define FREEDISPLAYTEXTBIG digits96
//
#define FREEMENUTEXTBIG iconset196
// #define FREEMENUTEXT iconset136  // OLD: 136pt icon font for menu buttons
#define FREEMENUTEXT iconset236     // NEW: 236pt icon font for menu buttons
//
// #define FREESTATUSTEXT iconset124  // OLD: 124pt icon font
//#define FREESTATUSTEXT iconset224     // NEW: 224pt icon font for status windows
#define FREESTATUSTEXT iconset220     // NEW: 224pt icon font for status windows
#define BATTERY_TEXT battery26
#define VOLTAGE_TEXT numbers20
#endif
#else
#define FREEDISPLAYTEXT &FreeSansBold42pt7b
#define FREEDISPLAYTEXTBIG &FreeSansBold42pt7b
//
#define FREEMENUTEXTBIG &FreeSansBold16pt7b
#define FREEMENUTEXT &AccidentalPresidency16pt7b
//
#define FREESTATUSTEXT &FreeSansBold8pt7b
#endif

constexpr uint16_t LPOS_X = 0; // Left Status Port ULH Corner X
#if defined(SIXSTATUS)
constexpr uint16_t URPOS_X =
    TFT_WIDTH / 2 + 22; // Right Status Port ULH Corner X
constexpr uint16_t UMPOS_X =
    TFT_WIDTH / 2 - 23; // Middle Status Port ULH Corner
constexpr uint16_t LRPOS_X =
    TFT_WIDTH / 2 + 22; // Right Status Port ULH Corner X
constexpr uint16_t LMPOS_X =
    TFT_WIDTH / 2 - 23; // Middle Status Port ULH Corner
#elif defined(FIVESTATUS)
constexpr uint16_t URPOS_X =
    TFT_WIDTH / 2 + 22; // Right Status Port ULH Corner X
constexpr uint16_t UMPOS_X =
    TFT_WIDTH / 2 - 23;                     // Middle Status Port ULH Corner
constexpr uint16_t LRPOS_X = TFT_WIDTH / 2; // Right Status Port LLH Corner X
constexpr uint16_t LMPOS_X = TFT_WIDTH / 2; // Middle Status Port LLH Corner
#else
constexpr uint16_t URPOS_X = TFT_WIDTH / 2; // Right Status Port ULH Corner X
constexpr uint16_t UMPOS_X = TFT_WIDTH / 2;
constexpr uint16_t LRPOS_X = TFT_WIDTH / 2; // Right Status Port ULH Corner X
constexpr uint16_t LMPOS_X = TFT_WIDTH / 2;
#endif
constexpr uint16_t UPOS_Y = 0; // Upper Status Port ULH Corner Y
constexpr uint16_t LPOS_Y =
    13 * TFT_HEIGHT / 32; // Lower Status Port ULH Corner Y
constexpr uint16_t FS_LPOS_Y =
    26 * TFT_HEIGHT / 32; // FS Lower Status Port ULH Corner Y

#if defined(SIXSTATUS)
constexpr uint16_t ULDIM_X = TFT_WIDTH / 2 - 23; // Left Status Port Width
constexpr uint16_t URDIM_X = TFT_WIDTH / 2 - 23; // Right Status Port Width
constexpr uint16_t LLDIM_X = TFT_WIDTH / 2 - 23; // Left Status Port Width
constexpr uint16_t LRDIM_X = TFT_WIDTH / 2 - 23; // Right Status Port Width
constexpr uint16_t MDIM_X = 44;                  // Middle Status Port Width
#elif defined(FIVESTATUS)
constexpr uint16_t ULDIM_X = TFT_WIDTH / 2 - 23; // Left Status Port Width
constexpr uint16_t URDIM_X = TFT_WIDTH / 2 - 23; // Right Status Port Width
constexpr uint16_t LLDIM_X = TFT_WIDTH / 2;      // Left Status Port Width
constexpr uint16_t LRDIM_X = TFT_WIDTH / 2;      // Right Status Port Width
constexpr uint16_t MDIM_X = 44;                  // Middle Status Port Width
#else
constexpr uint16_t ULDIM_X = TFT_WIDTH / 2; // Left Status Port Width
constexpr uint16_t URDIM_X = TFT_WIDTH / 2; // RIght Status Port Width
constexpr uint16_t LLDIM_X = TFT_WIDTH / 2; // Left Status Port Width
constexpr uint16_t LRDIM_X = TFT_WIDTH / 2; // RIght Status Port Width
#endif

constexpr uint16_t UDIM_Y = 3 * TFT_HEIGHT / 32;    // Upper Status Port Height
constexpr uint16_t LDIM_Y = 3 * TFT_HEIGHT / 32;    // Lower Status POrt Height
constexpr uint16_t FS_UDIM_Y = 6 * TFT_HEIGHT / 32; // Upper Status Port Height
constexpr uint16_t FS_LDIM_Y = 6 * TFT_HEIGHT / 32; // Lower Status POrt Height

constexpr uint16_t DDIM_X = TFT_WIDTH; // Display Port
constexpr uint16_t DDIM_Y = 10 * TFT_HEIGHT / 32;
constexpr uint16_t FS_DDIM_Y = 20 * TFT_HEIGHT / 32;

constexpr uint16_t MNDIM_X = TFT_WIDTH; // Menu Port
constexpr uint16_t MNDIM_Y = 16 * TFT_HEIGHT / 32;
constexpr uint16_t FS_MNDIM_Y = 32 * TFT_HEIGHT / 32;
constexpr uint16_t MNPOS_X = 0;
constexpr uint16_t MNPOS_Y = TFT_HEIGHT / 2;
constexpr uint16_t FS_MNPOS_Y = 0;

const struct objectAttributes _displayObj[] = {
    // Half Height Menu
    {{LPOS_X, UDIM_Y},
     {DDIM_X, DDIM_Y},
     {TFT_YELLOW, TFT_BLACK}, // DisplayPort
     {DISPLAYTEXT, FREEDISPLAYTEXT, DISPLAYTEXTWIDTH, DISPLAYTEXTHEIGHT,
      TFT_BLACK, 1},
     RECTANGLE},
    {{LPOS_X, UPOS_Y},
     {ULDIM_X, UDIM_Y},
     {TFT_YELLOW, TFT_BLACK}, // Upper Left StatusPOrt
     {1, FREESTATUSTEXT, STATUSTEXTWIDTH, STATUSTEXTHEIGHT, TFT_BLUE, 1},
     RECTANGLE},
    {{URPOS_X, UPOS_Y},
     {URDIM_X, UDIM_Y},
     {TFT_YELLOW, TFT_BLACK}, // Upper Right StatusPOrt
     {1, FREESTATUSTEXT, STATUSTEXTWIDTH, STATUSTEXTHEIGHT, TFT_BLUE, 1},
     RECTANGLE},
    {{LPOS_X, LPOS_Y},
     {LLDIM_X, LDIM_Y + 1},
     {TFT_YELLOW, TFT_BLACK}, // Lower Left StatusPOrt
     {1, FREESTATUSTEXT, STATUSTEXTWIDTH, STATUSTEXTHEIGHT, TFT_BLUE, 1},
     RECTANGLE},
    {{LRPOS_X, LPOS_Y},
     {LRDIM_X, LDIM_Y + 1},
     {TFT_YELLOW, TFT_BLACK}, // Lower Right StatusPOrt
     {1, FREESTATUSTEXT, STATUSTEXTWIDTH, STATUSTEXTHEIGHT, TFT_BLUE, 1},
     RECTANGLE},
    {{MNPOS_X, MNPOS_Y},
     {MNDIM_X, MNDIM_Y},
     {TFT_YELLOW, TFT_BLACK}, // MenuPort
     {1, FREEMENUTEXT, MENUTEXTWIDTH, MENUTEXTHEIGHT, TFT_BLUE, 1},
     RECTANGLE}
#if defined(SIXSTATUS) || defined(FIVESTATUS)
    ,
    {{UMPOS_X, UPOS_Y},
     {MDIM_X, UDIM_Y},
     {TFT_YELLOW, TFT_BLACK}, // Upper Middle StatusPOrt
     {1, FREESTATUSTEXT, STATUSTEXTWIDTH, STATUSTEXTHEIGHT, TFT_DARKGREEN, 1},
     RECTANGLE}
#endif
#if defined(SIXSTATUS)
    ,
    {{UMPOS_X, LPOS_Y},
     {MDIM_X, LDIM_Y + 1},
     {TFT_YELLOW, TFT_BLACK}, // Lower Middle StatusPOrt
     {1, FREESTATUSTEXT, STATUSTEXTWIDTH, STATUSTEXTHEIGHT, TFT_BLUE, 1},
     RECTANGLE}
#endif
    // FULL Height Menu (TODO)
    ,
    {{LPOS_X, FS_UDIM_Y},
     {DDIM_X, FS_DDIM_Y},
     {TFT_YELLOW, TFT_BLACK}, // DisplayPort
     {DISPLAYTEXT, FREEDISPLAYTEXT, DISPLAYTEXTWIDTH, DISPLAYTEXTHEIGHT,
      TFT_BLACK, 1},
     RECTANGLE},
    {{LPOS_X, UPOS_Y},
     {ULDIM_X, UDIM_Y},
     {TFT_YELLOW, TFT_BLACK}, // Upper Left StatusPOrt
     {1, FREESTATUSTEXT, STATUSTEXTWIDTH, STATUSTEXTHEIGHT, TFT_BLUE, 1},
     RECTANGLE},
    {{URPOS_X, UPOS_Y},
     {URDIM_X, UDIM_Y},
     {TFT_YELLOW, TFT_BLACK}, // Upper Right StatusPOrt
     {1, FREESTATUSTEXT, STATUSTEXTWIDTH, STATUSTEXTHEIGHT, TFT_BLUE, 1},
     RECTANGLE},
    {{LPOS_X, LPOS_Y - 1},
     {LLDIM_X, LDIM_Y + 1},
     {TFT_YELLOW, TFT_BLACK}, // Lower Left StatusPOrt
     {1, FREESTATUSTEXT, STATUSTEXTWIDTH, STATUSTEXTHEIGHT, TFT_BLUE, 1},
     RECTANGLE},
    {{URPOS_X, LPOS_Y - 1},
     {LRDIM_X, LDIM_Y + 1},
     {TFT_YELLOW, TFT_BLACK}, // Lower Left StatusPOrt
     {1, FREESTATUSTEXT, STATUSTEXTWIDTH, STATUSTEXTHEIGHT, TFT_BLUE, 1},
     RECTANGLE},
    {{LPOS_X, UPOS_Y},
     {MNDIM_X, FS_MNDIM_Y},
     {TFT_YELLOW, TFT_BLACK}, // MenuPort
     {1, FREEMENUTEXT, MENUTEXTWIDTH, MENUTEXTHEIGHT, TFT_BLUE, 1},
     RECTANGLE}
#if defined(SIXSTATUS)
    ,
    {{UMPOS_X, FS_LPOS_Y},
     {MDIM_X, FS_LDIM_Y + 1},
     {TFT_YELLOW, TFT_BLACK}, // Lower Left StatusPOrt
     {1, FREESTATUSTEXT, STATUSTEXTWIDTH, STATUSTEXTHEIGHT, TFT_BLUE, 1},
     RECTANGLE}
#endif
#if defined(FIVESTATUS) || defined(SIXSTATUS)
    ,
    {{UMPOS_X, UPOS_Y},
     {MDIM_X, FS_UDIM_Y},
     {TFT_YELLOW, TFT_BLACK}, // Upper Left StatusPOrt
     {1, FREESTATUSTEXT, STATUSTEXTWIDTH, STATUSTEXTHEIGHT, TFT_DARKGREEN, 1},
     RECTANGLE}
#endif
};

/*
const struct objectAttributes _displayObj[] =
{
        // Half Height Menu
        {	{LPOS_X, UDIM_Y},{LDIM_X , UDIM_Y},	{TFT_YELLOW,
TFT_BLACK},//DisplayPort {DISPLAYTEXT, FREEDISPLAYTEXT,DISPLAYTEXTWIDTH,
DISPLAYTEXTHEIGHT, TFT_BLACK,1},			 RECTANGLE}
        ,{	{LPOS_X, UPOS_Y},{LDIM_X, UDIM_Y},		{TFT_YELLOW,
TFT_BLACK},//Upper Left StatusPOrt {1, FREESTATUSTEXT,STATUSTEXTWIDTH,
STATUSTEXTHEIGHT, TFT_BLUE,1}, RECTANGLE}
        ,{	{TFT_WIDTH / 2, 0},{ TFT_WIDTH/2, 3* TFT_HEIGHT/32},
{TFT_YELLOW, TFT_BLACK},		//Upper Right StatusPOrt {1,
FREESTATUSTEXT,STATUSTEXTWIDTH, STATUSTEXTHEIGHT, TFT_BLUE,1}, RECTANGLE
}
        ,{	{0, 13*TFT_HEIGHT/32-1},{ TFT_WIDTH/2, 3* TFT_HEIGHT/32+1},
{TFT_YELLOW, TFT_BLACK},				//Lower Left StatusPOrt
                {1, FREESTATUSTEXT,STATUSTEXTWIDTH, STATUSTEXTHEIGHT,
TFT_BLUE,1}, RECTANGLE		}
        ,{	{TFT_WIDTH / 2, 13*TFT_HEIGHT/32-1},{ TFT_WIDTH/2, 3*
TFT_HEIGHT/32+1}, {TFT_YELLOW, TFT_BLACK},		//Lower Right StatusPOrt
                {1, FREESTATUSTEXT,STATUSTEXTWIDTH, STATUSTEXTHEIGHT,
TFT_BLUE,1}, RECTANGLE		}
        ,{	{0, 16*TFT_HEIGHT/32},{ TFT_WIDTH, 16 * TFT_HEIGHT/32},
{TFT_YELLOW, TFT_BLACK},	//MenuPort {1, FREEMENUTEXT,MENUTEXTWIDTH,
MENUTEXTHEIGHT, TFT_BLUE,1}, RECTANGLE			}
        // FULL Height Menu (TODO)
        ,{	{0, 6*TFT_HEIGHT/32},		{ TFT_WIDTH , 20* TFT_HEIGHT/32
},	{TFT_YELLOW, TFT_BLACK},//DisplayPort {DISPLAYTEXT,
FREEDISPLAYTEXT,DISPLAYTEXTWIDTH, DISPLAYTEXTHEIGHT, TFT_BLACK,1},
RECTANGLE}
        ,{	{0, 0},			{ TFT_WIDTH/2, 6* TFT_HEIGHT/32},
{TFT_YELLOW, TFT_BLACK},//Upper Left StatusPOrt {1,
FREESTATUSTEXT,STATUSTEXTWIDTH, STATUSTEXTHEIGHT, TFT_BLUE,1},
RECTANGLE}
        ,{	{TFT_WIDTH/2, 0},{ 44, 6* TFT_HEIGHT/32},
{TFT_YELLOW, TFT_BLACK},//Upper Left StatusPOrt {1,
FREESTATUSTEXT,STATUSTEXTWIDTH, STATUSTEXTHEIGHT, TFT_BLUE,1},
RECTANGLE}
        ,{	{TFT_WIDTH / 2, 0},{ TFT_WIDTH/2, 6* TFT_HEIGHT/32},
{TFT_YELLOW, TFT_BLACK},		//Upper Right StatusPOrt {1,
FREESTATUSTEXT,STATUSTEXTWIDTH, STATUSTEXTHEIGHT, TFT_BLUE,1}, RECTANGLE
}
        ,{	{0, 26*TFT_HEIGHT/32-1},{ TFT_WIDTH/2, 6* TFT_HEIGHT/32+1},
{TFT_YELLOW, TFT_BLACK},				//Lower Left StatusPOrt
                {1, FREESTATUSTEXT,STATUSTEXTWIDTH, STATUSTEXTHEIGHT,
TFT_BLUE,1}, RECTANGLE		}
        ,{	{TFT_WIDTH/2, 26*TFT_HEIGHT/32-1},{ 44, 6* TFT_HEIGHT/32+1},
{TFT_YELLOW, TFT_BLACK},				//Lower Left StatusPOrt
                {1, FREESTATUSTEXT,STATUSTEXTWIDTH, STATUSTEXTHEIGHT,
TFT_BLUE,1}, RECTANGLE		}
        ,{	{TFT_WIDTH/2, 26*TFT_HEIGHT/32-1},{ TFT_WIDTH/2, 6*
TFT_HEIGHT/32+1}, {TFT_YELLOW, TFT_BLACK},				//Lower
Left StatusPOrt {1, FREESTATUSTEXT,STATUSTEXTWIDTH, STATUSTEXTHEIGHT,
TFT_BLUE,1}, RECTANGLE		}
        ,{	{0, 0},{ TFT_WIDTH,  TFT_HEIGHT}, {TFT_YELLOW, TFT_BLACK},
//MenuPort {1, FREEMENUTEXT,MENUTEXTWIDTH, MENUTEXTHEIGHT, TFT_BLUE,1},
RECTANGLE			}
};
*/

typedef enum {
  DISPLAYPORT,
  STATUSPORTUL,
  STATUSPORTUR,
  STATUSPORTLL,
  STATUSPORTLR,
  MENUPORT,
#if defined(FIVESTATUS) || defined(SIXSTATUS)
  STATUSPORTUM,
#endif
#if defined(SIXSTATUS)
  STATUSPORTLM,
#endif
  DISPLAYPORTB,
  STATUSPORTBUL,
  STATUSPORTBUR,
  STATUSPORTBLL,
  STATUSPORTBLR,
  MENUPORTBIG,

#if defined(SIXSTATUS)
  STATUSPORTBUM,
  STATUSPORTBLM,
  DISPLAYPORTMAX = STATUSPORTBLM
#elif defined(FIVESTATUS)
  STATUSPORTBUM,
  DISPLAYPORTMAX = STATUSPORTBUM
#else
  DISPLAYPORTMAX = MENUPORTBIG
#endif
} displayObjIndex_t;