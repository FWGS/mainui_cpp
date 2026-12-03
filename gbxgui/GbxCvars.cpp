/*
GbxCvars.cpp - Gearbox GUI scripts: their console variables and commands, in this engine's terms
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
#include <stdio.h>
#include <string.h>
#include "strtools.h"
#include "GbxCvars.h"

#define ENGINE GBX_CVAR_ENGINE
#define KEPT GBX_CVAR_KEPT

#define MAX_BINDING_WORDS 4
#define MAX_BINDING_WORD 64

static const gbx_cvar_t s_Cvars[] =
{
	// Half-Life PS2: the first player's settings are the engine's, the second player's are only kept
	{ "volume", "volume", 1.0f, 0.0f, ENGINE },
	{ "bgmvolume", "MP3Volume", 1.0f, 0.0f, ENGINE },
	{ "skill", "skill", 1.0f, 0.0f, ENGINE },
	{ "v_gamma", "gamma", 0.6f, 0.3f, ENGINE }, // 2.5 .. 4.5 is 1.8 .. 3.0
	{ "sensitivity_0", "sensitivity", 1.0f, 0.0f, 0 },
	{ "m_pitch_0", "m_pitch", 1.0f, 0.0f, ENGINE },
	{ "joyyawsensitivity_0", "joy_yaw", -100.0f, 0.0f, ENGINE }, // the usual -1 is 100
	{ "joypitchsensitivity_0", "joy_pitch", 100.0f, 0.0f, ENGINE },
	{ "sensitivity_1", NULL, 1.0f, 0.0f, KEPT },
	{ "m_pitch_1", NULL, 1.0f, 0.0f, KEPT },
	{ "joyyawsensitivity_1", NULL, 1.0f, 0.0f, KEPT },
	{ "joypitchsensitivity_1", NULL, 1.0f, 0.0f, KEPT },
	{ "vibratePlayer_*", NULL, 1.0f, 0.0f, KEPT },
	{ "stereosound", NULL, 1.0f, 0.0f, KEPT },
	{ "gl_widescreen", NULL, 1.0f, 0.0f, KEPT },
	{ "sv_cjump_style_*", NULL, 1.0f, 0.0f, KEPT },
	{ "sv_crouch_toggle_*", NULL, 1.0f, 0.0f, KEPT },
	{ "cheat_*", NULL, 1.0f, 0.0f, KEPT },
	{ "intf_playerdead", NULL, 1.0f, 0.0f, KEPT },
	{ "pause_sound", NULL, 1.0f, 0.0f, KEPT },
	{ "last_decay_mission_attempted", NULL, 1.0f, 0.0f, KEPT },
	{ "decay_*", NULL, 1.0f, 0.0f, KEPT },

	// PS2 state passed from one front end script to the next
	{ "WhichPlayerPaused", NULL, 1.0f, 0.0f, KEPT },
	{ "NumDecayPlayers", NULL, 1.0f, 0.0f, KEPT },
	{ "AddOnState", NULL, 1.0f, 0.0f, KEPT },
	{ "AddOnSwapState", NULL, 1.0f, 0.0f, KEPT },
	{ "AddOnErrorMessage", NULL, 1.0f, 0.0f, KEPT },
	{ "GravityCheat*", NULL, 1.0f, 0.0f, KEPT },
	{ "GodCheat*", NULL, 1.0f, 0.0f, KEPT },
	{ "AmmoCheat*", NULL, 1.0f, 0.0f, KEPT },
	{ "InvisibleCheat*", NULL, 1.0f, 0.0f, KEPT },
	{ "SlowMotionCheat*", NULL, 1.0f, 0.0f, KEPT },
	{ "AlienModeCheat*", NULL, 1.0f, 0.0f, KEPT },
	{ "Slot1Available", NULL, 1.0f, 0.0f, KEPT },
	{ "Slot2Available", NULL, 1.0f, 0.0f, KEPT },

	// NightFire
	{ "cl_name", "name", 1.0f, 0.0f, ENGINE },
	{ "rate", "rate", 1.0f, 0.0f, ENGINE },
	{ "snd_mastervolume", "volume", 1.0f, 0.0f, ENGINE },
	{ "snd_musicvolume", "MP3Volume", 1.0f, 0.0f, ENGINE },
	{ "host_name", "hostname", 1.0f, 0.0f, ENGINE },
	{ "sv_password", "sv_password", 1.0f, 0.0f, ENGINE },
	{ "sv_lan", "sv_lan", 1.0f, 0.0f, ENGINE },
	{ "ctf_capture", NULL, 1.0f, 0.0f, KEPT },
	{ "model_dm", NULL, 1.0f, 0.0f, KEPT },
	{ "model_mi6", NULL, 1.0f, 0.0f, KEPT },
	{ "model_phx", NULL, 1.0f, 0.0f, KEPT },
	{ "bots_mode", NULL, 1.0f, 0.0f, KEPT },
	{ "bot_list", NULL, 1.0f, 0.0f, KEPT },
	{ "mp_hq_models", NULL, 1.0f, 0.0f, KEPT },
	{ "sv_iamdone", NULL, 1.0f, 0.0f, KEPT },

	// NightFire engine settings this engine lacks
	{ "r_modelresolution", NULL, 1.0f, 0.0f, KEPT },
	{ "cl_effectsdetail", NULL, 1.0f, 0.0f, KEPT },
	{ "r_enablecompressedtextures", NULL, 1.0f, 0.0f, KEPT },
	{ "r_textureresolution", NULL, 1.0f, 0.0f, KEPT },
	{ "r_traceglow", NULL, 1.0f, 0.0f, KEPT },

	// both games: the game library has these, and it is loaded with the first game
	{ "mp_*", NULL, 1.0f, 0.0f, KEPT },
};

static bool NameFits( const char *pattern, const char *name )
{
	int length = (int)strlen( pattern );

	if( length && pattern[length - 1] == '*' )
		return !strncmp( pattern, name, length - 1 );

	return !strcmp( pattern, name );
}

int CGbxCvars::Count()
{
	return (int)V_ARRAYSIZE( s_Cvars );
}

const gbx_cvar_t &CGbxCvars::Get( int i )
{
	return s_Cvars[i];
}

const gbx_cvar_t *CGbxCvars::Find( const char *script )
{
	for( int i = 0; i < Count(); i++ )
	{
		if( NameFits( s_Cvars[i].script, script ))
			return &s_Cvars[i];
	}

	return NULL;
}

const char *CGbxCvars::EngineName( const char *script )
{
	const gbx_cvar_t *cvar = Find( script );

	return cvar && cvar->engine ? cvar->engine : script;
}

bool CGbxCvars::IsKept( const char *engine )
{
	for( int i = 0; i < Count(); i++ )
	{
		if(( s_Cvars[i].flags & KEPT ) && NameFits( s_Cvars[i].engine ? s_Cvars[i].engine : s_Cvars[i].script, engine ))
			return true;
	}

	return false;
}

float CGbxCvars::ToEngine( const gbx_cvar_t *cvar, float value )
{
	return cvar ? value * cvar->scale + cvar->offset : value;
}

float CGbxCvars::ToScript( const gbx_cvar_t *cvar, float value )
{
	return cvar && cvar->scale != 0.0f ? ( value - cvar->offset ) / cvar->scale : value;
}

struct gbx_command_t
{
	const char *script; // the first word
	const char *engine; // "" drops the command
	bool console;       // PS2, else NightFire
};

static const gbx_command_t s_Commands[] =
{
	{ "quit", "disconnect", true }, // PS2 quit leaves the game, not the program
	{ "restartdecay", "restart", true },
	{ "pause", "", true }, // closing the menu unpauses
	{ "escape", "", true }, // the menu opens the front end itself
	{ "numclients", "", true }, // split screen players
	{ "triangulate", "", true },
	{ "name_0", "name", true },
	{ "model_0", "model", true },
	{ "name_1", "", true },
	{ "model_1", "", true },

	{ "CL_Disconnect", "disconnect", false },
	{ "CL_Retry", "reconnect", false },
	{ "loadgame", "load", false },
	{ "savegame", "save", false },
};

void CGbxCvars::Command( const char *line, bool console, CUtlString &out )
{
	out.Clear();

	// commands end at ; and line breaks outside quotes
	for( const char *p = line; *p; )
	{
		while( *p == ' ' || *p == '\t' || *p == ';' || *p == '\n' || *p == '\r' )
			p++;

		const char *start = p;
		bool quoted = false;

		for( ; *p && ( quoted || ( *p != ';' && *p != '\n' )); p++ )
		{
			if( *p == '"' )
				quoted = !quoted;
		}

		const char *end = p;

		while( end > start && ( end[-1] == ' ' || end[-1] == '\t' || end[-1] == '\r' ))
			end--;

		if( end == start )
			continue;

		int word = 0;

		while( start + word < end && start[word] != ' ' && start[word] != '\t' )
			word++;

		const char *name = NULL;

		for( int i = 0; i < (int)V_ARRAYSIZE( s_Commands ); i++ )
		{
			if( s_Commands[i].console == console && !V_strnicmp( start, s_Commands[i].script, word ) && !s_Commands[i].script[word] )
				name = s_Commands[i].engine;
		}

		if( name && !name[0] )
			continue;

		if( !out.IsEmpty( ))
			out += ";";

		if( name )
		{
			CUtlString rest;

			rest.SetDirect( start + word, (int)( end - start ) - word );
			out += name;
			out += rest.Get();
		}
		else
		{
			CUtlString whole;

			whole.SetDirect( start, (int)( end - start ));
			out += whole.Get();
		}
	}
}

struct gbx_binding_t
{
	const char *script, *engine;
};

// PS2 commands named differently here; the others only lose the player
static const gbx_binding_t s_Bindings[] =
{
	{ "+kbforward", "+forward" },
	{ "+kbback", "+back" },
	{ "+kbmoveleft", "+moveleft" },
	{ "+kbmoveright", "+moveright" },
	{ "force_centerview", "centerview" },
};

bool CGbxCvars::Binding( const char *command, CUtlString &out, int &player )
{
	char words[MAX_BINDING_WORDS][MAX_BINDING_WORD];
	int count = 0;

	out.Clear();
	player = 0;

	for( const char *p = command; *p && count < MAX_BINDING_WORDS; )
	{
		int length = 0;

		while( *p == ' ' || *p == '\t' )
			p++;

		while( *p && *p != ' ' && *p != '\t' )
		{
			if( length < MAX_BINDING_WORD - 1 )
				words[count][length++] = *p;
			p++;
		}

		words[count][length] = 0;

		if( length )
			count++;
	}

	if( !count )
		return false;

	// `+attack 0`, `impulse 0 100`: the player follows the command
	int rest = 1;

	if( count > 1 && ( !strcmp( words[1], "0" ) || !strcmp( words[1], "1" )))
	{
		player = words[1][0] - '0';
		rest = 2;
	}

	const char *name = words[0];

	for( int i = 0; i < (int)V_ARRAYSIZE( s_Bindings ); i++ )
	{
		if( !strcmp( name, s_Bindings[i].script ))
			name = s_Bindings[i].engine;
	}

	out = name;

	for( int i = rest; i < count; i++ )
	{
		out += " ";
		out += words[i];
	}

	return true;
}

int CGbxKept::Index( const char *name ) const
{
	for( int i = 0; i < m_Items.Count(); i++ )
	{
		if( !strcmp( m_Items[i].name.Get(), name ))
			return i;
	}

	return -1;
}

const char *CGbxKept::Get( const char *name ) const
{
	int index = Index( name );

	return index >= 0 ? m_Items[index].value.Get() : "";
}

void CGbxKept::Set( const char *name, const char *value )
{
	int index = Index( name );

	if( index >= 0 )
	{
		if( strcmp( m_Items[index].value.Get(), value ))
		{
			CUtlString copy( value ); // value may point into the text being replaced

			m_Items[index].value = copy;
			m_bChanged = true;
		}
		return;
	}

	index = m_Items.AddToTail();
	m_Items[index].name = name;
	m_Items[index].value = value;
	m_bChanged = true;
}

void CGbxKept::Remove( const char *name )
{
	int index = Index( name );

	if( index >= 0 )
	{
		m_Items.Remove( index );
		m_bChanged = true;
	}
}

void CGbxKept::Parse( const char *text )
{
	for( const char *p = text; *p; )
	{
		CUtlString parts[2];
		int count = 0;

		while( *p && *p != '\n' )
		{
			if( *p == ' ' || *p == '\t' || *p == '\r' )
			{
				p++;
				continue;
			}

			const char *start = p;
			int length;

			if( *p == '"' )
			{
				start = ++p;
				while( *p && *p != '"' && *p != '\n' )
					p++;
				length = (int)( p - start );
				if( *p == '"' )
					p++;
			}
			else
			{
				while( *p && *p != ' ' && *p != '\t' && *p != '\r' && *p != '\n' )
					p++;
				length = (int)( p - start );
			}

			if( count < 2 )
				parts[count++].SetDirect( start, length );
		}

		if( *p == '\n' )
			p++;

		if( count == 2 && parts[0].Get()[0] != '/' )
			Set( parts[0].Get(), parts[1].Get( ));
	}
}

void CGbxKept::Write( CUtlString &out ) const
{
	out.Clear();

	for( int i = 0; i < m_Items.Count(); i++ )
	{
		out += "\"";
		out += m_Items[i].name.Get();
		out += "\" \"";
		out += m_Items[i].value.Get();
		out += "\"\n";
	}
}
