/*
GbxSchema.h - Gearbox GUI scripts: the keywords and what follows each of them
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
#pragma once
#ifndef GBXSCHEMA_H
#define GBXSCHEMA_H

// Line breaks are insignificant, so a property ends after the number of values its keyword takes.
// Keywords are case sensitive and depend on the block: WRAP is a width in GUI_CAPTION and a bool in a variable.

enum gbx_kwkind_t
{
	GBX_KW_PROPERTY = 0, // KEYWORD value...
	GBX_KW_BLOCK,        // KEYWORD ... END
	GBX_KW_EVENT,        // KEYWORD GUI_COMMAND ... END
	GBX_KW_COMMAND,      // GUI_COMMAND word... END
	GBX_KW_LIST,         // KEYWORD word... END
};

enum gbx_argtype_t
{
	GBX_ARG_ANY = 0,
	GBX_ARG_NUMBER,
	GBX_ARG_BOOL,
};

struct gbx_block_t;

struct gbx_keyword_t
{
	const char *name;
	gbx_kwkind_t kind;
	int minArgs, maxArgs;     // values past minArgs are taken only while they fit argType
	gbx_argtype_t argType;
	const gbx_block_t *block; // GBX_KW_BLOCK only
};

enum
{
	GBX_BLOCK_KEYS = 1 << 0,  // any other word followed by GUI_COMMAND is a key or button (GUI_INPUT)
	GBX_BLOCK_FLAGS = 1 << 1, // any other word is a flag (GUI_FLAGS)
};

struct gbx_block_t
{
	const char *name;
	int flags;
	const gbx_keyword_t *keywords[3]; // tables ending with a NULL name, searched in order
};

extern const gbx_block_t g_GbxTopLevel;

const gbx_keyword_t *GbxFindKeyword( const gbx_block_t *block, const char *name );

// GUI_COMMAND or PARAMS: words up to END, in any block
bool GbxIsListKeyword( const char *name );

bool GbxLooksLikeBlock( const char *name );

#endif // GBXSCHEMA_H
