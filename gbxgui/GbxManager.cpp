/*
GbxManager.cpp - Gearbox GUI scripts: the GUIs that are up, one over the other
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
#include "GbxManager.h"
#include "GbxCvars.h"

#define MAX_ENTRY_LENGTH 255

// GUI_ACTION_MOVIE_VARIABLE states
enum
{
	MOVIE_NONE = 0,
	MOVIE_DONE = 3,
};

CGbxManager::CGbxManager() :
	m_pHost( NULL ), m_pGame( NULL ), m_pActions( NULL ),
	m_flPointerX( -1.0f ), m_flPointerY( -1.0f ), m_bFadeLeft( true ),
	m_pEditGui( NULL ), m_iEditCursor( 0 ), m_bEditInsert( true ),
	m_iEditStyle( 0 ), m_iEditLength( -1 ), m_flEditMin( 0.0f ), m_flEditMax( 0.0f )
{
}

CGbxManager::~CGbxManager()
{
	while( m_All.Count( ))
		Destroy( m_All[0] );
}

void CGbxManager::SetGame( IGbxGame *game )
{
	m_pGame = game;

	for( int i = 0; i < m_All.Count(); i++ )
		m_All[i]->gui->SetGame( game );
}

CGbxManager::dialog_t *CGbxManager::Entry( const CGbxGui *gui ) const
{
	for( int i = 0; i < m_All.Count(); i++ )
	{
		if( m_All[i]->gui == gui )
			return m_All[i];
	}

	return NULL;
}

CGbxGui *CGbxManager::Find( const char *script ) const
{
	for( int i = 0; i < m_All.Count(); i++ )
	{
		if( !strcmp( m_All[i]->name.Get(), script ))
			return m_All[i]->gui;
	}

	return NULL;
}

bool CGbxManager::IsVisible( const CGbxGui *gui ) const
{
	for( int i = 0; i < m_Visible.Count(); i++ )
	{
		if( m_Visible[i]->gui == gui )
			return true;
	}

	return false;
}

const char *CGbxManager::NameOf( const CGbxGui *gui ) const
{
	dialog_t *dialog = Entry( gui );

	return dialog ? dialog->name.Get() : "";
}

bool CGbxManager::AnyFlag( int flags ) const
{
	for( int i = 0; i < m_Visible.Count(); i++ )
	{
		if( m_Visible[i]->gui->Flags() & flags )
			return true;
	}

	return false;
}

float CGbxManager::VirtualWidth() const
{
	return m_Visible.Count() ? m_Visible[0]->gui->VirtualWidth() : 640.0f;
}

float CGbxManager::VirtualHeight() const
{
	return m_Visible.Count() ? m_Visible[0]->gui->VirtualHeight() : 480.0f;
}

// as Open, without showing it
CGbxManager::dialog_t *CGbxManager::Create( const char *script )
{
	CGbxGui *old = Find( script );

	if( old && (( old->Flags() & GBX_FLAG_UNIQUE ) || !IsVisible( old )))
		return Entry( old );

	if( !m_pHost )
		return NULL;

	CGbxGui *gui = new CGbxGui;

	gui->SetActions( this );
	gui->SetGame( m_pGame );
	gui->ShareFade( &m_bFadeLeft );

	if( !gui->Load( m_pHost, script ))
	{
		delete gui;
		return NULL;
	}

	dialog_t *dialog = new dialog_t;

	dialog->gui = gui;
	dialog->name = script;
	m_All.AddToHead( dialog );

	// lets a dialog it opens refer back to it
	gui->SetVariable( "THIS_MENU", script );

	if( gui->NumElements() > 0 )
		gui->SetFocus( 0, true );
	else
		gui->Show( 0 );

	return dialog;
}

void CGbxManager::Show( dialog_t *dialog, bool show )
{
	int index = m_Visible.Find( dialog );
	bool was = index != m_Visible.InvalidIndex();

	if( was )
		m_Visible.Remove( index );

	if( show )
	{
		// to the top, also if it was visible already
		dialog->gui->ClearExit();
		m_Visible.AddToHead( dialog );
		return;
	}

	if( !was )
		return;

	if( m_pEditGui == dialog->gui )
		EndEntry( true );

	// closed from outside: it exits as if it had left by itself
	if( !dialog->gui->IsExiting( ))
		dialog->gui->Exit();

	dialog->gui->ClearExit();
}

void CGbxManager::Destroy( dialog_t *dialog )
{
	m_Visible.FindAndRemove( dialog );
	m_All.FindAndRemove( dialog );

	if( m_pEditGui == dialog->gui )
		m_pEditGui = NULL;

	delete dialog->gui;
	delete dialog;
}

void CGbxManager::Prune()
{
	for( int i = m_All.Count() - 1; i >= 0; i-- )
	{
		dialog_t *dialog = m_All[i];

		if(( dialog->gui->Flags() & GBX_FLAG_DYNAMIC ) && m_Visible.Find( dialog ) == m_Visible.InvalidIndex( ))
			Destroy( dialog );
	}
}

CGbxGui *CGbxManager::Open( const char *script )
{
	dialog_t *dialog = Create( script );

	if( !dialog )
		return NULL;

	Show( dialog, true );
	return dialog->gui;
}

void CGbxManager::Close( const char *script )
{
	Close( Find( script ));
}

void CGbxManager::Close( CGbxGui *gui )
{
	dialog_t *dialog = Entry( gui );

	if( dialog )
		Show( dialog, false );
}

void CGbxManager::CloseAll()
{
	while( m_Visible.Count( ))
		Show( m_Visible[0], false );

	Prune();
}

void CGbxManager::Frame( double time )
{
	CUtlVector<dialog_t *> run;

	// no GUI runs actions now, so they can be destroyed
	Prune();

	// top down: hide those that exited, stop at the first BLOCK_FRAME
	for( int i = 0; i < m_Visible.Count(); )
	{
		dialog_t *dialog = m_Visible[i];

		if( dialog->gui->IsExiting( ))
		{
			Show( dialog, false );
			continue;
		}

		run.AddToTail( dialog );

		if( dialog->gui->Flags() & GBX_FLAG_BLOCK_FRAME )
			break;

		i++;
	}

	// bottom up; a frame can close GUIs but not destroy them
	for( int i = run.Count() - 1; i >= 0; i-- )
	{
		if( m_Visible.Find( run[i] ) != m_Visible.InvalidIndex( ))
			run[i]->gui->Frame( time );
	}
}

void CGbxManager::Draw( IGbxDevice *device, int x, int y, int width, int height )
{
	int last = m_Visible.Count() - 1;

	for( int i = 0; i < m_Visible.Count(); i++ )
	{
		if( m_Visible[i]->gui->Flags() & GBX_FLAG_BLOCK_FRAME )
		{
			last = i;
			break;
		}
	}

	for( int i = last; i >= 0; i-- )
		m_Visible[i]->gui->Draw( device, x, y, width, height );
}

// the topmost GUI that has a cursor draws it; one without USE_CURSOR hides it for those below
void CGbxManager::DrawCursor( IGbxDevice *device, int x, int y, int width, int height )
{
	for( int i = 0; i < m_Visible.Count(); i++ )
	{
		CGbxGui *gui = m_Visible[i]->gui;

		if( !( gui->Flags() & GBX_FLAG_USE_CURSOR ))
			return;

		// those below a BLOCK_CURSOR GUI did not get the pointer
		gui->SetPointer( m_flPointerX, m_flPointerY );

		if( gui->DrawCursor( device, x, y, width, height ))
			return;
	}
}

void CGbxManager::ForgetImages()
{
	for( int i = 0; i < m_All.Count(); i++ )
		m_All[i]->gui->ForgetImages();
}

void CGbxManager::Key( const char *name, int player, int number )
{
	CUtlVector<dialog_t *> order;

	order.AddVectorToTail( m_Visible );

	for( int i = 0; i < order.Count(); i++ )
	{
		if( m_Visible.Find( order[i] ) == m_Visible.InvalidIndex( ))
			continue;

		// before the key, which may close or destroy the GUI
		bool blocks = ( order[i]->gui->Flags() & ( GBX_FLAG_BLOCK_INPUT | GBX_FLAG_BLOCK_FRAME )) != 0;

		order[i]->gui->Key( name, player, number );

		if( blocks )
			break;
	}
}

void CGbxManager::SetPointer( float x, float y )
{
	CUtlVector<dialog_t *> order;

	m_flPointerX = x;
	m_flPointerY = y;
	order.AddVectorToTail( m_Visible );

	for( int i = 0; i < order.Count(); i++ )
	{
		if( m_Visible.Find( order[i] ) == m_Visible.InvalidIndex( ))
			continue;

		bool blocks = ( order[i]->gui->Flags() & ( GBX_FLAG_BLOCK_CURSOR | GBX_FLAG_BLOCK_FRAME )) != 0;

		order[i]->gui->SetPointer( x, y );

		if( blocks )
			break;
	}
}

void CGbxManager::PointerButton( int button, bool down )
{
	CUtlVector<dialog_t *> order;

	order.AddVectorToTail( m_Visible );

	for( int i = 0; i < order.Count(); i++ )
	{
		if( m_Visible.Find( order[i] ) == m_Visible.InvalidIndex( ))
			continue;

		bool blocks = ( order[i]->gui->Flags() & ( GBX_FLAG_BLOCK_CURSOR | GBX_FLAG_BLOCK_FRAME )) != 0;

		order[i]->gui->PointerButton( button, down );

		if( blocks )
			break;
	}
}

void CGbxManager::PointerWheel( int direction )
{
	CUtlVector<dialog_t *> order;

	order.AddVectorToTail( m_Visible );

	for( int i = 0; i < order.Count(); i++ )
	{
		if( m_Visible.Find( order[i] ) == m_Visible.InvalidIndex( ))
			continue;

		bool blocks = ( order[i]->gui->Flags() & ( GBX_FLAG_BLOCK_CURSOR | GBX_FLAG_BLOCK_FRAME )) != 0;

		order[i]->gui->PointerWheel( direction );

		if( blocks )
			break;
	}
}

bool CGbxManager::Action( CGbxGui &gui, const char *name, const CGbxArgs &args )
{
	if( !strcmp( name, "GUI_ACTION_DIALOG" ))
		return Dialog( gui, args );

	if( !strcmp( name, "GUI_ACTION_EXECUTE" ))
		return Execute( gui, args );

	if( !strcmp( name, "GUI_ACTION_SLIDER_HELPER" ))
		return Slider( gui, args );

	if( !strcmp( name, "GUI_ACTION_TEXT_ENTRY_HELPER" ))
		return TextEntry( gui, args );

	if( !strcmp( name, "GUI_ACTION_MOVIE_VARIABLE" ))
	{
		// movies don't play: one is over as soon as it starts
		int variable = gui.FindVariable( args.Argv( 0 ));
		const char *what = args.Argv( 1 );

		if( !strcmp( what, "PLAY" ) || !strcmp( what, "STOP" ))
			gui.SetFloat( variable, MOVIE_DONE );
		else if( !strcmp( what, "FREE" ))
			gui.SetFloat( variable, MOVIE_NONE );

		return true;
	}

	return m_pActions && m_pActions->Action( gui, name, args );
}

// GUI_ACTION_DIALOG OPENMENU name | CLOSEMENU name | SETVARIABLE name variable value | LOADACTION action
bool CGbxManager::Dialog( CGbxGui &gui, const CGbxArgs &args )
{
	const char *what = args.Argv( 0 );
	char buffer[64];

	// all actions are built in
	if( !strcmp( what, "LOADACTION" ))
		return true;

	// the name may be in a text variable, such as THIS_MENU
	CUtlString name( gui.Text( args.Argv( 1 ), buffer, sizeof( buffer )));

	if( !strcmp( what, "OPENMENU" ))
	{
		if( !Open( name.Get( )) && m_pHost )
			m_pHost->Diagnostic( GBX_WARNING, gui.Script(), 0, "GUI_ACTION_DIALOG OPENMENU: a script could not be opened" );
		return true;
	}

	if( !strcmp( what, "CLOSEMENU" ))
	{
		Close( name.Get( ));
		return true;
	}

	if( !strcmp( what, "SETVARIABLE" ))
	{
		// often before the dialog is opened
		dialog_t *target = Entry( Find( name.Get( )));
		CUtlString value( gui.Text( args.Argv( 3 ), buffer, sizeof( buffer )));

		if( !target )
			target = Create( name.Get( ));

		if( target )
			target->gui->SetVariable( args.Argv( 2 ), value.Get( ));
		return true;
	}

	return false;
}

// without the trailing zeros the engine prints
static void TidyNumber( const char *text, CUtlString &out )
{
	char *end;
	double value = strtod( text, &end );

	out = text;

	if( end != text && !*end && strchr( text, '.' ))
	{
		char tidy[64];

		snprintf( tidy, sizeof( tidy ), "%g", value );
		out = tidy;
	}
}

static bool IsScaled( const gbx_cvar_t *cvar )
{
	return cvar && ( cvar->scale != 1.0f || cvar->offset != 0.0f );
}

// ADD text [QUOTED], ADDLINE text [QUOTED], SETCVAR name value, GETCVAR name variable.
// ADDLINE also sends the line; text and value may name a variable
bool CGbxManager::Execute( CGbxGui &gui, const CGbxArgs &args )
{
	const char *what = args.Argv( 0 ), *second = args.Argv( 1 ), *third = args.Argv( 2 );
	char buffer[64];

	if( !strcmp( what, "ADD" ) || !strcmp( what, "ADDLINE" ))
	{
		bool quoted = !strcmp( third, "QUOTED" );

		if( quoted )
			m_Line += "\"";
		m_Line += gui.Text( second, buffer, sizeof( buffer ));
		if( quoted )
			m_Line += "\"";

		if( !strcmp( what, "ADDLINE" ))
		{
			CUtlString line;

			CGbxCvars::Command( m_Line.Get(), !gui.HasPointer(), line );
			m_Line.Clear();

			if( m_pGame && !line.IsEmpty( ))
				m_pGame->Command( line.Get( ));
		}
		return true;
	}

	bool set = !strcmp( what, "SETCVAR" );

	if( !set && strcmp( what, "GETCVAR" ))
		return false;

	const gbx_cvar_t *known = CGbxCvars::Find( second );
	const char *name = CGbxCvars::EngineName( second );

	if( !m_pGame || ( !( known && ( known->flags & GBX_CVAR_ENGINE )) && !m_pGame->CvarExists( name )))
		return true;

	int variable = gui.FindVariable( third );

	if( set )
	{
		if( variable != CGbxGui::NONE && !gui.IsString( variable ))
		{
			snprintf( buffer, sizeof( buffer ), "%g", CGbxCvars::ToEngine( known, gui.GetFloat( variable )));
			m_pGame->CvarSet( name, buffer );
		}
		else if( IsScaled( known ))
		{
			snprintf( buffer, sizeof( buffer ), "%g", CGbxCvars::ToEngine( known, (float)atof( gui.Text( third, buffer, sizeof( buffer )))));
			m_pGame->CvarSet( name, buffer );
		}
		else
		{
			CUtlString value( gui.Text( third, buffer, sizeof( buffer )));

			m_pGame->CvarSet( name, value.Get( ));
		}
		return true;
	}

	if( variable == CGbxGui::NONE )
		return true;

	CUtlString value;

	TidyNumber( m_pGame->CvarString( name ), value );

	if( gui.IsString( variable ) && !IsScaled( known ))
		gui.SetString( variable, value.Get( ));
	else
		gui.SetFloat( variable, CGbxCvars::ToScript( known, (float)atof( value.Get( ))));

	return true;
}

// UPDATE|V_UPDATE|REFRESH thumb min max value fraction [track]. UPDATE puts the thumb's left edge
// (V_UPDATE: top edge) at the pointer and sets the value from that, REFRESH only sets the fraction 0..1
bool CGbxManager::Slider( CGbxGui &gui, const CGbxArgs &args )
{
	if( args.Argc() < 6 )
		return true;

	const char *what = args.Argv( 0 );
	float thumb = (float)atof( args.Argv( 1 )), low = (float)atof( args.Argv( 2 )), high = (float)atof( args.Argv( 3 ));
	int valueVar = gui.FindVariable( args.Argv( 4 )), fractionVar = gui.FindVariable( args.Argv( 5 ));
	float value = gui.GetFloat( valueVar );
	bool vertical = !strcmp( what, "V_UPDATE" );

	if( value < low )
		value = low;
	if( value > high )
		value = high;

	float fraction = high != low ? ( value - low ) / ( high - low ) : 0.0f;
	float rect[4];

	if(( vertical || !strcmp( what, "UPDATE" )) && args.Argc() > 6 && gui.ElementRect( gui.FindElement( args.Argv( 6 )), rect ))
	{
		float x, y;

		gui.GetPointer( x, y );

		float at = vertical ? y : x, start = vertical ? rect[1] : rect[0];
		float end = ( vertical ? rect[3] : rect[2] ) - thumb;

		fraction = at <= start ? 0.0f : at >= end ? 1.0f : ( at - start ) / ( end - start );
		value = fraction * ( high - low ) + low;
	}

	gui.SetFloat( valueVar, value );
	gui.SetFloat( fractionVar, fraction );
	return true;
}

// Latin-1 letters: not 215 and 247, the multiplication and division signs
static bool IsAccented( int ch )
{
	return ch >= 192 && ch <= 255 && ch != 215 && ch != 247;
}

bool CGbxManager::Accepts( int ch ) const
{
	if( ch < 32 || ch > 255 )
		return false;

	if(( m_iEditStyle & STYLE_NOWS ) && ch == ' ' )
		return false;

	int kinds = m_iEditStyle & ~( STYLE_NOWS | STYLE_CAPS );

	if( !kinds )
		return true;

	if(( kinds & STYLE_PRINTABLE ) && ( ch < 127 || IsAccented( ch )))
		return true;

	if(( kinds & STYLE_NUMERIC ) && ch >= '0' && ch <= '9' )
		return true;

	if(( kinds & STYLE_ALPHA ) && (( ch >= 'a' && ch <= 'z' ) || ( ch >= 'A' && ch <= 'Z' ) || ch == ' ' ))
		return true;

	if(( kinds & STYLE_FOREIGN ) && IsAccented( ch ))
		return true;

	if(( kinds & STYLE_IPADDRESS ) && (( ch >= '0' && ch <= '9' ) || ch == '.' || ch == ':' ))
		return true;

	return false;
}

// the games show the cursor as a capital I
void CGbxManager::WriteEntry( bool cursor )
{
	CUtlString text;

	if( cursor )
	{
		text.SetDirect( m_EditText.Get(), m_iEditCursor );
		text += "I";
		text += m_EditText.Get() + m_iEditCursor;
	}
	else
		text = m_EditText;

	m_pEditGui->SetVariable( m_EditVariable.Get(), text.Get( ));
}

void CGbxManager::EndEntry( bool keep )
{
	if( !m_pEditGui )
		return;

	if( !keep )
		m_EditText = m_EditSaved;

	// numbers are clamped to NUMRANGE, an empty one is the minimum
	if(( m_iEditStyle & ~( STYLE_NOWS | STYLE_CAPS )) == STYLE_NUMERIC && m_flEditMax > m_flEditMin )
	{
		float value = m_EditText.IsEmpty() ? m_flEditMin : (float)atof( m_EditText.Get( ));

		if( m_EditText.IsEmpty() || value < m_flEditMin || value > m_flEditMax )
		{
			char number[32];

			snprintf( number, sizeof( number ), "%d", (int)( value < m_flEditMin ? m_flEditMin : value > m_flEditMax ? m_flEditMax : value ));
			m_EditText = number;
		}
	}

	WriteEntry( false );
	m_pEditGui = NULL;
}

bool CGbxManager::Char( int ch )
{
	if( !m_pEditGui )
		return false;

	if( !Accepts( ch ))
		return true; // typing goes nowhere else while a text is entered

	if(( m_iEditStyle & STYLE_CAPS ) && ch >= 'a' && ch <= 'z' )
		ch -= 'a' - 'A';

	int length = m_EditText.Length();
	bool over = !m_bEditInsert && m_iEditCursor < length;

	if( !over && m_iEditLength >= 0 && length >= m_iEditLength )
		return true;

	CUtlString text;

	text.SetDirect( m_EditText.Get(), m_iEditCursor );
	text.AppendChar( (char)ch );
	text += m_EditText.Get() + m_iEditCursor + ( over ? 1 : 0 );
	m_EditText = text;
	m_iEditCursor++;
	WriteEntry( true );
	return true;
}

bool CGbxManager::EditKey( int key )
{
	if( !m_pEditGui )
		return false;

	int length = m_EditText.Length();
	int remove = -1;

	switch( key )
	{
	case EDIT_BACKSPACE:
		remove = m_iEditCursor - 1;
		break;
	case EDIT_DELETE:
		remove = m_iEditCursor;
		break;
	case EDIT_LEFT:
		if( m_iEditCursor > 0 )
			m_iEditCursor--;
		break;
	case EDIT_RIGHT:
		if( m_iEditCursor < length )
			m_iEditCursor++;
		break;
	case EDIT_HOME:
		m_iEditCursor = 0;
		break;
	case EDIT_END:
		m_iEditCursor = length;
		break;
	case EDIT_INSERT:
		m_bEditInsert = !m_bEditInsert;
		break;
	default:
		return false;
	}

	if( remove >= 0 && remove < length )
	{
		const char *edit = m_EditText.Get();
		CUtlString text;

		text.SetDirect( edit, remove );
		text.Append( edit + remove + 1, length - remove - 1 );
		m_EditText = text;
		m_iEditCursor = remove;
	}

	WriteEntry( true );
	return true;
}

// SETPARAMS STYLE "ALPHA,NUMERIC,NOWS" | LENGTH n | NUMRANGE min max, BEGINENTRY variable,
// ENDENTRY 0|1 (1 keeps the text, 0 restores it), ISEDITING variable|ANY result
bool CGbxManager::TextEntry( CGbxGui &gui, const CGbxArgs &args )
{
	static const struct { const char *name; int flag; } s_Styles[] =
	{
		{ "ALPHA", STYLE_ALPHA }, { "NUMERIC", STYLE_NUMERIC }, { "PUNCTUATION", STYLE_PUNCTUATION },
		{ "SYMBOLS", STYLE_SYMBOLS }, { "FOREIGN", STYLE_FOREIGN },
	};
	const char *what = args.Argv( 0 ), *second = args.Argv( 1 ), *third = args.Argv( 2 );

	if( !strcmp( what, "SETPARAMS" ))
	{
		if( !strcmp( second, "LENGTH" ))
			m_iEditLength = atoi( third ) > MAX_ENTRY_LENGTH ? MAX_ENTRY_LENGTH : atoi( third );
		else if( !strcmp( second, "NUMRANGE" ))
		{
			m_flEditMin = (float)atof( third );
			m_flEditMax = (float)atof( args.Argv( 3 ));
		}
		else if( !strcmp( second, "STYLE" ))
		{
			// IPADDRESS and PRINTABLE stand alone, the other kinds add up
			if( strstr( third, "IPADDRESS" ))
				m_iEditStyle = STYLE_IPADDRESS;
			else if( strstr( third, "PRINTABLE" ))
				m_iEditStyle = STYLE_PRINTABLE;
			else
			{
				m_iEditStyle = 0;

				for( int i = 0; i < (int)V_ARRAYSIZE( s_Styles ); i++ )
				{
					if( strstr( third, s_Styles[i].name ))
						m_iEditStyle |= s_Styles[i].flag;
				}
			}

			if( strstr( third, "CAPS" ))
				m_iEditStyle |= STYLE_CAPS;
			if( strstr( third, "NOWS" ))
				m_iEditStyle |= STYLE_NOWS;
		}
		return true;
	}

	if( !strcmp( what, "BEGINENTRY" ))
	{
		int variable = gui.FindVariable( second );

		if( variable == CGbxGui::NONE || !gui.IsString( variable ))
			return true;

		if( m_pEditGui )
			EndEntry( true );

		// the text already there has to pass as well
		const char *text = gui.GetString( variable );

		m_EditText.Clear();

		for( int i = 0; text[i]; i++ )
		{
			if( Accepts((unsigned char)text[i] ) && ( m_iEditLength < 0 || (int)m_EditText.Length() < m_iEditLength ))
				m_EditText.AppendChar( text[i] );
		}

		m_pEditGui = &gui;
		m_EditVariable = second;
		m_EditSaved = m_EditText;
		m_iEditCursor = m_EditText.Length();
		m_bEditInsert = true;
		WriteEntry( true );
		return true;
	}

	if( !strcmp( what, "ENDENTRY" ))
	{
		EndEntry( gui.Number( second, 1.0f ) == 1.0f );
		return true;
	}

	if( !strcmp( what, "ISEDITING" ))
	{
		bool editing = m_pEditGui == &gui && ( !strcmp( second, "ANY" ) || !strcmp( second, m_EditVariable.Get( )));

		gui.SetFloat( gui.FindVariable( third ), editing ? 1.0f : 0.0f );
		return true;
	}

	return false;
}
