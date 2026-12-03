/*
test_gbxcvars.cpp - tests for the console variables behind script variables (gbxgui/GbxCvars)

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

static void TestCvars()
{
	CUtlString out;
	int player = 9;

	CHECK_STR( CGbxCvars::EngineName( "bgmvolume" ), "MP3Volume" );
	CHECK_STR( CGbxCvars::EngineName( "host_name" ), "hostname" );
	CHECK_STR( CGbxCvars::EngineName( "sensitivity_0" ), "sensitivity" );
	CHECK_STR( CGbxCvars::EngineName( "decay_ht01_completed" ), "decay_ht01_completed" );
	CHECK_STR( CGbxCvars::EngineName( "whatever" ), "whatever" );
	CHECK( CGbxCvars::IsKept( "cheat_godmode" ) && CGbxCvars::IsKept( "mp_fraglimit" ) && CGbxCvars::IsKept( "WhichPlayerPaused" ));
	CHECK( !CGbxCvars::IsKept( "volume" ) && !CGbxCvars::IsKept( "whatever" ));
	CHECK( !CGbxCvars::Find( "whatever" ));

	const gbx_cvar_t *gamma = CGbxCvars::Find( "v_gamma" ), *yaw = CGbxCvars::Find( "joyyawsensitivity_0" );

	CHECK_NEAR( CGbxCvars::ToEngine( gamma, 2.5f ), 1.8 ); CHECK_NEAR( CGbxCvars::ToEngine( gamma, 4.5f ), 3.0 );
	CHECK_NEAR( CGbxCvars::ToScript( gamma, 2.4f ), 3.5 );
	CHECK_NEAR( CGbxCvars::ToEngine( yaw, -1.0f ), 100 ); CHECK_NEAR( CGbxCvars::ToScript( yaw, 150.0f ), -1.5 );
	CHECK_NEAR( CGbxCvars::ToEngine( NULL, 7.0f ), 7 );

	// PS2 scripts `quit` to leave the game for the menu
	CGbxCvars::Command( "quit", true, out ); CHECK_STR( out.Get(), "disconnect" );
	CGbxCvars::Command( "quit", false, out ); CHECK_STR( out.Get(), "quit" );
	CGbxCvars::Command( "pause 0;escape", true, out ); CHECK_STR( out.Get(), "" );
	CGbxCvars::Command( "pause 1 ; restartdecay", true, out ); CHECK_STR( out.Get(), "restart" );
	CGbxCvars::Command( "name_0 Gordon;model_0 gordon;name_1 Gina; numclients 2", true, out ); CHECK_STR( out.Get(), "name Gordon;model gordon" );
	CGbxCvars::Command( "CL_Disconnect", false, out ); CHECK_STR( out.Get(), "disconnect" );
	CGbxCvars::Command( "cl_retry", false, out ); CHECK_STR( out.Get(), "reconnect" );
	CGbxCvars::Command( "loadgame bond3", false, out ); CHECK_STR( out.Get(), "load bond3" );
	CGbxCvars::Command( "maxplayers 1;map \"a;b\"", false, out ); CHECK_STR( out.Get(), "maxplayers 1;map \"a;b\"" );

	CHECK( CGbxCvars::Binding( "+kbforward 0", out, player )); CHECK_STR( out.Get(), "+forward" ); CHECK_INT( player, 0 );
	CHECK( CGbxCvars::Binding( "impulse 0 100", out, player )); CHECK_STR( out.Get(), "impulse 100" );
	CHECK( CGbxCvars::Binding( "+attack 1", out, player )); CHECK_STR( out.Get(), "+attack" ); CHECK_INT( player, 1 );
	CHECK( CGbxCvars::Binding( "lastinv", out, player )); CHECK_STR( out.Get(), "lastinv" ); CHECK_INT( player, 0 );
	CHECK( CGbxCvars::Binding( "force_centerview 0", out, player )); CHECK_STR( out.Get(), "centerview" );
	CHECK( !CGbxCvars::Binding( "", out, player ));

	CHECK_INT( CGbxKeys::ConsoleToEngine( 119 ), 119 ); CHECK_INT( CGbxKeys::ConsoleToEngine( 131 ), 131 );
	CHECK_INT( CGbxKeys::ConsoleToEngine( 200 ), 241 ); CHECK_INT( CGbxKeys::ConsoleToEngine( 215 ), 207 );
	CHECK_INT( CGbxKeys::ConsoleToEngine( 315 ), 0 );
	CHECK_INT( CGbxKeys::EngineToConsole( 241 ), 200 ); CHECK_INT( CGbxKeys::EngineToConsole( 218 ), 219 ); CHECK_INT( CGbxKeys::EngineToConsole( 203 ), 219 );
	CHECK_INT( CGbxKeys::NightfireToEngine( 87 ), 119 ); CHECK_INT( CGbxKeys::NightfireToEngine( 256 ), 127 );
	CHECK_INT( CGbxKeys::NightfireToEngine( 258 ), 129 ); CHECK_INT( CGbxKeys::NightfireToEngine( 340 ), 241 ); CHECK_INT( CGbxKeys::NightfireToEngine( 268 ), 136 );
	CHECK_INT( CGbxKeys::EngineToNightfire( 127 ), 256 ); CHECK_INT( CGbxKeys::EngineToNightfire( 240 ), 339 ); CHECK_INT( CGbxKeys::EngineToNightfire( 32 ), 32 );

	CGbxKept kept;

	kept.Parse( "\"a\" \"1\"\n\"b c\" \"two words\"\r\n// not this\n\"lonely\"\n" );
	CHECK_INT( kept.Count(), 2 );
	CHECK_STR( kept.Get( "b c" ), "two words" ); CHECK_STR( kept.Get( "nobody" ), "" );
	CHECK( kept.Changed( ));
	kept.ClearChanged();
	kept.Set( "a", "1" );
	CHECK( !kept.Changed( ));
	kept.Set( "a", "2" );
	CHECK( kept.Changed( ));
	kept.Write( out );
	CHECK_STR( out.Get(), "\"a\" \"2\"\n\"b c\" \"two words\"\n" );

	CTestHost host;
	CTestGame game;
	CGbxGui gui;

	host.AddFile( "gui/cv.txt",
		"GUI_VARIABLE_FLOAT NAME volume MIN_VALUE 0 MAX_VALUE 1 INITIAL_VALUE 1 END\n"
		"GUI_VARIABLE_FLOAT NAME v_gamma MIN_VALUE 2.5 MAX_VALUE 4.5 INITIAL_VALUE 3 END\n"
		"GUI_VARIABLE_FLOAT NAME cheat_godmode MIN_VALUE 0 MAX_VALUE 1 INITIAL_VALUE 0 END\n"
		"GUI_VARIABLE_FLOAT NAME mp_fraglimit MIN_VALUE 1 MAX_VALUE 50 INITIAL_VALUE 50 WRAP TRUE END\n"
		"GUI_VARIABLE_FLOAT NAME looper MIN_VALUE 0 MAX_VALUE 9 INITIAL_VALUE 4 END\n"
		"GUI_VARIABLE_FLOAT NAME made_up MIN_VALUE 0 MAX_VALUE 9 INITIAL_VALUE 5 END\n"
		"GUI_VARIABLE_FLOAT NAME rate MIN_VALUE 0 MAX_VALUE 99999 INITIAL_VALUE 5 END\n"
		"GUI_VARIABLE_STRING NAME cl_name VALUE \"x\" END\n"
		"GUI_VARIABLE_FLOAT NAME copy MIN_VALUE 0 MAX_VALUE 99999 END\n"
		"GUI_SCREEN NAME S GUI_GENERIC NAME E Z_PLANE 1 END END\n" );
	game.m_Cvars.Set( "looper", "77" );
	gui.SetGame( &game );
	CHECK( gui.Load( &host, "gui/cv.txt" ));

	CHECK_NEAR( Float( gui, "volume" ), 0.7 ); // the engine's value, not INITIAL_VALUE
	gui.SetVariable( "volume", "0.5" );
	CHECK_STR( game.m_Cvars.Get( "volume" ), "0.5" );
	game.m_Cvars.Set( "volume", "0.25" );
	CHECK_NEAR( Float( gui, "volume" ), 0.25 );

	CHECK_NEAR( Float( gui, "v_gamma" ), 3.5 ); // gamma 2.4
	gui.SetVariable( "v_gamma", "9" );
	CHECK_STR( game.m_Cvars.Get( "gamma" ), "3" ); // clamped to 4.5

	// not in the engine: kept by the menu, starting from INITIAL_VALUE
	CHECK_STR( game.m_Kept.Get( "cheat_godmode" ), "0" );
	gui.SetVariable( "cheat_godmode", "1" );
	CHECK_STR( game.m_Kept.Get( "cheat_godmode" ), "1" );
	CHECK_STR( game.m_Kept.Get( "mp_fraglimit" ), "50" );

	// registered later by the game library
	game.m_Cvars.Set( "mp_fraglimit", "20" );
	gui.BindCvars();
	CHECK_NEAR( Float( gui, "mp_fraglimit" ), 20 );
	RUN( gui, "GUI_ACTION_ADD_VARIABLE", "mp_fraglimit", "31" );
	CHECK_STR( game.m_Cvars.Get( "mp_fraglimit" ), "1" ); // WRAP: past the end is the start

	// not in the cvar table: the script's own, even when the engine has a cvar of that name
	CHECK_NEAR( Float( gui, "looper" ), 4 );
	CHECK_NEAR( Float( gui, "made_up" ), 5 );
	CHECK_NEAR( Float( gui, "rate" ), 25000 ); // in the cvar table

	CHECK_STR( Text( gui, "cl_name" ), "Player" );
	gui.SetVariable( "cl_name", "Bond" );
	CHECK_STR( game.m_Cvars.Get( "name" ), "Bond" );

	RUN( gui, "GUI_ACTION_SET_VARIABLE_VARIABLE", "copy", "bgmvolume" );
	CHECK_NEAR( Float( gui, "copy" ), 1 ); // MP3Volume
	CHECK_INT( host.m_iWarnings, 0 );
}

int main( void )
{
	static const test_t s_Tests[] = { TestCvars };

	return RunTests( s_Tests );
}
