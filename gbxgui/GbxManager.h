/*
GbxManager.h - Gearbox GUI scripts: the GUIs that are up, one over the other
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
#ifndef GBXMANAGER_H
#define GBXMANAGER_H

#include "GbxGui.h"

/*
GUIs stacked on top of each other, NightFire style: GUI_ACTION_DIALOG OPENMENU and
CLOSEMENU open and close scripts by name. Frames go down to the first GUI with
BLOCK_FRAME, keys to the first BLOCK_INPUT, the pointer to the first BLOCK_CURSOR.
DYNAMIC GUIs are destroyed once hidden. Actions shared by both games are handled
here, the rest go to SetActions.
*/
class CGbxManager : public IGbxActions
{
public:
	CGbxManager();
	~CGbxManager();

	// not owned, must outlive the manager
	void SetHost( IGbxScriptHost *host ) { m_pHost = host; }
	void SetGame( IGbxGame *game );
	void SetActions( IGbxActions *actions ) { m_pActions = actions; }
	IGbxGame *Game() const { return m_pGame; }

	// reuses a UNIQUE or hidden GUI of that script; NULL if the script can't be loaded
	CGbxGui *Open( const char *script );
	void Close( const char *script );
	void Close( CGbxGui *gui );
	void CloseAll();

	// visible or not
	CGbxGui *Find( const char *script ) const;
	bool IsVisible( const CGbxGui *gui ) const;

	// visible GUIs, 0 is the top one
	int NumVisible() const { return m_Visible.Count(); }
	CGbxGui *Visible( int index ) const { return m_Visible[index]->gui; }
	CGbxGui *Top() const { return m_Visible.Count() ? m_Visible[0]->gui : NULL; }
	const char *NameOf( const CGbxGui *gui ) const;

	// of any visible GUI
	bool AnyFlag( int flags ) const;

	// of the top GUI
	float VirtualWidth() const;
	float VirtualHeight() const;

	void Frame( double time );
	void Draw( IGbxDevice *device, int x, int y, int width, int height );
	void DrawCursor( IGbxDevice *device, int x, int y, int width, int height );
	void ForgetImages();

	// handed down from the top GUI
	void Key( const char *name, int player = 0, int number = 0 );
	void SetPointer( float x, float y );
	void PointerButton( int button, bool down );
	void PointerWheel( int direction );

	// text entry: true if a text is being entered and took the input
	enum { EDIT_BACKSPACE = 0, EDIT_LEFT, EDIT_RIGHT, EDIT_INSERT, EDIT_DELETE, EDIT_HOME, EDIT_END };

	bool IsEditing() const { return m_pEditGui != NULL; }
	bool Char( int ch );
	bool EditKey( int key );

	bool Action( CGbxGui &gui, const char *name, const CGbxArgs &args ) override;

private:
	struct dialog_t
	{
		CGbxGui *gui;
		CUtlString name;
	};

	// STYLE of GUI_ACTION_TEXT_ENTRY_HELPER SETPARAMS
	enum
	{
		STYLE_PRINTABLE = 1, STYLE_ALPHA = 2, STYLE_NUMERIC = 4, STYLE_PUNCTUATION = 8, STYLE_SYMBOLS = 16,
		STYLE_FOREIGN = 32, STYLE_IPADDRESS = 64, STYLE_CAPS = 256, STYLE_NOWS = 512,
	};

	dialog_t *Entry( const CGbxGui *gui ) const;
	dialog_t *Create( const char *script );
	void Show( dialog_t *dialog, bool show );
	void Destroy( dialog_t *dialog );
	void Prune();

	bool Dialog( CGbxGui &gui, const CGbxArgs &args );
	bool Execute( CGbxGui &gui, const CGbxArgs &args );
	bool Slider( CGbxGui &gui, const CGbxArgs &args );
	bool TextEntry( CGbxGui &gui, const CGbxArgs &args );

	void EndEntry( bool keep );
	void WriteEntry( bool cursor );
	bool Accepts( int ch ) const;

	IGbxScriptHost *m_pHost;
	IGbxGame *m_pGame;
	IGbxActions *m_pActions;

	CUtlVector<dialog_t *> m_All;     // newest first
	CUtlVector<dialog_t *> m_Visible; // top first
	float m_flPointerX, m_flPointerY;
	bool m_bFadeLeft; // shared by all the GUIs: the games fade once per run

	CUtlString m_Line; // GUI_ACTION_EXECUTE ADD collects a console line here

	// the text being entered
	CGbxGui *m_pEditGui;
	CUtlString m_EditVariable, m_EditText, m_EditSaved;
	int m_iEditCursor;
	bool m_bEditInsert;
	int m_iEditStyle, m_iEditLength;
	float m_flEditMin, m_flEditMax;
};

#endif // GBXMANAGER_H
