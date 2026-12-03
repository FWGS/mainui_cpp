/*
GbxSystem.cpp - Gearbox GUI scripts: what the PlayStation 2 does for its menus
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
#include <stdlib.h>
#include <string.h>
#include "GbxSystem.h"
#include "GbxCvars.h"

// the pause menu's quick save: PS2 name, engine name
static const char *kConsoleQuickSave = "sdjsave";
static const char *kEngineQuickSave = "quick";
static const char *kFreeEntry = "-- Unused Data --";
static const int kNumEngineKeys = 256;
static const int kMaxListRows = 16;

static void SetNumber( CGbxGui &gui, const char *variable, float value )
{
	gui.SetFloat( gui.FindVariable( variable ), value );
}

static void SetText( CGbxGui &gui, const char *variable, const char *text )
{
	gui.SetString( gui.FindVariable( variable ), text );
}

static bool CheckState( CGbxGui &gui, const char *variable, float result, const char *what, const char *value )
{
	if( !strcmp( what, "Initialize" ))
		SetNumber( gui, variable, 1.0f );
	else if( !strcmp( what, "Run" ))
		SetNumber( gui, variable, result );
	else if( !strcmp( what, "Set" ))
		SetNumber( gui, variable, (float)atof( value ));
	else
		return false;

	return true;
}

CGbxSystem::CGbxSystem() : m_pGame( NULL ), m_iDevice( DEVICE_PAD1 )
{
}

/*
=================
CGbxSystem::Action
=================
*/
bool CGbxSystem::Action( CGbxGui &gui, const char *name, const CGbxArgs &args )
{
	const char *first = args.Argv( 0 ), *second = args.Argv( 1 );

	if( !strcmp( name, "GUI_ACTION_BIND_HELPER" ))
		return BindHelper( gui, args );

	if( !strcmp( name, "GUI_ACTION_GAME_SAVE" ))
		return GameSave( gui, args );

	if( !strcmp( name, "GUI_ACTION_SYSTEM_SAVE_MANUAL_USE" ))
		return SettingsSave( gui, args );

	if( !strcmp( name, "GUI_ACTION_SYSTEM_IDENTIFY_STATE" ))
		return CheckState( gui, "SystemSaveInitializeState", 27.0f, first, second );

	if( !strcmp( name, "GUI_ACTION_ADD_ON_STATE" ))
		return CheckState( gui, "AddOnSwapState", 8.0f, first, second );

	if( !strcmp( name, "GUI_ACTION_MEMORY_SAVE" ))
	{
		if( !strcmp( first, "CreateMemorySave" ))
		{
			char line[64];

			snprintf( line, sizeof( line ), "save %s", kEngineQuickSave );
			m_pGame->Command( line );
			return true;
		}

		if( !strcmp( first, "DoesMemorySaveExist" ))
		{
			CUtlVector<gbx_save_t> saves;
			bool exists = false;

			m_pGame->ListSaves( saves );

			for( int i = 0; i < saves.Count() && !exists; i++ )
				exists = !V_stricmp( saves[i].name.Get(), kEngineQuickSave );

			SetNumber( gui, "MemorySaveExists", exists ? 1.0f : 0.0f );
			return true;
		}

		return false;
	}

	if( !strcmp( name, "GUI_ACTION_IS_DEVICE_CONNECTED" ))
	{
		// connected: pad 1 (the keyboard stands in for it), keyboard and mouse
		float value = 1.0f;

		if( !strcmp( second, "DUALSHOCK2" ))
			value = 0.0f;
		else if( !strcmp( second, "ALL_DEVICE_HASH" ))
			value = 7.0f;

		SetNumber( gui, first, value );
		return true;
	}

	// accepted no-ops; the script sets the volume cvar itself
	return !strcmp( name, "GUI_ACTION_VIBRATE" ) || !strcmp( name, "GUI_ACTION_DISPLAY_MODE" )
		|| !strcmp( name, "GUI_ACTION_SET_GAME" ) || !strcmp( name, "GUI_ACTION_MODIFY_VIEWPORT" )
		|| !strcmp( name, "GUI_ACTION_SET_VOLUME" );
}

/*
=================
CGbxSystem::Command
=================
*/
void CGbxSystem::Command( const char *line, CUtlString &out )
{
	CUtlString fixed;

	for( const char *p = line; *p; )
	{
		const char *end = strchr( p, ';' );
		int length = end ? (int)( end - p ) : (int)strlen( p );
		CUtlString part;

		part.SetDirect( p, length );
		p += length + ( end ? 1 : 0 );

		const char *text = part.Get();

		while( *text == ' ' )
			text++;

		if( !strncmp( text, "load ", 5 ))
		{
			char name[128];

			V_strncpy( name, text + 5, sizeof( name ));

			char *dot = strrchr( name, '.' );

			if( dot && !V_stricmp( dot, ".sav" ))
				*dot = 0;

			part = "load ";

			if( !V_stricmp( name, "LoadGame" ) && !m_SaveToLoad.IsEmpty( ))
				part += m_SaveToLoad.Get();
			else if( !V_stricmp( name, kConsoleQuickSave ))
				part += kEngineQuickSave;
			else
				part += name;
		}

		if( !fixed.IsEmpty( ))
			fixed += ";";
		fixed += part.Get();
	}

	CGbxCvars::Command( fixed.Get(), true, out );
}

void CGbxSystem::SetChapters( const char *text )
{
	m_Chapters.RemoveAll();

	for( const char *p = text; *p; )
	{
		const char *end = strchr( p, '\n' );
		int length = end ? (int)( end - p ) : (int)strlen( p );
		CUtlString line;

		line.SetDirect( p, length );
		p += length + ( end ? 1 : 0 );

		// c0a0   "Black Mesa Inbound"   1
		char map[64], title[128];
		int number = 0;

		if( sscanf( line.Get(), " %63s \"%127[^\"]\" %d", map, title, &number ) == 3 )
		{
			chapter_t &chapter = m_Chapters[m_Chapters.AddToTail()];

			chapter.map = map;
			chapter.title = title;
			chapter.number = number;
		}
	}
}

const CGbxSystem::chapter_t *CGbxSystem::ChapterOf( const char *map ) const
{
	for( int i = 0; i < m_Chapters.Count(); i++ )
	{
		if( !V_stricmp( m_Chapters[i].map.Get(), map ))
			return &m_Chapters[i];
	}

	return NULL;
}

void CGbxSystem::Scan( bool saving )
{
	m_Entries.RemoveAll();

	if( saving )
	{
		entry_t &free = m_Entries[m_Entries.AddToTail()];

		free.exists = false;
		free.title = kFreeEntry;
		free.chapter = 0;
	}

	CUtlVector<gbx_save_t> saves;

	m_pGame->ListSaves( saves );

	for( int i = 0; i < saves.Count(); i++ )
	{
		entry_t &entry = m_Entries[m_Entries.AddToTail()];
		const chapter_t *chapter = ChapterOf( saves[i].map.Get( ));

		// saves without a map are matched by the chapter title
		for( int k = 0; k < m_Chapters.Count() && !chapter; k++ )
		{
			if( !V_stricmp( m_Chapters[k].title.Get(), saves[i].title.Get( )))
				chapter = &m_Chapters[k];
		}

		const char *what = chapter ? chapter->title.Get() : !saves[i].title.IsEmpty() ? saves[i].title.Get() : saves[i].map.Get();
		char title[256];

		snprintf( title, sizeof( title ), "%s %s - %s", saves[i].date.Get(), saves[i].time.Get(), what );

		entry.exists = true;
		entry.name = saves[i].name;
		entry.title = title;
		entry.chapter = chapter ? chapter->number : 0;
	}
}

/*
=================
CGbxSystem::GameSave
=================
*/
bool CGbxSystem::GameSave( CGbxGui &gui, const CGbxArgs &args )
{
	const char *what = args.Argv( 0 ), *second = args.Argv( 1 );
	int index = (int)gui.Number( second, 0.0f );
	const entry_t *entry = index >= 0 && index < m_Entries.Count() ? &m_Entries[index] : NULL;

	if( !strcmp( what, "ScanLoad" ) || !strcmp( what, "ScanSave" ))
	{
		// slot 2 is empty
		if( index == 2 )
		{
			m_Entries.RemoveAll();
			SetNumber( gui, "NumSaves", 0.0f );
			SetNumber( gui, "ScanSlotState", 5.0f );
			return true;
		}

		Scan( !strcmp( what, "ScanSave" ));
		SetNumber( gui, "NumSaves", (float)m_Entries.Count( ));
		SetNumber( gui, "SpaceRequired", 0.0f );
		SetNumber( gui, "ScanSlotState", m_Entries.Count() ? 3.0f : 7.0f );
		return true;
	}

	if( !strcmp( what, "UpdateListing" ))
	{
		// entry `index` goes to row `position`
		int position = (int)gui.Number( args.Argv( 2 ), 1.0f );
		int first = index - ( position - 1 ), rows = 0;

		for( int row = 1; row <= kMaxListRows; row++ )
		{
			char name[32];
			int at = first + row - 1;

			snprintf( name, sizeof( name ), "Save%dName", row );

			int variable = gui.FindVariable( name );

			if( variable == CGbxGui::NONE )
				break;

			rows = row;
			gui.SetString( variable, at >= 0 && at < m_Entries.Count() ? m_Entries[at].title.Get() : "" );

			// never reset here, the script clears it
			if( at >= 0 && at < m_Entries.Count() && !m_Entries[at].exists )
				SetNumber( gui, "EmptySlot", (float)row );
		}

		bool more = m_Entries.Count() > rows;

		SetNumber( gui, "ChapterNumber", entry ? (float)entry->chapter : 0.0f );
		SetNumber( gui, "DrawUpArrow", more && first > 0 ? 1.0f : 0.0f );
		SetNumber( gui, "DrawDownArrow", more && first + rows < m_Entries.Count() ? 1.0f : 0.0f );
		return true;
	}

	if( !strcmp( what, "IsOverwrite" ))
		SetNumber( gui, "IsOverwrite", entry && entry->exists ? 1.0f : 0.0f );
	else if( !strcmp( what, "VerifySpace" ))
		SetNumber( gui, "IsEnoughSpace", 1.0f );
	else if( !strcmp( what, "VerifyCardPresence" ))
		SetNumber( gui, second, 1.0f );
	else if( !strcmp( what, "LoadSave" ))
	{
		m_SaveToLoad = entry && entry->exists ? entry->name.Get() : "";
		SetNumber( gui, "LoadSaveState", m_SaveToLoad.IsEmpty() ? 2.0f : 1.0f );
	}
	else if( !strcmp( what, "CreateSave" ))
	{
		if( !entry )
		{
			SetNumber( gui, "CreateSaveState", 2.0f );
			return true;
		}

		char line[256];

		if( entry->exists )
			snprintf( line, sizeof( line ), "save %s", entry->name.Get( ));
		else
		{
			// first free saveNNN
			int number = 0;

			for( bool taken = true; taken; number += taken )
			{
				taken = false;
				snprintf( line, sizeof( line ), "save%03d", number );

				for( int i = 0; i < m_Entries.Count() && !taken; i++ )
					taken = m_Entries[i].exists && !V_stricmp( m_Entries[i].name.Get(), line );
			}

			snprintf( line, sizeof( line ), "save save%03d", number );
		}

		m_pGame->Command( line );
		SetNumber( gui, "CreateSaveState", 1.0f );
	}
	else if( !strcmp( what, "DeleteSave" ))
	{
		if( entry && entry->exists )
		{
			char line[256];

			snprintf( line, sizeof( line ), "killsave %s", entry->name.Get( ));
			m_pGame->Command( line );
			m_Entries.Remove( index );
			SetNumber( gui, "DeleteSaveState", 3.0f );
		}
		else
			SetNumber( gui, "DeleteSaveState", 4.0f );
	}
	else if( !strcmp( what, "FormatCard" ))
		SetNumber( gui, "FormatCardState", 3.0f );
	else if( !strcmp( what, "InitializeCheck" ))
		SetNumber( gui, "GameSaveCheckState", 1.0f );
	else if( !strcmp( what, "RunCheck" ))
		SetNumber( gui, "GameSaveCheckState", 8.0f );
	else if( !strcmp( what, "UpdateCardAvailability" ))
	{
		SetNumber( gui, "Slot1Available", 1.0f );
		SetNumber( gui, "Slot2Available", 0.0f );
	}
	else if( !strcmp( what, "Initialize" ) || !strcmp( what, "Shutdown" ))
		m_Entries.RemoveAll();
	else if( strcmp( what, "SetGameName" ) && strcmp( what, "SaveToMemFS" ) && strcmp( what, "DeleteMemFSSave" ))
		return false;

	return true;
}

/*
=================
CGbxSystem::SettingsSave
=================
*/
bool CGbxSystem::SettingsSave( CGbxGui &gui, const CGbxArgs &args )
{
	const char *what = args.Argv( 0 );

	if( !strcmp( what, "MarkStartingSettings" ))
		return true;

	if( !strcmp( what, "HaveSettingsChanged" ))
		SetNumber( gui, "Options_HaveSettingsChanged", 0.0f );
	else if( !strcmp( what, "Scan" ))
		SetNumber( gui, "LoadSettings_ScanSlotState", 5.0f );
	else if( !strcmp( what, "SaveScan" ))
		SetNumber( gui, "SaveSettings_ScanSlotState", 11.0f );
	else if( !strcmp( what, "VerifyCardPresence" ))
		SetNumber( gui, args.Argv( 2 ), 1.0f );
	else
		return false;

	return true;
}

int CGbxSystem::DeviceOfKey( int key )
{
	if( key <= 0 )
		return 0;
	if( key < 200 )
		return DEVICE_KEYBOARD;
	if( key < 210 )
		return DEVICE_MOUSE;
	if( key < 300 )
		return DEVICE_PAD1;
	return DEVICE_PAD2;
}

CGbxSystem::keyrep_t *CGbxSystem::RepOf( int key )
{
	for( int i = 0; i < m_KeyReps.Count(); i++ )
	{
		if( m_KeyReps[i].key == key )
			return &m_KeyReps[i];
	}

	return NULL;
}

// "<Name>Number" is the variable of binding <Name> of the current device
CGbxSystem::binding_t *CGbxSystem::BindingOfVariable( const char *variable )
{
	int length = (int)strlen( variable ) - (int)strlen( "Number" );

	if( length <= 0 || strcmp( variable + length, "Number" ))
		return NULL;

	for( int i = 0; i < m_Bindings.Count(); i++ )
	{
		binding_t &binding = m_Bindings[i];

		if( binding.device == m_iDevice && (int)binding.name.Length() == length && !strncmp( binding.name.Get(), variable, length ))
			return &binding;
	}

	return NULL;
}

// console number of the device's key bound to the binding's command in the engine, -1 if none
int CGbxSystem::EngineKeyOf( const binding_t &binding ) const
{
	CUtlString command;
	int player;

	if( !CGbxCvars::Binding( binding.command.Get(), command, player ) || player != ( binding.device == DEVICE_PAD2 ? 1 : 0 ))
		return -1;

	for( int key = 1; key < kNumEngineKeys; key++ )
	{
		int console = CGbxKeys::EngineToConsole( key );

		if( console && DeviceOfKey( console ) == binding.device && !V_stricmp( m_pGame->KeyBinding( key ), command.Get( )))
			return console;
	}

	return -1;
}

void CGbxSystem::UnbindInEngine( const binding_t &binding )
{
	CUtlString command;
	int player;

	if( !CGbxCvars::Binding( binding.command.Get(), command, player ))
		return;

	for( int key = 1; key < kNumEngineKeys; key++ )
	{
		if( DeviceOfKey( CGbxKeys::EngineToConsole( key )) == binding.device && !V_stricmp( m_pGame->KeyBinding( key ), command.Get( )))
			m_pGame->KeyBind( key, "" );
	}
}

/*
=================
CGbxSystem::BindHelper
=================
*/
bool CGbxSystem::BindHelper( CGbxGui &gui, const CGbxArgs &args )
{
	const char *what = args.Argv( 0 ), *second = args.Argv( 1 ), *third = args.Argv( 2 );

	if( !strcmp( what, "KEYBOARD_MODE" ))
		m_iDevice = DEVICE_KEYBOARD;
	else if( !strcmp( what, "MOUSE_MODE" ))
		m_iDevice = DEVICE_MOUSE;
	else if( !strcmp( what, "CONTROLLER1_MODE" ))
		m_iDevice = DEVICE_PAD1;
	else if( !strcmp( what, "CONTROLLER2_MODE" ))
		m_iDevice = DEVICE_PAD2;
	else if( !strcmp( what, "KEY_REP" ))
	{
		int key = atoi( second );
		keyrep_t *rep = RepOf( key );

		if( !rep )
		{
			rep = &m_KeyReps[m_KeyReps.AddToTail()];
			rep->key = key;
			rep->devices = 0;
		}

		rep->devices |= m_iDevice;
		rep->text = third;

		// key names are shown in capitals, single characters as given
		if( rep->text.Length() > 1 )
		{
			char *text = rep->text.Access();

			for( int i = 0; text[i]; i++ )
			{
				if( text[i] >= 'a' && text[i] <= 'z' )
					text[i] -= 'a' - 'A';
			}
		}
	}
	else if( !strcmp( what, "PRESET" ))
	{
		binding_t *binding = NULL;

		for( int i = 0; i < m_Bindings.Count() && !binding; i++ )
		{
			if( m_Bindings[i].device == m_iDevice && !strcmp( m_Bindings[i].name.Get(), second ))
				binding = &m_Bindings[i];
		}

		if( !binding )
			binding = &m_Bindings[m_Bindings.AddToTail()];

		binding->device = m_iDevice;
		binding->name = second;
		binding->command = third;

		for( int i = 0; i < NUM_LAYOUTS; i++ )
			binding->keys[i] = atoi( args.Argv( 3 + i ));
	}
	else if( !strcmp( what, "UPDATE_CUSTOM_BINDS" ))
	{
		for( int i = 0; i < m_Bindings.Count(); i++ )
		{
			binding_t &binding = m_Bindings[i];

			if( binding.device != m_iDevice )
				continue;

			if( !strcmp( binding.command.Get(), "TITS" ))
				binding.keys[CUSTOM] = (int)gui.GetFloat( gui.FindVariable( "TitsConfigNumber" ));
			else
				binding.keys[CUSTOM] = EngineKeyOf( binding );
		}
	}
	else if( !strcmp( what, "FIND_PRESET" ))
	{
		int found = CUSTOM;

		for( int layout = 0; layout < CUSTOM && found == CUSTOM; layout++ )
		{
			bool same = true, any = false;

			for( int i = 0; i < m_Bindings.Count() && same; i++ )
			{
				const binding_t &binding = m_Bindings[i];

				if( binding.device != m_iDevice )
					continue;

				// 0 and -1 both mean no key
				int a = binding.keys[layout] > 0 ? binding.keys[layout] : 0, b = binding.keys[CUSTOM] > 0 ? binding.keys[CUSTOM] : 0;

				any = true;
				same = a == b || !strcmp( binding.command.Get(), "TITS" );
			}

			if( same && any )
				found = layout;
		}

		SetNumber( gui, second, (float)found );
	}
	else if( !strcmp( what, "APPLY_PRESET" ))
	{
		int layout = (int)gui.Number( second, 0.0f );

		if( layout < 0 || layout >= NUM_LAYOUTS )
			return true;

		for( int i = 0; i < m_Bindings.Count(); i++ )
		{
			if( m_Bindings[i].device != m_iDevice )
				continue;

			char variable[160];

			snprintf( variable, sizeof( variable ), "%sNumber", m_Bindings[i].name.Get( ));
			SetNumber( gui, variable, (float)( m_Bindings[i].keys[layout] > 0 || !strcmp( m_Bindings[i].command.Get(), "TITS" ) ? m_Bindings[i].keys[layout] : 0 ));
		}
	}
	else if( !strcmp( what, "TRANSLATE_GLYPHS" ))
	{
		for( int i = 0; i < m_Bindings.Count(); i++ )
		{
			if( m_Bindings[i].device != m_iDevice )
				continue;

			char variable[160];

			snprintf( variable, sizeof( variable ), "%sNumber", m_Bindings[i].name.Get( ));

			const keyrep_t *rep = RepOf( (int)gui.GetFloat( gui.FindVariable( variable )));
			CUtlString text( "= " );

			if( rep )
				text += rep->text.Get();

			snprintf( variable, sizeof( variable ), "%sGraphic", m_Bindings[i].name.Get( ));
			SetText( gui, variable, text.Get( ));
		}
	}
	else if( !strcmp( what, "IN_KEY_RANGE_VALID" ))
	{
		const keyrep_t *rep = RepOf( (int)gui.GetFloat( gui.FindVariable( "IN_KEY_NUMBER" )));

		SetNumber( gui, second, rep && ( rep->devices & m_iDevice ) ? 1.0f : 0.0f );
	}
	else if( !strcmp( what, "UPDATE_BIND" ))
	{
		binding_t *binding = BindingOfVariable( second );
		int key = (int)gui.Number( third, 0.0f );

		if( !binding )
			return true;

		// a key of the other pad counts as the same button of this one, a capital as its lowercase letter
		if( m_iDevice == DEVICE_PAD1 && key >= 310 && key <= 335 )
			key -= 100;
		else if( m_iDevice == DEVICE_PAD2 && key >= 210 && key <= 235 )
			key += 100;
		else if( m_iDevice == DEVICE_KEYBOARD && key >= 'A' && key <= 'Z' )
			key += 'a' - 'A';

		int old = (int)gui.GetFloat( gui.FindVariable( second ));

		// the binding that had this key gets the old one
		for( int i = 0; i < m_Bindings.Count(); i++ )
		{
			binding_t &other = m_Bindings[i];

			if( other.device != m_iDevice || &other == binding )
				continue;

			char variable[160];

			snprintf( variable, sizeof( variable ), "%sNumber", other.name.Get( ));

			if( (int)gui.GetFloat( gui.FindVariable( variable )) == key )
			{
				other.keys[CUSTOM] = old;
				SetNumber( gui, variable, (float)old );
			}
		}

		binding->keys[CUSTOM] = key;
		SetNumber( gui, second, (float)key );
	}
	else if( !strcmp( what, "UNBIND_ACTION" ))
	{
		binding_t *binding = BindingOfVariable( second );

		if( binding )
		{
			UnbindInEngine( *binding );
			binding->keys[CUSTOM] = 0;
		}

		SetNumber( gui, second, 0.0f );
	}
	else if( !strcmp( what, "BIND_TITS" ))
	{
		for( int i = 0; i < m_Bindings.Count(); i++ )
		{
			if( m_Bindings[i].device == m_iDevice && !strcmp( m_Bindings[i].command.Get(), "TITS" ))
				m_Bindings[i].keys[CUSTOM] = (int)gui.Number( second, 0.0f );
		}
	}
	else if( !strcmp( what, "SAVE_SETTINGS" ))
	{
		for( int i = 0; i < m_Bindings.Count(); i++ )
		{
			if( m_Bindings[i].device == m_iDevice && strcmp( m_Bindings[i].command.Get(), "TITS" ))
				UnbindInEngine( m_Bindings[i] );
		}

		for( int i = 0; i < m_Bindings.Count(); i++ )
		{
			const binding_t &binding = m_Bindings[i];

			if( binding.device != m_iDevice || !strcmp( binding.command.Get(), "TITS" ))
				continue;

			char variable[160];

			snprintf( variable, sizeof( variable ), "%sNumber", binding.name.Get( ));

			int key = CGbxKeys::ConsoleToEngine( (int)gui.GetFloat( gui.FindVariable( variable )));
			CUtlString command;
			int player;

			// pad 2 commands have no engine keys
			if( key && CGbxCvars::Binding( binding.command.Get(), command, player ) && !player )
				m_pGame->KeyBind( key, command.Get( ));
		}
	}
	else
		return false;

	return true;
}
