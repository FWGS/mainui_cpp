/*
GbxFont.h - Gearbox GUI scripts: font sheets and the pictures captions can show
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
#ifndef GBXFONT_H
#define GBXFONT_H

#include "GbxScript.h"
#include "utlstring.h"

struct gbx_glyph_t
{
	short x, y, w, h; // on the sheet; w is also the advance
};

/*
A sheet image and a .dat in NightFire's format, which mkps2menu.py also converts PS2 .psf fonts to:
  cellsize 31 37
  32 7 37 31 0      code width height x y
*/
class CGbxFont
{
public:
	CGbxFont();

	// name without extension: gui/fonts/alphafont; a missing optional font is not reported
	bool Load( IGbxScriptHost *host, const char *name, bool required = true );
	void Clear();

	bool IsLoaded() const { return m_bLoaded; }
	const char *Name() const { return m_Name.Get(); }
	int Height() const { return m_iHeight; } // line height
	const gbx_glyph_t &Glyph( unsigned char ch ) const { return m_Glyphs[ch]; }

private:
	gbx_glyph_t m_Glyphs[256];
	CUtlString m_Name;
	int m_iHeight;
	bool m_bLoaded;
};

struct gbx_picture_t
{
	const char *name;    // \NAME in a caption
	const char *texture; // as a script would name it
	float rect[4];       // left top right bottom, in texels
};

/*
Pictures for caption escapes such as "Press \X_BUTTON", compiled into the PS2 game.
Here a text file, one per line, # comments:
  X_BUTTON buttons.psi 107 87 125 106      name texture left top right bottom
*/
class CGbxPictures
{
public:
	bool Load( IGbxScriptHost *host, const char *path );
	void Clear();

	int Count() const { return m_Pictures.Count(); }
	const gbx_picture_t &Get( int i ) const { return m_Pictures[i]; }

	// name need not be terminated; -1 if there is no such picture
	int Find( const char *name, int length ) const;

private:
	CUtlVector<char> m_Text;
	CUtlVector<gbx_picture_t> m_Pictures;
};

#endif // GBXFONT_H
