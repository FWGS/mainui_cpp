/*
GbxNightfire.cpp - Gearbox GUI scripts: what NightFire's game does for its menus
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
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "GbxNightfire.h"

static const char *kDefaultMapPic = "gui/frontend/i_custom_map.png";
static const char *kNoKey = "---";
static const int kBackspace = 256; // NightFire key number
static const int kNumEngineKeys = 256;
static const int kMaxVideoModes = 256;
static const int kMaxBotSkin = 25;
static const int kSortColumns = 5;
static const float kGammaMin = 1.8f;
static const float kGammaRange = 1.2f;

static float Clamp( float value, float low, float high )
{
	return value < low ? low : value > high ? high : value;
}

static int IntOf( CGbxGui &gui, const char *word )
{
	return (int)gui.Number( word, 0.0f );
}

static void SetText( CGbxGui &gui, const char *variable, const char *text )
{
	gui.SetString( gui.FindVariable( variable ), text );
}

static void SetNumber( CGbxGui &gui, const char *variable, float value )
{
	gui.SetFloat( gui.FindVariable( variable ), value );
}

/*
=================
Scroll

SETSCROLL top delta rows if set, else GETSCROLLFRAC top var rows
=================
*/
static void Scroll( CGbxGui &gui, bool set, const char *topVariable, const char *arg, int rows, int total )
{
	int top = IntOf( gui, topVariable );

	if( set )
	{
		top += atoi( arg );

		if( top >= total - rows )
			top = total - rows - 1;
		if( top < 0 )
			top = 0;

		SetNumber( gui, topVariable, (float)top );
	}
	else
		SetNumber( gui, arg, total - rows - 1 < 1 ? 0.0f : Clamp( (float)top / ( total - rows - 1 ), 0.0f, 1.0f ));
}

CGbxNightfire::CGbxNightfire() :
	m_pGame( NULL ), m_iBindIndex( -1 ), m_iBindState( BIND_IDLE ), m_iMapType( MAP_DM ), m_bSaving( false ),
	m_flSfxVolume( 1.0f ), m_iLastBots( 0 ), m_bLocal( false ), m_bServersChanged( false ),
	m_iSelected( -1 ), m_iWorking( -1 ), m_bSettingsOpen( false ), m_bSettingsWrite( false ), m_iFilePos( 0 )
{
	m_Applied.mode = m_Pending.mode = 0;
	m_Applied.windowed = m_Pending.windowed = false;
	m_iSort[0] = m_iSort[1] = m_iSort[2] = -1;
	m_BotLabels[0] = "1";
	m_BotLabels[1] = "2";
	m_BotLabels[2] = "3";
	m_Reps.SetCount( NUM_KEYS );
}

/*
=================
CGbxNightfire::Action
=================
*/
bool CGbxNightfire::Action( CGbxGui &gui, const char *name, const CGbxArgs &args )
{
	if( !strcmp( name, "GUI_ACTION_KEY_CONFIG" ))
		return KeyConfig( gui, args );
	if( !strcmp( name, "GUI_ACTION_MAP_HELPER" ))
		return MapHelper( gui, args );
	if( !strcmp( name, "GUI_ACTION_SAVE_LOAD_HELPER" ))
		return SaveLoad( gui, args );
	if( !strcmp( name, "GUI_ACTION_SERVER_OPTIONS" ))
		return Options( gui, args );
	if( !strcmp( name, "GUI_ACTION_BOT_HELPER" ))
		return BotHelper( gui, args );
	if( !strcmp( name, "GUI_ACTION_GAMESPY" ))
		return GameSpy( gui, args );
	if( !strcmp( name, "GUI_SETTINGS_FILE" ))
		return SettingsFile( gui, args );
	if( !strcmp( name, "GUI_FILE_PARSER" ))
		return FileParser( gui, args );
	if( !strcmp( name, "GUI_ACTION_MUSIC" ))
		return Music( args );

	return false;
}

const char *CGbxNightfire::Rep( int key ) const
{
	return key > 0 && key < NUM_KEYS && !m_Reps[key].IsEmpty() ? m_Reps[key].Get() : NULL;
}

void CGbxNightfire::UnbindKey( int key )
{
	for( int i = 0; i < m_Bindings.Count(); i++ )
	{
		binding_t &binding = m_Bindings[i];

		if( binding.key1 == key )
		{
			binding.key1 = binding.key2;
			binding.key2 = -1;
		}
		else if( binding.key2 == key )
			binding.key2 = -1;
	}
}

void CGbxNightfire::BindKey( int index, int key )
{
	if( index < 0 || index >= m_Bindings.Count( ))
		return;

	UnbindKey( key );
	m_Bindings[index].key2 = m_Bindings[index].key1;
	m_Bindings[index].key1 = key;
}

bool CGbxNightfire::KeyInput( int key, bool down )
{
	if( m_iBindIndex < 0 )
		return false;

	// BINDSTATUS has not reported the last key yet
	if( m_iBindState == BIND_DONE )
		return true;

	m_iBindState = BIND_WAITING;

	if( !down )
		return true;

	int code = CGbxKeys::EngineToNightfire( key );

	// letters are named under their capitals
	if( code >= 'a' && code <= 'z' && !Rep( code ))
		code -= 'a' - 'A';

	if( code == kBackspace )
	{
		m_Bindings[m_iBindIndex].key1 = m_Bindings[m_iBindIndex].key2 = -1;
		m_iBindState = BIND_DONE;
	}
	else if( !Rep( code ))
		m_iBindState = BIND_REJECTED;
	else
	{
		BindKey( m_iBindIndex, code );
		m_iBindState = BIND_DONE;
	}

	return true;
}

/*
=================
CGbxNightfire::KeyConfig
=================
*/
bool CGbxNightfire::KeyConfig( CGbxGui &gui, const CGbxArgs &args )
{
	const char *what = args.Argv( 0 ), *second = args.Argv( 1 ), *third = args.Argv( 2 );

	if( !strcmp( what, "ADDREP" ))
	{
		int key = atoi( second );

		if( key > 0 && key < NUM_KEYS && m_Reps[key].IsEmpty( ))
			m_Reps[key] = third;
		return true;
	}

	if( !strcmp( what, "ADDBINDING" ))
	{
		int index = -1;

		for( int i = 0; i < m_Bindings.Count() && index < 0; i++ )
		{
			if( !V_stricmp( m_Bindings[i].command.Get(), third ))
				index = i;
		}

		if( index < 0 && m_Bindings.Count() < MAX_BINDINGS )
		{
			index = m_Bindings.AddToTail();
			m_Bindings[index].command = third;
			m_Bindings[index].key1 = args.Argc() > 3 ? atoi( args.Argv( 3 )) : -1;
			m_Bindings[index].key2 = args.Argc() > 4 ? atoi( args.Argv( 4 )) : -1;
		}

		char variable[128];

		snprintf( variable, sizeof( variable ), "%s_Number", second );
		SetNumber( gui, variable, (float)index );
		return true;
	}

	if( !strcmp( what, "LOADBINDINGS" ))
	{
		CUtlVector<int> seen;

		for( int i = 0; i < m_Bindings.Count(); i++ )
			m_Bindings[i].key1 = m_Bindings[i].key2 = -1;

		// where several NightFire keys are one engine key, the first gets the binding
		for( int key = 1; key < NUM_KEYS; key++ )
		{
			int engine = CGbxKeys::NightfireToEngine( key );

			if( !engine || !Rep( key ) || seen.Find( engine ) != seen.InvalidIndex( ))
				continue;

			seen.AddToTail( engine );

			const char *command = m_pGame->KeyBinding( engine );

			for( int i = 0; i < m_Bindings.Count() && command[0]; i++ )
			{
				if( !V_stricmp( m_Bindings[i].command.Get(), command ))
				{
					m_Bindings[i].key2 = m_Bindings[i].key1;
					m_Bindings[i].key1 = key;
				}
			}
		}
		return true;
	}

	if( !strcmp( what, "GETBINDINGS" ))
	{
		int index = IntOf( gui, second );
		const char *first = kNoKey, *other = kNoKey;

		if( index >= 0 && index < m_Bindings.Count( ))
		{
			const char *one = Rep( m_Bindings[index].key1 ), *two = Rep( m_Bindings[index].key2 );

			if( index == m_iBindIndex )
			{
				first = "???";
				other = one ? one : kNoKey;
			}
			else
			{
				first = one ? one : kNoKey;
				other = two ? two : kNoKey;
			}
		}

		SetText( gui, third, first );
		SetText( gui, args.Argv( 3 ), other );
		return true;
	}

	if( !strcmp( what, "BEGINBIND" ))
	{
		int index = IntOf( gui, second );

		m_iBindIndex = index >= 0 && index < m_Bindings.Count() ? index : -1;

		if( m_iBindIndex >= 0 )
			m_iBindState = BIND_WAITING;
		return true;
	}

	if( !strcmp( what, "BINDSTATUS" ))
	{
		SetNumber( gui, second, (float)m_iBindState );

		// a result is reported once
		if( m_iBindState != BIND_IDLE )
			m_iBindState = BIND_WAITING;
		return true;
	}

	if( !strcmp( what, "ENDBIND" ))
	{
		m_iBindIndex = -1;
		m_iBindState = BIND_IDLE;
		return true;
	}

	if( !strcmp( what, "BINDKEY" ))
	{
		BindKey( IntOf( gui, second ), IntOf( gui, third ));
		return true;
	}

	if( !strcmp( what, "UNBINDKEY" ))
	{
		int index = IntOf( gui, second );

		if( index >= 0 && index < m_Bindings.Count( ))
			m_Bindings[index].key1 = m_Bindings[index].key2 = -1;
		return true;
	}

	if( !strcmp( what, "CLEARBINDINGS" ))
	{
		for( int i = 0; i < m_Bindings.Count(); i++ )
			m_Bindings[i].key1 = m_Bindings[i].key2 = -1;
		return true;
	}

	if( !strcmp( what, "ISBINDABLE" ))
	{
		SetNumber( gui, third, Rep( IntOf( gui, second )) ? 1.0f : 0.0f );
		return true;
	}

	if( !strcmp( what, "SAVEBINDINGS" ))
	{
		for( int i = 0; i < m_Bindings.Count(); i++ )
		{
			const binding_t &binding = m_Bindings[i];

			for( int key = 1; key < kNumEngineKeys; key++ )
			{
				if( !V_stricmp( m_pGame->KeyBinding( key ), binding.command.Get( )))
					m_pGame->KeyBind( key, "" );
			}

			int first = CGbxKeys::NightfireToEngine( binding.key1 ), other = CGbxKeys::NightfireToEngine( binding.key2 );

			if( first )
				m_pGame->KeyBind( first, binding.command.Get( ));
			if( other )
				m_pGame->KeyBind( other, binding.command.Get( ));
		}
		return true;
	}

	return false;
}

int CGbxNightfire::MapType( const char *text ) const
{
	// "TDM" contains "DM" and so is both, as in NightFire
	return ( strstr( text, "DM" ) ? MAP_DM : 0 ) | ( strstr( text, "TDM" ) ? MAP_TDM : 0 ) | ( strstr( text, "CTF" ) ? MAP_CTF : 0 );
}

void CGbxNightfire::AddMap( const char *file, const char *name, const char *pic, int flags )
{
	for( int i = 0; i < m_Maps.Count(); i++ )
	{
		if( !V_stricmp( m_Maps[i].file.Get(), file ))
		{
			m_Maps[i].flags |= flags;
			return;
		}
	}

	// declared maps first, each group sorted by name
	int at = 0;

	for( ; at < m_Maps.Count(); at++ )
	{
		bool declared = ( m_Maps[at].flags & MAP_DECLARED ) != 0, mine = ( flags & MAP_DECLARED ) != 0;

		if( declared != mine ? mine : strcmp( name, m_Maps[at].name.Get( )) < 0 )
			break;
	}

	map_t map;

	map.name = name;
	map.file = file;
	map.pic = pic;
	map.flags = flags;
	m_Maps.InsertBefore( at, map );
}

int CGbxNightfire::FindMap( int type, int direction, int index ) const
{
	int count = m_Maps.Count();

	if( !count )
		return -1;

	if( index < 0 || index >= count )
		index = 0;

	if( !direction )
	{
		if( m_Maps[index].flags & type )
			return index;

		// otherwise the first map of the type
		direction = 1;
		index = count - 1;
	}

	// one round, ending at the start
	for( int step = 1; step <= count; step++ )
	{
		int at = (( index + direction * step ) % count + count ) % count;

		if( m_Maps[at].flags & type )
			return at;
	}

	return -1;
}

/*
=================
CGbxNightfire::MapHelper
=================
*/
bool CGbxNightfire::MapHelper( CGbxGui &gui, const CGbxArgs &args )
{
	const char *what = args.Argv( 0 ), *second = args.Argv( 1 ), *third = args.Argv( 2 );

	if( !strcmp( what, "ADDMAP" ))
	{
		AddMap( third, args.Argc() > 4 ? args.Argv( 4 ) : third, args.Argc() > 3 ? args.Argv( 3 ) : kDefaultMapPic, MapType( second ) | MAP_DECLARED );
		return true;
	}

	if( !strcmp( what, "SCANFORMAPS" ))
	{
		CUtlVector<CUtlString> files;

		m_pGame->FindFiles( "maps/*.bsp", files );

		for( int i = 0; i < files.Count(); i++ )
		{
			const char *path = files[i].Get(), *slash = strrchr( path, '/' );
			char name[64];

			V_strncpy( name, slash ? slash + 1 : path, sizeof( name ));

			char *dot = strchr( name, '.' );

			if( dot )
				*dot = 0;

			if( !strncmp( name, "dm_", 3 ))
				AddMap( name, name, kDefaultMapPic, MAP_DM | MAP_TDM );
			else if( !strncmp( name, "ctf_", 4 ))
				AddMap( name, name, kDefaultMapPic, MAP_CTF );
		}
		return true;
	}

	if( !strcmp( what, "SETCURRENTTYPE" ))
	{
		if( MapType( second ))
			m_iMapType = MapType( second );
		return true;
	}

	if( !strcmp( what, "GETINDEX" ))
	{
		SetNumber( gui, second, (float)FindMap( m_iMapType, atoi( third ), IntOf( gui, second )));
		return true;
	}

	int index = IntOf( gui, second );
	bool valid = index >= 0 && index < m_Maps.Count();

	if( !strcmp( what, "GETMAPNAME" ))
		SetText( gui, third, valid ? m_Maps[index].name.Get() : "" );
	else if( !strcmp( what, "GETMAPFILE" ))
		SetText( gui, third, valid ? m_Maps[index].file.Get() : "" );
	else if( !strcmp( what, "GETMAPPIC" ))
		SetText( gui, third, valid ? m_Maps[index].pic.Get() : kDefaultMapPic );
	else
		return false;

	return true;
}

static bool IsSpecialSave( const gbx_save_t &save )
{
	return !V_stricmp( save.name.Get(), "autosave" ) || !V_stricmp( save.name.Get(), "quick" );
}

// loading: 0 newest, 1 autosave, 2 quick, then the other saves; saving: 0 new save, then the other saves
const gbx_save_t *CGbxNightfire::SaveOfRow( int row ) const
{
	int first = m_bSaving ? 1 : 3;

	if( row < 0 )
		return NULL;

	if( row < first )
	{
		if( m_bSaving )
			return NULL;

		if( row == 0 )
			return m_Saves.Count() ? &m_Saves[0] : NULL;

		for( int i = 0; i < m_Saves.Count(); i++ )
		{
			if( !V_stricmp( m_Saves[i].name.Get(), row == 1 ? "autosave" : "quick" ))
				return &m_Saves[i];
		}

		return NULL;
	}

	for( int i = 0; i < m_Saves.Count(); i++ )
	{
		if( !IsSpecialSave( m_Saves[i] ) && row-- == first )
			return &m_Saves[i];
	}

	return NULL;
}

bool CGbxNightfire::CanSave() const
{
	return m_pGame->InGame() && m_pGame->MaxPlayers() <= 1;
}

/*
=================
CGbxNightfire::SaveLoad
=================
*/
bool CGbxNightfire::SaveLoad( CGbxGui &gui, const CGbxArgs &args )
{
	const char *what = args.Argv( 0 ), *second = args.Argv( 1 ), *third = args.Argv( 2 );

	if( !strncmp( what, "UPDATEFILELIST_", 15 ))
	{
		m_bSaving = !strcmp( what + 15, "SAVE" );
		m_Saves.RemoveAll();
		m_pGame->ListSaves( m_Saves );
		return true;
	}

	if( !strcmp( what, "COUNT" ))
	{
		SetNumber( gui, second, (float)m_Saves.Count( ));
		return true;
	}

	if( !strcmp( what, "SETSCROLL" ) || !strcmp( what, "GETSCROLLFRAC" ))
	{
		Scroll( gui, !strcmp( what, "SETSCROLL" ), second, third, atoi( args.Argv( 3 )), m_Saves.Count() + ( m_bSaving ? 1 : 3 ));
		return true;
	}

	if( !strcmp( what, "GETFIELD" ))
	{
		const gbx_save_t *save = SaveOfRow( IntOf( gui, args.Argv( 3 )));

		if( !strcmp( second, "CANSAVE" ))
			SetNumber( gui, third, CanSave() ? 1.0f : 0.0f );
		else if( !strcmp( second, "EXISTS" ))
			SetNumber( gui, third, save ? 1.0f : 0.0f );
		else if( !strcmp( second, "DESC" ))
			SetText( gui, third, save ? save->title.Get() : "" );
		else if( !strcmp( second, "MAP" ))
			SetText( gui, third, save ? save->map.Get() : "" );
		else if( !strcmp( second, "DATE" ))
		{
			char line[256] = "";

			if( save )
				snprintf( line, sizeof( line ), "%s %s", save->date.Get(), save->time.Get( ));
			SetText( gui, third, line );
		}
		else if( !strcmp( second, "LAUNCHSTRING" ))
		{
			// NightFire's command, GUI_ACTION_EXECUTE translates it
			char line[256] = "";

			if( save )
				snprintf( line, sizeof( line ), "loadgame %s", save->name.Get( ));
			SetText( gui, third, line );
		}
		return true;
	}

	if( !strcmp( what, "SETFIELD" ))
		return true;

	const gbx_save_t *save = SaveOfRow( IntOf( gui, second ));

	if( !strcmp( what, "LOADGAME" ))
	{
		if( save )
		{
			char line[256];

			snprintf( line, sizeof( line ), "load %s", save->name.Get( ));
			m_pGame->Command( line );
		}
		return true;
	}

	if( !strcmp( what, "SAVEGAME" ))
	{
		if( !CanSave( ))
			return true;

		char line[256];

		if( save )
			snprintf( line, sizeof( line ), "save %s", save->name.Get( ));
		else
		{
			// first free bondN
			int number = 0;

			for( bool taken = true; taken; number += taken )
			{
				taken = false;
				snprintf( line, sizeof( line ), "bond%d", number );

				for( int i = 0; i < m_Saves.Count() && !taken; i++ )
					taken = !V_stricmp( m_Saves[i].name.Get(), line );
			}

			snprintf( line, sizeof( line ), "save bond%d", number );
		}

		m_pGame->Command( line );
		return true;
	}

	if( !strcmp( what, "DELETEGAME" ))
	{
		if( save )
		{
			char line[256];

			snprintf( line, sizeof( line ), "killsave %s", save->name.Get( ));
			m_pGame->Command( line );
		}
		return true;
	}

	return false;
}

float CGbxNightfire::Cvar( const char *name ) const
{
	return (float)atof( m_pGame->CvarString( CGbxCvars::EngineName( name )));
}

void CGbxNightfire::SetCvar( const char *name, float value )
{
	char text[64];

	snprintf( text, sizeof( text ), "%g", value );
	m_pGame->CvarSet( CGbxCvars::EngineName( name ), text );
}

// mouse smoothing is look_filter in some engines, m_filter in others
const char *CGbxNightfire::FilterCvar() const
{
	return m_pGame->CvarExists( "look_filter" ) ? "look_filter" : "m_filter";
}

int CGbxNightfire::NumVideoModes() const
{
	int count = 0;

	while( count < kMaxVideoModes && m_pGame->VideoMode( count ))
		count++;

	return count;
}

void CGbxNightfire::GetOption( CGbxGui &gui, const char *field, int variable )
{
	float value = 0.0f;

	if( !strcmp( field, "MASTER_VOLUME" ))
		value = Cvar( "volume" );
	else if( !strcmp( field, "SFX_VOLUME" ))
		value = m_flSfxVolume;
	else if( !strcmp( field, "MUSIC_VOLUME" ))
		value = Cvar( "MP3Volume" );
	else if( !strcmp( field, "MODEL_QUALITY" ))
		value = Cvar( "r_modelresolution" ) == 0.0f ? 1.0f : 0.0f;
	else if( !strcmp( field, "EFFECTS_QUALITY" ))
		value = (float)(int)Cvar( "cl_effectsdetail" );
	else if( !strcmp( field, "TEXTURE_QUALITY" ))
		value = Cvar( "r_enablecompressedtextures" ) == 0.0f ? 1.0f : 0.0f;
	else if( !strcmp( field, "TEXTURE_RESOLUTION" ))
		value = (float)(int)Cvar( "r_textureresolution" );
	else if( !strcmp( field, "R_TRACEGLOW" ))
		value = Cvar( "r_traceglow" ) != 0.0f ? 1.0f : 0.0f;
	else if( !strcmp( field, "MOUSE_SENSITIVITY" ))
		value = Cvar( "sensitivity" );
	else if( !strcmp( field, "MOUSE_FILTER" ))
		value = Cvar( FilterCvar( )) != 0.0f ? 1.0f : 0.0f;
	else if( !strcmp( field, "MOUSE_INVERT" ))
		value = Cvar( "m_pitch" ) < 0.0f ? 1.0f : 0.0f;
	else if( !strcmp( field, "VIDEO_BRIGHTNESS" ))
		value = Clamp(( Cvar( "gamma" ) - kGammaMin ) / kGammaRange, 0.0f, 1.0f );
	else if( !strcmp( field, "VIDEO_WINDOWED" ))
		value = m_Pending.windowed ? 1.0f : 0.0f;
	else if( !strcmp( field, "VIDEO_32BIT" ))
		value = 1.0f;
	else if( !strcmp( field, "VIDEO_CHANGED" ))
		value = m_Pending.mode != m_Applied.mode || m_Pending.windowed != m_Applied.windowed ? 1.0f : 0.0f;
	else if( !strcmp( field, "R_DECALS" ))
	{
		// the scripts keep it as text
		char text[64];

		snprintf( text, sizeof( text ), "%d", (int)Cvar( "r_decals" ));
		gui.SetString( variable, text );
		return;
	}
	else if( !strcmp( field, "VIDEO_RESOLUTION" ))
	{
		const char *mode = m_pGame->VideoMode( m_Pending.mode );

		gui.SetString( variable, mode ? mode : "" );
		return;
	}
	else if( !strcmp( field, "VIDEO_REFRESH" ))
	{
		// the display's default
		if( gui.IsString( variable ))
			gui.SetString( variable, "0 Hz" );
		else
			gui.SetFloat( variable, 0.0f );
		return;
	}
	// VIDEO_AA, VIDEO_CANMODIFY_REFRESH, VIDEO_CANMODIFY_DEPTH: 0

	gui.SetFloat( variable, value );
}

void CGbxNightfire::SetOption( const char *field, const char *text )
{
	float value = (float)atof( text );

	if( !strcmp( field, "MASTER_VOLUME" ))
		SetCvar( "volume", Clamp( value, 0.0f, 1.0f ));
	else if( !strcmp( field, "SFX_VOLUME" ))
		m_flSfxVolume = value;
	else if( !strcmp( field, "MUSIC_VOLUME" ))
		SetCvar( "MP3Volume", Clamp( value, 0.0f, 1.0f ));
	else if( !strcmp( field, "MODEL_QUALITY" ))
		SetCvar( "r_modelresolution", value == 0.0f ? 1.0f : 0.0f );
	else if( !strcmp( field, "EFFECTS_QUALITY" ))
		SetCvar( "cl_effectsdetail", (float)(int)value );
	else if( !strcmp( field, "TEXTURE_QUALITY" ))
		SetCvar( "r_enablecompressedtextures", value == 0.0f ? 1.0f : 0.0f );
	else if( !strcmp( field, "TEXTURE_RESOLUTION" ))
		SetCvar( "r_textureresolution", (float)atoi( text ));
	else if( !strcmp( field, "R_DECALS" ))
		m_pGame->CvarSet( "r_decals", text );
	else if( !strcmp( field, "R_TRACEGLOW" ))
		SetCvar( "r_traceglow", value != 0.0f ? 1.0f : 0.0f );
	else if( !strcmp( field, "MOUSE_SENSITIVITY" ))
		SetCvar( "sensitivity", value );
	else if( !strcmp( field, "MOUSE_FILTER" ))
		SetCvar( FilterCvar(), value != 0.0f ? 1.0f : 0.0f );
	else if( !strcmp( field, "MOUSE_INVERT" ))
	{
		float pitch = fabsf( Cvar( "m_pitch" ));

		SetCvar( "m_pitch", value == 0.0f ? pitch : -pitch );
	}
	else if( !strcmp( field, "VIDEO_BRIGHTNESS" ))
		SetCvar( "gamma", kGammaRange * Clamp( value, 0.0f, 1.0f ) + kGammaMin );
	else if( !strcmp( field, "VIDEO_WINDOWED" ))
		m_Pending.windowed = value != 0.0f;
	else if( !strcmp( field, "VIDEO_RESOLUTION" ))
	{
		// a step through the modes, wrapping around
		int count = NumVideoModes();

		if( count > 0 && value != 0.0f )
			m_Pending.mode = (( m_Pending.mode + ( value > 0.0f ? 1 : -1 )) % count + count ) % count;
	}
	// VIDEO_AA, VIDEO_32BIT, VIDEO_REFRESH are ignored
}

/*
=================
CGbxNightfire::Options
=================
*/
bool CGbxNightfire::Options( CGbxGui &gui, const CGbxArgs &args )
{
	const char *what = args.Argv( 0 ), *second = args.Argv( 1 ), *third = args.Argv( 2 );

	if( !strcmp( what, "GETFIELD" ))
	{
		int variable = gui.FindVariable( third );

		if( variable != CGbxGui::NONE )
			GetOption( gui, second, variable );
		return true;
	}

	if( !strcmp( what, "SETFIELD" ))
	{
		int variable = gui.FindVariable( third );
		char value[64];

		if( variable == CGbxGui::NONE )
			V_strncpy( value, third, sizeof( value ));
		else if( gui.IsString( variable ))
			V_strncpy( value, gui.GetString( variable ), sizeof( value ));
		else
			snprintf( value, sizeof( value ), "%f", gui.GetFloat( variable ));

		SetOption( second, value );
		return true;
	}

	if( !strcmp( what, "LOADOPTIONS" ))
	{
		int count = NumVideoModes(), mode = (int)Cvar( "vid_mode" );

		m_Applied.mode = mode >= 0 && mode < count ? mode : 0;
		m_Applied.windowed = Cvar( "fullscreen" ) == 0.0f;
		m_Pending = m_Applied;
		return true;
	}

	if( !strcmp( what, "SAVEOPTIONS" ))
	{
		m_Applied = m_Pending;
		return true;
	}

	if( !strcmp( what, "VIDEO_MODESWITCH" ))
	{
		// vid_mode is only stored by the engine, vid_setmode switches; the window
		// mode goes first so the switch lands in it (as the stock video menu does).
		// fullscreen is left alone unless toggled, it may be 2 (borderless)
		if( m_Pending.windowed != m_Applied.windowed )
			SetCvar( "fullscreen", m_Pending.windowed ? 0.0f : 1.0f );

		if( m_Pending.mode != m_Applied.mode )
		{
			char cmd[32];

			snprintf( cmd, sizeof( cmd ), "vid_setmode %d", m_Pending.mode );
			m_pGame->Command( cmd );
			SetCvar( "vid_mode", (float)m_Pending.mode );
		}

		m_Applied = m_Pending;
		return true;
	}

	return false;
}

void CGbxNightfire::SetBotList()
{
	// an empty list leaves bot_list as it was, as in NightFire
	if( !m_Bots.Count( ))
		return;

	CUtlString list;

	for( int i = 0; i < m_Bots.Count(); i++ )
	{
		list += m_Bots[i].name.Get();
		list += ",";
		list += m_Bots[i].skin.Get();
		list += ",";
		list += m_Bots[i].skill.Get();
		list += ",";
	}

	m_pGame->CvarSet( "bot_list", list.Get( ));
}

/*
=================
CGbxNightfire::BotHelper
=================
*/
bool CGbxNightfire::BotHelper( CGbxGui &gui, const CGbxArgs &args )
{
	const char *what = args.Argv( 0 ), *second = args.Argv( 1 ), *third = args.Argv( 2 );

	if( !strcmp( what, "LOADBOTLIST" ))
	{
		CUtlString list( m_pGame->CvarString( "bot_list" ));
		CUtlString parts[3];
		int part = 0;

		m_Bots.RemoveAll();

		for( const char *p = list.Get(); *p && m_Bots.Count() < MAX_BOTS; )
		{
			const char *comma = strchr( p, ',' );
			int length = comma ? (int)( comma - p ) : (int)strlen( p );

			parts[part++].SetDirect( p, length );
			p += length + ( comma ? 1 : 0 );

			if( part == 3 )
			{
				bot_t &bot = m_Bots[m_Bots.AddToTail()];

				bot.name = parts[0];
				bot.skin = parts[1];
				bot.skill = parts[2];
				part = 0;
			}
		}
		return true;
	}

	if( !strcmp( what, "SAVECONFIG" ))
	{
		SetBotList();
		return true;
	}

	if( !strcmp( what, "COUNT" ))
	{
		SetNumber( gui, second, (float)m_Bots.Count( ));
		return true;
	}

	if( !strcmp( what, "LISTCHANGED" ))
	{
		SetNumber( gui, second, m_Bots.Count() != m_iLastBots ? 1.0f : 0.0f );
		m_iLastBots = m_Bots.Count();
		return true;
	}

	if( !strcmp( what, "LABELS" ))
	{
		for( int i = 0; i < NUM_SKILLS && i + 1 < args.Argc(); i++ )
			m_BotLabels[i] = args.Argv( i + 1 );
		return true;
	}

	if( !strcmp( what, "ENABLEBOTS" ))
		return true;

	if( !strcmp( what, "GETPARAMS" ))
	{
		int rows = IntOf( gui, args.Argv( 3 ));
		int top = (int)Clamp( (float)IntOf( gui, third ), 0.0f, (float)( MAX_BOTS - rows ));

		for( int i = 1; i <= rows; i++ )
		{
			const bot_t *bot = top + i - 1 < m_Bots.Count() ? &m_Bots[top + i - 1] : NULL;
			int skill = bot ? (int)Clamp( (float)atoi( bot->skill.Get( )) - 1.0f, 0.0f, (float)( NUM_SKILLS - 1 )) : 0;
			char variable[128];

			snprintf( variable, sizeof( variable ), "%s_%d", second, i );
			SetNumber( gui, variable, bot ? 1.0f : 0.0f );
			snprintf( variable, sizeof( variable ), "%s_name_%d", second, i );
			SetText( gui, variable, bot ? bot->name.Get() : "" );
			snprintf( variable, sizeof( variable ), "%s_skill_%d", second, i );
			SetText( gui, variable, bot ? m_BotLabels[skill].Get() : "" );
		}
		return true;
	}

	if( !strcmp( what, "SETSCROLL" ) || !strcmp( what, "GETSCROLLFRAC" ))
	{
		int rows = atoi( args.Argv( 3 )), top = IntOf( gui, second );
		float last = (float)( MAX_BOTS - rows );

		if( !strcmp( what, "SETSCROLL" ))
			SetNumber( gui, second, Clamp( (float)( top + atoi( third )), 0.0f, last ));
		else
			SetNumber( gui, third, last > 0.0f ? Clamp( top / last, 0.0f, 1.0f ) : 0.0f );
		return true;
	}

	if( !strcmp( what, "ADDBOT" ) || !strcmp( what, "RANDOMBOT" ))
	{
		if( m_Bots.Count() >= MAX_BOTS )
			return true;

		bot_t &bot = m_Bots[m_Bots.AddToTail()];
		char buffer[128];

		if( !strcmp( what, "RANDOMBOT" ))
		{
			snprintf( buffer, sizeof( buffer ), "bot_%d", m_Bots.Count() - 1 );
			bot.name = buffer;
			bot.skin = "2";
			bot.skill = "1";
			return true;
		}

		CUtlString name( gui.Text( third, buffer, sizeof( buffer )));

		bot.name = name.IsEmpty() ? "bot" : name.Get();
		snprintf( buffer, sizeof( buffer ), "%d", (int)Clamp( gui.Number( second, 0.0f ), 0.0f, (float)kMaxBotSkin ));
		bot.skin = buffer;
		snprintf( buffer, sizeof( buffer ), "%d", (int)gui.Number( args.Argv( 3 ), 1.0f ));
		bot.skill = buffer;
		return true;
	}

	if( !strcmp( what, "REMOVEBOT" ))
	{
		int index = IntOf( gui, second ) + IntOf( gui, third ) - 1;

		if( index >= 0 && index < m_Bots.Count( ))
			m_Bots.Remove( index );
		return true;
	}

	return false;
}

void CGbxNightfire::AddServer( const gbx_server_t &server )
{
	for( int i = 0; i < m_Servers.Count(); i++ )
	{
		if( !strcmp( m_Servers[i].address.Get(), server.address.Get( )))
		{
			m_Servers[i] = server;
			m_bServersChanged = true;
			return;
		}
	}

	m_Servers.AddToTail( server );
	m_Favorites.AddToTail( false );
	m_bServersChanged = true;
}

void CGbxNightfire::ClearServers()
{
	m_Servers.RemoveAll();
	m_Favorites.RemoveAll();
	m_iSelected = m_iWorking = -1;
	m_bServersChanged = true;
}

/*
=================
CGbxNightfire::GameSpy
=================
*/
bool CGbxNightfire::GameSpy( CGbxGui &gui, const CGbxArgs &args )
{
	const char *what = args.Argv( 0 ), *second = args.Argv( 1 ), *third = args.Argv( 2 );

	if( !strcmp( what, "GETFIELD" ))
	{
		const gbx_server_t *server = m_iWorking >= 0 && m_iWorking < m_Servers.Count() ? &m_Servers[m_iWorking] : NULL;
		int variable = gui.FindVariable( third );
		const char *text = NULL;
		float value = 0.0f;
		char buffer[128];

		if( variable == CGbxGui::NONE )
			return true;

		if( !strcmp( second, "SERVERCOUNT" ))
			value = (float)m_Servers.Count();
		else if( !strcmp( second, "SL_STATUS" ))
			value = 0.0f; // idle
		else if( !strcmp( second, "SELECTEDINDEX" ))
			value = m_iSelected < 0 ? -1.0f : (float)( m_iSelected - IntOf( gui, args.Argv( 3 )));
		else if( !strcmp( second, "FAVORITE" ))
			value = !server ? -1.0f : m_Favorites[m_iWorking] ? 1.0f : 0.0f;
		else if( !server )
			text = "";
		else if( !strcmp( second, "CONNECTSTRING" ))
			text = server->address.Get();
		else if( !strcmp( second, "SERVERPLAYERS" ))
		{
			snprintf( buffer, sizeof( buffer ), "%d / %d", server->players, server->maxPlayers );
			text = buffer;
		}
		else if( !strcmp( second, "SERVERPING" ))
		{
			// as a number: signal bars
			static const int s_PingLimits[] = { 26, 51, 101, 151, 201, 301, 401 };
			int bars = 0;

			while( bars < (int)V_ARRAYSIZE( s_PingLimits ) && server->ping >= s_PingLimits[bars] )
				bars++;

			snprintf( buffer, sizeof( buffer ), "%d", server->ping );
			text = buffer;
			value = (float)bars;
		}
		else if( !strcmp( second, "hostname" ))
			text = server->name.IsEmpty() ? server->address.Get() : server->name.Get();
		else if( !strcmp( second, "mapname" ))
			text = server->map.Get();
		else if( !strcmp( second, "gametype" ))
			text = server->game.Get();
		else if( !strcmp( second, "password" ))
		{
			text = server->password ? "1" : "0";
			value = server->password ? 1.0f : 0.0f;
		}
		else if( !strcmp( second, "dedicated" ))
		{
			text = server->dedicated ? "1" : "0";
			value = server->dedicated ? 1.0f : 0.0f;
		}
		else
			text = "";

		if( text && gui.IsString( variable ))
			gui.SetString( variable, text );
		else if( text && !value )
			gui.SetFloat( variable, (float)atof( text ));
		else
			gui.SetFloat( variable, value );
		return true;
	}

	if( !strcmp( what, "UPDATELIST" ) || !strcmp( what, "REFRESHLIST" ))
	{
		ClearServers();
		m_pGame->RequestServers( m_bLocal );
		return true;
	}

	if( !strcmp( what, "SETMODE" ))
		m_bLocal = !strcmp( second, "LAN" );
	else if( !strcmp( what, "STOPUPDATELIST" ))
	{
		if( !strcmp( second, "CLEARLIST" ))
			ClearServers();
	}
	else if( !strcmp( what, "SETSORTPRI" ))
	{
		// the column moves to the front of the three sort keys
		int column = atoi( second );

		if( m_iSort[0] != column )
		{
			m_iSort[2] = m_iSort[1] == column ? m_iSort[2] : m_iSort[1];
			m_iSort[1] = m_iSort[0];
			m_iSort[0] = column;
		}
	}
	else if( !strcmp( what, "GETSORTPRI" ))
	{
		for( int column = 0; column < kSortColumns; column++ )
		{
			int rank = 0;

			for( int i = 0; i < (int)V_ARRAYSIZE( m_iSort ); i++ )
			{
				if( m_iSort[i] == column )
					rank = i + 1;
			}

			SetNumber( gui, args.Argv( column + 1 ), (float)rank );
		}
	}
	else if( !strcmp( what, "SETSCROLL" ) || !strcmp( what, "GETSCROLLFRAC" ))
		Scroll( gui, !strcmp( what, "SETSCROLL" ), second, third, atoi( args.Argv( 3 )), m_Servers.Count( ));
	else if( !strcmp( what, "INVALIDATED" ))
	{
		SetNumber( gui, args.Argv( 3 ), m_bServersChanged ? 1.0f : 0.0f );
		m_bServersChanged = false;
	}
	else if( !strcmp( what, "SETWORKINGSERVER" ))
		m_iWorking = IntOf( gui, second ) + IntOf( gui, third );
	else if( !strcmp( what, "SELECTSERVER" ))
		m_iSelected = m_iWorking;
	else if( !strcmp( what, "TOGGLEFAVORITE" ))
	{
		if( m_iWorking >= 0 && m_iWorking < m_Favorites.Count( ))
			m_Favorites[m_iWorking] = !m_Favorites[m_iWorking];
	}
	else if( !strcmp( what, "ADDIP" ))
	{
		gbx_server_t server;
		char buffer[128];

		server.address = gui.Text( second, buffer, sizeof( buffer ));
		server.players = server.maxPlayers = server.ping = 0;
		server.password = server.dedicated = false;

		if( !server.address.IsEmpty( ))
			AddServer( server );
	}
	// INITIALIZE, SHUTDOWN, SETFILTER, SAVEFAVORITES, LOADFAVORITES and the rest are no-ops

	return true;
}

/*
=================
CGbxNightfire::SettingsFile
=================
*/
bool CGbxNightfire::SettingsFile( CGbxGui &gui, const CGbxArgs &args )
{
	const char *what = args.Argv( 0 ), *second = args.Argv( 1 );

	if( !strcmp( what, "LOAD" ) || !strcmp( what, "SAVE" ))
	{
		char path[256];
		CUtlVector<char> text;

		m_Settings.Clear();
		m_SettingsName = second;
		m_bSettingsOpen = true;
		m_bSettingsWrite = !strcmp( what, "SAVE" );
		snprintf( path, sizeof( path ), "save/%s.gui", second );

		if( !m_pGame->ReadFile( path, text ))
			return true;

		text.AddToTail( '\0' );

		// only `name = "value"` lines count
		for( char *line = text.Base(); line && *line; )
		{
			char *next = strchr( line, '\n' );

			if( next )
				*next++ = 0;

			char *equals = strstr( line, " = \"" ), *end = equals ? strrchr( equals, '"' ) : NULL;

			if( equals && end > equals + 3 )
			{
				*equals = *end = 0;
				m_Settings.Set( line, equals + 4 );
			}

			line = next;
		}
		return true;
	}

	if( !strcmp( what, "VARIABLE" ))
	{
		int variable = gui.FindVariable( second );

		if( !m_bSettingsOpen || variable == CGbxGui::NONE )
			return true;

		if( !m_bSettingsWrite )
		{
			if( m_Settings.Has( second ))
				gui.SetString( variable, m_Settings.Get( second ));
		}
		else if( gui.IsString( variable ))
			m_Settings.Set( second, gui.GetString( variable ));
		else
		{
			char value[64];

			snprintf( value, sizeof( value ), "%f", gui.GetFloat( variable ));
			m_Settings.Set( second, value );
		}
		return true;
	}

	if( !strcmp( what, "CLOSE" ))
	{
		if( m_bSettingsOpen && m_bSettingsWrite )
		{
			CUtlString text( "VARIABLES\n{\n" );
			char path[256];

			for( int i = 0; i < m_Settings.Count(); i++ )
			{
				text += m_Settings.Name( i );
				text += " = \"";
				text += m_Settings.Value( i );
				text += "\"\n";
			}

			text += "}\n\n";
			snprintf( path, sizeof( path ), "save/%s.gui", m_SettingsName.Get( ));
			m_pGame->WriteFile( path, text.Get(), text.Length( ));
		}

		m_Settings.Clear();
		m_bSettingsOpen = false;
		return true;
	}

	if( !strcmp( what, "WRITECONFIG" ))
	{
		m_pGame->Command( "host_writeconfig" );
		return true;
	}

	return false;
}

// words, "quoted strings" and commas; // comments are skipped
bool CGbxNightfire::NextToken( CUtlString &token )
{
	const char *text = m_File.Base();
	int end = m_File.Count() - 1; // without the terminating NUL

	token.Clear();

	for( ;; )
	{
		while( m_iFilePos < end && (unsigned char)text[m_iFilePos] <= ' ' )
			m_iFilePos++;

		if( m_iFilePos + 1 < end && text[m_iFilePos] == '/' && text[m_iFilePos + 1] == '/' )
		{
			while( m_iFilePos < end && text[m_iFilePos] != '\n' )
				m_iFilePos++;
			continue;
		}

		break;
	}

	if( m_iFilePos >= end )
		return false;

	int start = m_iFilePos;

	if( text[start] == '"' )
	{
		for( m_iFilePos++; m_iFilePos < end && text[m_iFilePos] != '"'; )
			m_iFilePos++;

		token.SetDirect( text + start + 1, m_iFilePos - start - 1 );

		if( m_iFilePos < end )
			m_iFilePos++;
		return true;
	}

	if( text[start] == ',' )
		m_iFilePos++;
	else
	{
		while( m_iFilePos < end && (unsigned char)text[m_iFilePos] > ' ' && text[m_iFilePos] != ',' && text[m_iFilePos] != '"' )
			m_iFilePos++;
	}

	token.SetDirect( text + start, m_iFilePos - start );
	return true;
}

/*
=================
CGbxNightfire::FileParser
=================
*/
bool CGbxNightfire::FileParser( CGbxGui &gui, const CGbxArgs &args )
{
	const char *what = args.Argv( 0 ), *second = args.Argv( 1 );

	if( !strcmp( what, "OPEN" ))
	{
		m_File.RemoveAll();
		m_iFilePos = 0;

		if( m_pGame->ReadFile( second, m_File ))
			m_File.AddToTail( '\0' );
		else
			m_File.RemoveAll();
		return true;
	}

	if( !strcmp( what, "REWIND" ) || !strcmp( what, "CLOSE" ))
	{
		m_iFilePos = 0;

		if( !strcmp( what, "CLOSE" ))
			m_File.RemoveAll();
		return true;
	}

	if( !strcmp( what, "PARSE" ))
	{
		int count = IntOf( gui, second );

		for( int i = 0; i < count && i + 2 < args.Argc() && m_File.Count() > 1; i++ )
		{
			CUtlString token;
			int variable = gui.FindVariable( args.Argv( i + 2 ));

			// wrap around: the credits loop
			if( !NextToken( token ))
			{
				m_iFilePos = 0;

				if( !NextToken( token ))
					break;
			}

			gui.SetString( variable, token.Get( ));

			// skip the commas after it
			for( ;; )
			{
				int before = m_iFilePos;

				if( !NextToken( token ) || strcmp( token.Get(), "," ))
				{
					m_iFilePos = before;
					break;
				}
			}
		}
		return true;
	}

	return false;
}

/*
=================
CGbxNightfire::Music

One track at a time, at the engine's music volume.
=================
*/
bool CGbxNightfire::Music( const CGbxArgs &args )
{
	const char *what = args.Argv( 0 );

	if( !strcmp( what, "PLAY" ) && args.Argc() > 3 )
	{
		char path[256];

		snprintf( path, sizeof( path ), "sound/music/mission/%s/%s", args.Argv( 1 ), args.Argv( 3 ));
		m_pGame->PlayMusic( path );
	}
	else if( !strcmp( what, "STOP" ) || !strcmp( what, "STOPALL" ))
		m_pGame->PlayMusic( NULL );

	return true;
}
