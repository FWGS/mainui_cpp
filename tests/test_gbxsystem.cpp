/*
test_gbxsystem.cpp - tests for the GUI actions of Half-Life PS2 (gbxgui/GbxSystem)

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

static void TestSystem()
{
	CTestHost host;
	CTestActions actions;
	CTestGame &game = actions.m_Game;
	CGbxGui gui;

	host.AddFile( "gui/sys.txt",
		"GUI_VARIABLE_FLOAT NAME SystemSaveInitializeState MIN_VALUE 1 MAX_VALUE 9999 INITIAL_VALUE 1 END\n"
		"GUI_VARIABLE_FLOAT NAME GameSaveCheckState MIN_VALUE 1 MAX_VALUE 9999 INITIAL_VALUE 1 END\n"
		"GUI_VARIABLE_FLOAT NAME ScanSlotState MIN_VALUE 0 MAX_VALUE 20 END\n"
		"GUI_VARIABLE_FLOAT NAME SaveSettings_ScanSlotState MIN_VALUE 0 MAX_VALUE 20 END\n"
		"GUI_VARIABLE_FLOAT NAME LoadSettings_ScanSlotState MIN_VALUE 0 MAX_VALUE 20 END\n"
		"GUI_VARIABLE_FLOAT NAME Options_HaveSettingsChanged MIN_VALUE 0 MAX_VALUE 1 INITIAL_VALUE 1 END\n"
		"GUI_VARIABLE_FLOAT NAME Pad MIN_VALUE 0 MAX_VALUE 99 END\n"
		"GUI_VARIABLE_FLOAT NAME NumSaves MIN_VALUE 0 MAX_VALUE 99999 END\n"
		"GUI_VARIABLE_FLOAT NAME SaveSlot MIN_VALUE 1 MAX_VALUE 2 INITIAL_VALUE 1 END\n"
		"GUI_VARIABLE_FLOAT NAME SaveIndex MIN_VALUE 0 MAX_VALUE 99999 END\n"
		"GUI_VARIABLE_FLOAT NAME SavePosition MIN_VALUE 0 MAX_VALUE 5 INITIAL_VALUE 1 END\n"
		"GUI_VARIABLE_FLOAT NAME ChapterNumber MIN_VALUE 0 MAX_VALUE 20 END\n"
		"GUI_VARIABLE_FLOAT NAME EmptySlot MIN_VALUE 0 MAX_VALUE 5 END\n"
		"GUI_VARIABLE_FLOAT NAME DrawUpArrow MIN_VALUE 0 MAX_VALUE 1 INITIAL_VALUE 1 END\n"
		"GUI_VARIABLE_FLOAT NAME DrawDownArrow MIN_VALUE 0 MAX_VALUE 1 INITIAL_VALUE 1 END\n"
		"GUI_VARIABLE_FLOAT NAME LoadSaveState MIN_VALUE 0 MAX_VALUE 4 END\n"
		"GUI_VARIABLE_FLOAT NAME CreateSaveState MIN_VALUE 0 MAX_VALUE 4 END\n"
		"GUI_VARIABLE_FLOAT NAME DeleteSaveState MIN_VALUE 0 MAX_VALUE 4 END\n"
		"GUI_VARIABLE_FLOAT NAME IsOverwrite MIN_VALUE 0 MAX_VALUE 1 END\n"
		"GUI_VARIABLE_FLOAT NAME MemorySaveExists MIN_VALUE 0 MAX_VALUE 1 END\n"
		"GUI_VARIABLE_STRING NAME Save1Name END\n"
		"GUI_VARIABLE_STRING NAME Save2Name END\n"
		"GUI_VARIABLE_STRING NAME Save3Name END\n"
		"GUI_VARIABLE_FLOAT NAME IN_KEY_NUMBER MIN_VALUE 0 MAX_VALUE 99999 END\n"
		"GUI_VARIABLE_FLOAT NAME IsValidKey MIN_VALUE 0 MAX_VALUE 1 END\n"
		"GUI_VARIABLE_FLOAT NAME PresetCursor MIN_VALUE 0 MAX_VALUE 4 END\n"
		"GUI_VARIABLE_FLOAT NAME MoveForwardButtonNumber MIN_VALUE 0 MAX_VALUE 99999 END\n"
		"GUI_VARIABLE_FLOAT NAME UseButtonNumber MIN_VALUE 0 MAX_VALUE 99999 END\n"
		"GUI_VARIABLE_STRING NAME MoveForwardButtonGraphic VALUE \"??\" END\n"
		"GUI_VARIABLE_STRING NAME UseButtonGraphic VALUE \"??\" END\n"
		"GUI_ACTION NAME Boot\n"
		"	GUI_COMMAND GUI_ACTION_SYSTEM_IDENTIFY_STATE \"Initialize\" END\n"
		"	GUI_COMMAND GUI_ACTION_GAME_SAVE \"InitializeCheck\" END\n"
		"	GUI_COMMAND GUI_ACTION_GAME_SAVE \"Initialize\" END\n"
		"	GUI_COMMAND GUI_ACTION_VIBRATE Pad 1 225 0.1 END\n"
		"	GUI_COMMAND GUI_ACTION_DISPLAY_MODE PAL END\n"
		"	GUI_COMMAND GUI_ACTION_SET_GAME valve END\n"
		"	GUI_COMMAND GUI_ACTION_SYSTEM_SAVE_MANUAL_USE MarkStartingSettings END\n"
		"END\n"
		"GUI_SCREEN NAME S GUI_GENERIC NAME E Z_PLANE 1 END END\n" );
	host.AddFile( "gui/fonts/alphafont.dat", kTestFont );
	gui.SetGame( &game );
	CHECK( gui.Load( &host, "gui/sys.txt" ));
	gui.SetActions( &actions );
	actions.m_System.SetChapters( "c0a0\t\t\"Black Mesa Inbound\"\t\t1\r\n\r\nc1a0 \"Anomalous Materials\" 2\n" );

	gui.Run( "Boot" );
	CHECK_NEAR( Float( gui, "SystemSaveInitializeState" ), 1 );
	CHECK_INT( host.m_iWarnings, 0 );
	RUN( gui, "GUI_ACTION_SYSTEM_IDENTIFY_STATE", "Run" );
	CHECK_NEAR( Float( gui, "SystemSaveInitializeState" ), 27 );
	RUN( gui, "GUI_ACTION_SYSTEM_IDENTIFY_STATE", "Set", "15" );
	CHECK_NEAR( Float( gui, "SystemSaveInitializeState" ), 15 );
	RUN( gui, "GUI_ACTION_GAME_SAVE", "RunCheck" );
	CHECK_NEAR( Float( gui, "GameSaveCheckState" ), 8 );
	RUN( gui, "GUI_ACTION_IS_DEVICE_CONNECTED", "Pad", "DUALSHOCK2" );
	CHECK_NEAR( Float( gui, "Pad" ), 0 );
	RUN( gui, "GUI_ACTION_IS_DEVICE_CONNECTED", "Pad", "KEYBOARD" );
	CHECK_NEAR( Float( gui, "Pad" ), 1 );
	RUN( gui, "GUI_ACTION_IS_DEVICE_CONNECTED", "Pad", "ALL_DEVICE_HASH" );
	CHECK_NEAR( Float( gui, "Pad" ), 7 );
	RUN( gui, "GUI_ACTION_SYSTEM_SAVE_MANUAL_USE", "HaveSettingsChanged" );
	CHECK_NEAR( Float( gui, "Options_HaveSettingsChanged" ), 0 );
	RUN( gui, "GUI_ACTION_SYSTEM_SAVE_MANUAL_USE", "SaveScan", "SaveSlot" );
	CHECK_NEAR( Float( gui, "SaveSettings_ScanSlotState" ), 11 );
	RUN( gui, "GUI_ACTION_SYSTEM_SAVE_MANUAL_USE", "Scan", "SaveSlot" );
	CHECK_NEAR( Float( gui, "LoadSettings_ScanSlotState" ), 5 );

	// nothing saved yet
	RUN( gui, "GUI_ACTION_GAME_SAVE", "ScanLoad", "SaveSlot" );
	CHECK_NEAR( Float( gui, "ScanSlotState" ), 7 );
	RUN( gui, "GUI_ACTION_MEMORY_SAVE", "DoesMemorySaveExist", "sdjsave.sav" );
	CHECK_NEAR( Float( gui, "MemorySaveExists" ), 0 );

	// saves are listed by date, time and chapter
	game.AddSave( "quick", "whatever", "c1a0", "Nov 29 2026", "12:30" );
	game.AddSave( "save000", "BLACK MESA INBOUND", "", "Nov 28 2026", "09:00" );
	RUN( gui, "GUI_ACTION_GAME_SAVE", "ScanLoad", "SaveSlot" );
	CHECK_NEAR( Float( gui, "ScanSlotState" ), 3 ); CHECK_NEAR( Float( gui, "NumSaves" ), 2 );
	RUN( gui, "GUI_ACTION_GAME_SAVE", "UpdateListing", "SaveIndex", "SavePosition" );
	CHECK_STR( Text( gui, "Save1Name" ), "Nov 29 2026 12:30 - Anomalous Materials" );
	CHECK_STR( Text( gui, "Save2Name" ), "Nov 28 2026 09:00 - Black Mesa Inbound" ); // chapter from the title, the map is unknown
	CHECK_STR( Text( gui, "Save3Name" ), "" );
	CHECK_NEAR( Float( gui, "ChapterNumber" ), 2 );
	CHECK_NEAR( Float( gui, "DrawUpArrow" ), 0 ); CHECK_NEAR( Float( gui, "DrawDownArrow" ), 0 );

	// the second save, shown in the second row
	gui.SetVariable( "SaveIndex", "1" );
	gui.SetVariable( "SavePosition", "2" );
	RUN( gui, "GUI_ACTION_GAME_SAVE", "UpdateListing", "SaveIndex", "SavePosition" );
	CHECK_STR( Text( gui, "Save1Name" ), "Nov 29 2026 12:30 - Anomalous Materials" );
	CHECK_NEAR( Float( gui, "ChapterNumber" ), 1 );
	RUN( gui, "GUI_ACTION_GAME_SAVE", "LoadSave", "SaveIndex" );
	CHECK_NEAR( Float( gui, "LoadSaveState" ), 1 );
	RUN( gui, "GUI_ACTION_APP_STRING", "load LoadGame.sav" );
	CHECK_STR( game.Last(), "load save000" );
	RUN( gui, "GUI_ACTION_APP_STRING", "pause 0;load sdjsave" );
	CHECK_STR( game.Last(), "load quick" );
	RUN( gui, "GUI_ACTION_APP_STRING", "quit" );
	CHECK_STR( game.Last(), "disconnect" );

	int sent = game.m_Commands.Count();

	RUN( gui, "GUI_ACTION_APP_STRING", "pause 0;escape" ); // nothing for the engine
	CHECK_INT( game.m_Commands.Count(), sent );
	RUN( gui, "GUI_ACTION_MEMORY_SAVE", "DoesMemorySaveExist", "sdjsave.sav" );
	CHECK_NEAR( Float( gui, "MemorySaveExists" ), 1 );
	RUN( gui, "GUI_ACTION_MEMORY_SAVE", "CreateMemorySave", "sdjsave.sav" );
	CHECK_STR( game.Last(), "save quick" );

	// the other slot is empty
	gui.SetVariable( "SaveSlot", "2" );
	RUN( gui, "GUI_ACTION_GAME_SAVE", "ScanLoad", "SaveSlot" );
	CHECK_NEAR( Float( gui, "ScanSlotState" ), 5 );
	gui.SetVariable( "SaveSlot", "1" );

	// saving: a free entry comes first
	gui.SetVariable( "SaveIndex", "0" );
	gui.SetVariable( "SavePosition", "1" );
	RUN( gui, "GUI_ACTION_GAME_SAVE", "ScanSave", "SaveSlot" );
	CHECK_NEAR( Float( gui, "ScanSlotState" ), 3 ); CHECK_NEAR( Float( gui, "NumSaves" ), 3 );
	RUN( gui, "GUI_ACTION_GAME_SAVE", "UpdateListing", "SaveIndex", "SavePosition" );
	CHECK_STR( Text( gui, "Save1Name" ), "-- Unused Data --" );
	CHECK_NEAR( Float( gui, "EmptySlot" ), 1 );
	RUN( gui, "GUI_ACTION_GAME_SAVE", "IsOverwrite", "SaveIndex" );
	CHECK_NEAR( Float( gui, "IsOverwrite" ), 0 );
	RUN( gui, "GUI_ACTION_GAME_SAVE", "CreateSave", "SaveIndex" );
	CHECK_STR( game.Last(), "save save001" ); // save000 is taken
	CHECK_NEAR( Float( gui, "CreateSaveState" ), 1 );
	gui.SetVariable( "SaveIndex", "2" );
	RUN( gui, "GUI_ACTION_GAME_SAVE", "IsOverwrite", "SaveIndex" );
	CHECK_NEAR( Float( gui, "IsOverwrite" ), 1 );
	RUN( gui, "GUI_ACTION_GAME_SAVE", "CreateSave", "SaveIndex" );
	CHECK_STR( game.Last(), "save save000" );
	RUN( gui, "GUI_ACTION_GAME_SAVE", "DeleteSave", "SaveIndex" );
	CHECK_STR( game.Last(), "killsave save000" );
	CHECK_NEAR( Float( gui, "DeleteSaveState" ), 3 );
	RUN( gui, "GUI_ACTION_GAME_SAVE", "DeleteSave", "SaveIndex" ); // no third save any more
	CHECK_NEAR( Float( gui, "DeleteSaveState" ), 4 );
	RUN( gui, "GUI_ACTION_GAME_SAVE", "Frobnicate" );
	CHECK( host.Reported( "GUI_ACTION_GAME_SAVE Frobnicate is not done yet" ));
	host.m_iWarnings = 0;

	game.KeyBind( 'w', "+forward" );
	game.KeyBind( 'f', "+use" );
	game.KeyBind( 207, "+use" ); // a gamepad button
	RUN( gui, "GUI_ACTION_BIND_HELPER", "KEYBOARD_MODE" );
	RUN( gui, "GUI_ACTION_BIND_HELPER", "KEY_REP", "119", "W" );
	RUN( gui, "GUI_ACTION_BIND_HELPER", "KEY_REP", "101", "E" );
	RUN( gui, "GUI_ACTION_BIND_HELPER", "KEY_REP", "102", "F" );
	RUN( gui, "GUI_ACTION_BIND_HELPER", "KEY_REP", "32", "space" );
	RUN( gui, "GUI_ACTION_BIND_HELPER", "PRESET", "MoveForwardButton", "+kbforward 0", "119", "97", "119", "119", "119" );
	RUN( gui, "GUI_ACTION_BIND_HELPER", "PRESET", "UseButton", "+use 0", "101", "101", "101", "101", "101" );

	// the current bindings match no preset: custom (4)
	RUN( gui, "GUI_ACTION_BIND_HELPER", "UPDATE_CUSTOM_BINDS" );
	RUN( gui, "GUI_ACTION_BIND_HELPER", "FIND_PRESET", "PresetCursor" );
	CHECK_NEAR( Float( gui, "PresetCursor" ), 4 );
	RUN( gui, "GUI_ACTION_BIND_HELPER", "APPLY_PRESET", "PresetCursor" );
	CHECK_NEAR( Float( gui, "MoveForwardButtonNumber" ), 119 ); CHECK_NEAR( Float( gui, "UseButtonNumber" ), 102 );
	RUN( gui, "GUI_ACTION_BIND_HELPER", "TRANSLATE_GLYPHS" );
	CHECK_STR( Text( gui, "MoveForwardButtonGraphic" ), "= W" ); CHECK_STR( Text( gui, "UseButtonGraphic" ), "= F" );

	gui.SetVariable( "IN_KEY_NUMBER", "5" );
	RUN( gui, "GUI_ACTION_BIND_HELPER", "IN_KEY_RANGE_VALID", "IsValidKey" );
	CHECK_NEAR( Float( gui, "IsValidKey" ), 0 );
	gui.SetVariable( "IN_KEY_NUMBER", "87" ); // a capital W is the key W
	RUN( gui, "GUI_ACTION_BIND_HELPER", "UPDATE_BIND", "UseButtonNumber", "IN_KEY_NUMBER" );
	CHECK_NEAR( Float( gui, "UseButtonNumber" ), 119 );
	CHECK_NEAR( Float( gui, "MoveForwardButtonNumber" ), 102 ); // swapped: it had W
	CHECK_STR( game.KeyBinding( 'w' ), "+forward" ); // applied on SAVE_SETTINGS
	RUN( gui, "GUI_ACTION_BIND_HELPER", "SAVE_SETTINGS" );
	CHECK_STR( game.KeyBinding( 'w' ), "+use" ); CHECK_STR( game.KeyBinding( 'f' ), "+forward" );
	CHECK_STR( game.KeyBinding( 207 ), "+use" ); // the gamepad is another device
	RUN( gui, "GUI_ACTION_BIND_HELPER", "UNBIND_ACTION", "UseButtonNumber" );
	CHECK_STR( game.KeyBinding( 'w' ), "" );
	CHECK_NEAR( Float( gui, "UseButtonNumber" ), 0 );
	RUN( gui, "GUI_ACTION_BIND_HELPER", "TRANSLATE_GLYPHS" );
	CHECK_STR( Text( gui, "UseButtonGraphic" ), "= " );

	// a preset that matches: the first one
	RUN( gui, "GUI_ACTION_BIND_HELPER", "CONTROLLER1_MODE" );
	RUN( gui, "GUI_ACTION_BIND_HELPER", "KEY_REP", "215", "\\X_BUTTON" );
	RUN( gui, "GUI_ACTION_BIND_HELPER", "PRESET", "UseButton", "+use 0", "217", "215", "217", "215", "0" );
	RUN( gui, "GUI_ACTION_BIND_HELPER", "UPDATE_CUSTOM_BINDS" );
	RUN( gui, "GUI_ACTION_BIND_HELPER", "FIND_PRESET", "PresetCursor" );
	CHECK_NEAR( Float( gui, "PresetCursor" ), 1 );
	RUN( gui, "GUI_ACTION_BIND_HELPER", "APPLY_PRESET", "PresetCursor" );
	RUN( gui, "GUI_ACTION_BIND_HELPER", "TRANSLATE_GLYPHS" );
	CHECK_NEAR( Float( gui, "UseButtonNumber" ), 215 );
	CHECK_STR( Text( gui, "UseButtonGraphic" ), "= \\X_BUTTON" );
	CHECK_NEAR( Float( gui, "MoveForwardButtonNumber" ), 102 ); // the keyboard's, untouched

	// no second controller: nothing changes
	RUN( gui, "GUI_ACTION_BIND_HELPER", "CONTROLLER2_MODE" );
	RUN( gui, "GUI_ACTION_BIND_HELPER", "PRESET", "UseButton", "+use 1", "317", "315", "317", "315", "0" );
	RUN( gui, "GUI_ACTION_BIND_HELPER", "UPDATE_CUSTOM_BINDS" );
	RUN( gui, "GUI_ACTION_BIND_HELPER", "APPLY_PRESET", "PresetCursor" );
	RUN( gui, "GUI_ACTION_BIND_HELPER", "SAVE_SETTINGS" );
	CHECK_STR( game.KeyBinding( 207 ), "+use" );
	CHECK_INT( host.m_iErrors, 0 );
	CHECK_INT( host.m_iWarnings, 0 );
}

int main( void )
{
	static const test_t s_Tests[] = { TestSystem };

	return RunTests( s_Tests );
}
