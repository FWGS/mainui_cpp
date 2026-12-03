/*
GbxCvars.h - Gearbox GUI scripts: their console variables and commands, in this engine's terms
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
#ifndef GBXCVARS_H
#define GBXCVARS_H

#include "utlvector.h"
#include "utlstring.h"

enum
{
	GBX_CVAR_ENGINE = 1, // the engine has it even before a game library is loaded
	GBX_CVAR_KEPT = 2,   // the menu stores it while the engine has no cvar of the name
};

// a script variable named like a cvar is that cvar; engine value = script value * scale + offset
struct gbx_cvar_t
{
	const char *script; // a trailing * matches any rest
	const char *engine; // NULL: same as script
	float scale, offset;
	int flags;          // GBX_CVAR_*
};

class CGbxCvars
{
public:
	// NULL if not in the table: the cvar of the same name, unscaled
	static const gbx_cvar_t *Find( const char *script );
	static const char *EngineName( const char *script );

	// by the engine's name
	static bool IsKept( const char *engine );

	static float ToEngine( const gbx_cvar_t *cvar, float value );
	static float ToScript( const gbx_cvar_t *cvar, float value );

	// a script's console line in this engine's terms, commands renamed or dropped; console: from
	// a PS2 script. out is empty if nothing is left
	static void Command( const char *line, bool console, CUtlString &out );

	// a PS2 binding such as `+kbforward 0` to the engine's command and the player; false if empty
	static bool Binding( const char *command, CUtlString &out, int &player );

	static int Count();
	static const gbx_cvar_t &Get( int i );
};

// values of GBX_CVAR_KEPT variables, as text
class CGbxKept
{
public:
	bool Has( const char *name ) const { return Index( name ) >= 0; }
	const char *Get( const char *name ) const; // "" if it is not kept
	void Set( const char *name, const char *value );
	void Remove( const char *name );
	void Clear() { m_Items.RemoveAll(); }

	int Count() const { return m_Items.Count(); }
	const char *Name( int i ) const { return m_Items[i].name.Get(); }
	const char *Value( int i ) const { return m_Items[i].value.Get(); }
	bool Changed() const { return m_bChanged; }
	void ClearChanged() { m_bChanged = false; }

	// lines of "name" "value"
	void Parse( const char *text );
	void Write( CUtlString &out ) const;

private:
	struct item_t
	{
		CUtlString name, value;
	};

	int Index( const char *name ) const;

	CUtlVector<item_t> m_Items;
	bool m_bChanged = false;
};

#endif // GBXCVARS_H
