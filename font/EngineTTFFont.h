/*
EngineTTFFont.h - engine-delegated TTF font backend for mainui
Copyright (C) 2026

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.
*/
#pragma once
#ifndef ENGINETTFFONT_H
#define ENGINETTFFONT_H

#include "FontManager.h"
#include "menu_int.h"


class CEngineTTFFont : public CBaseFont
{
public:
	CEngineTTFFont( ttf_funcs_t *pfns );
	~CEngineTTFFont( ) override;

	bool Create( const char *name,
		int tall, int weight,
		int blur, float brighten,
		int outlineSize,
		int scanlineOffset, float scanlineScale,
		int flags ) override;

	int GetCharWidth( int ch ) override;
	void GetCharABCWidths( int ch, int &a, int &b, int &c ) override;
	bool HasChar( int ch ) const override { return m_pfns->HasChar ? ( m_pfns->HasChar( m_engineFont, ch ) != 0 ) : true; }
	const char *GetBackendName( ) const override { return "engine"; }

	int DrawCharacter( int ch, Point pt, int charH, const unsigned int color, bool forceAdditive ) override;

private:
	ttf_funcs_t *m_pfns;
	void *m_engineFont;
};

#endif // ENGINETTFFONT_H
