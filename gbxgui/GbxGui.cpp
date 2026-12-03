/*
GbxGui.cpp - Gearbox GUI scripts: a script brought to life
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
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "strtools.h"
#include "GbxGui.h"
#include "GbxCvars.h"

// longer frames are clamped so animations don't jump ahead after a stall
static const double kLongestFrame = 0.1;

// the games' 60 Hz: scripts count frames, one shows its loading picture for exactly one
static const double kTick = 1.0 / 60.0;
static const int kMostTicksPerFrame = 6;
static const int kMostScreenChangesPerTick = 3;

// the games compare exactly; this absorbs float arithmetic that differs from theirs
static const float kSameNumber = 0.0001f;

static const int kPlanes = 100; // Z_PLANE 0 to 99

static bool IsTrue( const char *word )
{
	return !V_stricmp( word, "TRUE" ) || !V_stricmp( word, "YES" );
}

static bool IsNameChar( char c )
{
	return ( c >= 'A' && c <= 'Z' ) || ( c >= 'a' && c <= 'z' ) || ( c >= '0' && c <= '9' ) || c == '_';
}

// the games' test for a number as written; any other word names a variable
static bool IsNumber( const char *word )
{
	if( *word == '-' )
		word++;

	return *word >= '0' && *word <= '9';
}

static float Mix( float a, float b, float t )
{
	return a + ( b - a ) * t;
}

static bool BlendOf( const char *source, const char *dest, gbx_blend_t &blend )
{
	if( !strcmp( source, "GL_SRC_ALPHA" ) && !strcmp( dest, "GL_ONE_MINUS_SRC_ALPHA" ))
	{
		blend = GBX_BLEND_ALPHA;
		return true;
	}

	// the textures scripts add are opaque, so the source alpha makes no difference
	if(( !strcmp( source, "GL_ONE" ) || !strcmp( source, "GL_SRC_ALPHA" )) && !strcmp( dest, "GL_ONE" ))
	{
		blend = GBX_BLEND_ADD;
		return true;
	}

	blend = GBX_BLEND_ALPHA;
	return false;
}

CGbxGui::CGbxGui() :
	m_pHost( NULL ), m_bLoaded( false ), m_bPC( false ), m_bSizeGiven( false ), m_iFlags( 0 ),
	m_flScreenWidth( 512.0f ), m_flScreenHeight( 448.0f ),
	m_iVarElementState( NONE ), m_iVarThisGeneric( NONE ), m_iVarFocusName( NONE ), m_iVarKeyNumber( NONE ),
	m_pActions( NULL ), m_pGame( NULL ), m_iDepth( 0 ), m_flTickDebt( 0.0 ), m_flClock( 0.0 ), m_uRandom( 1 ),
	m_iFocus( NONE ), m_iHot( NONE ), m_iCaptured( NONE ), m_iButtons( 0 ),
	m_flPointerX( -1.0f ), m_flPointerY( -1.0f ),
	m_iPendingFocus( NONE ), m_iScreen( NONE ), m_iRendered( NONE ), m_iFade( FADE_NONE ), m_flFade( 1.0f ), m_bFadeLeft( true ), m_pFadeLeft( &m_bFadeLeft ),
	m_flTime( 0.0 ), m_bTimeKnown( false ), m_bExiting( false ), m_bRefresh( false ), m_iClose( NONE ),
	m_pDevice( NULL )
{
}

CGbxGui::~CGbxGui()
{
	Unload();
}

void CGbxGui::SetScreenSize( float width, float height )
{
	if( width > 0.0f && height > 0.0f )
	{
		m_flScreenWidth = width;
		m_flScreenHeight = height;
		m_bSizeGiven = true;
	}
}

// FNV-1a
static unsigned int HashName( const char *name )
{
	unsigned int hash = 2166136261u;

	for( int i = 0; name[i]; i++ )
		hash = ( hash ^ (unsigned char)name[i] ) * 16777619u;

	return hash;
}

void CGbxGui::CNames::Clear()
{
	m_Entries.RemoveAll();
	m_Buckets.RemoveAll();
}

void CGbxGui::CNames::Add( const char *name, int value )
{
	if( Find( name ) != NONE )
		return;

	if( !m_Buckets.Count( ))
	{
		m_Buckets.SetCount( BUCKETS );
		for( int i = 0; i < BUCKETS; i++ )
			m_Buckets[i] = NONE;
	}

	int bucket = HashName( name ) % BUCKETS;
	entry_t entry = { name, value, m_Buckets[bucket] };

	m_Buckets[bucket] = m_Entries.AddToTail( entry );
}

int CGbxGui::CNames::Find( const char *name ) const
{
	if( !m_Buckets.Count( ))
		return NONE;

	for( int i = m_Buckets[HashName( name ) % BUCKETS]; i != NONE; i = m_Entries[i].next )
	{
		if( !strcmp( m_Entries[i].name, name ))
			return m_Entries[i].value;
	}

	return NONE;
}

void CGbxGui::SetFont( const char *name )
{
	m_FontName = name;
}

void CGbxGui::Unload()
{
	m_bLoaded = false;
	m_bPC = false;
	m_iFlags = 0;
	m_Document.Clear();
	m_Pictures.Clear();

	for( int i = 0; i < m_Fonts.Count(); i++ )
		delete m_Fonts[i].font;
	m_Fonts.RemoveAll();

	m_VariableNames.Clear();
	m_ActionNames.Clear();
	m_ElementNames.Clear();
	m_iVarElementState = m_iVarThisGeneric = m_iVarFocusName = m_iVarKeyNumber = NONE;
	m_iHot = m_iCaptured = NONE;
	m_iButtons = 0;
	m_flPointerX = m_flPointerY = -1.0f;
	m_Variables.RemoveAll();
	m_Screens.RemoveAll();
	m_Elements.RemoveAll();
	m_Images.RemoveAll();
	m_Actions.RemoveAll();
	m_Reported.RemoveAll();
	m_NodeLink.RemoveAll();
	m_Order.RemoveAll();
	m_AssetDir.Clear();
	m_Script.Clear();
	m_iDepth = 0;
	m_flTickDebt = 0.0;
	m_flClock = 0.0;
	m_iFocus = m_iPendingFocus = m_iScreen = m_iRendered = NONE;
	m_iFade = FADE_NONE;
	m_flFade = 1.0f;
	m_bTimeKnown = false;
	m_bExiting = m_bRefresh = false;
	m_iClose = NONE;
	m_pDevice = NULL;
	m_pHost = NULL;
}

bool CGbxGui::Load( IGbxScriptHost *host, const char *script )
{
	Unload();
	m_pHost = host;
	m_Script = script;

	const char *slash = strrchr( script, '/' );

	if( slash )
		m_AssetDir.SetDirect( script, slash + 1 - script );

	bool clean = m_Document.LoadFile( host, script );
	char path[512];

	// font 0, the default; optional since NightFire names a font for every caption
	if( m_FontName.IsEmpty( ))
		snprintf( path, sizeof( path ), "%sfonts/alphafont", m_AssetDir.Get( ));
	else
		snprintf( path, sizeof( path ), "%s", m_FontName.Get( ));

	AddFont( path, false );

	// a script that can't be read has not even a root node
	if( m_Document.NumNodes() > 0 )
		Build();

	snprintf( path, sizeof( path ), "%sglyphs.txt", m_AssetDir.Get( ));
	m_Pictures.Load( host, path );

	m_bLoaded = clean && m_Screens.Count() > 0;

	if( m_bLoaded )
	{
		BindCvars();

		// captions fade in when a GUI opens
		m_iFade = FADE_IN;
		m_flFade = 0.0f;
	}

	return m_bLoaded;
}

void CGbxGui::Report( gbx_severity_t severity, int node, const char *fmt, ... ) const
{
	if( !m_pHost )
		return;

	char message[512];
	va_list args;

	va_start( args, fmt );
	vsnprintf( message, sizeof( message ), fmt, args );
	va_end( args );

	const char *file = "";
	int line = 0;

	if( node != NONE )
		m_Document.Locate( node, file, line );

	m_pHost->Diagnostic( severity, file, line, message );
}

// for diagnostics from commands, which run every tick
void CGbxGui::ReportOnce( const char *what, gbx_severity_t severity, int node, const char *fmt, ... )
{
	for( int i = 0; i < m_Reported.Count(); i++ )
	{
		if( m_Reported[i] == what )
			return;
	}

	m_Reported[m_Reported.AddToTail()] = what;

	char message[512];
	va_list args;

	va_start( args, fmt );
	vsnprintf( message, sizeof( message ), fmt, args );
	va_end( args );

	Report( severity, node, "%s", message );
}

void CGbxGui::AssetPath( const char *name, const char *extension, char *out, int size ) const
{
	bool hasDir = strchr( name, '/' ) || strchr( name, '\\' );
	int length = snprintf( out, size, "%s%s", hasDir ? "" : m_AssetDir.Get(), name );

	if( length >= size )
		length = size - 1;

	for( int i = 0; out[i]; i++ )
	{
		if( out[i] == '\\' )
			out[i] = '/';
	}

	if( !extension )
		return;

	// menu.psi is loaded as menu.png
	char *dot = strrchr( out, '.' );
	const char *slash = strrchr( out, '/' );

	if( dot && ( !slash || dot > slash ))
		length = (int)( dot - out );

	snprintf( out + length, size - length, "%s", extension );
}

void CGbxGui::Build()
{
	static const struct { const char *name; int flag; } s_Flags[] =
	{
		{ "USE_CURSOR", GBX_FLAG_USE_CURSOR }, { "USE_INPUT", GBX_FLAG_USE_INPUT },
		{ "BLOCK_CURSOR", GBX_FLAG_BLOCK_CURSOR }, { "BLOCK_INPUT", GBX_FLAG_BLOCK_INPUT },
		{ "BLOCK_FRAME", GBX_FLAG_BLOCK_FRAME }, { "PAUSE", GBX_FLAG_PAUSE },
		{ "UNIQUE", GBX_FLAG_UNIQUE }, { "DYNAMIC", GBX_FLAG_DYNAMIC },
	};
	const CGbxDocument &doc = m_Document;

	m_NodeLink.SetCount( doc.NumNodes( ));
	for( int i = 0; i < m_NodeLink.Count(); i++ )
		m_NodeLink[i] = NONE;

	// blocks only NightFire's dialect has
	for( int node = 1; node < doc.NumNodes() && !m_bPC; node++ )
	{
		const gbx_node_t &info = doc.Node( node );

		m_bPC = info.type == GBX_NODE_BLOCK && ( !strcmp( info.keyword, "MATERIAL_INFO" ) || !strcmp( info.keyword, "GUI_CAPTION_DRAWER" )
			|| !strcmp( info.keyword, "GUI_FLAGS" ) || !strcmp( info.keyword, "GUI_CURSOR" ));
	}

	if( !m_bSizeGiven )
	{
		m_flScreenWidth = m_bPC ? 640.0f : 512.0f;
		m_flScreenHeight = m_bPC ? 480.0f : 448.0f;
	}

	// variables first, the rest refers to them
	for( int node = doc.FirstChild( CGbxDocument::ROOT ); node != CGbxDocument::INVALID; node = doc.NextSibling( node ))
	{
		const char *keyword = doc.Node( node ).keyword;

		if( doc.Node( node ).type != GBX_NODE_BLOCK )
			continue;

		if( !strcmp( keyword, "GUI_VARIABLE_FLOAT" ))
			AddVariable( node, VAR_FLOAT );
		else if( !strcmp( keyword, "GUI_VARIABLE_INTEGER" ))
			AddVariable( node, VAR_INTEGER );
		else if( !strcmp( keyword, "GUI_VARIABLE_STRING" ))
			AddVariable( node, VAR_STRING );
		else if( !strcmp( keyword, "GUI_VARIABLE_TEXTURE" ))
			AddVariable( node, VAR_TEXTURE );
		else if( !strcmp( keyword, "GUI_VARIABLE_MOVIE" ))
			AddVariable( node, VAR_MOVIE );
	}

	m_iVarElementState = FindVariable( "CURRENT_ELEMENT_STATE" );
	m_iVarThisGeneric = FindVariable( "THIS_GENERIC" );
	m_iVarFocusName = FindVariable( "CURRENT_GENERIC_FOCUS" );
	m_iVarKeyNumber = FindVariable( "IN_KEY_NUMBER" );

	CUtlVector<const char *> unknown;

	for( int node = 1; node < doc.NumNodes(); node++ )
	{
		const gbx_node_t &info = doc.Node( node );

		if( info.type == GBX_NODE_BLOCK && !strcmp( info.keyword, "GUI_DEPENDENCY" ))
		{
			const char *name = doc.ArgString( doc.FindChild( node, "NAME" ), 0 );
			int variable = FindVariable( name );

			m_NodeLink[node] = variable;

			if( variable != NONE )
				continue;

			// once per name: macros repeat the same dependency on every screen
			bool told = false;

			for( int i = 0; i < unknown.Count() && !told; i++ )
				told = !strcmp( unknown[i], name );

			if( !told )
			{
				unknown.AddToTail( name );
				Report( GBX_WARNING, node, "GUI_DEPENDENCY on %s, which is not a variable of this script: it counts as 0", name );
			}
		}
		else if( info.type == GBX_NODE_PROPERTY && info.numArgs >= 1 && !strcmp( info.keyword, "TEXTURE" ))
		{
			// an image, or a texture variable, optionally with an @ in front
			const char *name = doc.ArgString( node, 0 );
			int variable = FindVariable( name[0] == '@' ? name + 1 : name );

			if( variable != NONE && IsString( variable ))
				m_NodeLink[node] = LINK_VARIABLE - variable;
			else if( name[0] == '@' )
				Report( GBX_WARNING, node, "TEXTURE %s: there is no such texture variable", name );
			else
				m_NodeLink[node] = AddImage( name );
		}
		else if( info.type == GBX_NODE_PROPERTY && info.numArgs >= 1 && !strcmp( info.keyword, "FONT" ))
		{
			m_NodeLink[node] = AddFont( doc.ArgString( node, 0 ), true );
		}
		else if( info.type == GBX_NODE_PROPERTY && !strcmp( info.keyword, "BLEND_FUNC" ))
		{
			gbx_blend_t blend;

			if( !BlendOf( doc.ArgString( node, 0 ), doc.ArgString( node, 1 ), blend ))
				Report( GBX_WARNING, node, "BLEND_FUNC %s %s is not one this code knows, drawn as plain transparency",
					doc.ArgString( node, 0 ), doc.ArgString( node, 1 ));
		}
	}

	for( int node = doc.FirstChild( CGbxDocument::ROOT ); node != CGbxDocument::INVALID; node = doc.NextSibling( node ))
	{
		const gbx_node_t &info = doc.Node( node );
		const char *keyword = info.keyword;

		if( info.type == GBX_NODE_EVENT && !strcmp( keyword, "ON_CLOSE" ))
		{
			m_iClose = node;
			continue;
		}

		if( info.type != GBX_NODE_BLOCK )
			continue;

		if( !strcmp( keyword, "GUI_SCREEN" ))
			AddScreen( node );
		else if( !strcmp( keyword, "GUI_FLAGS" ))
		{
			for( int child = doc.FirstChild( node ); child != CGbxDocument::INVALID; child = doc.NextSibling( child ))
			{
				for( int i = 0; i < (int)V_ARRAYSIZE( s_Flags ); i++ )
				{
					if( !strcmp( doc.Node( child ).keyword, s_Flags[i].name ))
						m_iFlags |= s_Flags[i].flag;
				}
			}
		}
		else if( !strcmp( keyword, "GUI_ACTION" ))
		{
			action_t action;

			action.name = doc.ArgString( doc.FindChild( node, "NAME" ), 0 );
			action.node = node;

			if( !action.name[0] )
				Report( GBX_WARNING, node, "an action without a NAME" );
			else if( FindAction( action.name ) != NONE )
				Report( GBX_WARNING, node, "action %s is defined again, the first definition stays", action.name );
			else
				m_ActionNames.Add( action.name, m_Actions.AddToTail( action ));
		}
	}
}

void CGbxGui::AddVariable( int node, int kind )
{
	const CGbxDocument &doc = m_Document;
	const char *name = doc.ArgString( doc.FindChild( node, "NAME" ), 0 );

	if( !name[0] )
	{
		Report( GBX_WARNING, node, "a variable without a NAME" );
		return;
	}

	if( FindVariable( name ) != NONE )
	{
		Report( GBX_WARNING, node, "variable %s is defined again, the first definition stays", name );
		return;
	}

	int index = m_Variables.AddToTail();
	variable_t &variable = m_Variables[index];

	m_VariableNames.Add( name, index );
	variable.name = name;
	variable.kind = kind;
	variable.bounded = true;

	// without MIN_VALUE and MAX_VALUE a number is stuck at 0
	variable.min = doc.ArgFloat( doc.FindChild( node, "MIN_VALUE" ), 0, 0.0f );
	variable.max = doc.ArgFloat( doc.FindChild( node, "MAX_VALUE" ), 0, 0.0f );
	variable.lerpTime = doc.ArgFloat( doc.FindChild( node, "LERP_TIME" ), 0, 0.0f );
	variable.loop = IsTrue( doc.ArgString( doc.FindChild( node, "LOOP" ), 0 ));
	variable.running = IsTrue( doc.ArgString( doc.FindChild( node, "RUNNING" ), 0 )) ? 1 : 0;
	variable.wrap = IsTrue( doc.ArgString( doc.FindChild( node, "WRAP" ), 0 ));
	variable.origin = 0.0;
	variable.cvar = NULL;

	float initial = doc.ArgFloat( doc.FindChild( node, "INITIAL_VALUE" ), 0, 0.0f );

	variable.value = variable.lerpTime != 0.0f ? variable.min : initial;

	if( variable.value < variable.min )
		variable.value = variable.min;
	if( variable.value > variable.max )
		variable.value = variable.max;

	// VALUE of a string, TEXTURE of a texture or a movie
	if( kind >= VAR_STRING )
	{
		variable.string = doc.ArgString( doc.FindChild( node, "VALUE" ), 0, doc.ArgString( doc.FindChild( node, "TEXTURE" ), 0 ));
		variable.value = 0.0f; // of a movie: whether it plays
		variable.bounded = false;
	}
}

void CGbxGui::AddScreen( int node )
{
	const CGbxDocument &doc = m_Document;
	int index = m_Screens.AddToTail();

	m_Screens[index].name = doc.ArgString( doc.FindChild( node, "NAME" ), 0 );
	m_Screens[index].node = node;
	m_Screens[index].fadeIn = doc.ArgFloat( doc.FindChild( node, "FADE_IN_TIME" ), 0, 0.0f );
	m_Screens[index].fadeOut = doc.ArgFloat( doc.FindChild( node, "FADE_OUT_TIME" ), 0, 0.0f );
	m_Screens[index].firstElement = m_Elements.Count();

	for( int child = doc.FindChild( node, "GUI_GENERIC" ); child != CGbxDocument::INVALID; child = doc.FindChild( node, "GUI_GENERIC", child ))
	{
		element_t &element = m_Elements[m_Elements.AddToTail()];
		gbx_visual_t own;

		element.name = doc.ArgString( doc.FindChild( child, "NAME" ), 0 );
		element.node = child;
		element.screen = index;
		element.isStatic = doc.FindChild( child, "STATIC" ) != CGbxDocument::INVALID;
		element.flags = 0;
		element.rendered = false;

		InitVisual( element.now );
		ReadBlock( child, own );
		ApplySettings( element.now, own, false );
		element.drawn = element.now;

		m_ElementNames.Add( element.name, m_Elements.Count() - 1 );
	}

	m_Screens[index].numElements = m_Elements.Count() - m_Screens[index].firstElement;
}

int CGbxGui::AddImage( const char *name )
{
	for( int i = 0; i < m_Images.Count(); i++ )
	{
		if( !V_stricmp( m_Images[i].name.Get(), name ))
			return i;
	}

	int index = m_Images.AddToTail();

	m_Images[index].name = name;
	m_Images[index].handle = m_Images[index].width = m_Images[index].height = 0;
	m_Images[index].tried = false;
	return index;
}

// name is a path without extension; a font that can't be read still gets an index and draws nothing
int CGbxGui::AddFont( const char *name, bool required )
{
	for( int i = 0; i < m_Fonts.Count(); i++ )
	{
		if( !V_stricmp( m_Fonts[i].font->Name(), name ))
			return i;
	}

	char sheet[512];
	font_t font;

	snprintf( sheet, sizeof( sheet ), "%s.png", name );
	font.font = new CGbxFont;
	font.font->Load( m_pHost, name, required );
	font.image = AddImage( sheet );
	return m_Fonts.AddToTail( font );
}

int CGbxGui::FindScreen( const char *name ) const
{
	for( int i = 0; i < m_Screens.Count(); i++ )
	{
		if( !strcmp( m_Screens[i].name, name ))
			return i;
	}

	return NONE;
}

int CGbxGui::FindElement( const char *name ) const
{
	return m_ElementNames.Find( name );
}

int CGbxGui::FindVariable( const char *name ) const
{
	return m_VariableNames.Find( name );
}

void CGbxGui::SetGame( IGbxGame *game )
{
	m_pGame = game;

	if( m_bLoaded )
		BindCvars();
}

/*
=================
CGbxGui::BindCvars

The games tie every variable to the cvar of the same name, so besides those
CGbxCvars knows, any variable named like a cvar that exists is bound.
=================
*/
void CGbxGui::BindCvars()
{
	for( int i = 0; i < m_Variables.Count(); i++ )
	{
		variable_t &v = m_Variables[i];

		v.cvarName.Clear();
		v.cvar = NULL;

		if( !m_pGame || v.kind == VAR_INTEGER || v.kind > VAR_STRING )
			continue;

		const gbx_cvar_t *known = CGbxCvars::Find( v.name );
		const char *name = CGbxCvars::EngineName( v.name );

		if( known )
		{
			if( !( known->flags & GBX_CVAR_ENGINE ) && !m_pGame->CvarExists( name ))
				continue;
		}
		else
		{
			// skill_level may be a cvar, Skill or looper are the script's own
			bool plain = strchr( name, '_' ) != NULL;

			for( int k = 0; name[k] && plain; k++ )
				plain = ( name[k] >= 'a' && name[k] <= 'z' ) || ( name[k] >= '0' && name[k] <= '9' ) || name[k] == '_';

			if( !plain || !m_pGame->CvarExists( name ))
				continue;
		}

		v.cvar = known;
		v.cvarName = name;

		// a kept cvar that is still empty takes the script's value
		if( known && ( known->flags & GBX_CVAR_KEPT ) && !m_pGame->CvarString( name )[0] )
			PushCvar( i );
		else
			PullCvar( i );
	}
}

void CGbxGui::PullCvar( int variable )
{
	variable_t &v = m_Variables[variable];

	if( v.cvarName.IsEmpty() || !m_pGame )
		return;

	const char *text = m_pGame->CvarString( v.cvarName.Get( ));

	if( v.kind == VAR_STRING )
		v.string = text;
	else
		v.value = CGbxCvars::ToScript( v.cvar, (float)atof( text ));
}

void CGbxGui::PushCvar( int variable )
{
	variable_t &v = m_Variables[variable];

	if( v.cvarName.IsEmpty() || !m_pGame )
		return;

	if( v.kind == VAR_STRING )
	{
		m_pGame->CvarSet( v.cvarName.Get(), v.string.Get( ));
		return;
	}

	char text[64];

	snprintf( text, sizeof( text ), "%g", CGbxCvars::ToEngine( v.cvar, v.value ));
	m_pGame->CvarSet( v.cvarName.Get(), text );
}

float CGbxGui::GetFloat( int variable ) const
{
	if( variable < 0 || variable >= m_Variables.Count( ))
		return 0.0f;

	const variable_t &v = m_Variables[variable];

	const_cast<CGbxGui *>( this )->PullCvar( variable );

	// a movie's value is whether it plays
	return v.kind == VAR_STRING || v.kind == VAR_TEXTURE ? (float)atof( v.string.Get( )) : v.value;
}

void CGbxGui::StoreFloat( int variable, float value )
{
	variable_t &v = m_Variables[variable];

	if( v.bounded )
	{
		if( v.wrap )
		{
			if( value < v.min )
				value = v.max;
			else if( value > v.max )
				value = v.min;
		}
		else
		{
			if( value < v.min )
				value = v.min;
			if( value > v.max )
				value = v.max;
		}
	}

	if( v.kind == VAR_INTEGER )
		value = (float)(int)value;

	v.value = value;
	PushCvar( variable );
}

void CGbxGui::SetFloat( int variable, float value )
{
	if( variable < 0 || variable >= m_Variables.Count( ))
		return;

	variable_t &v = m_Variables[variable];

	if( v.kind == VAR_STRING || v.kind == VAR_TEXTURE )
	{
		char text[64];

		snprintf( text, sizeof( text ), "%g", value );
		v.string = text;
		PushCvar( variable );
		return;
	}

	StoreFloat( variable, value );
}

void CGbxGui::AddFloat( int variable, float amount )
{
	if( variable < 0 || variable >= m_Variables.Count( ))
		return;

	SetFloat( variable, GetFloat( variable ) + amount );
}

const char *CGbxGui::GetString( int variable ) const
{
	if( variable < 0 || variable >= m_Variables.Count( ))
		return "";

	const variable_t &v = m_Variables[variable];

	if( v.kind < VAR_STRING )
		return "";

	const_cast<CGbxGui *>( this )->PullCvar( variable );

	return v.string.Get();
}

void CGbxGui::SetString( int variable, const char *value )
{
	if( variable < 0 || variable >= m_Variables.Count( ))
		return;

	variable_t &v = m_Variables[variable];

	if( v.kind < VAR_STRING )
	{
		StoreFloat( variable, (float)atof( value ));
		return;
	}

	// value may point into v.string
	CUtlString copy( value );

	v.string = copy;
	PushCvar( variable );
}

void CGbxGui::SetVariable( const char *name, const char *value )
{
	SetString( FindVariable( name ), value );
}

void CGbxGui::SetRunning( int variable, bool running )
{
	if( variable >= 0 && variable < m_Variables.Count( ))
		m_Variables[variable].running = running ? 1 : 0;
}

void CGbxGui::Rewind( int variable )
{
	if( variable < 0 || variable >= m_Variables.Count( ))
		return;

	m_Variables[variable].origin = m_flClock;
	m_Variables[variable].value = m_Variables[variable].min;
}

// variables the GUI writes itself: no clamping, no cvar
void CGbxGui::SetSpecial( int variable, const char *text, float number )
{
	if( variable == NONE )
		return;

	variable_t &v = m_Variables[variable];

	if( v.kind >= VAR_STRING )
		v.string = text;
	else
		v.value = number;
}

/*
=================
CGbxGui::RunVariables

A LERP_TIME variable follows the time since its last rewind, which PLAY and
PAUSE don't move: scripts rewind before they play.
=================
*/
void CGbxGui::RunVariables()
{
	for( int i = 0; i < m_Variables.Count(); i++ )
	{
		variable_t &v = m_Variables[i];

		if( v.kind > VAR_INTEGER || v.lerpTime <= 0.0f || !v.running )
			continue;

		double elapsed = m_flClock - v.origin;
		bool ended = false;

		if( elapsed > v.lerpTime )
		{
			if( v.loop )
				v.origin = m_flClock; // the overshoot of this tick is clamped by StoreFloat
			else
			{
				elapsed = v.lerpTime;
				ended = true;
			}
		}

		float range = v.max - v.min, part = (float)( elapsed / v.lerpTime );
		float value = v.running > 0 ? v.min + range * part : v.max - range * part;

		if( ended )
		{
			// NightFire falls back to MIN_VALUE, PS2 scripts wait for the end value
			if( m_bPC )
				value = v.min;

			v.running = 0;
		}

		StoreFloat( i, value );
	}
}

// immediately: a fade in going on goes on, else a new one starts
void CGbxGui::ShowScreen( int screen, bool immediately )
{
	m_iScreen = screen;

	if( !immediately )
	{
		m_iFade = FADE_IN;
		m_flFade = 0.0f;
	}
}

// the image a screen is drawn on, NONE if none
int CGbxGui::Background( int screen ) const
{
	gbx_visual_t visual;

	ResolveScreen( screen, visual );
	return visual.texture != NONE ? m_NodeLink[visual.texture] : NONE;
}

int CGbxGui::ElementState( int element ) const
{
	if( element < 0 || element >= m_Elements.Count( ))
		return GBX_STATE_IDLE;

	int flags = m_Elements[element].flags;

	if( flags & STATE_CAPTURED )
		return GBX_STATE_PRESSED;
	if( flags & STATE_HOT )
		return GBX_STATE_HOT;
	return flags & STATE_FOCUS ? GBX_STATE_FOCUS : GBX_STATE_IDLE;
}

bool CGbxGui::ElementRect( int element, float *rect ) const
{
	if( element < 0 || element >= m_Elements.Count() || !m_Elements[element].now.hasScreenRect )
		return false;

	memcpy( rect, m_Elements[element].now.screenRect, sizeof( float ) * 4 );
	return true;
}

void CGbxGui::SetFlags( int element, int set, int clear )
{
	m_Elements[element].flags = ( m_Elements[element].flags & ~clear ) | set;
}

// dependencies first, so the handler of the current state runs
void CGbxGui::RunEvent( int element, gbx_event_t event )
{
	ApplyDependencies( element );
	RunNode( m_Elements[element].now.events[event] );
}

void CGbxGui::RunNode( int node )
{
	if( node != NONE )
		RunCommands( node, NULL );
}

void CGbxGui::LeaveScreen()
{
	if( m_iCaptured != NONE )
	{
		SetFlags( m_iCaptured, 0, STATE_CAPTURED );
		m_iCaptured = NONE;
	}

	if( m_iHot != NONE )
	{
		int hot = m_iHot;

		m_iHot = NONE;
		LoseHot( hot );
	}
}

void CGbxGui::GiveFocus( int element, bool immediately )
{
	int old = m_iFocus;

	m_iPendingFocus = NONE;
	m_iFocus = NONE;

	if( old != NONE )
	{
		SetFlags( old, 0, STATE_FOCUS );
		RunEvent( old, GBX_EVENT_LOSE_FOCUS );
	}

	// LOSE_FOCUS moved the focus itself
	if( m_iFocus != NONE || m_iPendingFocus != NONE )
		return;

	if( m_Elements[element].screen != m_iScreen )
	{
		LeaveScreen();
		ShowScreen( m_Elements[element].screen, immediately );
	}

	m_iFocus = element;
	SetFlags( element, STATE_FOCUS, 0 );
	RunEvent( element, GBX_EVENT_GET_FOCUS );
}

void CGbxGui::Show( int screen )
{
	if( screen < 0 || screen >= m_Screens.Count( ))
		return;

	if( m_iFocus != NONE )
		SetFlags( m_iFocus, 0, STATE_FOCUS );

	LeaveScreen();
	m_iFocus = m_iPendingFocus = NONE;
	ShowScreen( screen, true );
}

void CGbxGui::SetFocus( int element, bool immediately )
{
	if( element < 0 || element >= m_Elements.Count( ))
	{
		if( m_iFocus != NONE )
			SetFlags( m_iFocus, 0, STATE_FOCUS );

		m_iFocus = m_iPendingFocus = NONE;
		return;
	}

	int screen = m_Elements[element].screen;

	if( screen == m_iScreen )
	{
		// also cancels a fade out to another screen
		m_iPendingFocus = NONE;

		if( m_iFade == FADE_OUT )
			m_iFade = FADE_IN;

		// scripts ask for the same focus every tick while they wait
		if( element != m_iFocus )
			GiveFocus( element, true );
		return;
	}

	// the games fade out once per run, to a screen on another background
	if( m_iScreen == NONE || immediately || !*m_pFadeLeft || Background( screen ) == Background( m_iScreen ))
	{
		GiveFocus( element, true );
		return;
	}

	*m_pFadeLeft = false;
	m_iPendingFocus = element;
	m_iFade = FADE_OUT;
}

void CGbxGui::Exit()
{
	if( m_bExiting )
		return;

	LeaveScreen();
	m_bExiting = true;

	if( m_iClose != NONE )
		RunCommands( m_iClose, NULL );
}

void CGbxGui::Frame( double time )
{
	double elapsed = m_bTimeKnown ? time - m_flTime : 0.0;

	m_flTime = time;
	m_bTimeKnown = true;

	if( !m_bLoaded )
		return;

	if( elapsed > kLongestFrame )
		elapsed = kLongestFrame;

	if( elapsed > 0.0 )
		m_flTickDebt += elapsed;

	// the slack lets a frame of a whole number of ticks run all of them despite rounding
	for( int i = 0; i < kMostTicksPerFrame && m_flTickDebt + 1e-9 >= kTick; i++ )
	{
		m_flTickDebt -= kTick;
		Tick();
	}

	if( m_flTickDebt > kTick )
		m_flTickDebt = 0.0; // too far behind to catch up

	// a screen shown by input between frames gets its first tick before it is drawn
	if( m_iRendered != m_iScreen )
	{
		m_flTickDebt -= kTick;
		Tick();
	}
}

void CGbxGui::Refresh()
{
	if( m_bLoaded )
		RenderScreen( false );
}

void CGbxGui::Tick()
{
	m_flClock += kTick;
	RunVariables();

	if( m_iFade == FADE_OUT )
	{
		float fadeOut = m_Screens[m_iScreen].fadeOut;

		m_flFade = fadeOut > 0.0f ? m_flFade - (float)( kTick / fadeOut ) : 0.0f;

		if( m_flFade <= 0.0f )
		{
			int element = m_iPendingFocus;

			m_flFade = 0.0f;
			m_iFade = FADE_NONE;

			if( element != NONE )
				GiveFocus( element, false );
		}
	}
	else if( m_iFade == FADE_IN && m_iScreen != NONE )
	{
		float fadeIn = m_Screens[m_iScreen].fadeIn;

		m_flFade = fadeIn > 0.0f ? m_flFade + (float)( kTick / fadeIn ) : 1.0f;

		if( m_flFade >= 1.0f )
		{
			m_flFade = 1.0f;
			m_iFade = FADE_NONE;
		}
	}

	SetSpecial( m_iVarFocusName, m_iFocus != NONE ? m_Elements[m_iFocus].name : "", 0.0f );
	RenderScreen( true );

	// a command switched screens: the new one gets this tick too
	for( int i = 0; i < kMostScreenChangesPerTick && m_iRendered != m_iScreen; i++ )
		RenderScreen( true );
}

// run false only follows dependencies, no commands run
void CGbxGui::RenderScreen( bool run )
{
	int screen = m_iScreen;

	m_Order.RemoveAll();
	m_iRendered = screen;

	if( screen == NONE )
		return;

	int first = m_Screens[screen].firstElement, count = m_Screens[screen].numElements;

	for( int i = 0; i < count; i++ )
		m_Elements[first + i].rendered = false;

	for( int z = 0; z < kPlanes; z++ )
	{
		for( int i = 0; i < count; i++ )
		{
			// a command switched screens
			if( m_iScreen != screen )
			{
				m_iRendered = NONE;
				return;
			}

			if( !m_Elements[first + i].rendered && (int)m_Elements[first + i].now.z == z )
				RenderElement( first + i, run );
		}
	}
}

void CGbxGui::RenderElement( int element, bool run )
{
	element_t &info = m_Elements[element]; // m_Elements doesn't change after Load
	bool hidden = (int)info.now.z == 0;
	int screen = m_iScreen;

	info.rendered = true;
	ApplyDependencies( element );

	// taken before the dependencies: a state that shows it takes effect next tick
	if( hidden )
		return;

	if( run )
	{
		// no WHILE_FOCUS while fading out to another screen
		if( element == m_iFocus && m_iPendingFocus == NONE )
			RunNode( info.now.events[GBX_EVENT_WHILE_FOCUS] );

		if( m_iScreen == screen )
			RunNode( info.now.events[GBX_EVENT_ON_RENDER] );

		if( m_iScreen != screen )
			return;

		ApplyDependencies( element );
	}

	info.drawn = info.now;
	m_Order.AddToTail( element );
}

void CGbxGui::MovePointer()
{
	if( !m_bLoaded || m_iScreen == NONE || !( m_iFlags & GBX_FLAG_USE_CURSOR ))
		return;

	const screen_t &screen = m_Screens[m_iScreen];
	int old = m_iHot, hot = NONE;

	for( int i = 0; i < screen.numElements; i++ )
	{
		int element = screen.firstElement + i;
		const element_t &info = m_Elements[element];

		if( m_iCaptured != NONE && element != m_iCaptured )
			continue;

		if( info.isStatic || !info.now.hasScreenRect )
			continue;

		const float *rect = info.now.screenRect;

		if( m_flPointerX < rect[0] || m_flPointerX > rect[2] || m_flPointerY < rect[1] || m_flPointerY > rect[3] )
			continue;

		if( hot == NONE || (int)info.now.z > (int)m_Elements[hot].now.z )
			hot = element;
	}

	m_iHot = hot;

	if( hot == old )
		return;

	if( old != NONE )
		LoseHot( old );

	if( hot != NONE && m_iHot == hot && ( m_iCaptured == NONE || m_iCaptured == hot ))
		GetHot( hot );
}

void CGbxGui::GetHot( int element )
{
	SetFlags( element, m_iCaptured == element ? STATE_HOT | STATE_CAPTURED : STATE_HOT, 0 );
	RunEvent( element, GBX_EVENT_GET_HOT );
}

void CGbxGui::LoseHot( int element )
{
	SetFlags( element, 0, STATE_HOT | STATE_CAPTURED );
	RunEvent( element, GBX_EVENT_LOSE_HOT );
}

void CGbxGui::Capture( int element )
{
	if( element == m_iCaptured )
		return;

	if( m_iCaptured != NONE )
		SetFlags( m_iCaptured, 0, STATE_CAPTURED );

	m_iCaptured = element;

	if( element != NONE )
		SetFlags( element, STATE_CAPTURED, 0 );
}

void CGbxGui::SetPointer( float x, float y )
{
	// the hot element changes when the pointer moves, not when elements move under it
	if( x == m_flPointerX && y == m_flPointerY )
		return;

	m_flPointerX = x;
	m_flPointerY = y;
	MovePointer();
}

void CGbxGui::PointerButton( int button, bool down )
{
	int bit = button ? 2 : 1;

	if( !m_bLoaded || m_iScreen == NONE || m_iPendingFocus != NONE )
		return;

	// buttons held before the GUI came up don't click
	if( !down && !( m_iButtons & bit ))
		return;

	m_iButtons = down ? m_iButtons | bit : m_iButtons & ~bit;

	int target = m_iCaptured != NONE ? m_iCaptured : m_iHot;

	if( target == NONE )
		return;

	if( down )
	{
		Capture( target );
		return;
	}

	bool click = m_iCaptured == target && m_iHot == target;

	Capture( NONE );

	if( click )
		Input( target, button ? "RCLICK" : "CLICK", 0 );
}

void CGbxGui::PointerWheel( int direction )
{
	if( !m_bLoaded || m_iScreen == NONE || m_iPendingFocus != NONE || m_iHot == NONE )
		return;

	Input( m_iHot, direction > 0 ? "MWUP" : "MWDOWN", 0 );
}

bool CGbxGui::Input( int element, const char *name, int player )
{
	const CGbxDocument &doc = m_Document;
	int input = m_Elements[element].now.input;

	if( input == NONE )
		return false;

	for( int child = doc.FirstChild( input ); child != CGbxDocument::INVALID; child = doc.NextSibling( child ))
	{
		const char *key = doc.Node( child ).keyword;

		if( doc.Node( child ).type != GBX_NODE_EVENT )
			continue;

		bool fits = !strcmp( key, name ) || !strcmp( key, "ANY" );

		// P1_X and P2_X are the X of one controller
		if( !fits && key[0] == 'P' && ( key[1] == '1' || key[1] == '2' ) && key[2] == '_' )
			fits = key[1] - '1' == player && !strcmp( key + 3, name );

		if( !fits )
			continue;

		SetSpecial( m_iVarThisGeneric, m_Elements[element].name, 0.0f );
		SetSpecial( m_iVarElementState, "", (float)ElementState( element ));
		RunCommands( child, NULL );
		return true;
	}

	return false;
}

bool CGbxGui::Key( const char *name, int player, int number )
{
	if( !m_bLoaded || m_iScreen == NONE || m_iPendingFocus != NONE )
		return false;

	char text[16];

	snprintf( text, sizeof( text ), "%d", number );
	SetSpecial( m_iVarKeyNumber, text, (float)number );

	return m_iFocus != NONE && Input( m_iFocus, name, player );
}

int CGbxGui::FindAction( const char *name ) const
{
	return m_ActionNames.Find( name );
}

// a variable the script doesn't define is created, as a string if value isn't a number
int CGbxGui::VariableFor( const char *name, const char *value, int node )
{
	int index = FindVariable( name );

	if( index != NONE || !name[0] )
		return index;

	char *end;

	strtod( value, &end );

	index = m_Variables.AddToTail();
	variable_t &variable = m_Variables[index];

	variable.made = name;
	variable.name = variable.made.Get();
	m_VariableNames.Add( variable.name, index );
	variable.kind = value[0] && ( end == value || *end ) ? VAR_STRING : VAR_FLOAT;
	variable.bounded = false;
	variable.loop = variable.wrap = false;
	variable.running = 0;
	variable.value = variable.min = variable.max = variable.lerpTime = 0.0f;
	variable.origin = 0.0;
	variable.cvar = NULL;

	ReportOnce( name, GBX_WARNING, node, "variable %s is not defined by the script, it is made up now", name );
	return index;
}

float CGbxGui::Operand( const char *word ) const
{
	if( IsNumber( word ))
		return (float)atof( word );

	int variable = FindVariable( word );

	return variable != NONE ? GetFloat( variable ) : (float)atof( word );
}

float CGbxGui::Number( const char *word, float def ) const
{
	int variable = FindVariable( word );

	if( variable != NONE )
		return GetFloat( variable );

	return IsNumber( word ) ? (float)atof( word ) : def;
}

const char *CGbxGui::Text( const char *word, char *buffer, int size ) const
{
	int variable = FindVariable( word );

	if( variable == NONE )
		return word;

	if( IsString( variable ))
		return GetString( variable );

	float value = GetFloat( variable );

	if( value == (float)(int)value )
		snprintf( buffer, size, "%d", (int)value );
	else
		snprintf( buffer, size, "%f", value );

	return buffer;
}

void CGbxGui::RunCommands( int parent, const CGbxArgs *params )
{
	const CGbxDocument &doc = m_Document;

	for( int child = doc.FirstChild( parent ); child != CGbxDocument::INVALID; child = doc.NextSibling( child ))
	{
		if( doc.Node( child ).type == GBX_NODE_COMMAND )
			RunCommand( child, params );
	}
}

void CGbxGui::RunCommand( int command, const CGbxArgs *params )
{
	enum { TEST_EQUALS = 0, TEST_NOTEQUALS, TEST_LESSTHAN, TEST_GREATERTHAN, TEST_STRINGSEQUAL, NUM_TESTS };
	static const char *const s_Tests[NUM_TESTS] = { "EQUALS", "NOTEQUALS", "LESSTHAN", "GREATERTHAN", "STRINGSEQUAL" };
	const CGbxDocument &doc = m_Document;
	char text[1024];
	const char *words[MAX_ARGS];
	int used = 0;
	int count = doc.NumArgs( command );

	if( count > MAX_ARGS )
	{
		ReportOnce( "words", GBX_WARNING, command, "a command of %d words, only the first %d count", count, MAX_ARGS );
		count = MAX_ARGS;
	}

	if( count <= 0 )
		return;

	// $paramN is replaced as text, also inside a quoted word
	for( int i = 0; i < count; i++ )
	{
		const char *word = doc.ArgString( command, i );

		if( !strchr( word, '$' ))
		{
			words[i] = word;
			continue;
		}

		words[i] = text + used;

		for( const char *p = word; *p; )
		{
			const char *piece = p;
			int length = 1;

			if( !strncmp( p, "$param", 6 ) && p[6] >= '0' && p[6] <= '9' )
			{
				int index = p[6] - '0';

				piece = params ? params->Argv( index ) : "";
				length = (int)strlen( piece );
				p += 7;
			}
			else
				p++;

			if( used + length + 1 >= (int)sizeof( text ))
			{
				ReportOnce( "long", GBX_ERROR, command, "a command too long to run" );
				return;
			}

			memcpy( text + used, piece, length );
			used += length;
		}

		text[used++] = 0;
	}

	int action = 0, test = -1;

	for( int i = 0; i < NUM_TESTS && test < 0; i++ )
	{
		if( !strcmp( words[0], s_Tests[i] ))
			test = i;
	}

	if( test >= 0 )
	{
		if( count < 3 )
		{
			ReportOnce( "test", GBX_WARNING, command, "%s without two things to compare", words[0] );
			return;
		}

		bool passed;

		if( test == TEST_STRINGSEQUAL )
		{
			char first[64], second[64];

			passed = !strcmp( Text( words[1], first, sizeof( first )), Text( words[2], second, sizeof( second )));
		}
		else
		{
			float a = Operand( words[1] ), b = Operand( words[2] );
			bool same = fabsf( a - b ) <= kSameNumber;

			passed = test == TEST_EQUALS ? same : test == TEST_NOTEQUALS ? !same : test == TEST_LESSTHAN ? ( a < b && !same ) : ( a > b && !same );
		}

		if( !passed || count == 3 )
			return;

		action = 3;
	}

	if( m_iDepth >= MAX_DEPTH )
	{
		ReportOnce( "depth", GBX_ERROR, command, "commands run each other without end, stopped at %s", words[action] );
		return;
	}

	m_iDepth++;
	CallAction( words[action], CGbxArgs( count - action - 1, words + action + 1 ), command );
	m_iDepth--;
}

void CGbxGui::CallAction( const char *name, const CGbxArgs &args, int node )
{
	// a string variable of that name holds the action to run
	int indirect = FindVariable( name );
	CUtlString meant;

	if( indirect != NONE && m_Variables[indirect].kind == VAR_STRING )
	{
		meant = GetString( indirect );

		if( FindAction( meant.Get( )) != NONE || !strncmp( meant.Get(), "GUI_", 4 ))
			name = meant.Get();
	}

	int action = FindAction( name );

	if( action != NONE )
	{
		RunCommands( m_Actions[action].node, &args );
		return;
	}

	// NightFire also has a few GUI_ actions without ACTION_
	bool prefixed = !strncmp( name, "GUI_ACTION_", 11 );

	if( !prefixed && strncmp( name, "GUI_", 4 ))
	{
		ReportOnce( name, GBX_WARNING, node, "%s is not an action, nothing happens", name );
		return;
	}

	if( prefixed && OwnAction( name + 11, args, node ))
		return;

	if( m_pActions && m_pActions->Action( *this, name, args ))
		return;

	// the first argument picks what some actions do: GUI_ACTION_GAME_SAVE "Initialize"
	char what[160];

	snprintf( what, sizeof( what ), "%s %s", name, args.Argv( 0 ));
	ReportOnce( what, GBX_WARNING, node, "%s is not done yet, nothing happens", what );
}

bool CGbxGui::OwnAction( const char *name, const CGbxArgs &args, int node )
{
	const char *first = args.Argv( 0 );
	const char *second = args.Argv( 1 );

	if( !strcmp( name, "SET_FOCUS" ))
	{
		char buffer[64];
		CUtlString target( Text( first, buffer, sizeof( buffer )));
		int element = FindElement( target.Get( ));

		if( element == NONE )
			ReportOnce( target.Get(), GBX_WARNING, node, "GUI_ACTION_SET_FOCUS: there is no element %s", target.Get( ));
		else
			SetFocus( element );
		return true;
	}

	if( !strcmp( name, "SET_VARIABLE" ))
	{
		int variable = VariableFor( first, second, node );

		if( variable == NONE )
			return true;

		const variable_t &v = m_Variables[variable];

		if( !V_stricmp( second, "NULL" ))
			SetString( variable, "" );
		else if( !strcmp( second, "RANDOM" ) || !strcmp( second, "RANDOMINT" ))
		{
			if( v.kind > VAR_INTEGER )
				return true;

			// the rand() of the games' C library
			m_uRandom = m_uRandom * 214013u + 2531011u;

			int number = ( m_uRandom >> 16 ) & 0x7fff;

			if( !strcmp( second, "RANDOMINT" ) || v.kind == VAR_INTEGER )
				SetFloat( variable, v.min + (float)( number % ( (int)( v.max - v.min ) + 1 )));
			else
				SetFloat( variable, v.min + ( v.max - v.min ) * (float)number / 32767.0f );
		}
		else
			SetString( variable, second );
		return true;
	}

	if( !strcmp( name, "ADD_VARIABLE" ))
	{
		int variable = VariableFor( first, second, node );

		if( variable == NONE )
			return true;

		if( m_Variables[variable].kind == VAR_STRING )
		{
			CUtlString longer( GetString( variable ));

			longer += second;
			SetString( variable, longer.Get( ));
		}
		else
			AddFloat( variable, Operand( second ));
		return true;
	}

	if( !strcmp( name, "SET_VARIABLE_VARIABLE" ))
	{
		int from = FindVariable( second );

		if( from == NONE )
		{
			const char *console = CGbxCvars::EngineName( second );

			if( m_pGame && m_pGame->CvarExists( console ))
			{
				CUtlString value( m_pGame->CvarString( console ));
				const gbx_cvar_t *known = CGbxCvars::Find( second );
				int to = VariableFor( first, value.Get(), node );

				if( to != NONE && !IsString( to ))
					SetFloat( to, CGbxCvars::ToScript( known, (float)atof( value.Get( ))));
				else
					SetString( to, value.Get( ));
			}
			else
				ReportOnce( second, GBX_WARNING, node, "GUI_ACTION_SET_VARIABLE_VARIABLE: there is no variable %s", second );
			return true;
		}

		// VariableFor may grow m_Variables, so no references across it
		bool text = IsString( from );
		int to = VariableFor( first, text ? "text" : "0", node );

		if( text )
		{
			CUtlString copy( GetString( from ));

			SetString( to, copy.Get( ));
		}
		else
			SetFloat( to, GetFloat( from ));
		return true;
	}

	if( !strcmp( name, "VCR_VARIABLE" ))
	{
		int variable = FindVariable( first );

		if( variable == NONE )
		{
			ReportOnce( first, GBX_WARNING, node, "GUI_ACTION_VCR_VARIABLE: there is no variable %s", first );
			return true;
		}

		variable_t &v = m_Variables[variable];

		if( !strcmp( second, "PLAY" ))
			v.running = 1;
		else if( !strcmp( second, "REVERSE" ))
			v.running = -1;
		else if( !strcmp( second, "PAUSE" ))
			v.running = 0;
		else if( !strcmp( second, "REWIND" ) || !strcmp( second, "FASTFORWARD" ))
		{
			v.origin = m_flClock;
			StoreFloat( variable, second[0] == 'R' ? v.min : v.max );
		}
		else
			ReportOnce( second, GBX_WARNING, node, "GUI_ACTION_VCR_VARIABLE: %s is not PLAY, REVERSE, PAUSE, REWIND or FASTFORWARD", second );
		return true;
	}

	if( !strcmp( name, "COPY_ATTRIBUTE" ))
	{
		CopyAttribute( first, second, args.Argv( 2 ), node );
		return true;
	}

	if( !strcmp( name, "EXIT" ) || !strcmp( name, "REFRESH" ))
	{
		if( name[0] == 'R' )
			m_bRefresh = true;

		Exit();
		return true;
	}

	return false;
}

void CGbxGui::CopyAttribute( const char *to, const char *from, const char *attribute, int node )
{
	int target = FindElement( to ), source = FindElement( from );

	if( strcmp( attribute, "SCREEN_RECT" ))
	{
		ReportOnce( attribute, GBX_WARNING, node, "GUI_ACTION_COPY_ATTRIBUTE: only SCREEN_RECT can be copied, not %s", attribute );
		return;
	}

	if( target == NONE || source == NONE )
	{
		ReportOnce( target == NONE ? to : from, GBX_WARNING, node, "GUI_ACTION_COPY_ATTRIBUTE: there is no element %s", target == NONE ? to : from );
		return;
	}

	if( !m_Elements[source].now.hasScreenRect )
		return;

	memcpy( m_Elements[target].now.screenRect, m_Elements[source].now.screenRect, sizeof( float ) * 4 );
	m_Elements[target].now.hasScreenRect = true;
	m_Elements[target].now.has |= GBX_HAS_SCREEN_RECT;
}

void CGbxGui::Run( const char *action, int argc, const char *const *argv )
{
	if( !m_bLoaded || m_iDepth >= MAX_DEPTH )
		return;

	m_iDepth++;
	CallAction( action, CGbxArgs( argc, argv ), NONE );
	m_iDepth--;
}

void CGbxGui::InitVisual( gbx_visual_t &visual ) const
{
	memset( &visual, 0, sizeof( visual ));

	for( int i = 0; i < 4; i++ )
		visual.color[i] = visual.tint[i] = 1.0f;

	visual.blend = GBX_BLEND_ALPHA;
	visual.texture = NONE;
	visual.frame = NONE;
	visual.caption = NONE;
	visual.captionScale[0] = visual.captionScale[1] = 1.0f;
	for( int i = 0; i < 8; i++ )
		visual.captionColors[i] = 1.0f;
	visual.input = NONE;
	for( int i = 0; i < GBX_EVENT_COUNT; i++ )
		visual.events[i] = NONE;
}

void CGbxGui::ReadFloats( int node, float *out, int count ) const
{
	for( int i = 0; i < count; i++ )
		out[i] = m_Document.ArgFloat( node, i, 0.0f );
}

// RGBA, either 0..1 or 0..255: values up to 1 are taken as the former
void CGbxGui::ReadColor( int node, int first, float *out ) const
{
	for( int i = 0; i < 4; i++ )
	{
		float value = m_Document.ArgFloat( node, first + i, 1.0f );

		out[i] = value <= 1.0f ? value : value / 255.0f;
	}
}

void CGbxGui::ReadCaption( int caption, gbx_visual_t &visual ) const
{
	const CGbxDocument &doc = m_Document;

	visual.caption = caption;
	visual.has |= GBX_HAS_CAPTION;

	// NightFire styles captions with GUI_CAPTION_DRAWER only
	if( m_bPC )
		return;

	for( int child = doc.FirstChild( caption ); child != CGbxDocument::INVALID; child = doc.NextSibling( child ))
	{
		const char *keyword = doc.Node( child ).keyword;

		if( !strcmp( keyword, "SCALE" ))
			ReadFloats( child, visual.captionScale, 2 );
		else if( !strcmp( keyword, "COLORS" ))
		{
			ReadColor( child, 0, visual.captionColors );
			ReadColor( child, 4, visual.captionColors + 4 );
		}
		else if( !strcmp( keyword, "WRAP" ))
			visual.captionWrap = doc.ArgFloat( child, 0, 0.0f );
	}
}

void CGbxGui::ReadMaterial( int material, gbx_visual_t &visual ) const
{
	const CGbxDocument &doc = m_Document;

	for( int child = doc.FirstChild( material ); child != CGbxDocument::INVALID; child = doc.NextSibling( child ))
	{
		const char *keyword = doc.Node( child ).keyword;

		if( !strcmp( keyword, "MATERIAL" ))
		{
			// frontend2x, frontend_wrap and frontend_reverse are drawn as plain frontend, their difference is unknown
			const char *name = doc.ArgString( child, 0 );

			visual.solid = !strcmp( name, "solid" );
			visual.blend = !strcmp( name, "spr_additive" ) ? GBX_BLEND_ADD : GBX_BLEND_ALPHA;
			visual.has |= GBX_HAS_BLEND;
		}
		else if( !strcmp( keyword, "TEXTURE" ))
		{
			visual.texture = child;
			visual.has |= GBX_HAS_TEXTURE;
		}
		else if( !strcmp( keyword, "TEXTURE_RECT" ) || !strcmp( keyword, "TEXTURE_RECT_LTWH" ))
		{
			ReadFloats( child, visual.textureRect, 4 );

			if( !strcmp( keyword, "TEXTURE_RECT_LTWH" ))
			{
				visual.textureRect[2] += visual.textureRect[0];
				visual.textureRect[3] += visual.textureRect[1];
			}

			visual.has |= GBX_HAS_TEXTURE_RECT;
		}
		else if( !strcmp( keyword, "COLOR" ))
		{
			// always 0..255, unlike COLOR_MODULATE
			for( int i = 0; i < 4; i++ )
				visual.tint[i] = doc.ArgFloat( child, i, 255.0f ) / 255.0f;

			visual.has |= GBX_HAS_TINT;
		}
		else if( !strcmp( keyword, "ROTATION" ))
		{
			visual.rotation = doc.ArgFloat( child, 0, 0.0f );
			visual.has |= GBX_HAS_ROTATION;
		}
	}
}

// resets whatever it doesn't set: nothing is kept from the drawer it replaces
void CGbxGui::ReadDrawer( int drawer, gbx_visual_t &visual ) const
{
	static const char *const s_Across[3] = { "LEFT", "CENTER", "RIGHT" }, *const s_Down[3] = { "TOP", "CENTER", "BOTTOM" };
	const CGbxDocument &doc = m_Document;

	visual.has |= GBX_HAS_DRAWER;
	visual.captionPlaced = true;
	visual.captionFont = 0;
	visual.captionScale[0] = visual.captionScale[1] = 1.0f;
	visual.captionWrap = visual.captionTruncate = 0.0f;
	visual.captionShadow = false;
	visual.captionJustify = visual.captionVertical = GBX_JUSTIFY_START;
	for( int i = 0; i < 8; i++ )
		visual.captionColors[i] = 1.0f;

	for( int child = doc.FirstChild( drawer ); child != CGbxDocument::INVALID; child = doc.NextSibling( child ))
	{
		const char *keyword = doc.Node( child ).keyword;
		const char *word = doc.ArgString( child, 0 );

		if( !strcmp( keyword, "FONT" ))
			visual.captionFont = m_NodeLink[child] >= 0 ? m_NodeLink[child] : 0;
		else if( !strcmp( keyword, "SCALE" ))
			ReadFloats( child, visual.captionScale, 2 );
		else if( !strcmp( keyword, "COLORS" ))
		{
			ReadColor( child, 0, visual.captionColors );
			ReadColor( child, 4, visual.captionColors + 4 );
		}
		else if( !strcmp( keyword, "TRUNCATE" ))
			visual.captionTruncate = doc.ArgFloat( child, 0, 0.0f );
		else if( !strcmp( keyword, "WRAP" ))
			visual.captionWrap = doc.ArgFloat( child, 0, 0.0f );
		else if( !strcmp( keyword, "DROPSHADOW" ))
			visual.captionShadow = IsTrue( word );
		else if( !strcmp( keyword, "JUSTIFY" ) || !strcmp( keyword, "VERTICAL" ))
		{
			bool vertical = keyword[0] == 'V';

			for( int i = 0; i < 3; i++ )
			{
				if( !strcmp( word, vertical ? s_Down[i] : s_Across[i] ))
					( vertical ? visual.captionVertical : visual.captionJustify ) = i;
			}
		}
	}
}

void CGbxGui::ReadBlock( int block, gbx_visual_t &visual ) const
{
	static const char *const s_Events[GBX_EVENT_COUNT] = { "GET_FOCUS", "LOSE_FOCUS", "WHILE_FOCUS", "ON_RENDER", "GET_HOT", "LOSE_HOT" };
	const CGbxDocument &doc = m_Document;

	InitVisual( visual );

	for( int child = doc.FirstChild( block ); child != CGbxDocument::INVALID; child = doc.NextSibling( child ))
	{
		const gbx_node_t &node = doc.Node( child );
		const char *keyword = node.keyword;

		if( node.type == GBX_NODE_BLOCK )
		{
			if( !strcmp( keyword, "GUI_CAPTION" ))
				ReadCaption( child, visual );
			else if( !strcmp( keyword, "GUI_INPUT" ))
			{
				visual.input = child;
				visual.has |= GBX_HAS_INPUT;
			}
			else if( !strcmp( keyword, "MATERIAL_INFO" ))
				ReadMaterial( child, visual );
			else if( !strcmp( keyword, "GUI_CAPTION_DRAWER" ))
				ReadDrawer( child, visual );
			else if( !strcmp( keyword, "GUI_FRAME" ))
			{
				visual.frame = child;
				visual.has |= GBX_HAS_FRAME;
			}
			continue;
		}

		if( node.type == GBX_NODE_EVENT )
		{
			for( int i = 0; i < GBX_EVENT_COUNT; i++ )
			{
				if( !strcmp( keyword, s_Events[i] ))
				{
					visual.events[i] = child;
					visual.has |= GBX_HAS_EVENT << i;
				}
			}
			continue;
		}

		if( node.type != GBX_NODE_PROPERTY )
			continue;

		if( !strcmp( keyword, "SCREEN_RECT" ) || !strcmp( keyword, "SCREEN_RECT_LTWH" ))
		{
			ReadFloats( child, visual.screenRect, 4 );

			if( !strcmp( keyword, "SCREEN_RECT_LTWH" ))
			{
				visual.screenRect[2] += visual.screenRect[0];
				visual.screenRect[3] += visual.screenRect[1];
			}

			visual.has |= GBX_HAS_SCREEN_RECT;
		}
		else if( !strcmp( keyword, "TEXTURE_RECT" ))
		{
			ReadFloats( child, visual.textureRect, 4 );
			visual.has |= GBX_HAS_TEXTURE_RECT;
		}
		else if( !strcmp( keyword, "TEXTURE" ))
		{
			visual.texture = child;
			visual.has |= GBX_HAS_TEXTURE;
		}
		else if( !strcmp( keyword, "Z_PLANE" ))
		{
			visual.z = doc.ArgFloat( child, 0, 0.0f );
			visual.has |= GBX_HAS_Z;
		}
		else if( !strcmp( keyword, "COLOR_MODULATE" ))
		{
			ReadColor( child, 0, visual.color );
			visual.has |= GBX_HAS_COLOR;
		}
		else if( !strcmp( keyword, "BLEND_FUNC" ))
		{
			BlendOf( doc.ArgString( child, 0 ), doc.ArgString( child, 1 ), visual.blend );
			visual.has |= GBX_HAS_BLEND;
		}
	}
}

// blends a part both states have, else copies it from the one that has it
static void MixPart( int part, int count, float *out, const float *a, const float *b, int hasA, int hasB, float t )
{
	const float *one = hasA & part ? a : b;

	if( !(( hasA | hasB ) & part ))
		return;

	for( int i = 0; i < count; i++ )
		out[i] = ( hasA & hasB & part ) ? Mix( a[i], b[i], t ) : one[i];
}

// false if the dependency has no states
bool CGbxGui::StateOf( int dependency, gbx_visual_t &out ) const
{
	const CGbxDocument &doc = m_Document;
	float value = GetFloat( m_NodeLink[dependency] );
	bool linear = IsTrue( doc.ArgString( doc.FindChild( dependency, "STATE_SELECTION_LINEAR" ), 0 ));
	int first = doc.FindChild( dependency, "GUI_ELEMENT_STATE" );

	if( first == CGbxDocument::INVALID )
		return false;

	float firstAt = doc.ArgFloat( doc.FindChild( first, "DEPENDS_VALUE" ), 0, 0.0f );
	int below = NONE, above = NONE;
	float belowAt = 0.0f, aboveAt = 0.0f;

	// states aren't always written in order
	for( int state = first; state != CGbxDocument::INVALID; state = doc.FindChild( dependency, "GUI_ELEMENT_STATE", state ))
	{
		float at = doc.ArgFloat( doc.FindChild( state, "DEPENDS_VALUE" ), 0, 0.0f );

		if( at <= value )
		{
			if( below == NONE || at > belowAt )
			{
				below = state;
				belowAt = at;
			}
		}
		else if( above == NONE || at < aboveAt )
		{
			above = state;
			aboveAt = at;
		}
	}

	if( below == NONE )
	{
		below = first;
		belowAt = firstAt;
	}

	if( above == NONE )
	{
		above = first;
		aboveAt = firstAt;
	}

	gbx_visual_t a, b;
	float t = 0.0f;

	ReadBlock( below, a );

	if( above == below )
		b = a;
	else
		ReadBlock( above, b );

	if( linear )
	{
		float down = fabsf( belowAt - value ), up = fabsf( aboveAt - value );

		t = down + up > 0.0f ? down / ( down + up ) : 0.0f;
	}

	InitVisual( out );
	out.has = ( a.has | b.has ) & ( GBX_HAS_EVENT - 1 );

	MixPart( GBX_HAS_Z, 1, &out.z, &a.z, &b.z, a.has, b.has, t );
	out.z = (float)(int)out.z;
	MixPart( GBX_HAS_SCREEN_RECT, 4, out.screenRect, a.screenRect, b.screenRect, a.has, b.has, t );
	MixPart( GBX_HAS_TEXTURE_RECT, 4, out.textureRect, a.textureRect, b.textureRect, a.has, b.has, t );
	MixPart( GBX_HAS_COLOR, 4, out.color, a.color, b.color, a.has, b.has, t );
	MixPart( GBX_HAS_TINT, 4, out.tint, a.tint, b.tint, a.has, b.has, t );
	MixPart( GBX_HAS_ROTATION, 1, &out.rotation, &a.rotation, &b.rotation, a.has, b.has, t );

	// the rest isn't blended: the lower state's if it has it, else the upper one's
	const gbx_visual_t &texture = a.has & GBX_HAS_TEXTURE ? a : b, &blend = a.has & GBX_HAS_BLEND ? a : b;
	const gbx_visual_t &caption = a.has & GBX_HAS_CAPTION ? a : b, &drawer = a.has & GBX_HAS_DRAWER ? a : b;

	out.texture = texture.texture;
	out.blend = blend.blend;
	out.solid = blend.solid;
	out.frame = a.has & GBX_HAS_FRAME ? a.frame : b.frame;
	out.input = a.has & GBX_HAS_INPUT ? a.input : b.input;
	out.caption = caption.caption;

	// caption looks come with GUI_CAPTION on PS2 and with GUI_CAPTION_DRAWER in NightFire
	const gbx_visual_t &style = m_bPC ? drawer : caption;

	memcpy( out.captionScale, style.captionScale, sizeof( out.captionScale ));
	memcpy( out.captionColors, style.captionColors, sizeof( out.captionColors ));
	out.captionWrap = style.captionWrap;
	out.captionPlaced = drawer.captionPlaced;
	out.captionFont = drawer.captionFont;
	out.captionJustify = drawer.captionJustify;
	out.captionVertical = drawer.captionVertical;
	out.captionTruncate = drawer.captionTruncate;
	out.captionShadow = drawer.captionShadow;

	// events: the lower state's while the value is on it, the upper one's once there if the lower has none
	for( int i = 0; i < GBX_EVENT_COUNT; i++ )
	{
		int bit = GBX_HAS_EVENT << i;

		if(( a.has & bit ) && t < 0.01f )
			out.events[i] = a.events[i];
		else if( !( a.has & bit ) && ( b.has & bit ) && t > 0.99f )
			out.events[i] = b.events[i];
		else
			continue;

		out.has |= bit;
	}

	return true;
}

// strip: a state without COLOR_MODULATE resets the element's colour, as the games do
void CGbxGui::ApplySettings( gbx_visual_t &now, const gbx_visual_t &s, bool strip ) const
{
	int has = s.has;

	if( has & GBX_HAS_Z )
		now.z = s.z;

	if( has & GBX_HAS_COLOR )
		memcpy( now.color, s.color, sizeof( now.color ));
	else if( strip )
	{
		now.color[0] = now.color[1] = now.color[2] = now.color[3] = 1.0f;
		now.has &= ~GBX_HAS_COLOR;
	}

	if( has & GBX_HAS_SCREEN_RECT )
	{
		memcpy( now.screenRect, s.screenRect, sizeof( now.screenRect ));
		now.hasScreenRect = true;
	}

	if( has & GBX_HAS_TEXTURE_RECT )
	{
		memcpy( now.textureRect, s.textureRect, sizeof( now.textureRect ));
		now.hasTextureRect = true;
	}

	if( has & GBX_HAS_TEXTURE )
		now.texture = s.texture;

	if( has & GBX_HAS_BLEND )
	{
		now.blend = s.blend;
		now.solid = s.solid;
	}

	if( has & GBX_HAS_TINT )
		memcpy( now.tint, s.tint, sizeof( now.tint ));

	if( has & GBX_HAS_ROTATION )
		now.rotation = s.rotation;

	if( has & GBX_HAS_FRAME )
		now.frame = s.frame;

	if( has & GBX_HAS_INPUT )
		now.input = s.input;

	if( has & GBX_HAS_CAPTION )
		now.caption = s.caption;

	if( has & ( m_bPC ? GBX_HAS_DRAWER : GBX_HAS_CAPTION ))
	{
		memcpy( now.captionScale, s.captionScale, sizeof( now.captionScale ));
		memcpy( now.captionColors, s.captionColors, sizeof( now.captionColors ));
		now.captionWrap = s.captionWrap;
	}

	if( has & GBX_HAS_DRAWER )
	{
		now.captionPlaced = s.captionPlaced;
		now.captionFont = s.captionFont;
		now.captionJustify = s.captionJustify;
		now.captionVertical = s.captionVertical;
		now.captionTruncate = s.captionTruncate;
		now.captionShadow = s.captionShadow;
	}

	for( int i = 0; i < GBX_EVENT_COUNT; i++ )
	{
		if( has & ( GBX_HAS_EVENT << i ))
			now.events[i] = s.events[i];
	}

	now.has |= has;
}

void CGbxGui::ApplyDependencies( int element )
{
	const CGbxDocument &doc = m_Document;
	element_t &info = m_Elements[element];
	gbx_visual_t settings;

	SetSpecial( m_iVarElementState, "", (float)ElementState( element ));

	for( int child = doc.FindChild( info.node, "GUI_DEPENDENCY" ); child != CGbxDocument::INVALID; child = doc.FindChild( info.node, "GUI_DEPENDENCY", child ))
	{
		if( StateOf( child, settings ))
			ApplySettings( info.now, settings, true );
	}
}

void CGbxGui::ResolveElement( int element, gbx_visual_t &visual )
{
	ApplyDependencies( element );
	visual = m_Elements[element].now;
}

void CGbxGui::ResolveScreen( int screen, gbx_visual_t &visual ) const
{
	// a screen's own TEXTURE fills it
	InitVisual( visual );
	visual.screenRect[2] = m_flScreenWidth;
	visual.screenRect[3] = m_flScreenHeight;
	visual.hasScreenRect = true;
	visual.z = 1.0f;

	gbx_visual_t own;

	ReadBlock( m_Screens[screen].node, own );
	own.has &= ~GBX_HAS_SCREEN_RECT;
	ApplySettings( visual, own, false );
}

// TEXT is a printf format, PARAMS the variables it prints; without PARAMS the text is taken as written
void CGbxGui::FormatCaption( int caption, CUtlVector<char> &text ) const
{
	const CGbxDocument &doc = m_Document;
	const char *format = doc.ArgString( doc.FindChild( caption, "TEXT" ), 0 );
	int params = doc.FindChild( caption, "PARAMS" );
	int numParams = doc.NumArgs( params ), param = 0;

	text.RemoveAll();

	if( params == CGbxDocument::INVALID )
	{
		text.AddMultipleToTail( (int)strlen( format ) + 1, format );
		return;
	}

	for( const char *p = format; *p; )
	{
		if( *p != '%' )
		{
			text.AddToTail( *p++ );
			continue;
		}

		char spec[24], piece[128];
		int length = 0;
		const char *q = p + 1;

		spec[length++] = '%';
		while( *q && strchr( "-+ #0123456789.", *q ) && length < (int)sizeof( spec ) - 2 )
			spec[length++] = *q++;

		char conversion = *q;

		if( conversion == '%' )
		{
			text.AddToTail( '%' );
			p = q + 1;
			continue;
		}

		// PARAMS that aren't variables are skipped
		int variable = NONE;

		while( param < numParams && variable == NONE )
			variable = FindVariable( doc.ArgString( params, param++ ));

		if( !conversion || !strchr( "sdifFeEgG", conversion ))
		{
			text.AddToTail( *p++ );
			continue;
		}

		p = q + 1;

		if( variable == NONE )
			continue;

		// the kind of the variable overrides the conversion letter
		int kind = m_Variables[variable].kind;

		// spec is the script's own, flags, width and precision
#if __GNUC__ || __clang__
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wformat-nonliteral"
#endif
		if( kind >= VAR_STRING && kind != VAR_MOVIE )
		{
			spec[length++] = 's';
			spec[length] = 0;
			snprintf( piece, sizeof( piece ), spec, GetString( variable ));
		}
		else if( kind == VAR_INTEGER || conversion == 'd' || conversion == 'i' )
		{
			spec[length++] = 'd';
			spec[length] = 0;
			snprintf( piece, sizeof( piece ), spec, (int)GetFloat( variable ));
		}
		else if( conversion == 's' )
			snprintf( piece, sizeof( piece ), "%g", GetFloat( variable ));
		else
		{
			spec[length++] = conversion;
			spec[length] = 0;
			snprintf( piece, sizeof( piece ), spec, (double)GetFloat( variable ));
		}
#if __GNUC__ || __clang__
#pragma GCC diagnostic pop
#endif

		text.AddMultipleToTail( (int)strlen( piece ), piece );
	}

	text.AddToTail( '\0' );
}

// \n is a line break, \NAME a picture from glyphs.txt such as \X_BUTTON
void CGbxGui::SplitText( const char *text, const CGbxFont &font )
{
	textitem_t item;

	m_Items.RemoveAll();

	for( const char *p = text; *p; )
	{
		item.kind = TEXT_CHAR;
		item.code = (unsigned char)*p;

		if( *p == '\\' )
		{
			int length = 0;

			while( IsNameChar( p[1 + length] ))
				length++;

			int picture = length ? m_Pictures.Find( p + 1, length ) : -1;

			if( picture >= 0 )
			{
				const gbx_picture_t &info = m_Pictures.Get( picture );

				item.kind = TEXT_PICTURE;
				item.code = picture;
				item.width = fabsf( info.rect[2] - info.rect[0] );
				m_Items.AddToTail( item );
				p += 1 + length;
				continue;
			}

			// "\nPress": no blank needed after the n
			if( p[1] == 'n' || p[1] == 'N' )
			{
				item.kind = TEXT_NEWLINE;
				item.width = 0.0f;
				m_Items.AddToTail( item );
				p += 2;
				continue;
			}
		}
		else if( *p == '\n' )
		{
			item.kind = TEXT_NEWLINE;
		}
		else if( *p == ' ' || *p == '\t' )
		{
			item.kind = TEXT_SPACE;
			item.code = ' ';
		}
		else if( *p == '\r' )
		{
			p++;
			continue;
		}

		// NightFire draws the font's first character for one it doesn't have
		if( m_bPC && item.kind != TEXT_NEWLINE && font.Glyph((unsigned char)item.code ).w == 0 )
			item.code = 0;

		item.width = item.kind == TEXT_NEWLINE ? 0.0f : font.Glyph((unsigned char)item.code ).w;
		m_Items.AddToTail( item );
		p++;
	}
}

float CGbxGui::Advance( const textitem_t &item, const gbx_visual_t &visual ) const
{
	if( item.kind == TEXT_NEWLINE )
		return 0.0f;

	// NightFire leaves a texel between characters and keeps to whole units
	if( visual.captionPlaced && item.kind != TEXT_PICTURE )
		return (float)(int)(( item.width + 1.0f ) * visual.captionScale[0] );

	return item.width * visual.captionScale[0];
}

// wrap breaks lines before the word that would pass it, truncate cuts a line and ends it in three dots; 0 is off
void CGbxGui::BreakLines( const gbx_visual_t &visual, const CGbxFont &font, float wrap, float truncate )
{
	textline_t line = { 0, 0, 0.0f, false };
	textitem_t dot = { TEXT_CHAR, '.', (float)font.Glyph( '.' ).w };
	int count = m_Items.Count();
	float dots = 3.0f * Advance( dot, visual );
	float x = 0.0f;
	bool cut = false; // the rest of this line was truncated

	m_Lines.RemoveAll();

	for( int i = 0; i < count; )
	{
		const textitem_t &first = m_Items[i];

		if( first.kind == TEXT_NEWLINE )
		{
			if( !cut )
			{
				line.end = i;
				m_Lines.AddToTail( line );
			}

			line.first = ++i;
			line.width = x = 0.0f;
			line.cut = cut = false;
			continue;
		}

		if( cut )
		{
			i++;
			continue;
		}

		if( first.kind == TEXT_SPACE )
		{
			x += Advance( first, visual );
			i++;
			continue;
		}

		int end = i;
		float width = 0.0f, last = 0.0f;

		for( ; end < count && ( m_Items[end].kind == TEXT_CHAR || m_Items[end].kind == TEXT_PICTURE ); end++ )
		{
			last = Advance( m_Items[end], visual );
			width += last;
		}

		// NightFire measures the word without its last character
		float reach = x + width - ( visual.captionPlaced ? last : 0.0f );

		if( wrap > 0.0f && x > 0.0f && reach > wrap )
		{
			line.end = i;
			m_Lines.AddToTail( line );
			line.first = i;
			line.width = x = 0.0f;
		}

		if( truncate > 0.0f && x + width > truncate )
		{
			for( ; i < end && x + Advance( m_Items[i], visual ) + dots <= truncate; i++ )
				x += Advance( m_Items[i], visual );

			line.end = i;
			line.width = x + dots;
			line.cut = true;
			m_Lines.AddToTail( line );
			cut = true;
			continue;
		}

		x += width;
		line.width = x; // trailing blanks don't count
		i = end;
	}

	if( !cut )
	{
		line.end = count;
		m_Lines.AddToTail( line );
	}
}

void CGbxGui::ForgetImages()
{
	for( int i = 0; i < m_Images.Count(); i++ )
	{
		m_Images[i].handle = 0;
		m_Images[i].tried = false;
	}
}

CGbxGui::image_t *CGbxGui::Image( int index )
{
	if( index < 0 || index >= m_Images.Count( ))
		return NULL;

	image_t &image = m_Images[index];

	if( !image.tried )
	{
		char path[512];

		image.tried = true;
		AssetPath( image.name.Get(), ".png", path, sizeof( path ));
		image.handle = m_pDevice->LoadImage( path, image.width, image.height );

		if( !image.handle )
			Report( GBX_WARNING, NONE, "cannot load the texture %s (looked for %s)", image.name.Get(), path );
		else if( image.width <= 0 || image.height <= 0 )
			image.handle = 0;
	}

	return image.handle ? &image : NULL;
}

// may grow m_Images, invalidating other image_t pointers
CGbxGui::image_t *CGbxGui::ImageByName( const char *name )
{
	return Image( AddImage( name ));
}

CGbxGui::image_t *CGbxGui::ImageOfTexture( int texture )
{
	int link = m_NodeLink[texture];

	if( link > LINK_VARIABLE )
		return Image( link );

	// movies aren't played
	int variable = LINK_VARIABLE - link;
	const char *name = GetString( variable );

	return name[0] && m_Variables[variable].kind != VAR_MOVIE ? ImageByName( name ) : NULL;
}

void CGbxGui::Draw( IGbxDevice *device, int x, int y, int width, int height )
{
	if( !m_bLoaded || !device || m_iScreen == NONE )
		return;

	if( device != m_pDevice )
	{
		ForgetImages();
		m_pDevice = device;
	}

	if( m_iRendered != m_iScreen )
		RenderScreen( false );

	gbx_visual_t background;

	m_Painter.Begin( device, x, y, width, height, m_flScreenWidth, m_flScreenHeight );
	ResolveScreen( m_iScreen, background );
	DrawVisual( background, false );

	for( int i = 0; i < m_Order.Count(); i++ )
		DrawVisual( m_Elements[m_Order[i]].drawn, m_Order[i] == m_iFocus );

	m_Painter.End();
}

bool CGbxGui::DrawCursor( IGbxDevice *device, int x, int y, int width, int height )
{
	const CGbxDocument &doc = m_Document;
	int cursor = m_bLoaded ? doc.FindChild( CGbxDocument::ROOT, "GUI_CURSOR" ) : CGbxDocument::INVALID;

	if( cursor == CGbxDocument::INVALID || !device || m_flPointerX < 0.0f || m_flPointerY < 0.0f )
		return false;

	if( device != m_pDevice )
	{
		ForgetImages();
		m_pDevice = device;
	}

	gbx_visual_t visual, own;
	int hotspot = doc.FindChild( cursor, "HOTSPOT" ), size = doc.FindChild( cursor, "SIZE" );

	InitVisual( visual );
	ReadBlock( cursor, own );
	ApplySettings( visual, own, false );
	visual.z = 1.0f;
	visual.screenRect[0] = m_flPointerX - doc.ArgFloat( hotspot, 0 );
	visual.screenRect[1] = m_flPointerY - doc.ArgFloat( hotspot, 1 );
	visual.screenRect[2] = visual.screenRect[0] + doc.ArgFloat( size, 0, 32.0f );
	visual.screenRect[3] = visual.screenRect[1] + doc.ArgFloat( size, 1, 32.0f );
	visual.hasScreenRect = true;

	m_Painter.Begin( device, x, y, width, height, m_flScreenWidth, m_flScreenHeight );
	DrawVisual( visual, false );
	m_Painter.End();
	return true;
}

void CGbxGui::DrawVisual( const gbx_visual_t &visual, bool focused )
{
	if( visual.hasScreenRect && ( visual.solid || visual.texture != NONE ))
	{
		const float color[4] = { visual.color[0] * visual.tint[0], visual.color[1] * visual.tint[1],
			visual.color[2] * visual.tint[2], visual.color[3] * visual.tint[3] };

		if( visual.solid )
			m_Painter.Fill( visual.screenRect, color );
		else
		{
			image_t *image = ImageOfTexture( visual.texture );

			if( image )
			{
				const float whole[4] = { 0.0f, 0.0f, (float)image->width, (float)image->height };

				m_Painter.Image( image->handle, image->width, image->height, visual.screenRect,
					visual.hasTextureRect ? visual.textureRect : whole, color, visual.blend, visual.rotation );
			}
		}
	}

	if( visual.frame != NONE )
		DrawFrame( visual );

	if( visual.caption != NONE )
		DrawCaption( visual, focused );
}

/*
=================
CGbxGui::DrawFrame

Nine pieces clockwise from the top left corner, the middle last. Corners are
BLOCKSIZE, the frame's own rect is relative to the element's top left corner.
=================
*/
void CGbxGui::DrawFrame( const gbx_visual_t &visual )
{
	static const unsigned char s_Column[9] = { 0, 1, 2, 2, 2, 1, 0, 0, 1 }, s_Row[9] = { 0, 0, 0, 1, 2, 2, 2, 1, 1 };
	const CGbxDocument &doc = m_Document;
	int frame = visual.frame;
	int texture = doc.FindChild( frame, "TEXTURE" ), rects = doc.FindChild( frame, "TEXTURE_RECT" );
	int colors = doc.FindChild( frame, "COLORS" ), place = doc.FindChild( frame, "SCREEN_RECT_LTWH" );
	int block = doc.FindChild( frame, "BLOCKSIZE" );
	bool sizes = false, texelSizes = false;

	if( place == CGbxDocument::INVALID )
		place = doc.FindChild( frame, "SCREEN_RECT" );
	else
		sizes = true;

	if( rects == CGbxDocument::INVALID )
	{
		rects = doc.FindChild( frame, "TEXTURE_RECT_LTWH" );
		texelSizes = true;
	}

	if( texture == CGbxDocument::INVALID || place == CGbxDocument::INVALID || !visual.hasScreenRect )
		return;

	image_t *image = ImageOfTexture( texture );

	if( !image )
		return;

	float left = visual.screenRect[0] + doc.ArgFloat( place, 0 ), top = visual.screenRect[1] + doc.ArgFloat( place, 1 );
	float right = sizes ? left + doc.ArgFloat( place, 2 ) : visual.screenRect[0] + doc.ArgFloat( place, 2 );
	float bottom = sizes ? top + doc.ArgFloat( place, 3 ) : visual.screenRect[1] + doc.ArgFloat( place, 3 );
	float blockX = doc.ArgFloat( block, 0 ), blockY = doc.ArgFloat( block, 1 );
	const float xs[4] = { left, left + blockX, right - blockX, right }, ys[4] = { top, top + blockY, bottom - blockY, bottom };
	gbx_blend_t blend = !strcmp( doc.ArgString( doc.FindChild( frame, "MATERIAL" ), 0 ), "spr_additive" ) ? GBX_BLEND_ADD : GBX_BLEND_ALPHA;

	for( int i = 0; i < 9; i++ )
	{
		const float rect[4] = { xs[s_Column[i]], ys[s_Row[i]], xs[s_Column[i] + 1], ys[s_Row[i] + 1] };
		float texels[4] = { 0.0f, 0.0f, (float)image->width, (float)image->height };
		float color[4] = { 1.0f, 1.0f, 1.0f, 1.0f };

		if( doc.NumArgs( rects ) >= i * 4 + 4 )
		{
			for( int k = 0; k < 4; k++ )
				texels[k] = doc.ArgFloat( rects, i * 4 + k );

			if( texelSizes )
			{
				texels[2] += texels[0];
				texels[3] += texels[1];
			}
		}

		if( doc.NumArgs( colors ) >= i * 4 + 4 )
			ReadColor( colors, i * 4, color );

		for( int k = 0; k < 4; k++ )
			color[k] *= visual.color[k];

		m_Painter.Image( image->handle, image->width, image->height, rect, texels, color, blend );
	}
}

void CGbxGui::DrawCaption( const gbx_visual_t &visual, bool focused )
{
	const CGbxFont &font = *m_Fonts[visual.captionFont].font;

	if( !font.IsLoaded( ))
	{
		ReportOnce( font.Name(), GBX_ERROR, visual.caption, "a caption needs the font %s, which cannot be read", font.Name( ));
		return;
	}

	float color[4];

	memcpy( color, visual.captionColors + ( focused ? 0 : 4 ), sizeof( color ));

	// the only thing PS2 fades; NightFire keeps the fade but never uses it
	if( !m_bPC )
		color[3] *= m_flFade;

	// NightFire's COLOR_MODULATE tints the text too
	if( visual.captionPlaced )
	{
		for( int i = 0; i < 4; i++ )
			color[i] *= visual.color[i];
	}

	if( color[3] <= 0.0f || !Image( m_Fonts[visual.captionFont].image ))
		return;

	FormatCaption( visual.caption, m_Text );
	SplitText( m_Text.Base(), font );

	const float *rect = visual.screenRect;
	float left = visual.hasScreenRect ? rect[0] : 0.0f, top = visual.hasScreenRect ? rect[1] : 0.0f;
	float bottom = visual.hasScreenRect ? rect[3] : 0.0f;

	if( !visual.captionPlaced )
	{
		// PS2: text starts at the rect's top left, the other corner is unused and WRAP is a screen x
		float lineHeight = font.Height() * visual.captionScale[1];
		float y = top;

		BreakLines( visual, font, visual.captionWrap > left ? visual.captionWrap - left : 0.0f, 0.0f );

		for( int i = 0; i < m_Lines.Count(); i++, y += lineHeight )
			DrawText( m_Lines[i], left, y, visual, color, true );
		return;
	}

	// NightFire: WRAP and TRUNCATE are widths and also the width JUSTIFY uses, the rect's right edge is unused
	float lineHeight = (float)(int)( font.Height() * visual.captionScale[1] );
	float width = visual.captionTruncate > 0.0f ? visual.captionTruncate : visual.captionWrap;
	float height = 0.0f;

	BreakLines( visual, font, visual.captionTruncate > 0.0f ? 0.0f : visual.captionWrap, visual.captionTruncate );

	// an empty line takes no room
	for( int i = 0; i < m_Lines.Count(); i++ )
		height += m_Lines[i].end > m_Lines[i].first ? lineHeight : 0.0f;

	float y = top;

	if( visual.captionVertical == GBX_JUSTIFY_CENTER )
		y = top + ( bottom - top - height ) * 0.5f;
	else if( visual.captionVertical == GBX_JUSTIFY_END )
		y = bottom - height;

	for( int i = 0; i < m_Lines.Count(); i++ )
	{
		const textline_t &line = m_Lines[i];
		float x = left;

		if( line.end <= line.first )
			continue;

		if( width > 0.0f && visual.captionJustify == GBX_JUSTIFY_CENTER )
			x = left + ( width - line.width ) * 0.5f;
		else if( width > 0.0f && visual.captionJustify == GBX_JUSTIFY_END )
			x = left + ( width - line.width );

		if( visual.captionShadow )
		{
			static const float s_ShadowOffsets[3] = { -1.0f, 1.0f, 2.0f }, s_ShadowAlpha[3] = { 0.2f, 0.7f, 0.2f };

			for( int k = 0; k < 3; k++ )
			{
				const float shadow[4] = { 0.0f, 0.0f, 0.0f, color[3] * s_ShadowAlpha[k] };

				DrawText( line, x + s_ShadowOffsets[k], y + s_ShadowOffsets[k], visual, shadow, false );
			}
		}

		DrawText( line, x, y, visual, color, true );
		y += lineHeight;
	}
}

void CGbxGui::DrawText( const textline_t &line, float x, float y, const gbx_visual_t &visual, const float *color, bool pictures )
{
	const CGbxFont &font = *m_Fonts[visual.captionFont].font;
	float scaleX = visual.captionScale[0], scaleY = visual.captionScale[1];
	float lineHeight = font.Height() * scaleY;
	int count = line.end - line.first + ( line.cut ? 3 : 0 );

	for( int i = 0; i < count; i++ )
	{
		textitem_t dot = { TEXT_CHAR, '.', (float)font.Glyph( '.' ).w };
		const textitem_t &item = line.first + i < line.end ? m_Items[line.first + i] : dot;

		if( item.kind == TEXT_CHAR )
		{
			const gbx_glyph_t &glyph = font.Glyph((unsigned char)item.code );
			image_t *sheet = Image( m_Fonts[visual.captionFont].image );

			if( sheet && visual.captionPlaced && glyph.w > 0 )
			{
				// NightFire: the glyph and the texel after it, a whole line high
				const float rect[4] = { x, y, x + ( glyph.w + 1 ) * scaleX, y + font.Height() * scaleY };
				const float texels[4] = { (float)glyph.x, (float)glyph.y, (float)( glyph.x + glyph.w + 1 ), (float)( glyph.y + font.Height( )) };

				m_Painter.Image( sheet->handle, sheet->width, sheet->height, rect, texels, color, GBX_BLEND_ALPHA );
			}
			else if( sheet && !visual.captionPlaced && glyph.w > 1 && glyph.h > 1 )
			{
				// glyphs touch on the PS2 sheets: inset half a texel so filtering doesn't pull in the neighbours
				const float inX = 0.5f * scaleX, inY = 0.5f * scaleY;
				const float rect[4] = { x + inX, y + inY, x + glyph.w * scaleX - inX, y + glyph.h * scaleY - inY };
				const float texels[4] = { glyph.x + 0.5f, glyph.y + 0.5f, glyph.x + glyph.w - 0.5f, glyph.y + glyph.h - 0.5f };

				m_Painter.Image( sheet->handle, sheet->width, sheet->height, rect, texels, color, GBX_BLEND_ALPHA );
			}
		}
		else if( item.kind == TEXT_PICTURE && pictures )
		{
			const gbx_picture_t &picture = m_Pictures.Get( item.code );
			image_t *image = ImageByName( picture.texture );

			if( image )
			{
				float height = fabsf( picture.rect[3] - picture.rect[1] ) * scaleY;
				float offset = ( lineHeight - height ) * 0.5f;
				const float rect[4] = { x, y + offset, x + item.width * scaleX, y + offset + height };
				const float white[4] = { 1.0f, 1.0f, 1.0f, color[3] };

				m_Painter.Image( image->handle, image->width, image->height, rect, picture.rect, white, GBX_BLEND_ALPHA );
			}
		}

		x += Advance( item, visual );
	}
}
