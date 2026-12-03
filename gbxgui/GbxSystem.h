/*
GbxSystem.h - Gearbox GUI scripts: what the PlayStation 2 does for its menus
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
#pragma once
#ifndef GBXSYSTEM_H
#define GBXSYSTEM_H

#include "GbxGui.h"

/*
Half-Life PS2 console actions. Memory card slot 1 is the engine's save directory, slot 2 is always empty.

GUI_ACTION_GAME_SAVE
	ScanLoad slot, ScanSave slot   NumSaves, ScanSlotState: 3 ok, 5 no card, 7 no saves; ScanSave lists a free entry first
	UpdateListing index position   Save1Name..SaveNName, ChapterNumber, EmptySlot, DrawUpArrow, DrawDownArrow
	LoadSave index                 LoadSaveState: 1 ok, 2 failed; the script then runs `load LoadGame.sav`
	CreateSave index               CreateSaveState: 1 ok, 2 failed
	DeleteSave index               DeleteSaveState: 3 deleted, 4 failed
	RunCheck                       GameSaveCheckState: 8 card ready
	FormatCard                     FormatCardState: 3 done
	IsOverwrite index, VerifySpace, VerifyCardPresence var, UpdateCardAvailability
GUI_ACTION_MEMORY_SAVE CreateMemorySave, DoesMemorySaveExist   the pause menu's quick save
GUI_ACTION_SYSTEM_IDENTIFY_STATE Initialize|Run|Set value   SystemSaveInitializeState: 27 done
GUI_ACTION_ADD_ON_STATE Initialize|Run|Set value            AddOnSwapState: 8 failed
GUI_ACTION_SYSTEM_SAVE_MANUAL_USE (settings on the card; the engine keeps its own)
	HaveSettingsChanged            Options_HaveSettingsChanged: 0
	Scan                           LoadSettings_ScanSlotState: 5 no card
	SaveScan                       SaveSettings_ScanSlotState: 11 no card
	VerifyCardPresence slot var
GUI_ACTION_IS_DEVICE_CONNECTED var device   ALL_DEVICE_HASH bits: 1 pad 1, 2 keyboard, 4 mouse, 8 pad 2
GUI_ACTION_BIND_HELPER
	KEYBOARD_MODE, MOUSE_MODE, CONTROLLER1_MODE, CONTROLLER2_MODE   device for what follows
	KEY_REP key "text"
	PRESET Name "command" k0 k1 k2 k3 k4   k0..k3 built-in layouts, k4 custom
	UPDATE_CUSTOM_BINDS                    custom layout from the engine's bindings
	FIND_PRESET var                        layout matching the custom one, 4 if none
	APPLY_PRESET layout                    <Name>Number
	TRANSLATE_GLYPHS                       <Name>Graphic
	IN_KEY_RANGE_VALID var                 is IN_KEY_NUMBER a key of the device
	UPDATE_BIND <Name>Number key, UNBIND_ACTION <Name>Number
	SAVE_SETTINGS                          <Name>Number keys go to the engine
	BIND_TITS value                        "TITS" bindings hold the stick layout, not a key

Commands are the PS2 engine's, with a player number (`+kbforward 0`); CGbxCvars::Binding translates them.
*/
class CGbxSystem
{
public:
	CGbxSystem();

	void SetGame( IGbxGame *game ) { m_pGame = game; }

	// contents of gui/maptochapter.txt
	void SetChapters( const char *text );

	// false if the action is unknown or cannot be done
	bool Action( CGbxGui &gui, const char *name, const CGbxArgs &args );

	// translates a script command for the engine; `load LoadGame.sav` loads the save picked by LoadSave
	void Command( const char *line, CUtlString &out );

private:
	enum { DEVICE_PAD1 = 1, DEVICE_PAD2 = 2, DEVICE_KEYBOARD = 4, DEVICE_MOUSE = 8 };
	enum { CUSTOM = 4, NUM_LAYOUTS = 5 };

	struct keyrep_t
	{
		int key, devices;
		CUtlString text;
	};

	struct binding_t
	{
		int device;
		CUtlString name, command;
		int keys[NUM_LAYOUTS];
	};

	struct chapter_t
	{
		CUtlString map, title;
		int number;
	};

	struct entry_t
	{
		bool exists; // false for the free entry
		CUtlString name, title;
		int chapter;
	};

	bool BindHelper( CGbxGui &gui, const CGbxArgs &args );
	bool GameSave( CGbxGui &gui, const CGbxArgs &args );
	bool SettingsSave( CGbxGui &gui, const CGbxArgs &args );

	static int DeviceOfKey( int key );
	keyrep_t *RepOf( int key );
	binding_t *BindingOfVariable( const char *variable );
	int EngineKeyOf( const binding_t &binding ) const;
	void UnbindInEngine( const binding_t &binding );

	void Scan( bool saving );
	const chapter_t *ChapterOf( const char *map ) const;

	IGbxGame *m_pGame;

	int m_iDevice;
	CUtlVector<keyrep_t> m_KeyReps;
	CUtlVector<binding_t> m_Bindings;

	CUtlVector<chapter_t> m_Chapters;
	CUtlVector<entry_t> m_Entries;
	CUtlString m_SaveToLoad;
};

#endif // GBXSYSTEM_H
