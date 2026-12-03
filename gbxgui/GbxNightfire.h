/*
GbxNightfire.h - Gearbox GUI scripts: what NightFire's game does for its menus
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
#ifndef GBXNIGHTFIRE_H
#define GBXNIGHTFIRE_H

#include "GbxGui.h"
#include "GbxCvars.h"

/*
NightFire's engine-side GUI actions.

GUI_ACTION_KEY_CONFIG
	ADDREP key "name"                      keys without a name cannot be bound
	ADDBINDING prefix "command" key1 key2  <prefix>_Number = row
	GETBINDINGS row var1 var2
	BEGINBIND row, ENDBIND
	BINDSTATUS var                         0 idle, 1 waiting, 2 key rejected, 3 bound
	BINDKEY row key, UNBINDKEY row, ISBINDABLE key var
	LOADBINDINGS, CLEARBINDINGS, SAVEBINDINGS
GUI_ACTION_MAP_HELPER
	ADDMAP "DM,TDM" file pic "name", SCANFORMAPS, SETCURRENTTYPE type
	GETINDEX var direction                 next map of the current type, direction 1 or -1; 0 keeps var if it fits
	GETMAPNAME index var, GETMAPFILE index var, GETMAPPIC index var
GUI_ACTION_SAVE_LOAD_HELPER
	UPDATEFILELIST_LOAD, UPDATEFILELIST_SAVE, COUNT var
	GETFIELD CANSAVE|EXISTS|DESC|MAP|DATE|LAUNCHSTRING var row
	LOADGAME row, SAVEGAME row, DELETEGAME row
GUI_ACTION_SERVER_OPTIONS
	GETFIELD field var, SETFIELD field value, LOADOPTIONS, SAVEOPTIONS, VIDEO_MODESWITCH
GUI_ACTION_BOT_HELPER
	LOADBOTLIST, SAVECONFIG                cvar bot_list: name,skin,skill,...
	ADDBOT skin name skill, RANDOMBOT, REMOVEBOT top row
	GETPARAMS prefix top rows              <prefix>_i, <prefix>_name_i, <prefix>_skill_i
	LABELS hard medium easy, COUNT var, LISTCHANGED var, ENABLEBOTS flag
GUI_ACTION_GAMESPY
	SETMODE LAN|INTERNET, UPDATELIST, REFRESHLIST, STOPUPDATELIST [CLEARLIST]
	SETWORKINGSERVER top row, SELECTSERVER, TOGGLEFAVORITE, ADDIP address
	GETFIELD field var                     working server: CONNECTSTRING SERVERPLAYERS SERVERPING FAVORITE hostname mapname gametype password dedicated
	GETFIELD SERVERCOUNT|SL_STATUS var, GETFIELD SELECTEDINDEX var top
	SETSORTPRI column, GETSORTPRI var0 .. var4, INVALIDATED top rows var
GUI_SETTINGS_FILE                         save/<name>.gui: VARIABLES { name = "value" }
	LOAD name, SAVE name, VARIABLE var, CLOSE, WRITECONFIG
GUI_FILE_PARSER
	OPEN path, REWIND, CLOSE, PARSE n var1 .. varn
GUI_ACTION_MUSIC
	PLAY mission selection track priority volume fadein fadeout, STOP selection, STOPALL

Saves, bots and servers scroll with SETSCROLL top delta rows and GETSCROLLFRAC top var rows.
*/
class CGbxNightfire
{
public:
	CGbxNightfire();

	void SetGame( IGbxGame *game ) { m_pGame = game; }

	// false if the action is not one of the above
	bool Action( CGbxGui &gui, const char *name, const CGbxArgs &args );

	// engine key number; true while a row waits for a key, the key is then consumed
	bool KeyInput( int key, bool down );
	bool IsAskingForKey() const { return m_iBindIndex >= 0; }

	// a reply to IGbxGame::RequestServers
	void AddServer( const gbx_server_t &server );

private:
	enum { MAX_BINDINGS = 64, NUM_KEYS = 345, MAX_BOTS = 12, NUM_SKILLS = 3 };
	enum { MAP_DM = 1, MAP_TDM = 2, MAP_CTF = 4, MAP_DECLARED = 8 };
	enum { BIND_IDLE = 0, BIND_WAITING, BIND_REJECTED, BIND_DONE };

	struct binding_t
	{
		CUtlString command;
		int key1, key2; // NightFire key numbers, -1 if none
	};

	struct map_t
	{
		CUtlString name, file, pic;
		int flags;
	};

	struct bot_t
	{
		CUtlString name, skin, skill;
	};

	struct video_t
	{
		int mode;
		bool windowed;
	};

	bool KeyConfig( CGbxGui &gui, const CGbxArgs &args );
	bool MapHelper( CGbxGui &gui, const CGbxArgs &args );
	bool SaveLoad( CGbxGui &gui, const CGbxArgs &args );
	bool Options( CGbxGui &gui, const CGbxArgs &args );
	bool BotHelper( CGbxGui &gui, const CGbxArgs &args );
	bool GameSpy( CGbxGui &gui, const CGbxArgs &args );
	bool SettingsFile( CGbxGui &gui, const CGbxArgs &args );
	bool FileParser( CGbxGui &gui, const CGbxArgs &args );
	bool Music( const CGbxArgs &args );

	const char *Rep( int key ) const;
	void BindKey( int index, int key );
	void UnbindKey( int key );

	int MapType( const char *text ) const;
	void AddMap( const char *file, const char *name, const char *pic, int flags );
	int FindMap( int type, int direction, int index ) const;

	const gbx_save_t *SaveOfRow( int row ) const;
	bool CanSave() const;

	float Cvar( const char *name ) const;
	void SetCvar( const char *name, float value );
	const char *FilterCvar() const;
	void GetOption( CGbxGui &gui, const char *field, int variable );
	void SetOption( const char *field, const char *text );
	int NumVideoModes() const;

	void SetBotList();
	void ClearServers();
	bool NextToken( CUtlString &token );

	IGbxGame *m_pGame;

	CUtlVector<binding_t> m_Bindings;
	CUtlVector<CUtlString> m_Reps; // key names by NightFire key number
	int m_iBindIndex; // the row waiting for a key, -1 if none
	int m_iBindState;

	CUtlVector<map_t> m_Maps;
	int m_iMapType;

	CUtlVector<gbx_save_t> m_Saves;
	bool m_bSaving; // row 0 is a new save

	video_t m_Applied, m_Pending;
	float m_flSfxVolume;

	CUtlVector<bot_t> m_Bots;
	CUtlString m_BotLabels[NUM_SKILLS];
	int m_iLastBots;

	CUtlVector<gbx_server_t> m_Servers;
	CUtlVector<bool> m_Favorites;
	bool m_bLocal, m_bServersChanged;
	int m_iSelected, m_iWorking;
	int m_iSort[3];

	CGbxKept m_Settings;
	CUtlString m_SettingsName;
	bool m_bSettingsOpen, m_bSettingsWrite;

	CUtlVector<char> m_File;
	int m_iFilePos;
};

#endif // GBXNIGHTFIRE_H
