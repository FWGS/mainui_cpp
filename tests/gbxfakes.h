/*
gbxfakes.h - a script host, a game, actions and a device that record what the Gearbox GUI runtime asks of them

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
#ifndef GBXFAKES_H
#define GBXFAKES_H

#include "GbxGui.h"
#include "GbxManager.h"
#include "GbxSystem.h"
#include "GbxNightfire.h"
#include "GbxCvars.h"
#include "gbxtest.h"

typedef const char *word_t;

#define RUN( gui, action, ... ) \
	do \
	{ \
		word_t run_words[] = { __VA_ARGS__ }; \
		( gui ).Run( action, (int)V_ARRAYSIZE( run_words ), run_words ); \
	} while( 0 )

class CTestHost : public IGbxScriptHost
{
public:
	CTestHost() : m_iWarnings( 0 ), m_iErrors( 0 ) { }

	void AddFile( const char *name, const char *text )
	{
		file_t file = { name, text };
		m_Files.AddToTail( file );
	}

	bool LoadFile( const char *path, CUtlVector<char> &out ) override
	{
		for( int i = 0; i < m_Files.Count(); i++ )
		{
			if( !V_stricmp( m_Files[i].name, path ))
			{
				out.AddMultipleToTail( (int)strlen( m_Files[i].text ), m_Files[i].text );
				return true;
			}
		}

		return false;
	}

	void Diagnostic( gbx_severity_t severity, const char *file, int line, const char *message ) override
	{
		if( severity == GBX_ERROR )
			m_iErrors++;
		else
			m_iWarnings++;

		char text[768];

		snprintf( text, sizeof( text ), "%s:%d: %s: %s", file, line, severity == GBX_ERROR ? "error" : "warning", message );
		m_Log.AddMultipleToTail( (int)strlen( text ), text );
		m_Log.AddToTail( '\n' );
	}

	bool Reported( const char *text )
	{
		m_Log.AddToTail( 0 );
		bool found = strstr( m_Log.Base(), text ) != NULL;
		m_Log.Remove( m_Log.Count() - 1 );
		return found;
	}

	int TimesReported( const char *text )
	{
		int count = 0;

		m_Log.AddToTail( 0 );
		for( const char *p = m_Log.Base(); ( p = strstr( p, text )) != NULL; p++ )
			count++;
		m_Log.Remove( m_Log.Count() - 1 );
		return count;
	}

	int m_iWarnings, m_iErrors;

private:
	struct file_t
	{
		const char *name;
		const char *text;
	};

	CUtlVector<file_t> m_Files;
	CUtlVector<char> m_Log;
};

class CTestGame : public IGbxGame
{
public:
	CTestGame() : m_pHost( NULL ), m_pListener( NULL ), m_bInGame( false ), m_iMaxPlayers( 1 ), m_iRequests( 0 ), m_bLocal( false )
	{
		static const char *const s_Cvars[] = { "volume", "0.7", "MP3Volume", "1", "sensitivity", "3", "m_pitch", "0.022",
			"gamma", "2.4", "joy_yaw", "100", "joy_pitch", "100", "hostname", "Half-Life", "name", "Player", "rate", "25000",
			"skill", "1", "vid_mode", "1", "fullscreen", "1", "r_decals", "300", "look_filter", "0", "sv_lan", "0", "sv_password", "",
			"maxplayers", "1" };

		for( int i = 0; i < (int)V_ARRAYSIZE( s_Cvars ); i += 2 )
			m_Cvars.Set( s_Cvars[i], s_Cvars[i + 1] );

		m_Bindings.SetCount( 256 );
	}

	void Command( const char *text ) override
	{
		m_Commands[m_Commands.AddToTail()] = text;
	}

	bool CvarExists( const char *name ) override { return m_Cvars.Has( name ) || CGbxCvars::IsKept( name ); }
	const char *CvarString( const char *name ) override { return m_Cvars.Has( name ) ? m_Cvars.Get( name ) : m_Kept.Get( name ); }

	void CvarSet( const char *name, const char *value ) override
	{
		if( m_Cvars.Has( name ))
			m_Cvars.Set( name, value );
		else if( CGbxCvars::IsKept( name ))
			m_Kept.Set( name, value );
	}

	const char *KeyName( int ) override { return "KEY"; }
	const char *KeyBinding( int key ) override { return key > 0 && key < m_Bindings.Count() ? m_Bindings[key].Get() : ""; }

	void KeyBind( int key, const char *command ) override
	{
		if( key > 0 && key < m_Bindings.Count( ))
			m_Bindings[key] = command;
	}

	// a single '*' wildcard, enough for maps/*.bsp
	void FindFiles( const char *pattern, CUtlVector<CUtlString> &out ) override
	{
		const char *star = strchr( pattern, '*' );
		int head = star ? (int)( star - pattern ) : (int)strlen( pattern );
		const char *tail = star ? star + 1 : "";

		for( int i = 0; i < m_Files.Count(); i++ )
		{
			const char *name = m_Files[i].Get();
			int length = (int)strlen( name ), end = (int)strlen( tail );

			if( !strncmp( name, pattern, head ) && length >= head + end && !strcmp( name + length - end, tail ))
				out[out.AddToTail()] = name;
		}
	}

	bool ReadFile( const char *path, CUtlVector<char> &out ) override
	{
		if( m_Written.Has( path ))
		{
			const char *text = m_Written.Get( path );

			out.AddMultipleToTail( (int)strlen( text ), text );
			return true;
		}

		return m_pHost && m_pHost->LoadFile( path, out );
	}

	bool WriteFile( const char *path, const char *data, int length ) override
	{
		CUtlString text;

		text.SetDirect( data, length );
		m_Written.Set( path, text.Get( ));
		return true;
	}

	void ListSaves( CUtlVector<gbx_save_t> &out ) override
	{
		for( int i = 0; i < m_Saves.Count(); i++ )
			out.AddToTail( m_Saves[i] );
	}

	bool InGame() override { return m_bInGame; }
	int MaxPlayers() override { return m_iMaxPlayers; }

	const char *VideoMode( int index ) override
	{
		static const char *const s_Modes[] = { "640 x 480", "800 x 600", "1024 x 768" };

		return index >= 0 && index < (int)V_ARRAYSIZE( s_Modes ) ? s_Modes[index] : NULL;
	}

	void PlayMusic( const char *track ) override { m_Music = track ? track : ""; }

	void RequestServers( bool local ) override
	{
		m_iRequests++;
		m_bLocal = local;

		if( !m_pListener )
			return;

		gbx_server_t server;

		server.address = "10.0.0.1:27015";
		server.name = "First";
		server.map = "dm_one";
		server.game = "dm";
		server.players = 1;
		server.maxPlayers = 4;
		server.ping = 20;
		server.password = server.dedicated = false;
		m_pListener->AddServer( server );

		server.address = "10.0.0.2:27015";
		server.name = "Second";
		server.map = "ctf_two";
		server.game = "ctf";
		server.players = 3;
		server.maxPlayers = 8;
		server.ping = 120;
		server.password = true;
		m_pListener->AddServer( server );
	}

	void AddSave( const char *name, const char *title, const char *map, const char *date, const char *time )
	{
		gbx_save_t &save = m_Saves[m_Saves.AddToTail()];

		save.name = name;
		save.title = title;
		save.map = map;
		save.date = date;
		save.time = time;
	}

	int Count( const char *command ) const
	{
		int count = 0;

		for( int i = 0; i < m_Commands.Count(); i++ )
			count += m_Commands[i] == command;
		return count;
	}

	const char *Last() const { return m_Commands.Count() ? m_Commands[m_Commands.Count() - 1].Get() : ""; }

	CTestHost *m_pHost;
	CGbxNightfire *m_pListener;
	CGbxKept m_Cvars, m_Kept, m_Written;
	CUtlVector<CUtlString> m_Bindings, m_Commands, m_Files;
	CUtlVector<gbx_save_t> m_Saves;
	CUtlString m_Music;
	bool m_bInGame;
	int m_iMaxPlayers, m_iRequests;
	bool m_bLocal;
};

class CTestActions : public IGbxActions
{
public:
	CTestActions()
	{
		m_System.SetGame( &m_Game );
		m_Nightfire.SetGame( &m_Game );
		m_Game.m_pListener = &m_Nightfire;
	}

	bool Action( CGbxGui &gui, const char *name, const CGbxArgs &args ) override
	{
		CUtlString line( name );

		for( int i = 0; i < args.Argc(); i++ )
		{
			line += "|";
			line += args.Argv( i );
		}

		m_Calls[m_Calls.AddToTail()] = line.Get();

		if( !strcmp( name, "GUI_ACTION_SET_FRONT_END" ))
			m_FrontEndElement = args.Argv( 2 );

		if( !strcmp( name, "GUI_ACTION_APP_STRING" ))
		{
			CUtlString out;

			m_System.Command( args.Argv( 0 ), out );

			if( !out.IsEmpty( ))
				m_Game.Command( out.Get( ));
			return true;
		}

		if( gui.HasPointer() ? m_Nightfire.Action( gui, name, args ) : m_System.Action( gui, name, args ))
			return true;

		return !strcmp( name, "GUI_ACTION_PLAY_SOUND" ) || !strcmp( name, "GUI_ACTION_BOND_SOUND" )
			|| !strcmp( name, "GUI_ACTION_PRINTF" ) || !strcmp( name, "GUI_ACTION_SET_FRONT_END" )
			|| !strcmp( name, "GUI_ACTION_SET_PAUSE_MENU" );
	}

	int Count( const char *line ) const
	{
		int count = 0;

		for( int i = 0; i < m_Calls.Count(); i++ )
			count += m_Calls[i] == line;
		return count;
	}

	int CountNamed( const char *name ) const
	{
		int count = 0, length = (int)strlen( name );

		for( int i = 0; i < m_Calls.Count(); i++ )
			count += !strncmp( m_Calls[i].Get(), name, length ) && ( !m_Calls[i].Get()[length] || m_Calls[i].Get()[length] == '|' );
		return count;
	}

	CUtlString m_FrontEndElement;
	CUtlVector<CUtlString> m_Calls;
	CTestGame m_Game;
	CGbxSystem m_System;
	CGbxNightfire m_Nightfire;
};

struct draw_t
{
	int image;
	int x, y, w, h;
	int texels[4];
	unsigned char rgba[4];
	gbx_blend_t blend;
	int clip[4]; // x y w h, w < 0: none
	bool fill;
	float degrees;
};

class CRecorder : public IGbxDevice
{
public:
	CRecorder() : m_iLoads( 0 ), m_bTurns( false ) { NoClip(); }

	void SetSize( const char *path, int width, int height )
	{
		image_t image;

		V_strncpy( image.path, path, sizeof( image.path ));
		image.width = width;
		image.height = height;
		m_Images.AddToTail( image );
	}

	int Handle( const char *path ) const
	{
		for( int i = 0; i < m_Images.Count(); i++ )
		{
			if( !strcmp( m_Images[i].path, path ))
				return i + 1;
		}
		return 0;
	}

	int LoadImage( const char *path, int &width, int &height ) override
	{
		m_iLoads++;

		if( strstr( path, "missing" ))
			return 0;

		if( !Handle( path ))
			SetSize( path, 64, 64 );

		int handle = Handle( path );

		width = m_Images[handle - 1].width;
		height = m_Images[handle - 1].height;
		return handle;
	}

	void DrawImage( int image, int x, int y, int w, int h, const int texels[4], const unsigned char rgba[4], gbx_blend_t blend ) override
	{
		draw_t draw;

		draw.image = image;
		draw.x = x;
		draw.y = y;
		draw.w = w;
		draw.h = h;
		memcpy( draw.texels, texels, sizeof( draw.texels ));
		memcpy( draw.rgba, rgba, sizeof( draw.rgba ));
		draw.blend = blend;
		memcpy( draw.clip, m_iClip, sizeof( draw.clip ));
		draw.fill = false;
		draw.degrees = 0.0f;
		m_Draws.AddToTail( draw );
	}

	bool DrawImageTurned( int image, int x, int y, int w, int h, const int texels[4], const unsigned char rgba[4], gbx_blend_t blend, float degrees ) override
	{
		if( !m_bTurns )
			return false;

		DrawImage( image, x, y, w, h, texels, rgba, blend );
		m_Draws[m_Draws.Count() - 1].degrees = degrees;
		return true;
	}

	void FillRect( int x, int y, int w, int h, const unsigned char rgba[4] ) override
	{
		draw_t draw;

		memset( &draw, 0, sizeof( draw ));
		draw.x = x;
		draw.y = y;
		draw.w = w;
		draw.h = h;
		memcpy( draw.rgba, rgba, sizeof( draw.rgba ));
		memcpy( draw.clip, m_iClip, sizeof( draw.clip ));
		draw.fill = true;
		m_Draws.AddToTail( draw );
	}

	void SetClip( int x, int y, int w, int h ) override
	{
		m_iClip[0] = x;
		m_iClip[1] = y;
		m_iClip[2] = w;
		m_iClip[3] = h;
	}

	void ClearClip() override { NoClip(); }

	int Count( int image ) const
	{
		int count = 0;

		for( int i = 0; i < m_Draws.Count(); i++ )
			count += !m_Draws[i].fill && m_Draws[i].image == image;
		return count;
	}

	const draw_t &Nth( int image, int n ) const
	{
		static draw_t s_None;

		for( int i = 0; i < m_Draws.Count(); i++ )
		{
			if( !m_Draws[i].fill && m_Draws[i].image == image && !n-- )
				return m_Draws[i];
		}
		return s_None;
	}

	CUtlVector<draw_t> m_Draws;
	int m_iLoads;
	bool m_bTurns;

private:
	struct image_t
	{
		char path[128];
		int width, height;
	};

	void NoClip()
	{
		m_iClip[0] = m_iClip[1] = 0;
		m_iClip[2] = m_iClip[3] = -1;
	}

	CUtlVector<image_t> m_Images;
	int m_iClip[4];
};

// A is 8 wide, a blank 4, b 6; lines are 20 high
static const char kTestFont[] =
	"cellsize 10 20\r\n"
	"32 4 20 14 0\r\n"
	"65 8 20 0 0\r\n"
	"71 8 20 30 0\r\n"
	"98 6 20 8 0\r\n"
	"111 6 20 40 0\r\n";

inline float Float( CGbxGui &gui, const char *name )
{
	return gui.GetFloat( gui.FindVariable( name ));
}

inline const char *Text( CGbxGui &gui, const char *name )
{
	return gui.GetString( gui.FindVariable( name ));
}

#endif // GBXFAKES_H
