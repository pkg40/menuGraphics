////////////////////////////////////////////////////////////////////////////////
// ERROR: menusSettings.h has been moved to core/framework/
// This file should not be included anymore
////////////////////////////////////////////////////////////////////////////////
#error "menusSettings.h has been moved to core/framework/ - do not include this version"

// This file is included by motorControllerMenuTables.h after the handler enum is defined
// The enum should already be available when this file is included via motorControllerMenuTables.h
// However, if included from other locations, we need to ensure enum is available
// Updated to use newMotorController handlerDefinitions.h (includes HANDLER_IS_EVENT, HANDLER_IS_SENSOR)
// handlerDefinitions.h has #pragma once, so it will prevent double inclusion automatically
#include "../../newMotorController/handlerDefinitions.h"

// Ensure state machine types (flags) are available - needed for menu table entries
// These flags are required for menu table entries (VC_FLAG, STRING_FLAG, etc.)
// Include unconditionally - #pragma once in unifiedStateMachineTypes.h prevents double inclusion
#include <unifiedStateMachineTypes.h>

#ifdef LONG_STATE_TABLE 
     //***********************************************************************
     //* Display Mode - Reference for new format with LONG_STATE_TABLE support
     //***********************************************************************
     //* DAY
     {0,0,0,0, DISPLAYMENU , 0, 0, eventDOWN , SETTINGSMENU, 1, 0, OP1_0, OP2_0, SAVE_CONFIG_FLAG, HANDLER_DISPLAY},
     {0,0,0,0, DISPLAYMENU , 0, 0, eventRIGHT, DISPLAYMENU , 1, 0, OP1_0, OP2_0, OP3_0, HANDLER_NOP},
     {0,0,0,0, DISPLAYMENU , 0, 0, eventLEFT , DISPLAYMENU , 3, 0, OP1_0, OP2_0, OP3_0, HANDLER_NOP},
     //* NIGHT
     {0,0,0,0, DISPLAYMENU , 1, 0, eventDOWN , SETTINGSMENU, 1, 0, OP1_2, OP2_0, SAVE_CONFIG_FLAG, HANDLER_DISPLAY},
     {0,0,0,0, DISPLAYMENU , 1, 0, eventRIGHT, DISPLAYMENU , 2, 0, OP1_0, OP2_0, OP3_0, HANDLER_NOP},
     {0,0,0,0, DISPLAYMENU , 1, 0, eventLEFT , DISPLAYMENU , 0, 0, OP1_0, OP2_0, OP3_0, HANDLER_NOP},
     //* HIGH CONTRAST
     {0,0,0,0, DISPLAYMENU , 2, 0, eventDOWN , SETTINGSMENU, 1, 0, OP1_3, OP2_0, SAVE_CONFIG_FLAG, HANDLER_DISPLAY},
     {0,0,0,0, DISPLAYMENU , 2, 0, eventRIGHT, DISPLAYMENU , 3, 0, OP1_0, OP2_0, OP3_0, HANDLER_NOP},
     {0,0,0,0, DISPLAYMENU , 2, 0, eventLEFT , DISPLAYMENU , 1, 0, OP1_0, OP2_0, OP3_0, HANDLER_NOP},
     //* EXIT
     {0,0,0,0, DISPLAYMENU , 3, 0, eventDOWN , SETTINGSMENU, 0, 0, OP1_0, OP2_0, OP3_0, HANDLER_NOP},
     {0,0,0,0, DISPLAYMENU , 3, 0, eventRIGHT, DISPLAYMENU , 0, 0, OP1_0, OP2_0, OP3_0, HANDLER_NOP},
     {0,0,0,0, DISPLAYMENU , 3, 0, eventLEFT , DISPLAYMENU , 2, 0, OP1_0, OP2_0, OP3_0, HANDLER_NOP},

#else
 //***********************
 //* Calibration Menu
 //***********************
     //* IDLE OFFSET
     {CALMENU     , 0, 0, eventDOWN ,  SETTINGSMENU     , 1, 0, OP1_0, eeDUMMY, NONE, HANDLER_NOP}, //122
     {CALMENU     , 0, 0, eventRIGHT, CALMENU     , 1, 0, OP1_0, eeMAX, STRING_FLAG, HANDLER_NOP},
     {CALMENU     , 0, 0, eventLEFT ,  CALMENU     , 3, 0, OP1_0, OP2_0, OP3_0, HANDLER_NOP},
     //* SetPoint Limit
     {CALMENU     , 1, 0, eventDOWN ,  SETTINGSMENU, 1, 0, OP1_0, eeCALOFFSET, NONE, HANDLER_CAL_SET}, //130
     {CALMENU     , 1, 0, eventRIGHT, CALMENU     , 2, 0, OP1_0, OP2_0, OP3_0, HANDLER_NOP},
     {CALMENU     , 1, 0, eventLEFT ,  CALMENU     , 0, 0, OP1_0, OP2_0, OP3_0, HANDLER_NOP},
     //* Input Stepsize
     {CALMENU     , 2, 0, eventDOWN ,  SETTINGSMENU, 1, 0, OP1_0, eeCALOFFSET, NONE, HANDLER_CAL_RESET},        //146
     {CALMENU     , 2, 0, eventRIGHT, CALMENU     , 5, 0, OP1_0, OP2_0, OP3_0, HANDLER_NOP},
     {CALMENU     , 2, 0, eventLEFT ,  CALMENU     , 1, 0, OP1_0, OP2_0, OP3_0, HANDLER_NOP},
     //* Auto mode Period
     {CALMENU     , 3, 0, eventDOWN ,  ADJMENU, 0, 0, OP1_0, eeMAX, NONE, HANDLER_LOAD}, //146
     {CALMENU     , 3, 0, eventRIGHT, CALMENU     , 0, 0, OP1_0, OP2_0, OP3_0, HANDLER_NOP},
     {CALMENU     , 3, 0, eventLEFT ,  CALMENU    , 4, 0, OP1_0, OP2_0, OP3_0, HANDLER_NOP},
     //* Clear Calibration
     {CALMENU     , 4, 0, eventDOWN ,  ADJMENU   , 0, 0, OP1_0, eeCALSTEP, NONE, HANDLER_LOAD}, //146
     {CALMENU     , 4, 0, eventRIGHT, CALMENU     , 3, 0, OP1_0, OP2_0, OP3_0, HANDLER_NOP},
     {CALMENU     , 4, 0, eventLEFT ,  CALMENU    , 5, 0, OP1_0, OP2_0, OP3_0, HANDLER_NOP},
     //* EXIT to main menu
     {CALMENU     , 5, 0, eventDOWN , ADJMENU, 0, 0, OP1_0, eeCALPERIOD, NONE, HANDLER_LOAD}, //146
     {CALMENU     , 5, 0, eventRIGHT, CALMENU     , 4, 0, OP1_0, OP2_0, OP3_0, HANDLER_NOP},
     {CALMENU     , 5, 0, eventLEFT , CALMENU     , 2, 0, OP1_0, OP2_0, OP3_0, HANDLER_NOP},

     //*************************
     //* Display Mode - Common entries for all applications
     //*************************
     //* DAY
     {DISPLAYMENU , 0, 0, eventDOWN , SETTINGSMENU, 1, 0, OP1_0, OP2_0, SAVE_CONFIG_FLAG, HANDLER_DISPLAY},
     {DISPLAYMENU , 0, 0, eventRIGHT, DISPLAYMENU , 1, 0, OP1_0, OP2_0, OP3_0, HANDLER_NOP},
     {DISPLAYMENU , 0, 0, eventLEFT , DISPLAYMENU , 3, 0, OP1_0, OP2_0, OP3_0, HANDLER_NOP},
     //* NIGHT
     {DISPLAYMENU , 1, 0, eventDOWN , SETTINGSMENU, 1, 0, OP1_2, OP2_0, SAVE_CONFIG_FLAG, HANDLER_DISPLAY},
     {DISPLAYMENU , 1, 0, eventRIGHT, DISPLAYMENU , 2, 0, OP1_0, OP2_0, OP3_0, HANDLER_NOP},
     {DISPLAYMENU , 1, 0, eventLEFT , DISPLAYMENU , 0, 0, OP1_0, OP2_0, OP3_0, HANDLER_NOP},
     //* HIGH CONTRAST
     {DISPLAYMENU , 2, 0, eventDOWN , SETTINGSMENU, 1, 0, OP1_3, OP2_0, SAVE_CONFIG_FLAG, HANDLER_DISPLAY},
     {DISPLAYMENU , 2, 0, eventRIGHT, DISPLAYMENU , 3, 0, OP1_0, OP2_0, OP3_0, HANDLER_NOP},
     {DISPLAYMENU , 2, 0, eventLEFT , DISPLAYMENU , 1, 0, OP1_0, OP2_0, OP3_0, HANDLER_NOP},
     //* EXIT
     {DISPLAYMENU , 3, 0, eventDOWN , SETTINGSMENU, 0, 0, OP1_0, OP2_0, OP3_0, HANDLER_NOP},
     {DISPLAYMENU , 3, 0, eventRIGHT, DISPLAYMENU , 0, 0, OP1_0, OP2_0, OP3_0, HANDLER_NOP},
     {DISPLAYMENU , 3, 0, eventLEFT , DISPLAYMENU , 2, 0, OP1_0, OP2_0, OP3_0, HANDLER_NOP},

     //************************0
     //* WiFi on/off Menu
     //*************************
     //*ON/BACK/OFF
     {WIFIMENU   , 1, 0, eventDOWN , SETTINGSMENU   , 2, 0, OP1_0, eeWIRELESS, E_FLAG, HANDLER_NOP},
     {WIFIMENU   , 1, 0, eventRIGHT, SETTINGSMENU   , 2, 0, TRUE, eeWIRELESS, VC_FLAG, HANDLER_FLAG},
     {WIFIMENU   , 1, 0, eventLEFT , SETTINGSMENU   , 2, 0, FALSE, eeWIRELESS, VC_FLAG, HANDLER_FLAG},

     //************************0
     //* Input Direction Menu
     //*************************
     //*RIGHTY/BACK/LEFTY
     {INPUTMENU   , 1, 0, eventDOWN , SETTINGSMENU   , 2, 0, OP1_0, eeDIRECTION, E_FLAG, HANDLER_NOP},
     {INPUTMENU   , 1, 0, eventRIGHT, SETTINGSMENU   , 2, 0, RIGHTY, eeDIRECTION, VC_FLAG, HANDLER_FLAG},
     {INPUTMENU   , 1, 0, eventLEFT , SETTINGSMENU   , 2, 0, LEFTY, eeDIRECTION, VC_FLAG, HANDLER_FLAG},

     //*************************
     //* SOUND
     //*************************
     //*UNMUTE/BACK/MUTE
     {SOUNDMENU   , 1, 0, eventDOWN , SETTINGSMENU   , 2, 0, OP1_0, eeSOUND, E_FLAG, HANDLER_NOP},
     {SOUNDMENU   , 1, 0, eventRIGHT, SETTINGSMENU   , 2, 0, MUTE, eeSOUND, VC_FLAG, HANDLER_FLAG},
     {SOUNDMENU   , 1, 0, eventLEFT , SETTINGSMENU   , 2, 0, UNMUTE, eeSOUND, VC_FLAG, HANDLER_FLAG},

     //*************************
     //*  Menu
     //*************************
	{POWERMENU,  0, 0, eventDOWN , SETTINGSMENU, 3, 0, OP1_0, eeDUMMY, OP3_0, HANDLER_NOP}, //81
	{POWERMENU,  0, 0, eventRIGHT, POWERMENU,  1, 0, OP1_0, eeONOFF, OP3_0, HANDLER_NOP},
	{POWERMENU,  0, 0, eventLEFT , POWERMENU,  2, 0, OP1_0, eeREBOOT, OP3_0, HANDLER_NOP},

	{POWERMENU,  1, 0, eventDOWN , SETTINGSMENU, 3, 0, OP1_0, eeONOFF, VC_FLAG, HANDLER_FLAG}, //105
	{POWERMENU,  1, 0, eventRIGHT, POWERMENU,  3, 0, OP1_0, eeDUMMY, OP3_0, HANDLER_NOP},
	{POWERMENU,  1, 0, eventLEFT , POWERMENU,  0, 0, OP1_0, eeEXIT, STRING_FLAG, HANDLER_NOP},

	{POWERMENU,  2, 0, eventDOWN , SETTINGSMENU, 3, 0, OP1_0, eeREBOOT, OP3_0, HANDLER_FLAG}, //105
	{POWERMENU,  2, 0, eventRIGHT, POWERMENU,  0, 0, OP1_0, eeEXIT, STRING_FLAG, HANDLER_NOP},
	{POWERMENU,  2, 0, eventLEFT , POWERMENU,  3, 0, OP1_0, eeREBOOT, STRING_FLAG, HANDLER_NOP},

	{POWERMENU,  3, 0, eventDOWN , SETTINGSMENU , 3, 0, OP1_0, eeDUMMY, OP3_0, HANDLER_NOP}, //105
	{POWERMENU,  3, 0, eventRIGHT, POWERMENU,  2, 0, OP1_0, eeREBOOT, STRING_FLAG, HANDLER_NOP},
	{POWERMENU,  3, 0, eventLEFT , POWERMENU,  1, 0, OP1_0, eeONOFF, STRING_FLAG, HANDLER_NOP},

     //***************************************
     //* Settings menus
     //***************************************
     {SETTINGSMENU, 0, 0, eventDOWN , MAINMENU    , 5, 0, OP1_0, eeEXIT, OP3_0, HANDLER_NOP},
     {SETTINGSMENU, 0, 0, eventRIGHT, SETTINGSMENU, 1, 0, OP1_0, eeDUMMY, STRING_FLAG, HANDLER_NOP},
     {SETTINGSMENU, 0, 0, eventLEFT , SETTINGSMENU, 3, 0, OP1_0, eeDUMMY, STRING_FLAG, HANDLER_NOP},
     //* Display Mode
     {SETTINGSMENU, 1, 0, eventDOWN , CALMENU , 0, 0, OP1_0, eeDUMMY, OP3_0, HANDLER_NOP},
     {SETTINGSMENU, 1, 0, eventRIGHT, SETTINGSMENU, 2, 0, OP1_0, eeDUMMY, STRING_FLAG, HANDLER_NOP},
     {SETTINGSMENU, 1, 0, eventLEFT , SETTINGSMENU, 0, 0, OP1_0, eeEXIT, STRING_FLAG, HANDLER_NOP},
     //* Calibrate
     {SETTINGSMENU, 2, 0, eventDOWN , CONFIGMENU     , 0, 0, OP1_0, eeDUMMY, OP3_0, HANDLER_NOP},
     {SETTINGSMENU, 2, 0, eventRIGHT, SETTINGSMENU, 5, 0, OP1_0, eeDUMMY, STRING_FLAG, HANDLER_NOP},
     {SETTINGSMENU, 2, 0, eventLEFT , SETTINGSMENU, 1, 0, OP1_0, eeDUMMY, STRING_FLAG, HANDLER_NOP},
     //* Input Direction
     {SETTINGSMENU, 3, 0, eventDOWN , POWERMENU   , 1, 0, OP1_0, eeDUMMY, OP3_0, HANDLER_NOP},
     {SETTINGSMENU, 3, 0, eventRIGHT, SETTINGSMENU, 0, 0, OP1_0, eeEXIT, STRING_FLAG, HANDLER_NOP},
     {SETTINGSMENU, 3, 0, eventLEFT , SETTINGSMENU, 4, 0, OP1_0, eeDUMMY, STRING_FLAG, HANDLER_NOP},
     //* Poweroff
     {SETTINGSMENU, 4, 0, eventDOWN , WIFIMENU   , 1, 0, OP1_0, eeDUMMY, OP3_0, HANDLER_NOP},
     {SETTINGSMENU, 4, 0, eventRIGHT, SETTINGSMENU, 3, 0, OP1_0, eeDUMMY, STRING_FLAG, HANDLER_NOP},
     {SETTINGSMENU, 4, 0, eventLEFT , SETTINGSMENU, 5, 0, OP1_0, eeDUMMY, STRING_FLAG, HANDLER_NOP},
     //* Next Page
     {SETTINGSMENU, 5, 0, eventDOWN , MOTORMENU1, 0, 0, OP1_0, eeDUMMY, RC_FLAG|OP3_0, HANDLER_NOP},
     {SETTINGSMENU, 5, 0, eventRIGHT, SETTINGSMENU, 4, 0, OP1_0, eeDUMMY, STRING_FLAG, HANDLER_NOP},
     {SETTINGSMENU, 5, 0, eventLEFT , SETTINGSMENU, 2, 0, OP1_0, eeDUMMY, STRING_FLAG, HANDLER_NOP},

     //***************************************
     //* CONFIGMENU
     //***************************************
     //* Previous Page
     {CONFIGMENU , 0, 0, eventDOWN , SETTINGSMENU, 2, 0, OP1_0, OP2_0, OP3_0, HANDLER_NOP},
     {CONFIGMENU , 0, 0, eventRIGHT, CONFIGMENU , 1, 0, OP1_0, eeDIRECTION, STRING_FLAG, HANDLER_NOP},
     {CONFIGMENU , 0, 0, eventLEFT , CONFIGMENU , 3, 0, OP1_0, eeSOUND, STRING_FLAG, HANDLER_NOP},
     //* Run Diagnostic
     {CONFIGMENU , 1, 0, eventDOWN , INPUTMENU, 0, 0, OP1_0, eeDUMMY, OP3_0, HANDLER_NOP},
     {CONFIGMENU , 1, 0, eventRIGHT, CONFIGMENU , 2, 0, OP1_0, eeDISPMODE, STRING_FLAG, HANDLER_NOP},
     {CONFIGMENU , 1, 0, eventLEFT , CONFIGMENU , 0, 0, OP1_0, eeEXIT, STRING_FLAG, HANDLER_NOP},
     //* Run Menu System Stress Test
     {CONFIGMENU , 2, 0, eventDOWN , DISPLAYMENU    , 1, 0, OP1_0, eeDUMMY, RC_FLAG, HANDLER_NOP},
     {CONFIGMENU , 2, 0, eventRIGHT, CONFIGMENU , 5, 0, OP1_0, eeFACTORY, STRING_FLAG, HANDLER_NOP},
     {CONFIGMENU , 2, 0, eventLEFT , CONFIGMENU , 1, 0, OP1_0, eeDIRECTION, STRING_FLAG, HANDLER_NOP},
     //* Switch to OTA mode
     {CONFIGMENU , 3, 0, eventDOWN , SOUNDMENU    , 1, 0, OP1_0, eeDUMMY, RC_FLAG, HANDLER_NOP},
     {CONFIGMENU , 3, 0, eventRIGHT, CONFIGMENU , 0, 0, OP1_0, eeEXIT, STRING_FLAG, HANDLER_NOP},
     {CONFIGMENU , 3, 0, eventLEFT , CONFIGMENU , 4, 0, OP1_0, eeCOMMIT, STRING_FLAG, HANDLER_NOP},
     //* Factory Reset
     {CONFIGMENU , 4, 0, eventDOWN , SETTINGSMENU, 2, 0, OP1_0, eeDUMMY, VC_FLAG, HANDLER_NOP},
     {CONFIGMENU , 4, 0, eventRIGHT, CONFIGMENU , 3, 0, OP1_0, eeSOUND, STRING_FLAG, HANDLER_NOP},
     {CONFIGMENU , 4, 0, eventLEFT , CONFIGMENU , 5, 0, OP1_0, eeFACTORY, STRING_FLAG, HANDLER_NOP},
     //* EXIT to main menu
     {CONFIGMENU , 5, 0, eventDOWN , SETTINGSMENU, 2, 0, OP1_0, eeFACTORY, VC_FLAG, HANDLER_FLAG},
     {CONFIGMENU , 5, 0, eventRIGHT, CONFIGMENU , 4, 0, OP1_0, eeCOMMIT, STRING_FLAG, HANDLER_NOP},
     {CONFIGMENU , 5, 0, eventLEFT , CONFIGMENU , 2, 0, OP1_0, eeDISPMODE, STRING_FLAG, HANDLER_NOP},
#endif