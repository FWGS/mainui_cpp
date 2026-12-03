/*
GbxGame.h - Gearbox GUI scripts: what the menus need from the game they sit on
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
#ifndef GBXGAME_H
#define GBXGAME_H

#include "utlvector.h"
#include "utlstring.h"

struct gbx_save_t
{
	CUtlString name; // file base name, as `load` takes it
	CUtlString title;
	CUtlString map;
	CUtlString date;
	CUtlString time;
};

struct gbx_server_t
{
	CUtlString address; // what `connect` takes
	CUtlString name, map, game;
	int players, maxPlayers, ping;
	bool password, dedicated;
};

// Cvar and command names are the engine's (CGbxCvars translates those of the scripts), keys are the engine's numbers
class IGbxGame
{
public:
	virtual void Command( const char *text ) = 0;

	virtual bool CvarExists( const char *name ) = 0;
	virtual const char *CvarString( const char *name ) = 0; // "" if there is no such variable
	virtual void CvarSet( const char *name, const char *value ) = 0;

	virtual const char *KeyName( int key ) = 0;
	virtual const char *KeyBinding( int key ) = 0; // "" if the key does nothing
	virtual void KeyBind( int key, const char *command ) = 0;

	// pattern like maps/*.bsp
	virtual void FindFiles( const char *pattern, CUtlVector<CUtlString> &out ) = 0;
	virtual bool ReadFile( const char *path, CUtlVector<char> &out ) = 0;
	virtual bool WriteFile( const char *path, const char *data, int length ) = 0;

	// saved games, newest first
	virtual void ListSaves( CUtlVector<gbx_save_t> &out ) = 0;

	virtual bool InGame() = 0;
	virtual int MaxPlayers() = 0;

	// "640 x 480", NULL past the last
	virtual const char *VideoMode( int index ) = 0;

	// NULL stops the music
	virtual void PlayMusic( const char *track ) = 0;

	// results arrive asynchronously
	virtual void RequestServers( bool local ) = 0;

protected:
	~IGbxGame() { }
};

/*
Key numbers of the PS2 game (IN_KEY_NUMBER, GUI_ACTION_BIND_HELPER) and of NightFire
(GUI_ACTION_KEY_CONFIG) to and from the engine's; 0 if there is no such key.
PS2: up to 152 as in the engine, 200-208 mouse, 210-225 first controller, 310-325 second.
*/
class CGbxKeys
{
public:
	static int ConsoleToEngine( int key );
	static int EngineToConsole( int key );
	static int NightfireToEngine( int key );
	static int EngineToNightfire( int key );
};

#endif // GBXGAME_H
