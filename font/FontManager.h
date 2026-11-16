/*
FontManager.h - font manager
Copyright (C) 2017 a1batross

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
#ifndef FONTMANAGER_H
#define FONTMANAGER_H

#include "utlvector.h"
#include "utlstring.h"
#include "Primitive.h"
#include "FontRenderer.h"

#include "BaseMenu.h"

#if defined(__ANDROID__) || TARGET_OS_IPHONE || defined(XASH_SAILFISH) || defined(MAINUI_FONT_SCALE)
#define SCALE_FONTS
#endif

#if defined(_WIN32)
#undef GetCharABCWidths
#endif // defined(_WIN32)

class CBaseFont
{
public:
	CBaseFont( );
	virtual ~CBaseFont( );

	virtual bool Create(
		const char *name,
		int tall, int weight,
		int blur, float brighten,
		int outlineSize,
		int scanlineOffset, float scanlineScale,
		int flags ) = 0;
	virtual bool HasChar( int ch ) const = 0;
	virtual const char *GetBackendName( ) const = 0;
	virtual int GetCharWidth( int ch ) = 0;
	virtual void GetCharABCWidths( int ch, int &a, int &b, int &c );
	virtual int  DrawCharacter( int ch, Point pt, int charH, const unsigned int color, bool forceAdditive = false ) = 0;

	inline int GetHeight( ) const { return m_iHeight + GetEfxOffset( ); }
	inline int GetTall( ) const { return m_iTall; }
	inline const char *GetName( ) const { return m_szName; }
	inline int GetAscent( ) const { return m_iAscent; }
	inline int GetMaxCharWidth( ) const { return m_iMaxCharWidth; }
	inline int GetFlags( ) const { return m_iFlags; }
	inline int GetWeight( ) const { return m_iWeight; }
	inline int GetEfxOffset( ) const { return m_iBlur + m_iOutlineSize; }
	inline int GetEllipsisWide( ) { return m_iEllipsisWide; }

	bool IsEqualTo( const char *name, int tall, int weight, int blur, int flags ) const;

protected:
	char m_szName[32];
	int	 m_iTall, m_iWeight, m_iFlags, m_iHeight, m_iMaxCharWidth;
	int  m_iAscent;
	bool m_bAdditive;

	// blurring
	int  m_iBlur;
	float m_fBrighten;

	// Scanlines
	int  m_iScanlineOffset;
	float m_fScanlineScale;

	// Outlines
	int  m_iOutlineSize;
	int  m_iEllipsisWide;
	friend class CFontManager;
};

/*
 * Font manager is used for creating and operating with fonts
 **/
class CFontManager
{
public:
	CFontManager();
	~CFontManager();

	void VidInit();

	void DeleteAllFonts();
	void DeleteFont( HFont hFont );

	HFont GetFontByName( const char *name );
	void  GetCharABCWide( HFont font, int ch, int &a, int &b, int &c );
	int   GetFontTall( HFont font );
	int   GetFontAscent( HFont font );
	bool  GetFontUnderlined( HFont font );

	int   GetCharacterWidthScaled(HFont font, int ch, int charH );

	void  GetTextSize( HFont font, const char *text, int *wide, int *tall = NULL, int size = -1 );

	// simplified version, counts only newlines
	int   GetTextHeight( HFont font, const char *text, int size = -1 );
	int   GetTextHeightExt( HFont font, const char *text, int height, int visibleWidth, int size = -1 );

	/*
	 * Determine how text should be cut, to fit in "visibleWidth"
	 * NOTE: this function DOES NOT work with multi-line strings
	 *
	 * If reverse is set, return value will indicate starting index, because ending index is always at string index
	 * If reverse is NOT set, return value will indicate ending index, because starting index is always at 0
	 */
	int	  CutText(HFont fontHandle, const char *text, int height, int visibleSize, bool reverse, bool stopAtWhitespace = false, int *width = NULL, bool *remaining = NULL );

	int GetTextWideScaled( HFont font, const char *text, const int height, int size = -1 );

	int DrawCharacter( HFont font, int ch, Point pt, int charH, const unsigned int color, bool forceAdditive = false );

	CBaseFont *GetIFontFromHandle( HFont font );

	int GetEllipsisWide( HFont font ); // cached wide of "..."
private:
	int  GetCharacterWidth( HFont font, int ch );
	int  GetTextWide( HFont font, const char *text, int size = -1 );

	CUtlVector<CBaseFont *> m_Fonts;

	friend class CFontBuilder;
};

// lazy to fix code everywhere
#ifndef CLIENT_DLL
extern CFontManager *g_FontMgr;
#endif

#endif // FONTMANAGER_H
