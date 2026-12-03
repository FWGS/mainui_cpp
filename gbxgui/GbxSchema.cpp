/*
GbxSchema.cpp - Gearbox GUI scripts: the keywords and what follows each of them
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

#include <stddef.h>
#include <string.h>
#include "miniutl.h"
#include "GbxSchema.h"

#define PROP( name, count, type )         { name, GBX_KW_PROPERTY, count, count, GBX_ARG_##type, NULL }
#define PROP_OPT( name, min, max, type )  { name, GBX_KW_PROPERTY, min, max, GBX_ARG_##type, NULL }
#define BLOCK( name, block )              { name, GBX_KW_BLOCK, 0, 0, GBX_ARG_ANY, &block }
#define EVENT( name )                     { name, GBX_KW_EVENT, 0, 0, GBX_ARG_ANY, NULL }
#define LIST( name )                      { name, GBX_KW_LIST, 0, 0, GBX_ARG_ANY, NULL }
#define COMMAND                           { "GUI_COMMAND", GBX_KW_COMMAND, 0, 0, GBX_ARG_ANY, NULL }
#define KEYWORDS_END                      { NULL, GBX_KW_PROPERTY, 0, 0, GBX_ARG_ANY, NULL }

namespace
{
// blocks and keyword tables refer to each other in a cycle
extern const gbx_block_t s_VariableFloat;
extern const gbx_block_t s_VariableString;
extern const gbx_block_t s_Action;
extern const gbx_block_t s_Screen;
extern const gbx_block_t s_Generic;
extern const gbx_block_t s_Caption;
extern const gbx_block_t s_Input;
extern const gbx_block_t s_Dependency;
extern const gbx_block_t s_ElementState;

// 007 NightFire
extern const gbx_block_t s_VariableInteger;
extern const gbx_block_t s_VariableTexture;
extern const gbx_block_t s_VariableMovie;
extern const gbx_block_t s_Flags;
extern const gbx_block_t s_Cursor;
extern const gbx_block_t s_MaterialInfo;
extern const gbx_block_t s_CaptionDrawer;
extern const gbx_block_t s_Frame;

const gbx_keyword_t s_TopLevelKeywords[] =
{
	BLOCK( "GUI_VARIABLE_FLOAT", s_VariableFloat ),
	BLOCK( "GUI_VARIABLE_STRING", s_VariableString ),
	BLOCK( "GUI_ACTION", s_Action ),
	BLOCK( "GUI_SCREEN", s_Screen ),

	BLOCK( "GUI_VARIABLE_INTEGER", s_VariableInteger ),
	BLOCK( "GUI_VARIABLE_TEXTURE", s_VariableTexture ),
	BLOCK( "GUI_VARIABLE_MOVIE", s_VariableMovie ),
	BLOCK( "GUI_FLAGS", s_Flags ),
	BLOCK( "GUI_CURSOR", s_Cursor ),
	EVENT( "ON_CLOSE" ),
	KEYWORDS_END
};

const gbx_keyword_t s_VariableFloatKeywords[] =
{
	PROP( "NAME", 1, ANY ),
	PROP( "INITIAL_VALUE", 1, NUMBER ),
	PROP( "MIN_VALUE", 1, NUMBER ),
	PROP( "MAX_VALUE", 1, NUMBER ),
	PROP( "LERP_TIME", 1, NUMBER ),
	PROP( "LOOP", 1, BOOL ),
	PROP( "RUNNING", 1, BOOL ),
	PROP( "WRAP", 1, BOOL ),
	KEYWORDS_END
};

const gbx_keyword_t s_VariableStringKeywords[] =
{
	PROP( "NAME", 1, ANY ),
	PROP( "VALUE", 1, ANY ),
	KEYWORDS_END
};

const gbx_keyword_t s_ActionKeywords[] =
{
	PROP( "NAME", 1, ANY ),
	COMMAND,
	KEYWORDS_END
};

const gbx_keyword_t s_ScreenKeywords[] =
{
	PROP( "NAME", 1, ANY ),
	PROP( "FADE_IN_TIME", 1, NUMBER ),
	PROP( "FADE_OUT_TIME", 1, NUMBER ),
	PROP( "TEXTURE", 1, ANY ),
	PROP( "TEXTURE_RECT", 4, NUMBER ),
	BLOCK( "GUI_GENERIC", s_Generic ),
	KEYWORDS_END
};

const gbx_keyword_t s_ElementKeywords[] =
{
	PROP( "Z_PLANE", 1, NUMBER ),
	PROP( "SCREEN_RECT", 4, NUMBER ),
	PROP( "TEXTURE", 1, ANY ),
	PROP( "TEXTURE_RECT", 4, NUMBER ),
	PROP( "BLEND_FUNC", 2, ANY ),
	PROP_OPT( "COLOR_MODULATE", 3, 4, NUMBER ),
	BLOCK( "GUI_CAPTION", s_Caption ),
	BLOCK( "GUI_INPUT", s_Input ),
	BLOCK( "GUI_DEPENDENCY", s_Dependency ),
	EVENT( "GET_FOCUS" ),
	EVENT( "LOSE_FOCUS" ),
	EVENT( "WHILE_FOCUS" ),
	EVENT( "ON_RENDER" ),

	PROP( "SCREEN_RECT_LTWH", 4, NUMBER ),
	BLOCK( "MATERIAL_INFO", s_MaterialInfo ),
	BLOCK( "GUI_CAPTION_DRAWER", s_CaptionDrawer ),
	BLOCK( "GUI_FRAME", s_Frame ),
	EVENT( "GET_HOT" ),
	EVENT( "LOSE_HOT" ),
	KEYWORDS_END
};

const gbx_keyword_t s_GenericKeywords[] =
{
	PROP( "NAME", 1, ANY ),
	PROP( "STATIC", 0, ANY ),
	KEYWORDS_END
};

const gbx_keyword_t s_ElementStateKeywords[] =
{
	PROP( "DEPENDS_VALUE", 1, NUMBER ),
	KEYWORDS_END
};

const gbx_keyword_t s_DependencyKeywords[] =
{
	PROP( "NAME", 1, ANY ),
	PROP( "STATE_SELECTION_LINEAR", 1, BOOL ),
	BLOCK( "GUI_ELEMENT_STATE", s_ElementState ),
	KEYWORDS_END
};

const gbx_keyword_t s_CaptionKeywords[] =
{
	PROP( "TEXT", 1, ANY ),
	PROP( "SCALE", 2, NUMBER ),
	PROP( "COLORS", 8, NUMBER ),
	PROP( "WRAP", 1, NUMBER ),
	LIST( "PARAMS" ),
	KEYWORDS_END
};

const gbx_keyword_t s_NoKeywords[] =
{
	KEYWORDS_END
};

const gbx_keyword_t s_VariableTextureKeywords[] =
{
	PROP( "NAME", 1, ANY ),
	PROP( "TEXTURE", 1, ANY ),
	KEYWORDS_END
};

const gbx_keyword_t s_VariableMovieKeywords[] =
{
	PROP( "NAME", 1, ANY ),
	PROP( "TEXTURE", 1, ANY ),
	PROP( "LOOPING", 1, BOOL ),
	PROP( "AUDIO", 1, BOOL ),
	PROP( "EXCLUSIVE", 1, BOOL ),
	KEYWORDS_END
};

const gbx_keyword_t s_CursorKeywords[] =
{
	BLOCK( "MATERIAL_INFO", s_MaterialInfo ),
	PROP( "HOTSPOT", 2, NUMBER ),
	PROP( "SIZE", 2, NUMBER ),
	KEYWORDS_END
};

const gbx_keyword_t s_MaterialInfoKeywords[] =
{
	PROP( "MATERIAL", 1, ANY ),
	PROP( "TEXTURE", 1, ANY ),
	PROP( "TEXTURE_RECT", 4, NUMBER ),
	PROP( "TEXTURE_RECT_LTWH", 4, NUMBER ),
	PROP( "COLOR", 4, NUMBER ),
	PROP( "ROTATION", 1, NUMBER ),
	KEYWORDS_END
};

const gbx_keyword_t s_CaptionDrawerKeywords[] =
{
	PROP( "FONT", 1, ANY ),
	PROP( "SCALE", 2, NUMBER ),
	PROP( "MATERIAL", 1, ANY ),
	PROP( "COLORS", 8, NUMBER ),
	PROP( "JUSTIFY", 1, ANY ),
	PROP( "VERTICAL", 1, ANY ),
	PROP( "TRUNCATE", 1, NUMBER ),
	PROP( "DROPSHADOW", 1, BOOL ),
	PROP( "WRAP", 1, ANY ),
	KEYWORDS_END
};

// nine pieces: TEXTURE_RECT and COLORS list a value set for each, closed by END
const gbx_keyword_t s_FrameKeywords[] =
{
	PROP( "MATERIAL", 1, ANY ),
	PROP( "TEXTURE", 1, ANY ),
	PROP( "BLOCKSIZE", 2, NUMBER ),
	LIST( "TEXTURE_RECT" ),
	LIST( "COLORS" ),
	PROP( "SCREEN_RECT_LTWH", 4, NUMBER ),
	KEYWORDS_END
};

const gbx_block_t s_VariableFloat = { "GUI_VARIABLE_FLOAT", 0, { s_VariableFloatKeywords } };
const gbx_block_t s_VariableString = { "GUI_VARIABLE_STRING", 0, { s_VariableStringKeywords } };
const gbx_block_t s_Action = { "GUI_ACTION", 0, { s_ActionKeywords } };
const gbx_block_t s_Screen = { "GUI_SCREEN", 0, { s_ScreenKeywords, s_ElementKeywords } };
const gbx_block_t s_Generic = { "GUI_GENERIC", 0, { s_GenericKeywords, s_ElementKeywords } };
const gbx_block_t s_ElementState = { "GUI_ELEMENT_STATE", 0, { s_ElementStateKeywords, s_ElementKeywords } };
const gbx_block_t s_Dependency = { "GUI_DEPENDENCY", 0, { s_DependencyKeywords } };
const gbx_block_t s_Caption = { "GUI_CAPTION", 0, { s_CaptionKeywords } };
const gbx_block_t s_Input = { "GUI_INPUT", GBX_BLOCK_KEYS, { s_NoKeywords } };

const gbx_block_t s_VariableInteger = { "GUI_VARIABLE_INTEGER", 0, { s_VariableFloatKeywords } };
const gbx_block_t s_VariableTexture = { "GUI_VARIABLE_TEXTURE", 0, { s_VariableTextureKeywords } };
const gbx_block_t s_VariableMovie = { "GUI_VARIABLE_MOVIE", 0, { s_VariableMovieKeywords } };
const gbx_block_t s_Flags = { "GUI_FLAGS", GBX_BLOCK_FLAGS, { s_NoKeywords } };
const gbx_block_t s_Cursor = { "GUI_CURSOR", 0, { s_CursorKeywords } };
const gbx_block_t s_MaterialInfo = { "MATERIAL_INFO", 0, { s_MaterialInfoKeywords } };
const gbx_block_t s_CaptionDrawer = { "GUI_CAPTION_DRAWER", 0, { s_CaptionDrawerKeywords } };
const gbx_block_t s_Frame = { "GUI_FRAME", 0, { s_FrameKeywords } };
}

const gbx_block_t g_GbxTopLevel = { "the script", 0, { s_TopLevelKeywords } };

const gbx_keyword_t *GbxFindKeyword( const gbx_block_t *block, const char *name )
{
	for( size_t i = 0; i < V_ARRAYSIZE( block->keywords ) && block->keywords[i]; i++ )
	{
		const gbx_keyword_t *keywords = block->keywords[i];

		for( int j = 0; keywords[j].name; j++ )
		{
			if( !strcmp( keywords[j].name, name ))
				return &keywords[j];
		}
	}

	return NULL;
}

bool GbxIsListKeyword( const char *name )
{
	return !strcmp( name, "GUI_COMMAND" ) || !strcmp( name, "PARAMS" );
}

bool GbxLooksLikeBlock( const char *name )
{
	// GUI_ACTION_* are built-in command names, not blocks
	return !strncmp( name, "GUI_", 4 ) && strncmp( name, "GUI_ACTION_", 11 );
}
