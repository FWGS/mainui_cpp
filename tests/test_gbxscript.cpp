/*
test_gbxscript.cpp - tests for the Gearbox GUI script reader (gbxgui/)

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.
*/

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "GbxDocument.h"
#include "gbxtest.h"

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

		FILE *f = fopen( path, "rb" );

		if( !f )
		{
			// the game data on disk has lower case file names
			CUtlVector<char> lower;
			lower.AddMultipleToTail( (int)strlen( path ) + 1, path );

			char *base = strrchr( lower.Base(), '/' );
			base = base ? base + 1 : lower.Base();

			for( int i = 0; base[i]; i++ )
				base[i] = (char)tolower( (unsigned char)base[i] );

			f = fopen( lower.Base(), "rb" );
		}

		if( !f )
			return false;

		char chunk[65536];
		size_t got;

		while(( got = fread( chunk, 1, sizeof( chunk ), f )) > 0 )
			out.AddMultipleToTail( (int)got, chunk );

		fclose( f );
		return true;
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
		return strstr( Log(), text ) != NULL;
	}

	const char *Log()
	{
		// the NUL stays in the allocation, just past Count()
		m_Log.AddToTail( 0 );
		m_Log.Remove( m_Log.Count() - 1 );
		return m_Log.Count() ? m_Log.Base() : "";
	}

	void Reset()
	{
		m_Log.RemoveAll();
		m_iWarnings = m_iErrors = 0;
	}

	int m_iWarnings;
	int m_iErrors;

private:
	struct file_t
	{
		const char *name;
		const char *text;
	};

	CUtlVector<file_t> m_Files;
	CUtlVector<char> m_Log;
};

// with the skipped tokens this has to add up to NumTokens()
static int CountTreeTokens( const CGbxDocument &doc )
{
	int count = 0;

	for( int i = 1; i < doc.NumNodes(); i++ )
	{
		const gbx_node_t &node = doc.Node( i );

		count += 1 + node.numArgs;

		// the END of an unknown block is counted as skipped
		if( node.terminated && !( node.type == GBX_NODE_BLOCK && !node.def ))
			count++;
	}

	return count;
}

static void DumpNode( const CGbxDocument &doc, int index, int depth )
{
	static const char *const s_Types[] = { "block", "prop", "command", "event", "list", "flag" };
	const gbx_node_t &node = doc.Node( index );

	if( index != CGbxDocument::ROOT )
	{
		printf( "%*s%s", depth * 2, "", node.keyword );

		for( int i = 0; i < node.numArgs; i++ )
		{
			const gbx_arg_t &arg = doc.Arg( index, i );
			printf( arg.quoted ? " \"%s\"" : " %s", arg.text );
		}

		printf( "   <%s%s>\n", s_Types[node.type], node.def || node.type == GBX_NODE_EVENT || node.type == GBX_NODE_FLAG || node.type == GBX_NODE_COMMAND ? "" : ", unknown" );
	}

	for( int child = doc.FirstChild( index ); child != CGbxDocument::INVALID; child = doc.NextSibling( child ))
		DumpNode( doc, child, depth + 1 );
}

static bool Parse( CGbxDocument &doc, CTestHost &host, const char *text )
{
	host.Reset();
	bool ok = doc.LoadBuffer( &host, "test", text, (int)strlen( text ));

	CHECK_INT( CountTreeTokens( doc ) + doc.NumSkippedTokens(), doc.NumTokens( ));
	return ok;
}

// path is like "GUI_SCREEN/GUI_GENERIC/NAME"
static int Find( const CGbxDocument &doc, const char *path, int node = CGbxDocument::ROOT )
{
	char buffer[256];

	V_strncpy( buffer, path, sizeof( buffer ));

	for( char *word = strtok( buffer, "/" ); word && node != CGbxDocument::INVALID; word = strtok( NULL, "/" ))
		node = doc.FindChild( node, word );

	return node;
}

static int CountChildren( const CGbxDocument &doc, int node )
{
	int count = 0;

	for( int child = doc.FirstChild( node ); child != CGbxDocument::INVALID; child = doc.NextSibling( child ))
		count++;

	return count;
}

struct expect_t
{
	const char *text;
	int line;
	bool quoted;
	bool unterminated;
};

static void CheckTokens( const char *source, int length, const expect_t *expect, int count, int line )
{
	CUtlVector<char> buffer;
	CGbxLexer lexer;
	gbx_token_t token;
	int i = 0;

	buffer.AddMultipleToTail( length, source );
	buffer.AddToTail( 0 );
	lexer.Init( buffer.Base(), length );

	for( ; lexer.Next( token ); i++ )
	{
		if( i >= count )
		{
			g_iFailures++;
			printf( "FAILED %s:%d: extra token \"%s\"\n", __FILE__, line, token.text );
			continue;
		}

		g_iChecks++;
		if( strcmp( token.text, expect[i].text ) || token.line != expect[i].line || token.quoted != expect[i].quoted || token.unterminated != expect[i].unterminated )
		{
			g_iFailures++;
			printf( "FAILED %s:%d: token %d is %s%s%s on line %d%s, wanted %s%s%s on line %d%s\n", __FILE__, line, i, token.quoted ? "\"" : "", token.text, token.quoted ? "\"" : "", token.line, token.unterminated ? " (open)" : "", expect[i].quoted ? "\"" : "", expect[i].text, expect[i].quoted ? "\"" : "", expect[i].line, expect[i].unterminated ? " (open)" : "" );
		}
	}

	g_iChecks++;
	if( i < count )
	{
		g_iFailures++;
		printf( "FAILED %s:%d: got %d tokens, wanted %d\n", __FILE__, line, i, count );
	}
}

#define CHECK_TOKENS( source, ... ) \
	do \
	{ \
		static const expect_t s_Expect[] = { __VA_ARGS__ }; \
		CheckTokens( source, (int)sizeof( source ) - 1, s_Expect, (int)V_ARRAYSIZE( s_Expect ), __LINE__ ); \
	} while( 0 )

#define CHECK_NO_TOKENS( source ) CheckTokens( source, (int)sizeof( source ) - 1, NULL, 0, __LINE__ )

static void TestLexer()
{
	CHECK_TOKENS( "GUI_SCREEN\n\tNAME  MainMenu\r\nEND",
		{ "GUI_SCREEN", 1, false, false }, { "NAME", 2, false, false }, { "MainMenu", 2, false, false }, { "END", 3, false, false } );

	// comments: whole line, after code, glued to a word
	CHECK_TOKENS( "# heading\nMAX_VALUE 1  #PAL\nf######\nNAME x#y z\nEND",
		{ "MAX_VALUE", 2, false, false }, { "1", 2, false, false }, { "f", 3, false, false },
		{ "NAME", 4, false, false }, { "x", 4, false, false }, { "END", 5, false, false } );

	// strings: spaces kept, # is text, no escapes
	CHECK_TOKENS( "TEXT \"Press \\X_BUTTON # now\" KEY_REP 92 \"\\\" END \"\"",
		{ "TEXT", 1, false, false }, { "Press \\X_BUTTON # now", 1, true, false }, { "KEY_REP", 1, false, false },
		{ "92", 1, false, false }, { "\\", 1, true, false }, { "END", 1, false, false }, { "", 1, true, false } );

	// an unclosed string ends with its line
	CHECK_TOKENS( "SAVE \"nightfire\"\" END\r\nNEXT \"open\nLAST",
		{ "SAVE", 1, false, false }, { "nightfire", 1, true, false }, { " END", 1, true, true },
		{ "NEXT", 2, false, false }, { "open", 2, true, true }, { "LAST", 3, false, false } );

	// a quote ends a word and starts a string
	CHECK_TOKENS( "a\"b c\"d", { "a", 1, false, false }, { "b c", 1, true, false }, { "d", 1, false, false } );

	// NUL ends the text
	CHECK_TOKENS( "END\n\0GARBAGE", { "END", 1, false, false } );
	CHECK_TOKENS( "A B\0C", { "A", 1, false, false }, { "B", 1, false, false } );
	CHECK_TOKENS( "\"open\0C", { "open", 1, true, true } );

	CHECK_NO_TOKENS( "" );
	CHECK_NO_TOKENS( " \t\r\n# nothing\n" );
}

static const char *Preprocess( CTestHost &host, const char *name, CUtlVector<char> &out, CGbxSourceMap &map, int *errors = NULL )
{
	host.Reset();
	out.RemoveAll();
	map.Clear();

	CGbxPreprocessor pre( &host, out, map );
	bool ok = pre.ProcessFile( name );

	CHECK( ok );
	if( errors )
		*errors = pre.NumErrors();

	out.AddToTail( 0 );
	return out.Base();
}

static void TestPreprocessor()
{
	CTestHost host;
	CUtlVector<char> out;
	CGbxSourceMap map;
	int errors;

	// whole words only, inside strings too, bodies trimmed and rescanned
	host.AddFile( "words.txt",
		"!define SAVE          Quick Save\n"
		"!define SAVE_WARNING  Saving...   \n"
		"!define WHITE\t1.0 1.0 1.0 1.0\n"
		"!define COLORS_WHITE  WHITE WHITE\n"
		"TEXT \"SAVE\" \"SAVE_WARNING\" SAVE_ SAVED 2SAVE $SAVE\n"
		"COLORS COLORS_WHITE\n" );
	CHECK_STR( Preprocess( host, "words.txt", out, map, &errors ),
		"\n\n\n\n"
		"TEXT \"Quick Save\" \"Saving...\" SAVE_ SAVED 2SAVE $Quick Save\n"
		"COLORS 1.0 1.0 1.0 1.0 1.0 1.0 1.0 1.0\n" );
	CHECK_INT( errors, 0 );
	CHECK_INT( map.NumLines(), 6 );
	CHECK_INT( map.Line( 5 ), 5 );

	// redefinition; a self-referencing macro does not recurse
	host.AddFile( "redefine.txt", "!define A 1\nA\n!define A 2\nA\n!define B B C\n!define C B\nB\n" );
	CHECK_STR( Preprocess( host, "redefine.txt", out, map ), "\n1\n\n2\n\n\nB B\n" );

	// empty body
	host.AddFile( "empty.txt", "!define NOTHING\n[NOTHING]\n" );
	CHECK_STR( Preprocess( host, "empty.txt", out, map ), "\n[]\n" );

	// backslash continuation, still one output line per input line
	host.AddFile( "continue.txt",
		"!define BOX GUI_GENERIC \\\r\n"
		"\tNAME Box \\\r\n"
		"END\r\n"
		"BOX\r\n"
		"after\r\n" );
	CHECK_STR( Preprocess( host, "continue.txt", out, map ), "\n\n\nGUI_GENERIC  \tNAME Box  END\nafter\n" );
	CHECK_INT( map.Line( 4 ), 4 );
	CHECK_INT( map.Line( 5 ), 5 );

	// !include: next to the includer, any letter case, macros carry over both ways
	host.AddFile( "gui/pausestr.txt", "#strings\n!define RESUME Resume Game\n" );
	host.AddFile( "gui/pause.txt", "!define SCALE_BIG 1.5 1.5\n!include \"PauseStr.txt\"\nTEXT \"RESUME\"\nSCALE SCALE_BIG\n" );
	CHECK_STR( Preprocess( host, "gui/pause.txt", out, map, &errors ), "\n\n#strings\n\nTEXT \"Resume Game\"\nSCALE 1.5 1.5\n" );
	CHECK_INT( errors, 0 );
	CHECK_STR( map.File( 3 ), "gui/PauseStr.txt" );
	CHECK_INT( map.Line( 3 ), 1 );
	CHECK_STR( map.File( 5 ), "gui/pause.txt" );
	CHECK_INT( map.Line( 5 ), 3 );

	// errors are reported and processing goes on
	host.AddFile( "broken.txt", "!include \"missing.txt\"\n!ifdef X\n!define\nstill here\n" );
	CHECK_STR( Preprocess( host, "broken.txt", out, map, &errors ), "\n\n\nstill here\n" );
	CHECK_INT( errors, 3 );
	CHECK( host.Reported( "broken.txt:1: error: cannot read included script missing.txt" ));
	CHECK( host.Reported( "broken.txt:2: error: unknown directive !ifdef" ));
	CHECK( host.Reported( "broken.txt:3: error: !define without a name" ));

	host.AddFile( "loop.txt", "!include \"loop.txt\"\n" );
	Preprocess( host, "loop.txt", out, map, &errors );
	CHECK_INT( errors, 1 );
	CHECK( host.Reported( "nested too deep" ));

	// preprocessed text passes unchanged, everything from the NUL on is dropped
	host.AddFile( "done.txt", "\n\nTEXT \"Quick Save\"\r\n\tEND\n\0junk" );
	CHECK_STR( Preprocess( host, "done.txt", out, map ), "\n\nTEXT \"Quick Save\"\n\tEND\n" );
}

static void TestParser()
{
	CTestHost host;
	CGbxDocument doc;

	CHECK( Parse( doc, host,
		"GUI_VARIABLE_FLOAT\n"
		"\tNAME looper\n"
		"\tMAX_VALUE 1\n\tMIN_VALUE 0\n\tLERP_TIME 20\n\tLOOP TRUE\n\tRUNNING TRUE\n"
		"END\n"
		"GUI_ACTION\n"
		"\tNAME ChangeVibration\n"
		"\tGUI_COMMAND GUI_ACTION_SET_VARIABLE vibratePlayer_0 \"$param0\" END\n"
		"\tGUI_COMMAND EQUALS vibratePlayer_0 1 GUI_ACTION_VIBRATE WhichPlayer 1 225 0.1 END\n"
		"END\n"
		"GUI_SCREEN\n"
		"\tNAME MainMenu\n"
		"\tTEXTURE black.psi\n"
		"\tTEXTURE_RECT 0 0 16 16\n"
		"\tGUI_GENERIC\n"
		"\t\tNAME MainMenu_Resume\n"
		"\t\tZ_PLANE 10\n"
		"\t\tSCREEN_RECT 170 165 314 185\n"
		"\t\tGET_FOCUS GUI_COMMAND CheckForMemorySave END\n"
		"\t\tGUI_CAPTION\n"
		"\t\t\tTEXT \"Slot %.0f of %.0f\"\n"
		"\t\t\tPARAMS SaveSlot SlotCount END\n"
		"\t\t\tCOLORS 1.0 0.88 0.0 1.0 0.72 0.32 0.0 1.0\n"
		"\t\tEND\n"
		"\t\tGUI_INPUT\n"
		"\t\t\tUP     GUI_COMMAND ChangeButtonFocus MainMenu_Quit END\n"
		"\t\t\tP1_X   GUI_COMMAND TalkToHalfLife \"pause 0\" END\n"
		"\t\tEND\n"
		"\t\tGUI_DEPENDENCY\n"
		"\t\t\tNAME looper\n"
		"\t\t\tSTATE_SELECTION_LINEAR TRUE\n"
		"\t\t\tGUI_ELEMENT_STATE\n"
		"\t\t\t\tDEPENDS_VALUE 0.0\n"
		"\t\t\t\tTEXTURE_RECT 0 0 64 64\n"
		"\t\t\t\tWHILE_FOCUS GUI_COMMAND END\n"
		"\t\t\tEND\n"
		"\t\tEND\n"
		"\tEND\n"
		"END\n" ));
	CHECK_INT( host.m_iWarnings, 0 );
	CHECK_INT( doc.NumSkippedTokens(), 0 );
	CHECK_INT( CountChildren( doc, CGbxDocument::ROOT ), 3 );

	int node = Find( doc, "GUI_VARIABLE_FLOAT/LERP_TIME" );
	CHECK( node != CGbxDocument::INVALID );
	CHECK( doc.ArgFloat( node, 0 ) == 20.0f );
	CHECK( doc.ArgFloat( node, 1, -1.0f ) == -1.0f );

	int action = Find( doc, "GUI_ACTION" );
	CHECK_STR( doc.ArgString( Find( doc, "NAME", action ), 0 ), "ChangeVibration" );
	int command = doc.FindChild( action, "GUI_COMMAND" );
	CHECK_INT( doc.Node( command ).type, GBX_NODE_COMMAND );
	CHECK_INT( doc.NumArgs( command ), 3 );
	CHECK_STR( doc.ArgString( command, 2 ), "$param0" );
	CHECK( doc.Arg( command, 2 ).quoted );
	CHECK( !doc.Arg( command, 1 ).quoted );
	command = doc.FindChild( action, "GUI_COMMAND", command );
	CHECK_INT( doc.NumArgs( command ), 8 );
	CHECK_STR( doc.ArgString( command, 0 ), "EQUALS" );
	CHECK( doc.FindChild( action, "GUI_COMMAND", command ) == CGbxDocument::INVALID );

	int generic = Find( doc, "GUI_SCREEN/GUI_GENERIC" );
	CHECK_INT( doc.Node( generic ).type, GBX_NODE_BLOCK );
	CHECK( doc.Node( generic ).terminated );
	CHECK( doc.ArgFloat( Find( doc, "SCREEN_RECT", generic ), 3 ) == 185.0f );

	int event = Find( doc, "GET_FOCUS", generic );
	CHECK_INT( doc.Node( event ).type, GBX_NODE_EVENT );
	CHECK_INT( CountChildren( doc, event ), 1 );
	CHECK_STR( doc.ArgString( doc.FirstChild( event ), 0 ), "CheckForMemorySave" );

	int params = Find( doc, "GUI_CAPTION/PARAMS", generic );
	CHECK_INT( doc.Node( params ).type, GBX_NODE_LIST );
	CHECK_INT( doc.NumArgs( params ), 2 );
	CHECK_STR( doc.ArgString( params, 1 ), "SlotCount" );
	CHECK_INT( doc.NumArgs( Find( doc, "GUI_CAPTION/COLORS", generic )), 8 );

	int input = Find( doc, "GUI_INPUT", generic );
	CHECK_INT( CountChildren( doc, input ), 2 );
	int key = Find( doc, "P1_X", input );
	CHECK_INT( doc.Node( key ).type, GBX_NODE_EVENT );
	CHECK( doc.Node( key ).def == NULL );
	CHECK_STR( doc.ArgString( doc.FirstChild( key ), 1 ), "pause 0" );

	int state = Find( doc, "GUI_DEPENDENCY/GUI_ELEMENT_STATE", generic );
	CHECK( doc.ArgFloat( Find( doc, "DEPENDS_VALUE", state ), 0, -1.0f ) == 0.0f );
	int idle = doc.FirstChild( Find( doc, "WHILE_FOCUS", state ));
	CHECK_INT( doc.NumArgs( idle ), 0 );
	CHECK( doc.Node( idle ).terminated );

	const char *file;
	int line;
	doc.Locate( generic, file, line );
	CHECK_STR( file, "test" );
	CHECK_INT( line, 18 );

	// line breaks are insignificant
	CHECK( Parse( doc, host,
		"GUI_SCREEN NAME S GUI_GENERIC    \tNAME Side    \tZ_PLANE 6    \tTEXTURE menuglow.psi    \t"
		"BLEND_FUNC GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA GUI_DEPENDENCY NAME looper STATE_SELECTION_LINEAR TRUE "
		"GUI_ELEMENT_STATE DEPENDS_VALUE 0.0 TEXTURE_RECT 0 0 64 64 END END END GUI_GENERIC NAME\nOther\nSCREEN_RECT 1\n2\n3 4 END END" ));
	CHECK_INT( host.m_iWarnings, 0 );
	CHECK_INT( CountChildren( doc, Find( doc, "GUI_SCREEN" )), 3 );
	CHECK_STR( doc.ArgString( Find( doc, "GUI_SCREEN/GUI_GENERIC/GUI_DEPENDENCY/GUI_ELEMENT_STATE/TEXTURE_RECT" ), 3 ), "64" );
	CHECK_STR( doc.ArgString( Find( doc, "GUI_SCREEN/GUI_GENERIC/BLEND_FUNC" ), 1 ), "GL_ONE_MINUS_SRC_ALPHA" );

	// a command without END stops at the next GUI_COMMAND (PS2 midhl.txt)
	CHECK( Parse( doc, host,
		"GUI_ACTION\n"
		"  NAME ResumeGame\n"
		"  GUI_COMMAND GUI_ACTION_GAME_SAVE \"DeleteMemFSSave\"\n"
		"  GUI_COMMAND GUI_ACTION_EXIT END\n"
		"END\n"
		"GUI_ACTION NAME Next END\n" ));
	CHECK_INT( host.m_iWarnings, 1 );
	CHECK( host.Reported( "test:3: warning: GUI_COMMAND has no END" ));
	CHECK_INT( doc.NumSkippedTokens(), 0 );
	action = Find( doc, "GUI_ACTION" );
	CHECK_INT( CountChildren( doc, action ), 3 );
	command = doc.FindChild( action, "GUI_COMMAND" );
	CHECK_INT( doc.NumArgs( command ), 2 );
	CHECK( !doc.Node( command ).terminated );
	command = doc.FindChild( action, "GUI_COMMAND", command );
	CHECK_STR( doc.ArgString( command, 0 ), "GUI_ACTION_EXIT" );
	CHECK( doc.Node( command ).terminated );
	CHECK_INT( CountChildren( doc, CGbxDocument::ROOT ), 2 );

	// unknown words are skipped, keywords are case sensitive
	CHECK( Parse( doc, host,
		"f########\n"
		"GUI_ACTION\n"
		"  NAME SetupPlayer1\n"
		"  $param0 = name\n"
		"  $param1 = model\n"
		"  GUI_COMMAND GUI_ACTION_APP_STRING \"name_0 $param0\" END\n"
		"END\n"
		"GUI_SCREEN\n"
		"  GUI_GENERIC\n"
		"    credit_style_1\n"
		"    NAME Line\n"
		"  END\n"
		"END\n" ));
	CHECK_INT( doc.NumSkippedTokens(), 8 );
	CHECK_INT( host.m_iWarnings, 8 );
	CHECK( host.Reported( "test:1: warning: f means nothing in the script, skipped" ));
	CHECK( host.Reported( "test:4: warning: name means nothing in GUI_ACTION, skipped" ));
	CHECK( host.Reported( "test:10: warning: credit_style_1 means nothing in GUI_GENERIC, skipped" ));
	CHECK_STR( doc.ArgString( Find( doc, "GUI_ACTION/NAME" ), 0 ), "SetupPlayer1" );
	CHECK_INT( CountChildren( doc, Find( doc, "GUI_ACTION" )), 2 );
	CHECK_STR( doc.ArgString( Find( doc, "GUI_SCREEN/GUI_GENERIC/NAME" ), 0 ), "Line" );

	// a quote inside a string closes it (PS2 legal text)
	CHECK( Parse( doc, host,
		"GUI_VARIABLE_STRING\n"
		"  NAME Legal\n"
		"  VALUE \"Sierra and the \"S\" logo are trademarks.\"\n"
		"END\n" ));
	CHECK_STR( doc.ArgString( Find( doc, "GUI_VARIABLE_STRING/VALUE" ), 0 ), "Sierra and the " );
	CHECK_INT( doc.NumSkippedTokens(), 2 );
	CHECK( host.Reported( "test:3: warning: S means nothing in GUI_VARIABLE_STRING, skipped" ));
	CHECK( host.Reported( "test:3: warning: \" logo are trademarks.\" means nothing in GUI_VARIABLE_STRING, skipped" ));

	// a stray quote takes the END of a command, the string ends with its line (NightFire)
	CHECK( Parse( doc, host,
		"GUI_ACTION\n"
		"  GUI_COMMAND GUI_SETTINGS_FILE SAVE \"nightfire\"\" END\n"
		"  GUI_COMMAND GUI_ACTION_EXIT END\n"
		"END\n" ));
	CHECK_INT( host.m_iWarnings, 2 );
	CHECK( host.Reported( "is not closed, it ends with the line" ));
	command = Find( doc, "GUI_ACTION/GUI_COMMAND" );
	CHECK_INT( doc.NumArgs( command ), 4 );
	CHECK_STR( doc.ArgString( command, 3 ), " END" );
	CHECK_STR( doc.ArgString( doc.FindChild( Find( doc, "GUI_ACTION" ), "GUI_COMMAND", command ), 0 ), "GUI_ACTION_EXIT" );

	// a command spans lines up to its END (NightFire)
	CHECK( Parse( doc, host,
		"GUI_SCREEN\n"
		"GUI_GENERIC\n"
		"  NAME join_server_fav_1\n"
		"  MATERIAL_INFO COLOR 255 255 255 0 END ON_RENDER GUI_COMMAND UpdateFavoritesState\n"
		"  server_fav_1\n"
		"  END\n"
		"\n"
		"  GUI_INPUT\n"
		"    CLICK GUI_COMMAND FavoriteButtonClick 0 server_fav_1 END\n"
		"  END\n"
		"END\n"
		"END\n" ));
	CHECK_INT( host.m_iWarnings, 0 );
	generic = Find( doc, "GUI_SCREEN/GUI_GENERIC" );
	command = doc.FirstChild( Find( doc, "ON_RENDER", generic ));
	CHECK_INT( doc.NumArgs( command ), 2 );
	CHECK_STR( doc.ArgString( command, 1 ), "server_fav_1" );
	CHECK( Find( doc, "GUI_INPUT/CLICK", generic ) != CGbxDocument::INVALID );
	CHECK( doc.Node( Find( doc, "GUI_SCREEN" )).terminated );

	// a command without END takes the END of its block, the next GUI_ACTION closes the block (NightFire)
	CHECK( Parse( doc, host,
		"GUI_ACTION\n"
		"  NAME ClickSetGameSpyMode\n"
		"  GUI_COMMAND STD_BUTTON_ACTION 1 END\n"
		"  GUI_COMMAND SetGameSpyMode $param0\n"
		"END\n"
		"\n"
		"GUI_ACTION\n"
		"  NAME SetGameSpyMode\n"
		"  GUI_COMMAND HandleGameSpyChange END\n"
		"END\n" ));
	CHECK_INT( doc.NumErrors(), 0 );
	CHECK_INT( host.m_iWarnings, 1 );
	CHECK( host.Reported( "test:7: warning: GUI_ACTION cannot be inside GUI_ACTION, which is closed here: its END is missing" ));
	CHECK_INT( CountChildren( doc, CGbxDocument::ROOT ), 2 );
	action = Find( doc, "GUI_ACTION" );
	CHECK_STR( doc.ArgString( Find( doc, "NAME", action ), 0 ), "ClickSetGameSpyMode" );
	CHECK_INT( CountChildren( doc, action ), 3 );
	CHECK( !doc.Node( action ).terminated );
	action = doc.FindChild( CGbxDocument::ROOT, "GUI_ACTION", action );
	CHECK_STR( doc.ArgString( Find( doc, "NAME", action ), 0 ), "SetGameSpyMode" );
	CHECK_INT( CountChildren( doc, action ), 2 );
	CHECK( doc.Node( action ).terminated );

	// the same, several levels deep
	CHECK( Parse( doc, host,
		"GUI_SCREEN\n"
		"  NAME First\n"
		"  GUI_GENERIC\n"
		"    NAME a\n"
		"    GET_FOCUS GUI_COMMAND Foo\n"
		"  END\n"
		"  GUI_GENERIC\n"
		"    NAME b\n"
		"    GUI_DEPENDENCY\n"
		"      GUI_ELEMENT_STATE\n"
		"        DEPENDS_VALUE 1\n"
		"GUI_VARIABLE_FLOAT NAME v END\n"
		"GUI_SCREEN NAME Second END\n" ));
	CHECK_INT( doc.NumErrors(), 0 );
	CHECK_INT( host.m_iWarnings, 2 );
	CHECK( host.Reported( "test:7: warning: GUI_GENERIC cannot be inside GUI_GENERIC" ));
	CHECK( host.Reported( "test:12: warning: GUI_VARIABLE_FLOAT cannot be inside GUI_ELEMENT_STATE" ));
	CHECK_INT( CountChildren( doc, CGbxDocument::ROOT ), 3 );
	node = Find( doc, "GUI_SCREEN" );
	CHECK_INT( CountChildren( doc, node ), 3 );
	generic = doc.FindChild( node, "GUI_GENERIC" );
	CHECK_STR( doc.ArgString( Find( doc, "NAME", generic ), 0 ), "a" );
	generic = doc.FindChild( node, "GUI_GENERIC", generic );
	CHECK_STR( doc.ArgString( Find( doc, "NAME", generic ), 0 ), "b" );
	CHECK( Find( doc, "GUI_DEPENDENCY/GUI_ELEMENT_STATE/DEPENDS_VALUE", generic ) != CGbxDocument::INVALID );
	CHECK_STR( doc.ArgString( Find( doc, "GUI_VARIABLE_FLOAT/NAME" ), 0 ), "v" );
	node = doc.FindChild( CGbxDocument::ROOT, "GUI_SCREEN", node );
	CHECK_STR( doc.ArgString( Find( doc, "NAME", node ), 0 ), "Second" );

	// END is never a value, optional values are taken only when they fit, types are checked
	CHECK( Parse( doc, host,
		"GUI_SCREEN\n"
		"  GUI_GENERIC\n"
		"    COLOR_MODULATE 1.0 0.5 0.25\n"
		"    Z_PLANE 3\n"
		"    COLOR_MODULATE 255 255 255 0 Z_PLANE ten\n"
		"    TEXTURE\n"
		"  END\n"
		"  FADE_IN_TIME -.5 FADE_OUT_TIME 1e3 GUI_GENERIC Z_PLANE 0.9f SCREEN_RECT 1. +2 3F 4.5e-1 END\n"
		"END\n"
		"GUI_VARIABLE_FLOAT LOOP maybe MIN_VALUE 0x10 MAX_VALUE inf END\n" ));
	generic = Find( doc, "GUI_SCREEN/GUI_GENERIC" );
	node = doc.FindChild( generic, "COLOR_MODULATE" );
	CHECK_INT( doc.NumArgs( node ), 3 );
	CHECK_INT( doc.NumArgs( doc.FindChild( generic, "COLOR_MODULATE", node )), 4 );
	CHECK_INT( doc.NumArgs( Find( doc, "TEXTURE", generic )), 0 );
	CHECK( doc.Node( generic ).terminated );
	CHECK( doc.ArgFloat( Find( doc, "GUI_SCREEN/FADE_IN_TIME" ), 0 ) == -0.5f );
	CHECK( doc.ArgFloat( Find( doc, "GUI_SCREEN/FADE_OUT_TIME" ), 0 ) == 1000.0f );
	generic = doc.FindChild( Find( doc, "GUI_SCREEN" ), "GUI_GENERIC", generic );
	CHECK_NEAR( doc.ArgFloat( Find( doc, "Z_PLANE", generic ), 0 ), 0.9 );
	CHECK_NEAR( doc.ArgFloat( Find( doc, "SCREEN_RECT", generic ), 3 ), 0.45 );
	CHECK_INT( host.m_iWarnings, 5 );
	CHECK( host.Reported( "test:5: warning: Z_PLANE wants a number, not \"ten\"" ));
	CHECK( host.Reported( "test:6: warning: TEXTURE wants 1 values, there are 0" ));
	CHECK( host.Reported( "LOOP wants TRUE or FALSE, not \"maybe\"" ));
	CHECK( host.Reported( "MIN_VALUE wants a number, not \"0x10\"" ));
	CHECK( host.Reported( "MAX_VALUE wants a number, not \"inf\"" ));

	// keys need their command; events too
	CHECK( Parse( doc, host,
		"GUI_SCREEN GUI_GENERIC\n"
		"  GUI_INPUT\n"
		"    X GUI_COMMAND A END\n"
		"    TRIANGLE\n"
		"    \"X\" GUI_COMMAND B END\n"
		"  END\n"
		"  LOSE_FOCUS NAME Lost\n"
		"END END\n" ));
	input = Find( doc, "GUI_SCREEN/GUI_GENERIC/GUI_INPUT" );
	CHECK_INT( CountChildren( doc, input ), 1 );
	CHECK( host.Reported( "test:4: warning: TRIANGLE means nothing in GUI_INPUT, skipped" ));
	CHECK( host.Reported( "test:5: warning: \"X\" means nothing in GUI_INPUT, skipped" ));
	CHECK( host.Reported( "test:5: warning: GUI_COMMAND is out of place in GUI_INPUT, skipped up to its END" ));
	CHECK_INT( host.m_iWarnings, 4 );
	CHECK_INT( doc.NumSkippedTokens(), 5 );
	CHECK( host.Reported( "test:7: warning: LOSE_FOCUS is not followed by a GUI_COMMAND" ));
	CHECK_STR( doc.ArgString( Find( doc, "GUI_SCREEN/GUI_GENERIC/NAME" ), 0 ), "Lost" );

	// an unknown block is skipped whole, nested ENDs included
	CHECK( Parse( doc, host,
		"GUI_SCREEN\n"
		"  GUI_HOLOGRAM\n"
		"    NAME Inner\n"
		"    GUI_SPARKLE SIZE 3 END\n"
		"    ON_SPIN GUI_COMMAND Spin \"fast\" END\n"
		"    PARAMS a b END\n"
		"  END\n"
		"  NAME Outer\n"
		"END\n"
		"GUI_ACTION NAME After END\n" ));
	CHECK_INT( host.m_iErrors, 0 );
	CHECK_INT( host.m_iWarnings, 1 );
	CHECK( host.Reported( "test:2: warning: GUI_HOLOGRAM is not known inside GUI_SCREEN, skipped up to its END" ));
	CHECK_INT( CountChildren( doc, CGbxDocument::ROOT ), 2 );
	node = Find( doc, "GUI_SCREEN/GUI_HOLOGRAM" );
	CHECK( node != CGbxDocument::INVALID && doc.Node( node ).def == NULL );
	CHECK_INT( CountChildren( doc, node ), 0 );
	CHECK_STR( doc.ArgString( Find( doc, "GUI_SCREEN/NAME" ), 0 ), "Outer" );
	CHECK_STR( doc.ArgString( Find( doc, "GUI_ACTION/NAME" ), 0 ), "After" );

	// errors: a block left open, an END too many
	CHECK( !Parse( doc, host, "GUI_SCREEN\n  NAME Open\n  GUI_GENERIC\n    NAME AlsoOpen\n" ));
	CHECK_INT( doc.NumErrors(), 2 );
	CHECK( host.Reported( "test:3: error: GUI_GENERIC is not closed" ));
	CHECK( host.Reported( "test:1: error: GUI_SCREEN is not closed" ));
	CHECK_STR( doc.ArgString( Find( doc, "GUI_SCREEN/GUI_GENERIC/NAME" ), 0 ), "AlsoOpen" );

	CHECK( Parse( doc, host, "GUI_ACTION NAME A END\nEND\nGUI_ACTION NAME B END\n" ));
	CHECK_INT( doc.NumWarnings(), 1 );
	CHECK( host.Reported( "test:2: warning: END with nothing to close" ));
	CHECK_INT( CountChildren( doc, CGbxDocument::ROOT ), 2 );

	// empty scripts
	CHECK( Parse( doc, host, "" ));
	CHECK_INT( doc.NumNodes(), 1 );
	CHECK( Parse( doc, host, "\n# only a comment\n\0" ));
	CHECK_INT( doc.NumNodes(), 1 );
}

static void TestDocument()
{
	CTestHost host;
	CGbxDocument doc;

	host.AddFile( "gui/PauseStr.txt",
		"#pausegui.txt\n"
		"!define LOCALIZE_PAUSE_QUICK_SAVE           Quick Save\n"
		"!define LOCALIZE_PAUSE_QUICK_SAVE_WARNING   Saving data to console's memory.\n"
		"!define LOCALIZE_PAUSE_VIBRATION            Vibration:\n" );
	host.AddFile( "gui/pausegui.txt",
		"!include \"PauseStr.txt\"\n"
		"!define CAPTION_HIGHLIGHT_COLOR     1.0 0.88 0.0 1.0\n"
		"!define CAPTION_NORMAL_COLOR        0.72 0.32 0.0 1.0\n"
		"!define CAPTION_COLORS              CAPTION_HIGHLIGHT_COLOR CAPTION_NORMAL_COLOR\n"
		"!define LEFT_ALIGNMENT  170\n"
		"GUI_SCREEN\n"
		"\tNAME SingleplayerPauseMenu\n"
		"\tGUI_GENERIC\n"
		"\t\tSCREEN_RECT LEFT_ALIGNMENT 195 327 215\n"
		"\t\tGUI_CAPTION\n"
		"\t\t\tTEXT \"LOCALIZE_PAUSE_VIBRATION \"\n"
		"\t\t\tCOLORS CAPTION_COLORS\n"
		"\t\tEND\n"
		"\t\tGUI_CAPTION\n"
		"\t\t\tTEXT \"LOCALIZE_PAUSE_QUICK_SAVE_WARNING\"\n"
		"\t\t\tBOGUS\n"
		"\t\tEND\n"
		"\tEND\n"
		"END\n" );

	host.Reset();
	CHECK( doc.LoadFile( &host, "gui/pausegui.txt" ));
	CHECK_INT( CountTreeTokens( doc ) + doc.NumSkippedTokens(), doc.NumTokens( ));

	int generic = Find( doc, "GUI_SCREEN/GUI_GENERIC" );
	CHECK( doc.ArgFloat( Find( doc, "SCREEN_RECT", generic ), 0 ) == 170.0f );

	int caption = doc.FindChild( generic, "GUI_CAPTION" );
	CHECK_STR( doc.ArgString( Find( doc, "TEXT", caption ), 0 ), "Vibration: " );
	CHECK_INT( doc.NumArgs( Find( doc, "COLORS", caption )), 8 );
	CHECK_NEAR( doc.ArgFloat( Find( doc, "COLORS", caption ), 4 ), 0.72 );

	caption = doc.FindChild( generic, "GUI_CAPTION", caption );
	CHECK_STR( doc.ArgString( Find( doc, "TEXT", caption ), 0 ), "Saving data to console's memory." );

	// diagnostics give the source file and line, not the preprocessed line
	CHECK_INT( host.m_iWarnings, 1 );
	CHECK( host.Reported( "gui/pausegui.txt:16: warning: BOGUS means nothing in GUI_CAPTION, skipped" ));

	const char *file;
	int line;
	doc.Locate( generic, file, line );
	CHECK_STR( file, "gui/pausegui.txt" );
	CHECK_INT( line, 8 );

	host.Reset();
	CHECK( !doc.LoadFile( &host, "gui/nothere.txt" ));
	CHECK_INT( doc.NumErrors(), 1 );
	CHECK( host.Reported( "gui/nothere.txt:0: error: cannot read the script" ));
}

static int CompareLines( const void *a, const void *b )
{
	return strcmp( *(const char *const *)a, *(const char *const *)b );
}

// counts identical messages, ignoring file and line
static void SummarizeLog( const char *log )
{
	CUtlVector<char> text;
	CUtlVector<const char *> lines;

	text.AddMultipleToTail( (int)strlen( log ) + 1, log );

	for( char *line = strtok( text.Base(), "\n" ); line; line = strtok( NULL, "\n" ))
	{
		char *message = strstr( line, ": warning: " );
		if( !message )
			message = strstr( line, ": error: " );
		lines.AddToTail( message ? message + 2 : line );
	}

	if( lines.Count( ))
		qsort( lines.Base(), lines.Count(), sizeof( const char * ), CompareLines );

	for( int i = 0; i < lines.Count(); )
	{
		int j = i;
		while( j < lines.Count() && !strcmp( lines[i], lines[j] ))
			j++;

		printf( "  %5d x %.200s\n", j - i, lines[i] );
		i = j;
	}
}

static bool ReadScript( const char *path, bool verbose, bool dump )
{
	CTestHost host;
	CGbxDocument doc;
	int counts[GBX_NODE_FLAG + 1] = { };

	doc.LoadFile( &host, path );

	for( int i = 1; i < doc.NumNodes(); i++ )
		counts[doc.Node( i ).type]++;

	int accounted = CountTreeTokens( doc ) + doc.NumSkippedTokens();

	printf( "%s: %d words, %d blocks, %d properties, %d commands, %d events, %d lists, %d flags; %d skipped, %d warnings, %d errors%s\n", path, doc.NumTokens(), counts[GBX_NODE_BLOCK], counts[GBX_NODE_PROPERTY], counts[GBX_NODE_COMMAND], counts[GBX_NODE_EVENT], counts[GBX_NODE_LIST], counts[GBX_NODE_FLAG], doc.NumSkippedTokens(), doc.NumWarnings(), doc.NumErrors(), accounted == doc.NumTokens() ? "" : "  WORDS LOST" );

	if( verbose )
		printf( "%s", host.Log( ));
	else
		SummarizeLog( host.Log( ));

	if( dump )
		DumpNode( doc, CGbxDocument::ROOT, -1 );

	return accounted == doc.NumTokens() && doc.NumErrors() == 0;
}

int main( int argc, char **argv )
{
	static const test_t s_Tests[] = { TestLexer, TestPreprocessor, TestParser, TestDocument };
	bool verbose = false, dump = false;
	int result = RunTests( s_Tests ), unread = 0;

	for( int i = 1; i < argc; i++ )
	{
		if( !strcmp( argv[i], "-v" ))
			verbose = true;
		else if( !strcmp( argv[i], "--dump" ))
			dump = true;
		else if( !ReadScript( argv[i], verbose, dump ))
			unread++;
	}

	// scripts given on the command line come as the test after the built-in ones
	if( !result && unread )
		result = Result( (int)V_ARRAYSIZE( s_Tests ) + 1, unread );

	return result;
}
