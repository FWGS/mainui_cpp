/*
GbxFrontend.cpp -- the menus of Gearbox's console games, drawn from their GUI scripts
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
#if MAINUI_GBX_MENU_INTERPRETER
#include "Framework.h"
#include "keydefs.h"
#include "const.h"
#include "GbxManager.h"
#include "GbxSystem.h"
#include "GbxNightfire.h"
#include "GbxCvars.h"

// Half-Life PS2; the chapter list names saved games
#define GBX_CONSOLE_SCRIPT     "gui/guidef.txt"
#define GBX_CONSOLE_PAUSE      "gui/pausegui.txt"
#define GBX_CONSOLE_PAUSE_MANY "gui/dmpause.txt"
#define GBX_CONSOLE_CHAPTERS   "gui/maptochapter.txt"

// NightFire
#define GBX_NIGHTFIRE_SCRIPT      "gui/Scripts/Mainmenu/Nightfire.txt"
#define GBX_NIGHTFIRE_ESCAPE      "gui/Scripts/Escapemenu/menu.txt"
#define GBX_NIGHTFIRE_ESCAPE_MANY "gui/Scripts/Escapemenu/mpmenu.txt"

// GBX_CVAR_KEPT values the engine has no cvar for
#define GBX_KEPT_FILE "gbxgui.cfg"

static bool LoadEngineFile( const char *path, CUtlVector<char> &out )
{
	int length = 0;
	byte *data = EngFuncs::COM_LoadFile( path, &length );

	if( !data )
		return false;

	out.AddMultipleToTail( length, (const char *)data );
	EngFuncs::COM_FreeFile( data );
	return true;
}

class CGbxEngineHost : public IGbxScriptHost
{
public:
	bool LoadFile( const char *path, CUtlVector<char> &out ) override
	{
		return LoadEngineFile( path, out );
	}

	void Diagnostic( gbx_severity_t severity, const char *file, int line, const char *message ) override
	{
		// the shipped scripts are full of harmless oddities: warnings are for developers
		if( severity == GBX_ERROR )
			Con_Printf( "^1Error:^7 %s:%d: %s\n", file, line, message );
		else
			Con_DPrintf( "^3Warning:^7 %s:%d: %s\n", file, line, message );
	}
};

class CGbxEngineDevice : public IGbxDevice
{
public:
	int LoadImage( const char *path, int &width, int &height ) override
	{
		if( !EngFuncs::FileExists( path ))
			return 0;

		HIMAGE image = EngFuncs::PIC_Load( path );

		if( !image )
			return 0;

		width = EngFuncs::PIC_Width( image );
		height = EngFuncs::PIC_Height( image );
		return image;
	}

	void DrawImage( int image, int x, int y, int w, int h, const int texels[4], const unsigned char rgba[4], gbx_blend_t blend ) override
	{
		wrect_t rect;

		rect.left = texels[0];
		rect.top = texels[1];
		rect.right = texels[2];
		rect.bottom = texels[3];

		EngFuncs::PIC_Set( image, rgba[0], rgba[1], rgba[2], rgba[3] );

		if( blend == GBX_BLEND_ADD )
			EngFuncs::PIC_DrawAdditive( x, y, w, h, &rect );
		else
			EngFuncs::PIC_DrawTrans( x, y, w, h, &rect );
	}

	bool DrawImageTurned( int image, int x, int y, int w, int h, const int texels[4], const unsigned char rgba[4], gbx_blend_t blend, float degrees ) override
	{
		triangleapi_t *tri = EngFuncs::TriAPI();
		int width = EngFuncs::PIC_Width( image ), height = EngFuncs::PIC_Height( image );

		if( !tri || width <= 0 || height <= 0 )
			return false;

		// before PIC_Bind: the software renderer picks how to draw when the picture is bound
		tri->RenderMode( blend == GBX_BLEND_ADD ? kRenderTransAdd : kRenderTransAlpha );

		if( !EngFuncs::PIC_Bind( image ))
			return false;

		float angle = degrees * (float)M_PI / 180.0f, c = cosf( angle ), s = sinf( angle );
		float halfW = w * 0.5f, halfH = h * 0.5f, middleX = x + halfW, middleY = y + halfH;
		const float corners[4][2] = { { -halfW, -halfH }, { halfW, -halfH }, { halfW, halfH }, { -halfW, halfH } };
		const float u[4] = { (float)texels[0], (float)texels[2], (float)texels[2], (float)texels[0] };
		const float v[4] = { (float)texels[1], (float)texels[1], (float)texels[3], (float)texels[3] };
		float alpha = rgba[3] / 255.0f;

		// as PIC_Set does, for window fades
		if( uiStatic.enableAlphaFactor )
			alpha *= uiStatic.alphaFactor;

		tri->Color4f( rgba[0] / 255.0f, rgba[1] / 255.0f, rgba[2] / 255.0f, alpha );
		tri->Begin( TRI_QUADS );

		for( int i = 0; i < 4; i++ )
		{
			float px, py;

			GbxTurnCorner( c, s, corners[i][0], corners[i][1], px, py );
			tri->TexCoord2f( u[i] / width, v[i] / height );
			tri->Vertex3f( middleX + px, middleY + py, 0.0f );
		}

		tri->End();
		return true;
	}

	void FillRect( int x, int y, int w, int h, const unsigned char rgba[4] ) override
	{
		EngFuncs::FillRGBA( x, y, w, h, rgba[0], rgba[1], rgba[2], rgba[3] );
	}

	void SetClip( int x, int y, int w, int h ) override
	{
		EngFuncs::PIC_EnableScissor( x, y, w, h );
	}

	void ClearClip() override
	{
		EngFuncs::PIC_DisableScissor();
	}
};

/*
The engine can't tell a missing cvar from an empty one. GBX_CVAR_KEPT values it
has no cvar for are kept in GBX_KEPT_FILE and handed over once it has one: mp_ cvars
come with the game library, which is loaded for the first game.
*/
class CGbxEngineGame : public IGbxGame
{
public:
	CGbxEngineGame() : m_bLoaded( false ) { }

	void Command( const char *text ) override
	{
		EngFuncs::ClientCmdF( false, "%s\n", text );
	}

	bool CvarExists( const char *name ) override
	{
		return InEngine( name ) || CGbxCvars::IsKept( name );
	}

	const char *CvarString( const char *name ) override
	{
		const char *value = EngFuncs::GetCvarString( name );

		if( value[0] )
			return value;

		Load();
		return m_Kept.Get( name );
	}

	void CvarSet( const char *name, const char *value ) override
	{
		if( InEngine( name ))
		{
			EngFuncs::CvarSetString( name, value );
			return;
		}

		if( CGbxCvars::IsKept( name ))
		{
			Load();
			m_Kept.Set( name, value );
		}
	}

	const char *KeyName( int key ) override
	{
		const char *name = EngFuncs::KeynumToString( key );

		return name ? name : "";
	}

	const char *KeyBinding( int key ) override
	{
		const char *binding = EngFuncs::KEY_GetBinding( key );

		return binding ? binding : "";
	}

	void KeyBind( int key, const char *command ) override
	{
		EngFuncs::KEY_SetBinding( key, command );
	}

	void FindFiles( const char *pattern, CUtlVector<CUtlString> &out ) override
	{
		int count = 0;
		char **files = EngFuncs::GetFilesList( pattern, &count, false );

		for( int i = 0; i < count; i++ )
			out[out.AddToTail()] = files[i];
	}

	bool ReadFile( const char *path, CUtlVector<char> &out ) override
	{
		return LoadEngineFile( path, out );
	}

	bool WriteFile( const char *path, const char *data, int length ) override
	{
		return EngFuncs::COM_SaveFile( path, data, length ) != 0;
	}

	void ListSaves( CUtlVector<gbx_save_t> &out ) override
	{
		int count = 0;
		char **files = EngFuncs::GetFilesList( "save/*.sav", &count, true );

		qsort( files, count, sizeof( *files ), CompareSaves );

		for( int i = 0; i < count; i++ )
		{
			char comment[256], name[CS_SIZE];

			if( !EngFuncs::GetSaveComment( files[i], comment ))
				continue;

			gbx_save_t &save = out[out.AddToTail()];
			const char *title = comment, *bracket;

			// without the kind of save: [autosave]Title
			if( comment[0] == '[' && ( bracket = strchr( comment, ']' )))
				title = bracket + 1;

			comment[CS_SIZE - 1] = comment[CS_SIZE + CS_TIME - 1] = comment[CS_SIZE + CS_TIME * 2 - 1] = 0;
			COM_FileBase( files[i], name, sizeof( name ));
			save.name = name;
			save.title = title;
			save.time = comment + CS_SIZE;
			save.date = comment + CS_SIZE + CS_TIME;
		}
	}

	bool InGame() override
	{
		return CL_IsActive();
	}

	int MaxPlayers() override
	{
		return (int)EngFuncs::GetCvarFloat( "maxplayers" );
	}

	const char *VideoMode( int index ) override
	{
		return index >= 0 ? EngFuncs::GetModeString( index ) : NULL;
	}

	void PlayMusic( const char *track ) override
	{
		if( track && EngFuncs::FileExists( track ))
			EngFuncs::PlayBackgroundTrack( track, track );
		else
			EngFuncs::StopBackgroundTrack();
	}

	void RequestServers( bool local ) override
	{
		EngFuncs::ClientCmd( false, local ? "localservers\n" : "internetservers\n" );
	}

	// kept values go to the engine once it has the cvar
	void HandOver()
	{
		for( int i = m_Kept.Count() - 1; i >= 0; i-- )
		{
			if( EngFuncs::GetCvarString( m_Kept.Name( i ))[0] )
			{
				CUtlString name( m_Kept.Name( i ));

				EngFuncs::CvarSetString( name.Get(), m_Kept.Value( i ));
				m_Kept.Remove( name.Get( ));
			}
		}
	}

	void SetKept( const char *name, const char *value )
	{
		Load();
		m_Kept.Set( name, value );
	}

	void Save()
	{
		if( !m_bLoaded || !m_Kept.Changed( ))
			return;

		CUtlString text;

		m_Kept.Write( text );
		EngFuncs::COM_SaveFile( GBX_KEPT_FILE, text.Get(), text.Length( ));
		m_Kept.ClearChanged();
	}

private:
	static int CompareSaves( const void *a, const void *b )
	{
		int result = 0;

		EngFuncs::CompareFileTime( *(const char *const *)b, *(const char *const *)a, &result );
		return result;
	}

	static bool InEngine( const char *name )
	{
		// GBX_CVAR_ENGINE cvars exist even when empty
		for( int i = 0; i < CGbxCvars::Count(); i++ )
		{
			const gbx_cvar_t &cvar = CGbxCvars::Get( i );

			if(( cvar.flags & GBX_CVAR_ENGINE ) && cvar.engine && !strcmp( cvar.engine, name ))
				return true;
		}

		return EngFuncs::GetCvarString( name )[0] != 0;
	}

	void Load()
	{
		if( m_bLoaded )
			return;

		m_bLoaded = true;

		CUtlVector<char> text;

		if( ReadFile( GBX_KEPT_FILE, text ))
		{
			text.AddToTail( '\0' );
			m_Kept.Parse( text.Base( ));
			m_Kept.ClearChanged();
		}
	}

	CGbxKept m_Kept;
	bool m_bLoaded;
};

// the game's scripted menu when ui_gbxgui is 1, or any script put up with menu_gbxgui
class CMenuGbxFrontend : public CMenuBaseWindow, public IGbxActions
{
public:
	CMenuGbxFrontend();

	void Draw() override;
	bool KeyDown( int key ) override;
	bool KeyUp( int key ) override;
	void Char( int key ) override;
	bool DrawAnimation() override { return true; } // the scripts fade their screens
	bool IsRoot() const override { return true; }
	void VidInit() override;
	void Hide() override;

	bool Action( CGbxGui &gui, const char *name, const CGbxArgs &args ) override;

	bool Open( const char *script, const char *element );
	bool Start();
	void SetByHand()
	{
		m_bByHand = true;
		m_bPaused = false;
	}

	void AddServer( netadr_t adr, const char *info );

private:
	enum { GAME_NONE = 0, GAME_CONSOLE, GAME_NIGHTFIRE };

	int Installed() const;
	void SetUp();
	bool OpenConsole( const char *script, const char *element );
	void ConsoleLine( const char *line );
	bool ConsoleKey( int key );
	bool NightfireKey( int key, bool down );
	void Viewport( int &x, int &y, int &width, int &height ) const;

	CGbxEngineHost m_Host;
	CGbxEngineDevice m_Device;
	CGbxEngineGame m_Game;
	CGbxManager m_Manager;
	CGbxSystem m_System;
	CGbxNightfire m_Nightfire;
	bool m_bSetUp;

	// GUI_ACTION_SET_FRONT_END, GUI_ACTION_SET_PAUSE_MENU
	CUtlString m_FrontEnd, m_FrontEndElement, m_PauseMenu, m_PauseElement;
	CUtlString m_Shown;    // the PS2 script that is up
	bool m_bByHand;        // put up with menu_gbxgui: Escape closes it
	bool m_bPaused;        // the menu of a game in progress
	bool m_bTyping;        // EnableTextInput state
	double m_flEmptySince; // when the last GUI closed with no game running
	double m_flHandOver;   // time of the last m_Game.HandOver()
};

ADD_MENU3( menu_gbxgui, CMenuGbxFrontend, UI_GbxFrontend_Menu );

CMenuGbxFrontend::CMenuGbxFrontend() : CMenuBaseWindow( "GbxFrontend" ),
	m_bSetUp( false ), m_bByHand( false ), m_bPaused( false ), m_bTyping( false ), m_flEmptySince( 0.0 ), m_flHandOver( 0.0 )
{
}

void CMenuGbxFrontend::SetUp()
{
	if( m_bSetUp )
		return;

	m_bSetUp = true;
	m_Manager.SetHost( &m_Host );
	m_Manager.SetGame( &m_Game );
	m_Manager.SetActions( this );
	m_System.SetGame( &m_Game );
	m_Nightfire.SetGame( &m_Game );

	CUtlVector<char> chapters;

	if( m_Game.ReadFile( GBX_CONSOLE_CHAPTERS, chapters ))
	{
		chapters.AddToTail( '\0' );
		m_System.SetChapters( chapters.Base( ));
	}
}

int CMenuGbxFrontend::Installed() const
{
	if( EngFuncs::FileExists( GBX_CONSOLE_SCRIPT ))
		return GAME_CONSOLE;

	return EngFuncs::FileExists( GBX_NIGHTFIRE_SCRIPT ) ? GAME_NIGHTFIRE : GAME_NONE;
}

// closes all others; element may be empty
bool CMenuGbxFrontend::Open( const char *script, const char *element )
{
	SetUp();
	m_Manager.CloseAll();
	m_Shown.Clear();

	CGbxGui *gui = m_Manager.Open( script );

	if( !gui )
	{
		Con_Printf( "menu_gbxgui: cannot use %s\n", script );
		return false;
	}

	if( element[0] )
	{
		int focus = gui->FindElement( element );

		if( focus == CGbxGui::NONE )
			Con_Printf( "menu_gbxgui: no element %s in %s, starting at the first one\n", element, script );
		else
			gui->SetFocus( focus, true );
	}

	return true;
}

// the PS2 files are installed with lowercase names, whatever the scripts call them
bool CMenuGbxFrontend::OpenConsole( const char *script, const char *element )
{
	CUtlString path( script );

	path.ToLower();

	if( !Open( path.Get(), element ))
		return false;

	m_Shown = path;
	return true;
}

// the front end, or the pause menu in a game; false if the game has no scripts or ui_gbxgui is 0
bool CMenuGbxFrontend::Start()
{
	int game = Installed();

	if( game == GAME_NONE || !EngFuncs::GetCvarFloat( "ui_gbxgui" ))
		return false;

	bool playing = CL_IsActive();
	bool many = EngFuncs::GetCvarFloat( "maxplayers" ) > 1.0f;

	SetUp();
	m_bByHand = false;

	if( game == GAME_CONSOLE )
	{
		CUtlString script, element;

		if( playing )
		{
			script = !m_PauseMenu.IsEmpty() ? m_PauseMenu.Get() : many ? GBX_CONSOLE_PAUSE_MANY : GBX_CONSOLE_PAUSE;
			element = m_PauseElement;
			m_Game.SetKept( "WhichPlayerPaused", "1" ); // always the first player
		}
		else
		{
			script = !m_FrontEnd.IsEmpty() ? m_FrontEnd.Get() : GBX_CONSOLE_SCRIPT;
			element = m_FrontEndElement;
		}

		// the front end goes on where it was left, a pause menu starts anew
		bool same = !playing && !m_bPaused && m_Manager.NumVisible() > 0 && !V_stricmp( m_Shown.Get(), script.Get( ));

		if( !same && !OpenConsole( script.Get(), element.Get( )))
			return false;
	}
	else
	{
		const char *script = !playing ? GBX_NIGHTFIRE_SCRIPT : many ? GBX_NIGHTFIRE_ESCAPE_MANY : GBX_NIGHTFIRE_ESCAPE;
		CGbxGui *top = m_Manager.Top();

		// the main menu stays as it was, with its dialogs
		if( playing || m_bPaused || !top || !m_Manager.Find( script ))
		{
			if( !Open( script, "" ))
				return false;

			if( playing && many )
			{
				m_Manager.Top()->SetVariable( "mpmenu_server", EngFuncs::GetCvarFloat( "host_serverstate" ) ? "1" : "0" );
				m_Manager.Top()->SetVariable( "mpmenu_teamplay", EngFuncs::GetCvarFloat( "mp_teamplay" ) ? "1" : "0" );
			}
		}
	}

	m_bPaused = playing;

	if( !IsVisible( ))
		Show();

	return true;
}

void CMenuGbxFrontend::VidInit()
{
	// textures are lost with the video mode
	m_Manager.ForgetImages();
	CMenuBaseWindow::VidInit();
}

void CMenuGbxFrontend::Hide()
{
	if( m_bTyping )
	{
		EngFuncs::EnableTextInput( false );
		m_bTyping = false;
	}

	if( m_bPaused )
		m_Game.SetKept( "WhichPlayerPaused", "0" );

	m_Game.Save();
	CMenuBaseWindow::Hide();
}

// the largest 4:3 rectangle, centred
void CMenuGbxFrontend::Viewport( int &x, int &y, int &width, int &height ) const
{
	height = ScreenHeight;
	width = height * 4 / 3;

	if( width > ScreenWidth )
	{
		width = ScreenWidth;
		height = width * 3 / 4;
	}

	x = ( ScreenWidth - width ) / 2;
	y = ( ScreenHeight - height ) / 2;
}

void CMenuGbxFrontend::Draw()
{
	int x, y, width, height;

	Viewport( x, y, width, height );
	EngFuncs::FillRGBA( 0, 0, ScreenWidth, ScreenHeight, 0, 0, 0, 255 );

	if( gpGlobals->time - m_flHandOver > 1.0 || gpGlobals->time < m_flHandOver )
	{
		m_Game.HandOver();
		m_flHandOver = gpGlobals->time;
	}

	if( m_Manager.AnyFlag( GBX_FLAG_USE_CURSOR ) && width > 0 && height > 0 )
		m_Manager.SetPointer(( uiStatic.cursorX - x ) * m_Manager.VirtualWidth() / width, ( uiStatic.cursorY - y ) * m_Manager.VirtualHeight() / height );

	// GUI_ACTION_REFRESH: open the script again once it has exited
	CGbxGui *top = m_Manager.Top();
	CUtlString again;

	if( top && top->IsExiting() && top->WantsRefresh( ))
		again = top->Script();

	m_Manager.Frame( gpGlobals->time );

	if( !again.IsEmpty() && !m_Manager.NumVisible( ))
		m_Manager.Open( again.Get( ));

	m_Manager.Draw( &m_Device, x, y, width, height );

	// turned pictures are not clipped: the bars go over them
	if( x > 0 )
	{
		EngFuncs::FillRGBA( 0, 0, x, ScreenHeight, 0, 0, 0, 255 );
		EngFuncs::FillRGBA( x + width, 0, ScreenWidth - x - width, ScreenHeight, 0, 0, 0, 255 );
	}

	if( y > 0 )
	{
		EngFuncs::FillRGBA( 0, 0, ScreenWidth, y, 0, 0, 0, 255 );
		EngFuncs::FillRGBA( 0, y + height, ScreenWidth, ScreenHeight - y - height, 0, 0, 0, 255 );
	}

	// the engine may bring up an on-screen keyboard
	if( m_Manager.IsEditing() != m_bTyping )
	{
		m_bTyping = m_Manager.IsEditing();
		EngFuncs::EnableTextInput( m_bTyping );
	}

	if( m_Manager.NumVisible( ))
	{
		m_flEmptySince = 0.0;
		return;
	}

	// All GUIs closed. In a game, back to it; else the script probably started one: if none
	// comes in a few seconds, or the script was put up by hand, start the menu over
	if( CL_IsActive( ))
	{
		if( IsVisible( ))
			Hide();
		return;
	}

	if( m_flEmptySince == 0.0 )
		m_flEmptySince = gpGlobals->time;

	if( m_bByHand || gpGlobals->time - m_flEmptySince > 3.0 )
	{
		m_flEmptySince = 0.0;

		if( !Start() && IsVisible( ))
			Hide();
	}
}

// GUI_ACTION_APP_STRING; `escape` goes to the front end script
void CMenuGbxFrontend::ConsoleLine( const char *line )
{
	bool frontEnd = false;

	for( const char *p = line; *p && !frontEnd; )
	{
		while( *p == ' ' || *p == ';' )
			p++;

		frontEnd = !strncmp( p, "escape", 6 ) && ( !p[6] || p[6] == ';' || p[6] == ' ' );

		while( *p && *p != ';' )
			p++;
	}

	CUtlString out;

	m_System.Command( line, out );

	if( !out.IsEmpty( ))
		EngFuncs::ClientCmdF( false, "%s\n", out.Get( ));

	if( frontEnd && !m_FrontEnd.IsEmpty( ))
	{
		CUtlString script( m_FrontEnd ), element( m_FrontEndElement );

		OpenConsole( script.Get(), element.Get( ));
	}
}

bool CMenuGbxFrontend::Action( CGbxGui &gui, const char *name, const CGbxArgs &args )
{
	const char *first = args.Argv( 0 );
	char path[256];

	if( !strcmp( name, "GUI_ACTION_PLAY_SOUND" ))
	{
		// select.vag 1.0: the volume is not used
		gui.AssetPath( first, ".wav", path, sizeof( path ));
		EngFuncs::PlayLocalSound( path );
		return true;
	}

	if( !strcmp( name, "GUI_ACTION_BOND_SOUND" ))
	{
		EngFuncs::PlayLocalSound( first ); // relative to sound/
		return true;
	}

	if( !strcmp( name, "GUI_ACTION_APP_STRING" ))
	{
		ConsoleLine( first );
		return true;
	}

	bool frontEnd = !strcmp( name, "GUI_ACTION_SET_FRONT_END" );

	if( frontEnd || !strcmp( name, "GUI_ACTION_SET_PAUSE_MENU" ))
	{
		// archive script [element]; all files are in one directory, the archive is not used
		gui.AssetPath( args.Argv( 1 ), NULL, path, sizeof( path ));

		if( frontEnd )
		{
			m_FrontEnd = path;
			m_FrontEndElement = args.Argv( 2 );
		}
		else
		{
			m_PauseMenu = path;
			m_PauseElement = args.Argv( 2 );
		}
		return true;
	}

	if( !strcmp( name, "GUI_ACTION_PRINTF" ))
	{
		Con_DPrintf( "%s\n", first );
		return true;
	}

	return gui.HasPointer() ? m_Nightfire.Action( gui, name, args ) : m_System.Action( gui, name, args );
}

// Enter is X, and START where X does nothing: screens differ in which one confirms
static void ButtonsOfKey( int key, const char *&first, const char *&second )
{
	first = second = NULL;

	switch( key )
	{
	case K_UPARROW:
	case K_DPAD_UP:
		first = "UP";
		break;
	case K_DOWNARROW:
	case K_DPAD_DOWN:
		first = "DOWN";
		break;
	case K_LEFTARROW:
	case K_DPAD_LEFT:
		first = "LEFT";
		break;
	case K_RIGHTARROW:
	case K_DPAD_RIGHT:
		first = "RIGHT";
		break;
	case K_ENTER:
	case K_KP_ENTER:
	case K_MOUSE1:
		first = "X";
		second = "START";
		break;
	case K_SPACE:
		first = "START";
		second = "X";
		break;
	case K_ESCAPE:
	case K_BACKSPACE:
	case K_MOUSE2:
		first = "TRIANGLE";
		break;
	case K_TAB:
		first = "SELECT";
		break;
	case K_DEL:
		first = "SQUARE";
		break;
	case K_PGUP:
		first = "LEFTSHOULDER1";
		break;
	case K_PGDN:
		first = "RIGHTSHOULDER1";
		break;
	case K_HOME:
		first = "LEFTSHOULDER2";
		break;
	case K_END:
		first = "RIGHTSHOULDER2";
		break;

	// gamepad buttons by position, not by label
	case K_A_BUTTON:
		first = "X";
		break;
	case K_B_BUTTON:
		first = "CIRCLE";
		break;
	case K_X_BUTTON:
		first = "SQUARE";
		break;
	case K_Y_BUTTON:
		first = "TRIANGLE";
		break;
	case K_L1_BUTTON:
		first = "LEFTSHOULDER1";
		break;
	case K_R1_BUTTON:
		first = "RIGHTSHOULDER1";
		break;
	case K_L2_BUTTON:
	case K_LTRIGGER:
		first = "LEFTSHOULDER2";
		break;
	case K_R2_BUTTON:
	case K_RTRIGGER:
		first = "RIGHTSHOULDER2";
		break;
	case K_LSTICK:
		first = "L3";
		break;
	case K_RSTICK:
		first = "R3";
		break;
	case K_BACK_BUTTON:
		first = "SELECT";
		break;
	case K_START_BUTTON:
		first = "START";
		break;
	}
}

// true if the script had a use for the key
bool CMenuGbxFrontend::ConsoleKey( int key )
{
	CGbxGui *gui = m_Manager.Top();

	// every key has its PS2 number in IN_KEY_NUMBER for the controls screens; one that is no button is KEY
	int number = CGbxKeys::EngineToConsole( key );
	const char *first, *second;

	ButtonsOfKey( key, first, second );

	if( gui->Key( first ? first : "KEY", 0, number ))
		return true;

	return second && gui->Key( second, 0, number );
}

bool CMenuGbxFrontend::NightfireKey( int key, bool down )
{
	// the controls screen may be waiting for a key
	m_Nightfire.KeyInput( key, down );

	if( key == K_MOUSE1 || key == K_MOUSE2 )
	{
		m_Manager.PointerButton( key == K_MOUSE2, down );
		return true;
	}

	if( !down )
		return true;

	static const struct { int key, edit; } s_Edits[] =
	{
		{ K_BACKSPACE, CGbxManager::EDIT_BACKSPACE }, { K_LEFTARROW, CGbxManager::EDIT_LEFT },
		{ K_RIGHTARROW, CGbxManager::EDIT_RIGHT }, { K_INS, CGbxManager::EDIT_INSERT },
		{ K_DEL, CGbxManager::EDIT_DELETE }, { K_HOME, CGbxManager::EDIT_HOME }, { K_END, CGbxManager::EDIT_END },
	};

	for( size_t i = 0; i < V_ARRAYSIZE( s_Edits ); i++ )
	{
		if( s_Edits[i].key == key && m_Manager.EditKey( s_Edits[i].edit ))
			return true;
	}

	switch( key )
	{
	case K_MWHEELUP:
		m_Manager.PointerWheel( 1 );
		break;
	case K_MWHEELDOWN:
		m_Manager.PointerWheel( -1 );
		break;
	case K_UPARROW:
	case K_DPAD_UP:
		m_Manager.Key( "UP", 0, 11 );
		break;
	case K_DOWNARROW:
	case K_DPAD_DOWN:
		m_Manager.Key( "DOWN", 0, 12 );
		break;
	case K_LEFTARROW:
	case K_DPAD_LEFT:
		m_Manager.Key( "LEFT", 0, 13 );
		break;
	case K_RIGHTARROW:
	case K_DPAD_RIGHT:
		m_Manager.Key( "RIGHT", 0, 14 );
		break;
	case K_ESCAPE:
	case K_B_BUTTON:
		m_Manager.Key( "CANCEL", 0, 15 );
		break;
	case K_ENTER:
	case K_KP_ENTER:
	case K_A_BUTTON:
		m_Manager.Key( "ACCEPT", 0, 16 );
		break;
	}

	return true;
}

bool CMenuGbxFrontend::KeyDown( int key )
{
	CGbxGui *top = m_Manager.Top();

	if( !top )
		return true;

	if( top->HasPointer( ))
		return NightfireKey( key, true );

	if( ConsoleKey( key ))
		return true;

	// Escape the script has no use for leaves a pause menu or a script put up by hand
	if( UI::Key::IsEscape( key ) && !top->IsLeavingScreen() && ( m_bByHand || m_bPaused ))
		Hide();

	return true;
}

bool CMenuGbxFrontend::KeyUp( int key )
{
	CGbxGui *top = m_Manager.Top();

	if( top && top->HasPointer( ))
		NightfireKey( key, false );

	return true;
}

void CMenuGbxFrontend::Char( int key )
{
	m_Manager.Char( key );
}

void CMenuGbxFrontend::AddServer( netadr_t adr, const char *info )
{
	if( !m_bSetUp )
		return;

	gbx_server_t server;

	server.address = EngFuncs::NET_AdrToString( adr );
	server.name = Info_ValueForKey( info, "host" );
	server.map = Info_ValueForKey( info, "map" );
	server.game = Info_ValueForKey( info, "gamedir" );
	server.players = atoi( Info_ValueForKey( info, "numcl" ));
	server.maxPlayers = atoi( Info_ValueForKey( info, "maxcl" ));
	server.ping = 0;
	server.password = !strcmp( Info_ValueForKey( info, "password" ), "1" );
	server.dedicated = !strcmp( Info_ValueForKey( info, "dedicated" ), "1" );
	m_Nightfire.AddServer( server );
}

/*
=================
UI_GbxFrontend_Menu

menu_gbxgui [script [element]]
=================
*/
void UI_GbxFrontend_Menu( void )
{
	// menus are created with the first video mode
	if( !menu_gbxgui )
		return;

	const char *script = EngFuncs::CmdArgv( 1 );

	if( !script[0] )
	{
		if( !menu_gbxgui->Start( ))
			Con_Printf( "menu_gbxgui: this game has no GUI scripts, or ui_gbxgui is 0\n" );
		return;
	}

	if( menu_gbxgui->Open( script, EngFuncs::CmdArgv( 2 )))
	{
		menu_gbxgui->SetByHand();

		if( !menu_gbxgui->IsVisible( ))
			menu_gbxgui->Show();
	}
}

bool UI_GbxFrontend_Start( void )
{
	return menu_gbxgui && menu_gbxgui->Start();
}

void UI_GbxFrontend_AddServer( netadr_t adr, const char *info )
{
	if( menu_gbxgui )
		menu_gbxgui->AddServer( adr, info );
}

#endif // MAINUI_GBX_MENU_INTERPRETER
