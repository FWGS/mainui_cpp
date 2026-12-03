/*
GbxKeys.cpp - Gearbox GUI scripts: the key numbers of the games and of this engine
Copyright (C) 2026 Alibek Omarov

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.
*/
#include "GbxGame.h"

// keydefs.h, which gbxgui can't include
enum
{
	E_BACKSPACE = 127, E_UPARROW = 128, E_ALT = 132, E_CTRL = 133, E_SHIFT = 134, E_F1 = 135, E_INS = 147,
	E_DEL = 148, E_PGDN = 149, E_PGUP = 150, E_HOME = 151, E_END = 152, E_KP_HOME = 160, E_KP_MUL = 176,
	E_LTRIGGER = 203, E_RTRIGGER = 204, E_JOY1 = 203, E_AUX1 = 207,
	E_A = 207, E_B = 208, E_X = 209, E_Y = 210, E_L1 = 211, E_R1 = 212, E_BACK = 213, E_START = 215,
	E_LSTICK = 216, E_RSTICK = 217, E_L2 = 218, E_R2 = 219, E_DPAD_UP = 222,
	E_MWHEELDOWN = 239, E_MWHEELUP = 240, E_MOUSE1 = 241, E_PAUSE = 255,
};

// NightFire's numbers past the characters; left and right modifiers come in pairs
enum
{
	NF_BACKSPACE = 256, NF_UPARROW = 257, NF_ALT = 261, NF_CTRL = 263, NF_SHIFT = 265, NF_F1 = 267,
	NF_INS = 279, NF_KP_HOME = 285, NF_KP_MUL = 300, NF_JOY1 = 301, NF_AUX1 = 305, NF_PAUSE = 337,
	NF_MWHEELDOWN = 338, NF_MWHEELUP = 339, NF_MOUSE1 = 340, NF_MOUSE5 = 344,
};

struct keypair_t
{
	short game, engine;
};

// PS2 mouse and first controller; its L2 and R2 buttons are the engine's triggers
static const keypair_t s_Console[] =
{
	{ 200, E_MOUSE1 }, { 201, E_MOUSE1 + 1 }, { 202, E_MOUSE1 + 2 }, { 207, E_MWHEELDOWN }, { 208, E_MWHEELUP },
	{ 210, E_DPAD_UP }, { 211, E_DPAD_UP + 1 }, { 212, E_DPAD_UP + 2 }, { 213, E_DPAD_UP + 3 },
	{ 214, E_Y }, { 215, E_A }, { 216, E_X }, { 217, E_B },
	{ 218, E_L1 }, { 219, E_LTRIGGER }, { 220, E_LSTICK }, { 221, E_R1 }, { 222, E_RTRIGGER }, { 223, E_RSTICK },
	{ 224, E_BACK }, { 225, E_START },
	{ 219, E_L2 }, { 222, E_R2 }, // engine to PS2 only
};

int CGbxKeys::ConsoleToEngine( int key )
{
	if( key > 0 && key <= E_END )
		return key;

	for( int i = 0; i < (int)V_ARRAYSIZE( s_Console ); i++ )
	{
		if( s_Console[i].game == key )
			return s_Console[i].engine;
	}

	return 0;
}

int CGbxKeys::EngineToConsole( int key )
{
	if( key > 0 && key <= E_END )
		return key;

	for( int i = 0; i < (int)V_ARRAYSIZE( s_Console ); i++ )
	{
		if( s_Console[i].engine == key )
			return s_Console[i].game;
	}

	return 0;
}

int CGbxKeys::NightfireToEngine( int key )
{
	if( key <= 0 )
		return 0;
	if( key < 127 )
		return key >= 'A' && key <= 'Z' ? key + 32 : key; // the engine binds lowercase letters
	if( key < NF_BACKSPACE )
		return 0;
	if( key == NF_BACKSPACE )
		return E_BACKSPACE;
	if( key < NF_ALT )
		return E_UPARROW + key - NF_UPARROW;
	if( key < NF_F1 )
		return key < NF_CTRL ? E_ALT : key < NF_SHIFT ? E_CTRL : E_SHIFT;
	if( key < NF_INS )
		return E_F1 + key - NF_F1;
	if( key < NF_KP_HOME )
		return E_INS + key - NF_INS;
	if( key < NF_KP_MUL )
		return E_KP_HOME + key - NF_KP_HOME;
	if( key == NF_KP_MUL )
		return E_KP_MUL;
	if( key < NF_AUX1 )
		return E_JOY1 + key - NF_JOY1;
	if( key < NF_PAUSE )
		return E_AUX1 + key - NF_AUX1;
	if( key == NF_PAUSE )
		return E_PAUSE;
	if( key == NF_MWHEELDOWN )
		return E_MWHEELDOWN;
	if( key == NF_MWHEELUP )
		return E_MWHEELUP;
	if( key <= NF_MOUSE5 )
		return E_MOUSE1 + key - NF_MOUSE1;
	return 0;
}

int CGbxKeys::EngineToNightfire( int key )
{
	if( key <= 0 )
		return 0;
	if( key < 127 )
		return key;

	// ascending, so the left one of a modifier pair wins
	for( int game = NF_BACKSPACE; game <= NF_MOUSE5; game++ )
	{
		if( NightfireToEngine( game ) == key )
			return game;
	}

	return 0;
}
