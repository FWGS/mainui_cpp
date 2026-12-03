/*
test_gbxnightfire.cpp - tests for the GUI actions of 007 NightFire (gbxgui/GbxNightfire)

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

static void TestNightfire()
{
	CTestHost host;
	CTestActions actions;
	CTestGame &game = actions.m_Game;
	CGbxGui gui;

	host.AddFile( "gui/nf.txt",
		"GUI_FLAGS USE_CURSOR USE_INPUT END\n"
		"GUI_VARIABLE_FLOAT NAME _Fwd_Number MIN_VALUE -1 MAX_VALUE 64 END\n"
		"GUI_VARIABLE_FLOAT NAME _Jump_Number MIN_VALUE -1 MAX_VALUE 64 END\n"
		"GUI_VARIABLE_FLOAT NAME f MIN_VALUE -1000 MAX_VALUE 100000 END\n"
		"GUI_VARIABLE_FLOAT NAME g MIN_VALUE -1000 MAX_VALUE 100000 END\n"
		"GUI_VARIABLE_FLOAT NAME top MIN_VALUE 0 MAX_VALUE 1000 END\n"
		"GUI_VARIABLE_STRING NAME s VALUE \"\" END\n"
		"GUI_VARIABLE_STRING NAME t VALUE \"\" END\n"
		"GUI_VARIABLE_FLOAT NAME bot_1 MIN_VALUE 0 MAX_VALUE 1 END\n"
		"GUI_VARIABLE_FLOAT NAME bot_2 MIN_VALUE 0 MAX_VALUE 1 END\n"
		"GUI_VARIABLE_FLOAT NAME bot_3 MIN_VALUE 0 MAX_VALUE 1 END\n"
		"GUI_VARIABLE_STRING NAME bot_name_1 END\n"
		"GUI_VARIABLE_STRING NAME bot_name_2 END\n"
		"GUI_VARIABLE_STRING NAME bot_name_3 END\n"
		"GUI_VARIABLE_STRING NAME bot_skill_1 END\n"
		"GUI_VARIABLE_STRING NAME bot_skill_2 END\n"
		"GUI_VARIABLE_STRING NAME bot_skill_3 END\n"
		"GUI_VARIABLE_FLOAT NAME seen MIN_VALUE 0 MAX_VALUE 9 INITIAL_VALUE 1 END\n"
		"GUI_VARIABLE_STRING NAME label VALUE \"hello\" END\n"
		"GUI_SCREEN NAME S GUI_GENERIC NAME E Z_PLANE 1 END END\n" );
	host.AddFile( "gui/credits.txt", "1, \"James Bond\",\r\n// nobody\r\n2 , \"Q\" ,\r\n" );
	game.m_pHost = &host;
	gui.SetGame( &game );
	CHECK( gui.Load( &host, "gui/nf.txt" ));
	gui.SetActions( &actions );

	RUN( gui, "GUI_ACTION_KEY_CONFIG", "ADDREP", "87", "W" );
	RUN( gui, "GUI_ACTION_KEY_CONFIG", "ADDREP", "340", "MOUSE1" );
	RUN( gui, "GUI_ACTION_KEY_CONFIG", "ADDREP", "32", "SPACE" );
	RUN( gui, "GUI_ACTION_KEY_CONFIG", "ADDREP", "32", "again" ); // the first name stays
	RUN( gui, "GUI_ACTION_KEY_CONFIG", "ADDBINDING", "_Fwd", "+forward", "-1", "-1" );
	RUN( gui, "GUI_ACTION_KEY_CONFIG", "ADDBINDING", "_Jump", "+jump", "-1", "-1" );
	CHECK_NEAR( Float( gui, "_Fwd_Number" ), 0 ); CHECK_NEAR( Float( gui, "_Jump_Number" ), 1 );
	RUN( gui, "GUI_ACTION_KEY_CONFIG", "ADDBINDING", "_Jump", "+FORWARD", "-1", "-1" ); // the same command in any case: the same row
	CHECK_NEAR( Float( gui, "_Jump_Number" ), 0 );
	gui.SetVariable( "_Jump_Number", "1" );

	game.KeyBind( 'w', "+forward" );
	game.KeyBind( 241, "+FORWARD" );
	game.KeyBind( 32, "+jump" );
	game.KeyBind( 'x', "+jump" ); // no ADDREP name: not shown, and left alone
	RUN( gui, "GUI_ACTION_KEY_CONFIG", "LOADBINDINGS" );
	RUN( gui, "GUI_ACTION_KEY_CONFIG", "GETBINDINGS", "_Fwd_Number", "s", "t" );
	CHECK_STR( Text( gui, "s" ), "MOUSE1" ); CHECK_STR( Text( gui, "t" ), "W" ); // the highest key first
	RUN( gui, "GUI_ACTION_KEY_CONFIG", "GETBINDINGS", "_Jump_Number", "s", "t" );
	CHECK_STR( Text( gui, "s" ), "SPACE" ); CHECK_STR( Text( gui, "t" ), "---" );

	CHECK( !actions.m_Nightfire.KeyInput( 'w', true ));
	RUN( gui, "GUI_ACTION_KEY_CONFIG", "BEGINBIND", "_Jump_Number" );
	CHECK( actions.m_Nightfire.IsAskingForKey( ));
	RUN( gui, "GUI_ACTION_KEY_CONFIG", "BINDSTATUS", "f" );
	CHECK_NEAR( Float( gui, "f" ), 1 );
	RUN( gui, "GUI_ACTION_KEY_CONFIG", "GETBINDINGS", "_Jump_Number", "s", "t" );
	CHECK_STR( Text( gui, "s" ), "???" ); CHECK_STR( Text( gui, "t" ), "SPACE" );
	CHECK( actions.m_Nightfire.KeyInput( 27, true )); // Escape has no ADDREP name: refused
	RUN( gui, "GUI_ACTION_KEY_CONFIG", "BINDSTATUS", "f" );
	CHECK_NEAR( Float( gui, "f" ), 2 );
	RUN( gui, "GUI_ACTION_KEY_CONFIG", "BINDSTATUS", "f" );
	CHECK_NEAR( Float( gui, "f" ), 1 ); // the refusal is reported once
	CHECK( actions.m_Nightfire.KeyInput( 'w', false ));
	CHECK( actions.m_Nightfire.KeyInput( 'w', true )); // W goes from one row to the other
	RUN( gui, "GUI_ACTION_KEY_CONFIG", "BINDSTATUS", "f" );
	CHECK_NEAR( Float( gui, "f" ), 3 );
	RUN( gui, "GUI_ACTION_KEY_CONFIG", "ENDBIND" );
	CHECK( !actions.m_Nightfire.IsAskingForKey( ));
	RUN( gui, "GUI_ACTION_KEY_CONFIG", "GETBINDINGS", "_Jump_Number", "s", "t" );
	CHECK_STR( Text( gui, "s" ), "W" ); CHECK_STR( Text( gui, "t" ), "SPACE" );
	RUN( gui, "GUI_ACTION_KEY_CONFIG", "GETBINDINGS", "_Fwd_Number", "s", "t" );
	CHECK_STR( Text( gui, "s" ), "MOUSE1" ); CHECK_STR( Text( gui, "t" ), "---" );
	RUN( gui, "GUI_ACTION_KEY_CONFIG", "SAVEBINDINGS" );
	CHECK_STR( game.KeyBinding( 'w' ), "+jump" ); CHECK_STR( game.KeyBinding( 32 ), "+jump" );
	CHECK_STR( game.KeyBinding( 241 ), "+forward" ); CHECK_STR( game.KeyBinding( 'x' ), "" );
	RUN( gui, "GUI_ACTION_KEY_CONFIG", "ISBINDABLE", "87", "f" );
	CHECK_NEAR( Float( gui, "f" ), 1 );
	RUN( gui, "GUI_ACTION_KEY_CONFIG", "ISBINDABLE", "88", "f" );
	CHECK_NEAR( Float( gui, "f" ), 0 );

	game.m_Files[game.m_Files.AddToTail()] = "maps/dm_extra.bsp";
	game.m_Files[game.m_Files.AddToTail()] = "maps/m1_story.bsp";
	game.m_Files[game.m_Files.AddToTail()] = "maps/ctf_two.bsp";
	game.m_Files[game.m_Files.AddToTail()] = "maps/dm_austria.bsp";
	RUN( gui, "GUI_ACTION_MAP_HELPER", "ADDMAP", "CTF", "ctf_romania", "pic_r.png", "Romania" );
	RUN( gui, "GUI_ACTION_MAP_HELPER", "ADDMAP", "DM,TDM", "dm_austria", "pic_a.png", "Austria" );
	RUN( gui, "GUI_ACTION_MAP_HELPER", "SCANFORMAPS" ); // Austria, Romania, then ctf_two, dm_extra
	gui.SetVariable( "f", "0" );
	RUN( gui, "GUI_ACTION_MAP_HELPER", "GETINDEX", "f", "0" );
	CHECK_NEAR( Float( gui, "f" ), 0 );
	RUN( gui, "GUI_ACTION_MAP_HELPER", "GETINDEX", "f", "1" );
	CHECK_NEAR( Float( gui, "f" ), 3 ); // the next one for a deathmatch
	RUN( gui, "GUI_ACTION_MAP_HELPER", "GETMAPNAME", "f", "s" );
	CHECK_STR( Text( gui, "s" ), "dm_extra" );
	RUN( gui, "GUI_ACTION_MAP_HELPER", "GETMAPPIC", "f", "s" );
	CHECK_STR( Text( gui, "s" ), "gui/frontend/i_custom_map.png" );
	RUN( gui, "GUI_ACTION_MAP_HELPER", "GETINDEX", "f", "1" );
	CHECK_NEAR( Float( gui, "f" ), 0 ); // wraps around
	RUN( gui, "GUI_ACTION_MAP_HELPER", "GETINDEX", "f", "-1" );
	CHECK_NEAR( Float( gui, "f" ), 3 );
	RUN( gui, "GUI_ACTION_MAP_HELPER", "SETCURRENTTYPE", "CTF" );
	gui.SetVariable( "f", "0" );
	RUN( gui, "GUI_ACTION_MAP_HELPER", "GETINDEX", "f", "0" );
	CHECK_NEAR( Float( gui, "f" ), 1 ); // Austria is not a CTF map: the first one that is
	RUN( gui, "GUI_ACTION_MAP_HELPER", "GETMAPNAME", "f", "s" );
	CHECK_STR( Text( gui, "s" ), "Romania" );
	RUN( gui, "GUI_ACTION_MAP_HELPER", "GETMAPFILE", "f", "s" );
	CHECK_STR( Text( gui, "s" ), "ctf_romania" );
	RUN( gui, "GUI_ACTION_MAP_HELPER", "GETMAPPIC", "f", "s" );
	CHECK_STR( Text( gui, "s" ), "pic_r.png" );
	RUN( gui, "GUI_ACTION_MAP_HELPER", "GETMAPNAME", "99", "s" );
	CHECK_STR( Text( gui, "s" ), "" );

	game.AddSave( "quick", "Quick", "m1", "01/02/03", "10:00" );
	game.AddSave( "bond1", "Mission One", "m1", "01/02/03", "09:00" );
	game.AddSave( "autosave", "Auto", "m1", "01/02/03", "08:00" );
	game.AddSave( "bond0", "Older", "m0", "31/01/03", "07:00" );
	RUN( gui, "GUI_ACTION_SAVE_LOAD_HELPER", "UPDATEFILELIST_LOAD" );
	RUN( gui, "GUI_ACTION_SAVE_LOAD_HELPER", "COUNT", "f" );
	CHECK_NEAR( Float( gui, "f" ), 4 );
	RUN( gui, "GUI_ACTION_SAVE_LOAD_HELPER", "GETFIELD", "DESC", "s", "0" );
	CHECK_STR( Text( gui, "s" ), "Quick" ); // the newest
	RUN( gui, "GUI_ACTION_SAVE_LOAD_HELPER", "GETFIELD", "DESC", "s", "1" );
	CHECK_STR( Text( gui, "s" ), "Auto" );
	RUN( gui, "GUI_ACTION_SAVE_LOAD_HELPER", "GETFIELD", "DESC", "s", "2" );
	CHECK_STR( Text( gui, "s" ), "Quick" );
	RUN( gui, "GUI_ACTION_SAVE_LOAD_HELPER", "GETFIELD", "DESC", "s", "3" );
	CHECK_STR( Text( gui, "s" ), "Mission One" );
	RUN( gui, "GUI_ACTION_SAVE_LOAD_HELPER", "GETFIELD", "LAUNCHSTRING", "s", "3" );
	CHECK_STR( Text( gui, "s" ), "loadgame bond1" );
	RUN( gui, "GUI_ACTION_SAVE_LOAD_HELPER", "GETFIELD", "DATE", "s", "4" );
	CHECK_STR( Text( gui, "s" ), "31/01/03 07:00" );
	RUN( gui, "GUI_ACTION_SAVE_LOAD_HELPER", "GETFIELD", "MAP", "s", "4" );
	CHECK_STR( Text( gui, "s" ), "m0" );
	RUN( gui, "GUI_ACTION_SAVE_LOAD_HELPER", "GETFIELD", "EXISTS", "f", "4" );
	CHECK_NEAR( Float( gui, "f" ), 1 );
	RUN( gui, "GUI_ACTION_SAVE_LOAD_HELPER", "GETFIELD", "EXISTS", "f", "5" );
	CHECK_NEAR( Float( gui, "f" ), 0 );
	RUN( gui, "GUI_ACTION_SAVE_LOAD_HELPER", "GETFIELD", "CANSAVE", "f" );
	CHECK_NEAR( Float( gui, "f" ), 0 ); // no game is on
	RUN( gui, "GUI_ACTION_SAVE_LOAD_HELPER", "LOADGAME", "4" );
	CHECK_STR( game.Last(), "load bond0" );

	// the save list starts with a new slot
	game.m_bInGame = true;
	RUN( gui, "GUI_ACTION_SAVE_LOAD_HELPER", "UPDATEFILELIST_SAVE" );
	RUN( gui, "GUI_ACTION_SAVE_LOAD_HELPER", "GETFIELD", "CANSAVE", "f" );
	CHECK_NEAR( Float( gui, "f" ), 1 );
	RUN( gui, "GUI_ACTION_SAVE_LOAD_HELPER", "GETFIELD", "EXISTS", "f", "0" );
	CHECK_NEAR( Float( gui, "f" ), 0 );
	RUN( gui, "GUI_ACTION_SAVE_LOAD_HELPER", "GETFIELD", "DESC", "s", "1" );
	CHECK_STR( Text( gui, "s" ), "Mission One" );
	RUN( gui, "GUI_ACTION_SAVE_LOAD_HELPER", "SAVEGAME", "0" );
	CHECK_STR( game.Last(), "save bond2" ); // bond0 and bond1 are taken
	RUN( gui, "GUI_ACTION_SAVE_LOAD_HELPER", "SAVEGAME", "1" );
	CHECK_STR( game.Last(), "save bond1" );
	RUN( gui, "GUI_ACTION_SAVE_LOAD_HELPER", "DELETEGAME", "2" );
	CHECK_STR( game.Last(), "killsave bond0" );
	gui.SetVariable( "top", "0" );
	RUN( gui, "GUI_ACTION_SAVE_LOAD_HELPER", "SETSCROLL", "top", "1", "3" );
	CHECK_NEAR( Float( gui, "top" ), 1 );
	RUN( gui, "GUI_ACTION_SAVE_LOAD_HELPER", "SETSCROLL", "top", "1", "3" );
	CHECK_NEAR( Float( gui, "top" ), 1 ); // five rows, three shown
	RUN( gui, "GUI_ACTION_SAVE_LOAD_HELPER", "GETSCROLLFRAC", "top", "f", "3" );
	CHECK_NEAR( Float( gui, "f" ), 1 );
	RUN( gui, "GUI_ACTION_SAVE_LOAD_HELPER", "SETSCROLL", "top", "-5", "3" );
	CHECK_NEAR( Float( gui, "top" ), 0 );

	RUN( gui, "GUI_ACTION_SERVER_OPTIONS", "GETFIELD", "MASTER_VOLUME", "f" );
	CHECK_NEAR( Float( gui, "f" ), 0.7 );
	RUN( gui, "GUI_ACTION_SERVER_OPTIONS", "SETFIELD", "MASTER_VOLUME", "2" );
	CHECK_STR( game.m_Cvars.Get( "volume" ), "1" );
	RUN( gui, "GUI_ACTION_SERVER_OPTIONS", "SETFIELD", "MOUSE_INVERT", "1" );
	CHECK_STR( game.m_Cvars.Get( "m_pitch" ), "-0.022" );
	RUN( gui, "GUI_ACTION_SERVER_OPTIONS", "GETFIELD", "MOUSE_INVERT", "f" );
	CHECK_NEAR( Float( gui, "f" ), 1 );
	RUN( gui, "GUI_ACTION_SERVER_OPTIONS", "SETFIELD", "MOUSE_INVERT", "0" );
	CHECK_STR( game.m_Cvars.Get( "m_pitch" ), "0.022" );
	RUN( gui, "GUI_ACTION_SERVER_OPTIONS", "GETFIELD", "VIDEO_BRIGHTNESS", "f" );
	CHECK_NEAR( Float( gui, "f" ), 0.5 );
	RUN( gui, "GUI_ACTION_SERVER_OPTIONS", "SETFIELD", "VIDEO_BRIGHTNESS", "1" );
	CHECK_STR( game.m_Cvars.Get( "gamma" ), "3" );
	RUN( gui, "GUI_ACTION_SERVER_OPTIONS", "GETFIELD", "R_DECALS", "s" );
	CHECK_STR( Text( gui, "s" ), "300" );
	gui.SetVariable( "g", "7.5" );
	RUN( gui, "GUI_ACTION_SERVER_OPTIONS", "SETFIELD", "MOUSE_SENSITIVITY", "g" ); // a variable's value
	CHECK_STR( game.m_Cvars.Get( "sensitivity" ), "7.5" );
	RUN( gui, "GUI_ACTION_SERVER_OPTIONS", "SETFIELD", "MOUSE_FILTER", "1" );
	CHECK_STR( game.m_Cvars.Get( "look_filter" ), "1" );
	RUN( gui, "GUI_ACTION_SERVER_OPTIONS", "SETFIELD", "MODEL_QUALITY", "1" ); // kept by the menu, inverted
	CHECK_STR( game.m_Kept.Get( "r_modelresolution" ), "0" );
	RUN( gui, "GUI_ACTION_SERVER_OPTIONS", "GETFIELD", "MODEL_QUALITY", "f" );
	CHECK_NEAR( Float( gui, "f" ), 1 );

	// video settings apply on VIDEO_MODESWITCH
	RUN( gui, "GUI_ACTION_SERVER_OPTIONS", "LOADOPTIONS" );
	RUN( gui, "GUI_ACTION_SERVER_OPTIONS", "GETFIELD", "VIDEO_RESOLUTION", "s" );
	CHECK_STR( Text( gui, "s" ), "800 x 600" );
	RUN( gui, "GUI_ACTION_SERVER_OPTIONS", "GETFIELD", "VIDEO_WINDOWED", "f" );
	CHECK_NEAR( Float( gui, "f" ), 0 );
	RUN( gui, "GUI_ACTION_SERVER_OPTIONS", "GETFIELD", "VIDEO_CHANGED", "f" );
	CHECK_NEAR( Float( gui, "f" ), 0 );
	RUN( gui, "GUI_ACTION_SERVER_OPTIONS", "SETFIELD", "VIDEO_RESOLUTION", "1" );
	RUN( gui, "GUI_ACTION_SERVER_OPTIONS", "GETFIELD", "VIDEO_RESOLUTION", "s" );
	CHECK_STR( Text( gui, "s" ), "1024 x 768" );
	RUN( gui, "GUI_ACTION_SERVER_OPTIONS", "SETFIELD", "VIDEO_RESOLUTION", "1" );
	RUN( gui, "GUI_ACTION_SERVER_OPTIONS", "GETFIELD", "VIDEO_RESOLUTION", "s" );
	CHECK_STR( Text( gui, "s" ), "640 x 480" ); // wraps around
	RUN( gui, "GUI_ACTION_SERVER_OPTIONS", "SETFIELD", "VIDEO_WINDOWED", "1" );
	RUN( gui, "GUI_ACTION_SERVER_OPTIONS", "GETFIELD", "VIDEO_CHANGED", "f" );
	CHECK_NEAR( Float( gui, "f" ), 1 );
	CHECK_STR( game.m_Cvars.Get( "vid_mode" ), "1" );
	RUN( gui, "GUI_ACTION_SERVER_OPTIONS", "VIDEO_MODESWITCH" );
	CHECK_STR( game.m_Cvars.Get( "vid_mode" ), "0" ); CHECK_STR( game.m_Cvars.Get( "fullscreen" ), "0" );
	CHECK( game.Count( "vid_setmode 0" ) == 1 ); // vid_mode alone does not switch in Xash
	RUN( gui, "GUI_ACTION_SERVER_OPTIONS", "GETFIELD", "VIDEO_CHANGED", "f" );
	CHECK_NEAR( Float( gui, "f" ), 0 );
	// window mode only: no resize
	RUN( gui, "GUI_ACTION_SERVER_OPTIONS", "SETFIELD", "VIDEO_WINDOWED", "0" );
	RUN( gui, "GUI_ACTION_SERVER_OPTIONS", "VIDEO_MODESWITCH" );
	CHECK_STR( game.m_Cvars.Get( "fullscreen" ), "1" );
	CHECK( game.Count( "vid_setmode 0" ) == 1 );
	// resolution only: borderless stays borderless
	game.m_Cvars.Set( "fullscreen", "2" );
	RUN( gui, "GUI_ACTION_SERVER_OPTIONS", "LOADOPTIONS" );
	RUN( gui, "GUI_ACTION_SERVER_OPTIONS", "SETFIELD", "VIDEO_RESOLUTION", "1" );
	RUN( gui, "GUI_ACTION_SERVER_OPTIONS", "VIDEO_MODESWITCH" );
	CHECK_STR( game.m_Cvars.Get( "fullscreen" ), "2" ); CHECK_STR( game.m_Cvars.Get( "vid_mode" ), "1" );
	CHECK_STR( game.Last(), "vid_setmode 1" );

	game.m_Kept.Set( "bot_list", "Jaws,3,2,Oddjob,1,1," );
	RUN( gui, "GUI_ACTION_BOT_HELPER", "LOADBOTLIST" );
	RUN( gui, "GUI_ACTION_BOT_HELPER", "COUNT", "f" );
	CHECK_NEAR( Float( gui, "f" ), 2 );
	RUN( gui, "GUI_ACTION_BOT_HELPER", "LABELS", "HARD", "MEDIUM", "EASY" );
	gui.SetVariable( "top", "0" );
	RUN( gui, "GUI_ACTION_BOT_HELPER", "GETPARAMS", "bot", "top", "3" );
	CHECK_NEAR( Float( gui, "bot_1" ), 1 ); CHECK_STR( Text( gui, "bot_name_1" ), "Jaws" ); CHECK_STR( Text( gui, "bot_skill_1" ), "MEDIUM" );
	CHECK_STR( Text( gui, "bot_name_2" ), "Oddjob" ); CHECK_STR( Text( gui, "bot_skill_2" ), "HARD" );
	CHECK_NEAR( Float( gui, "bot_3" ), 0 ); CHECK_STR( Text( gui, "bot_name_3" ), "" );
	RUN( gui, "GUI_ACTION_BOT_HELPER", "ADDBOT", "5", "Baron", "3" );
	RUN( gui, "GUI_ACTION_BOT_HELPER", "SAVECONFIG" );
	CHECK_STR( game.m_Kept.Get( "bot_list" ), "Jaws,3,2,Oddjob,1,1,Baron,5,3," );
	RUN( gui, "GUI_ACTION_BOT_HELPER", "LISTCHANGED", "f" );
	CHECK_NEAR( Float( gui, "f" ), 1 );
	RUN( gui, "GUI_ACTION_BOT_HELPER", "LISTCHANGED", "f" );
	CHECK_NEAR( Float( gui, "f" ), 0 );
	RUN( gui, "GUI_ACTION_BOT_HELPER", "REMOVEBOT", "top", "1" );
	RUN( gui, "GUI_ACTION_BOT_HELPER", "RANDOMBOT" );
	RUN( gui, "GUI_ACTION_BOT_HELPER", "GETPARAMS", "bot", "top", "3" );
	CHECK_STR( Text( gui, "bot_name_1" ), "Oddjob" ); CHECK_STR( Text( gui, "bot_name_3" ), "bot_2" );
	RUN( gui, "GUI_ACTION_BOT_HELPER", "SETSCROLL", "top", "9", "7" );
	CHECK_NEAR( Float( gui, "top" ), 5 );
	RUN( gui, "GUI_ACTION_BOT_HELPER", "GETSCROLLFRAC", "top", "f", "7" );
	CHECK_NEAR( Float( gui, "f" ), 1 );

	RUN( gui, "GUI_SETTINGS_FILE", "SAVE", "nightfire" );
	RUN( gui, "GUI_SETTINGS_FILE", "VARIABLE", "seen" );
	RUN( gui, "GUI_SETTINGS_FILE", "VARIABLE", "label" );
	RUN( gui, "GUI_SETTINGS_FILE", "CLOSE" );
	CHECK_STR( game.m_Written.Get( "save/nightfire.gui" ), "VARIABLES\n{\nseen = \"1.000000\"\nlabel = \"hello\"\n}\n\n" );
	gui.SetVariable( "seen", "0" );
	gui.SetVariable( "label", "" );
	RUN( gui, "GUI_SETTINGS_FILE", "LOAD", "nightfire" );
	RUN( gui, "GUI_SETTINGS_FILE", "VARIABLE", "seen" );
	RUN( gui, "GUI_SETTINGS_FILE", "VARIABLE", "label" );
	RUN( gui, "GUI_SETTINGS_FILE", "CLOSE" );
	CHECK_NEAR( Float( gui, "seen" ), 1 ); CHECK_STR( Text( gui, "label" ), "hello" );
	RUN( gui, "GUI_SETTINGS_FILE", "WRITECONFIG" );
	CHECK_STR( game.Last(), "host_writeconfig" );

	RUN( gui, "GUI_FILE_PARSER", "OPEN", "gui/credits.txt" );
	RUN( gui, "GUI_FILE_PARSER", "PARSE", "2", "f", "s" );
	CHECK_NEAR( Float( gui, "f" ), 1 ); CHECK_STR( Text( gui, "s" ), "James Bond" );
	RUN( gui, "GUI_FILE_PARSER", "PARSE", "2", "f", "s" );
	CHECK_NEAR( Float( gui, "f" ), 2 ); CHECK_STR( Text( gui, "s" ), "Q" );
	RUN( gui, "GUI_FILE_PARSER", "PARSE", "2", "f", "s" ); // wraps to the start
	CHECK_NEAR( Float( gui, "f" ), 1 ); CHECK_STR( Text( gui, "s" ), "James Bond" );
	RUN( gui, "GUI_FILE_PARSER", "REWIND" );
	RUN( gui, "GUI_FILE_PARSER", "PARSE", "1", "f" );
	CHECK_NEAR( Float( gui, "f" ), 1 );
	RUN( gui, "GUI_FILE_PARSER", "CLOSE" );
	RUN( gui, "GUI_FILE_PARSER", "PARSE", "1", "f" );

	RUN( gui, "GUI_ACTION_MUSIC", "PLAY", "gui", "ambient", "track.ogg", "0", "100", "5000", "5000" );
	CHECK_STR( game.m_Music.Get(), "sound/music/mission/gui/track.ogg" );
	RUN( gui, "GUI_ACTION_MUSIC", "STOPALL" );
	CHECK_STR( game.m_Music.Get(), "" );

	RUN( gui, "GUI_ACTION_GAMESPY", "INITIALIZE" );
	RUN( gui, "GUI_ACTION_GAMESPY", "SETMODE", "LAN" );
	RUN( gui, "GUI_ACTION_GAMESPY", "UPDATELIST" );
	CHECK_INT( game.m_iRequests, 1 ); CHECK( game.m_bLocal );
	RUN( gui, "GUI_ACTION_GAMESPY", "GETFIELD", "SERVERCOUNT", "f" );
	CHECK_NEAR( Float( gui, "f" ), 2 );
	RUN( gui, "GUI_ACTION_GAMESPY", "INVALIDATED", "top", "17", "f" );
	CHECK_NEAR( Float( gui, "f" ), 1 );
	RUN( gui, "GUI_ACTION_GAMESPY", "INVALIDATED", "top", "17", "f" );
	CHECK_NEAR( Float( gui, "f" ), 0 );
	gui.SetVariable( "top", "0" );
	RUN( gui, "GUI_ACTION_GAMESPY", "SETWORKINGSERVER", "top", "1" );
	RUN( gui, "GUI_ACTION_GAMESPY", "GETFIELD", "hostname", "s" );
	CHECK_STR( Text( gui, "s" ), "Second" );
	RUN( gui, "GUI_ACTION_GAMESPY", "GETFIELD", "SERVERPLAYERS", "s" );
	CHECK_STR( Text( gui, "s" ), "3 / 8" );
	RUN( gui, "GUI_ACTION_GAMESPY", "GETFIELD", "CONNECTSTRING", "s" );
	CHECK_STR( Text( gui, "s" ), "10.0.0.2:27015" );
	RUN( gui, "GUI_ACTION_GAMESPY", "GETFIELD", "SERVERPING", "f" );
	CHECK_NEAR( Float( gui, "f" ), 3 ); // ping 120: three steps down from the best
	RUN( gui, "GUI_ACTION_GAMESPY", "GETFIELD", "SERVERPING", "s" );
	CHECK_STR( Text( gui, "s" ), "120" );
	RUN( gui, "GUI_ACTION_GAMESPY", "GETFIELD", "password", "f" );
	CHECK_NEAR( Float( gui, "f" ), 1 );
	RUN( gui, "GUI_ACTION_GAMESPY", "GETFIELD", "SELECTEDINDEX", "f", "top" );
	CHECK_NEAR( Float( gui, "f" ), -1 );
	RUN( gui, "GUI_ACTION_GAMESPY", "SELECTSERVER" );
	RUN( gui, "GUI_ACTION_GAMESPY", "GETFIELD", "SELECTEDINDEX", "f", "top" );
	CHECK_NEAR( Float( gui, "f" ), 1 );
	RUN( gui, "GUI_ACTION_GAMESPY", "TOGGLEFAVORITE" );
	RUN( gui, "GUI_ACTION_GAMESPY", "GETFIELD", "FAVORITE", "f" );
	CHECK_NEAR( Float( gui, "f" ), 1 );
	RUN( gui, "GUI_ACTION_GAMESPY", "STOPUPDATELIST", "CLEARLIST" );
	RUN( gui, "GUI_ACTION_GAMESPY", "GETFIELD", "SERVERCOUNT", "f" );
	CHECK_NEAR( Float( gui, "f" ), 0 );

	CHECK_INT( host.m_iErrors, 0 );
	CHECK_INT( host.m_iWarnings, 0 );
}

int main( void )
{
	static const test_t s_Tests[] = { TestNightfire };

	return RunTests( s_Tests );
}
