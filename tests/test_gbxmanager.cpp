/*
test_gbxmanager.cpp - tests for several Gearbox GUIs at once (gbxgui/GbxManager)

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.
*/

#include "gbxfakes.h"

static const char *kManagerMain =
	"GUI_FLAGS USE_CURSOR USE_INPUT BLOCK_CURSOR BLOCK_INPUT DYNAMIC UNIQUE END\n"
	"GUI_VARIABLE_STRING NAME THIS_MENU VALUE \"\" END\n"
	"GUI_VARIABLE_STRING NAME answer VALUE \"\" END\n"
	"GUI_VARIABLE_STRING NAME typed VALUE \"abc\" END\n"
	"GUI_VARIABLE_STRING NAME num VALUE \"7\" END\n"
	"GUI_VARIABLE_STRING NAME shown VALUE \"\" END\n"
	"GUI_VARIABLE_FLOAT NAME presses MIN_VALUE 0 MAX_VALUE 100 END\n"
	"GUI_VARIABLE_FLOAT NAME closed MIN_VALUE 0 MAX_VALUE 100 END\n"
	"GUI_VARIABLE_FLOAT NAME value MIN_VALUE 0 MAX_VALUE 100 END\n"
	"GUI_VARIABLE_FLOAT NAME frac MIN_VALUE 0 MAX_VALUE 1 END\n"
	"GUI_VARIABLE_FLOAT NAME editing MIN_VALUE 0 MAX_VALUE 1 END\n"
	"GUI_VARIABLE_FLOAT NAME limit MIN_VALUE 0 MAX_VALUE 100 END\n"
	"GUI_VARIABLE_MOVIE NAME film TEXTURE \"movies/intro.bik\" END\n"
	"ON_CLOSE GUI_COMMAND GUI_ACTION_ADD_VARIABLE closed 1 END\n"
	"GUI_ACTION NAME AskQuit\n"
	"	GUI_COMMAND GUI_ACTION_DIALOG SETVARIABLE \"gui/quit.txt\" caller THIS_MENU END\n"
	"	GUI_COMMAND GUI_ACTION_DIALOG OPENMENU \"gui/quit.txt\" END\n"
	"END\n"
	"GUI_SCREEN NAME S\n"
	"	GUI_GENERIC NAME first Z_PLANE 1 SCREEN_RECT_LTWH 0 0 100 20\n"
	"		GUI_INPUT\n"
	"			ACCEPT GUI_COMMAND GUI_ACTION_ADD_VARIABLE presses 1 END\n"
	"			CANCEL GUI_COMMAND AskQuit END\n"
	"		END\n"
	"	END\n"
	"	GUI_GENERIC NAME track Z_PLANE 1 SCREEN_RECT_LTWH 100 100 212 10\n"
	"		GUI_INPUT CLICK GUI_COMMAND GUI_ACTION_SLIDER_HELPER UPDATE 12 0 20 value frac track END END\n"
	"	END\n"
	"END\n";

static const char *kManagerQuit =
	"GUI_FLAGS USE_CURSOR USE_INPUT BLOCK_CURSOR BLOCK_INPUT DYNAMIC END\n"
	"GUI_VARIABLE_STRING NAME THIS_MENU VALUE \"\" END\n"
	"GUI_VARIABLE_STRING NAME caller VALUE \"\" END\n"
	"GUI_ACTION NAME Answer\n"
	"	GUI_COMMAND GUI_ACTION_DIALOG SETVARIABLE caller answer $param0 END\n"
	"	GUI_COMMAND GUI_ACTION_EXIT END\n"
	"END\n"
	"GUI_SCREEN NAME Q\n"
	"	GUI_GENERIC NAME yes Z_PLANE 1 SCREEN_RECT_LTWH 0 0 50 20\n"
	"		GUI_INPUT\n"
	"			ACCEPT GUI_COMMAND Answer yes END\n"
	"			CANCEL GUI_COMMAND GUI_ACTION_DIALOG CLOSEMENU THIS_MENU END\n"
	"		END\n"
	"	END\n"
	"END\n";

static void TestManager()
{
	CTestHost host;
	CTestActions game;
	CGbxManager manager;
	double now = 50.0;

	host.AddFile( "gui/main.txt", kManagerMain );
	host.AddFile( "gui/quit.txt", kManagerQuit );
	manager.SetHost( &host );
	manager.SetGame( &game.m_Game );
	manager.SetActions( &game );

	CHECK( !manager.Open( "gui/nothing.txt" ));
	host.m_iErrors = 0;

	CGbxGui *main = manager.Open( "gui/main.txt" );

	CHECK( main != NULL );
	CHECK_INT( manager.NumVisible(), 1 );
	CHECK( manager.Top() == main && manager.IsVisible( main ));
	CHECK_STR( Text( *main, "THIS_MENU" ), "gui/main.txt" );
	CHECK_STR( manager.NameOf( main ), "gui/main.txt" );
	CHECK( manager.AnyFlag( GBX_FLAG_USE_CURSOR ) && !manager.AnyFlag( GBX_FLAG_BLOCK_FRAME ));
	CHECK_NEAR( manager.VirtualWidth(), 640 );
	CHECK_INT( main->Focus(), 0 );

	manager.Frame( now );
	manager.Key( "ACCEPT" );
	CHECK_NEAR( Float( *main, "presses" ), 1 );

	manager.Key( "CANCEL" );
	CHECK_INT( manager.NumVisible(), 2 );

	CGbxGui *quit = manager.Top();

	CHECK( quit != main && manager.Find( "gui/quit.txt" ) == quit );
	CHECK( manager.Visible( 1 ) == main );
	CHECK_STR( Text( *quit, "caller" ), "gui/main.txt" );
	manager.Frame( now += 0.05 );
	manager.Key( "ACCEPT" );
	CHECK_NEAR( Float( *main, "presses" ), 1 ); // the dialog has BLOCK_INPUT
	CHECK_STR( Text( *main, "answer" ), "yes" );
	CHECK( quit->IsExiting( ));

	// hidden on the next frame; DYNAMIC, so freed on the one after
	manager.Frame( now += 0.05 );
	CHECK_INT( manager.NumVisible(), 1 );
	CHECK( manager.Find( "gui/quit.txt" ) == quit );
	manager.Frame( now += 0.05 );
	CHECK( !manager.Find( "gui/quit.txt" ));

	// UNIQUE: opening it again gives the open one
	CHECK( manager.Open( "gui/main.txt" ) == main );
	CHECK_INT( manager.NumVisible(), 1 );

	manager.Key( "CANCEL" );
	CHECK_INT( manager.NumVisible(), 2 );
	manager.Key( "CANCEL" );
	CHECK_INT( manager.NumVisible(), 1 );
	CHECK( manager.Top() == main );
	manager.Frame( now += 0.05 );

	RUN( *main, "GUI_ACTION_EXECUTE", "ADD", "map " );
	RUN( *main, "GUI_ACTION_EXECUTE", "ADDLINE", "typed" );
	CHECK_STR( game.m_Game.Last(), "map abc" );
	RUN( *main, "GUI_ACTION_EXECUTE", "ADD", "connect " );
	RUN( *main, "GUI_ACTION_EXECUTE", "ADDLINE", "1.2.3.4", "QUOTED" );
	CHECK_STR( game.m_Game.Last(), "connect \"1.2.3.4\"" );
	RUN( *main, "GUI_ACTION_EXECUTE", "ADDLINE", "CL_Disconnect" );
	CHECK_STR( game.m_Game.Last(), "disconnect" );
	RUN( *main, "GUI_ACTION_EXECUTE", "SETCVAR", "host_name", "typed" );
	CHECK_STR( game.m_Game.m_Cvars.Get( "hostname" ), "abc" );
	RUN( *main, "GUI_ACTION_EXECUTE", "GETCVAR", "host_name", "shown" );
	CHECK_STR( Text( *main, "shown" ), "abc" );
	RUN( *main, "GUI_ACTION_EXECUTE", "SETCVAR", "mp_timelimit", "30" ); // kept by the menu until a game registers it
	CHECK_STR( game.m_Game.m_Kept.Get( "mp_timelimit" ), "30" );
	game.m_Game.m_Kept.Set( "mp_timelimit", "25.000000" );
	RUN( *main, "GUI_ACTION_EXECUTE", "GETCVAR", "mp_timelimit", "limit" );
	CHECK_NEAR( Float( *main, "limit" ), 25 );
	RUN( *main, "GUI_ACTION_EXECUTE", "GETCVAR", "mp_timelimit", "shown" );
	CHECK_STR( Text( *main, "shown" ), "25" );
	RUN( *main, "GUI_ACTION_EXECUTE", "SETCVAR", "no_such_thing", "1" );
	CHECK( !game.m_Game.m_Cvars.Has( "no_such_thing" ) && !game.m_Game.m_Kept.Has( "no_such_thing" ));

	// a 12 wide thumb on a track from 100 to 312
	manager.SetPointer( 206, 105 );
	CHECK_INT( main->Hot(), main->FindElement( "track" ));
	manager.PointerButton( 0, true );
	manager.PointerButton( 0, false );
	CHECK_NEAR( Float( *main, "frac" ), 0.53 );
	CHECK_NEAR( Float( *main, "value" ), 10.6 );
	manager.SetPointer( 630, 105 );
	RUN( *main, "GUI_ACTION_SLIDER_HELPER", "UPDATE", "12", "0", "20", "value", "frac", "track" );
	CHECK_NEAR( Float( *main, "frac" ), 1 ); CHECK_NEAR( Float( *main, "value" ), 20 );
	main->SetVariable( "value", "5" );
	RUN( *main, "GUI_ACTION_SLIDER_HELPER", "REFRESH", "12", "0", "20", "value", "frac" );
	CHECK_NEAR( Float( *main, "frac" ), 0.25 );
	manager.SetPointer( -1, -1 );

	// the text cursor is a capital I in the variable
	CHECK( !manager.IsEditing() && !manager.Char( 'q' ));
	RUN( *main, "GUI_ACTION_TEXT_ENTRY_HELPER", "SETPARAMS", "STYLE", "ALPHA,NUMERIC" );
	RUN( *main, "GUI_ACTION_TEXT_ENTRY_HELPER", "SETPARAMS", "LENGTH", "5" );
	RUN( *main, "GUI_ACTION_TEXT_ENTRY_HELPER", "BEGINENTRY", "typed" );
	CHECK( manager.IsEditing( ));
	CHECK_STR( Text( *main, "typed" ), "abcI" );
	CHECK( manager.Char( 'd' ));
	CHECK_STR( Text( *main, "typed" ), "abcdI" );
	manager.Char( '!' ); // neither a letter nor a digit
	CHECK_STR( Text( *main, "typed" ), "abcdI" );
	CHECK( manager.EditKey( CGbxManager::EDIT_LEFT ));
	CHECK_STR( Text( *main, "typed" ), "abcId" );
	manager.Char( 'x' );
	CHECK_STR( Text( *main, "typed" ), "abcxId" );
	manager.Char( 'y' ); // LENGTH 5
	CHECK_STR( Text( *main, "typed" ), "abcxId" );
	manager.EditKey( CGbxManager::EDIT_BACKSPACE );
	CHECK_STR( Text( *main, "typed" ), "abcId" );
	manager.EditKey( CGbxManager::EDIT_HOME );
	manager.EditKey( CGbxManager::EDIT_DELETE );
	CHECK_STR( Text( *main, "typed" ), "Ibcd" );
	manager.EditKey( CGbxManager::EDIT_INSERT ); // overwrite mode
	manager.Char( 'z' );
	CHECK_STR( Text( *main, "typed" ), "zIcd" );
	RUN( *main, "GUI_ACTION_TEXT_ENTRY_HELPER", "ISEDITING", "typed", "editing" );
	CHECK_NEAR( Float( *main, "editing" ), 1 );
	RUN( *main, "GUI_ACTION_TEXT_ENTRY_HELPER", "ISEDITING", "num", "editing" );
	CHECK_NEAR( Float( *main, "editing" ), 0 );
	RUN( *main, "GUI_ACTION_TEXT_ENTRY_HELPER", "ISEDITING", "ANY", "editing" );
	CHECK_NEAR( Float( *main, "editing" ), 1 );
	RUN( *main, "GUI_ACTION_TEXT_ENTRY_HELPER", "ENDENTRY", "1" );
	CHECK( !manager.IsEditing( ));
	CHECK_STR( Text( *main, "typed" ), "zcd" );

	// ENDENTRY 0 discards the edit
	RUN( *main, "GUI_ACTION_TEXT_ENTRY_HELPER", "BEGINENTRY", "typed" );
	manager.Char( 'q' );
	CHECK_STR( Text( *main, "typed" ), "zcdqI" );
	RUN( *main, "GUI_ACTION_TEXT_ENTRY_HELPER", "ENDENTRY", "0" );
	CHECK_STR( Text( *main, "typed" ), "zcd" );

	// clamped to NUMRANGE, and an empty entry is the lowest
	RUN( *main, "GUI_ACTION_TEXT_ENTRY_HELPER", "SETPARAMS", "STYLE", "NUMERIC" );
	RUN( *main, "GUI_ACTION_TEXT_ENTRY_HELPER", "SETPARAMS", "LENGTH", "2" );
	RUN( *main, "GUI_ACTION_TEXT_ENTRY_HELPER", "SETPARAMS", "NUMRANGE", "2", "32" );
	RUN( *main, "GUI_ACTION_TEXT_ENTRY_HELPER", "BEGINENTRY", "num" );
	manager.Char( 'a' );
	manager.EditKey( CGbxManager::EDIT_BACKSPACE );
	CHECK_STR( Text( *main, "num" ), "I" );
	RUN( *main, "GUI_ACTION_TEXT_ENTRY_HELPER", "ENDENTRY" );
	CHECK_STR( Text( *main, "num" ), "2" );
	RUN( *main, "GUI_ACTION_TEXT_ENTRY_HELPER", "BEGINENTRY", "num" );
	manager.EditKey( CGbxManager::EDIT_BACKSPACE );
	manager.Char( '9' );
	manager.Char( '9' );
	RUN( *main, "GUI_ACTION_TEXT_ENTRY_HELPER", "ENDENTRY", "1" );
	CHECK_STR( Text( *main, "num" ), "32" );

	// movies aren't played: PLAY ends at once (3)
	CHECK_NEAR( Float( *main, "film" ), 0 );
	RUN( *main, "GUI_ACTION_MOVIE_VARIABLE", "film", "PLAY" );
	CHECK_NEAR( Float( *main, "film" ), 3 );

	// Close() runs ON_CLOSE
	manager.Close( main );
	CHECK_INT( manager.NumVisible(), 0 );
	CHECK_NEAR( Float( *main, "closed" ), 1 );
	manager.Frame( now += 0.05 );
	CHECK( !manager.Find( "gui/main.txt" ));
	CHECK_INT( host.m_iErrors, 0 );
	CHECK_INT( host.m_iWarnings, 0 );
}

int main( void )
{
	static const test_t s_Tests[] = { TestManager };

	return RunTests( s_Tests );
}
