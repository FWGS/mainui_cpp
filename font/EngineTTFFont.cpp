/*
EngineTTFFont.cpp - engine-delegated TTF font backend for mainui
Copyright (C) 2026

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.
*/
#include "EngineTTFFont.h"
#include "FontManager.h"
#include "Utils.h"
#include "BaseMenu.h"

static_assert(
	FONT_ITALIC == TTF_ITALIC &&
	FONT_UNDERLINE == TTF_UNDERLINE &&
	FONT_STRIKEOUT == TTF_STRIKEOUT &&
	FONT_NEAREST == TTF_NEAREST &&
	FONT_MONO == TTF_MONO,
	"EFontFlags must match TTF_* flags" );

CEngineTTFFont::CEngineTTFFont( ttf_funcs_t *pfns )
	: CBaseFont( ), m_pfns( pfns ), m_engineFont( nullptr )
{ }

CEngineTTFFont::~CEngineTTFFont( )
{
	if( m_engineFont )
		m_pfns->Destroy( m_engineFont );
}

bool CEngineTTFFont::Create( const char *name, int tall, int weight,
	int blur, float brighten,
	int outlineSize,
	int scanlineOffset, float scanlineScale,
	int flags )
{
	m_engineFont = m_pfns->Create( name, tall, weight, flags, blur, brighten, outlineSize, scanlineOffset, scanlineScale );
	if( !m_engineFont )
		return false;

	Q_strncpy( m_szName, name, sizeof( m_szName ) );
	m_iTall = tall;
	m_iWeight = weight;
	m_iFlags = flags;
	m_iBlur = blur;
	m_fBrighten = brighten;
	m_iOutlineSize = outlineSize;
	m_iScanlineOffset = scanlineOffset;
	m_fScanlineScale = scanlineScale;

	m_iHeight = m_pfns->GetHeight( m_engineFont );
	m_iAscent = m_pfns->GetAscent( m_engineFont );
	m_iMaxCharWidth = m_pfns->GetMaxCharWidth ? m_pfns->GetMaxCharWidth( m_engineFont ) : 0;
	m_iEllipsisWide = m_pfns->GetEllipsisWide( m_engineFont );

	return true;
}

int CEngineTTFFont::GetCharWidth( int ch )
{
	return m_pfns->GetCharWidth( m_engineFont, ch );
}

void CEngineTTFFont::GetCharABCWidths( int ch, int &a, int &b, int &c )
{
	if( m_pfns->GetABCWidths )
		m_pfns->GetABCWidths( m_engineFont, ch, &a, &b, &c );
	else
	{
		a = c = 0;
		b = GetCharWidth( ch );
	}
}

bool CEngineTTFFont::HasChar( int ch ) const
{
	return m_pfns->HasChar ? ( m_pfns->HasChar( m_engineFont, ch ) != 0 ) : true;
}

void CEngineTTFFont::SetRenderMode( bool forceAdditive )
{
	if( m_pfns->SetRenderMode )
		m_pfns->SetRenderMode( forceAdditive );
}

int CEngineTTFFont::DrawCharacter( int ch, Point pt, int charH, const unsigned int color, bool forceAdditive )
{
	int r, g, b, a;
	(void)forceAdditive;
	UnpackRGBA( r, g, b, a, color );

	if( uiStatic.enableAlphaFactor )
		a = (int)( a * uiStatic.alphaFactor );

	// mainui disables SCALE_FONTS, so charH only triggers scaling when explicitly enabled
#ifdef SCALE_FONTS
	return m_pfns->DrawChar( m_engineFont, pt.x, pt.y, ch, charH, r, g, b, a );
#else
	return m_pfns->DrawChar( m_engineFont, pt.x, pt.y, ch, 0, r, g, b, a );
#endif
}
