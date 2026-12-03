/*
GbxFont.cpp - Gearbox GUI scripts: font sheets and the pictures captions can show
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
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "GbxFont.h"
#include "GbxLexer.h"

// fonts and picture lists are words separated by blanks, as scripts are
static bool LoadWords( IGbxScriptHost *host, const char *path, CUtlVector<char> &text, CGbxLexer &lexer )
{
	text.RemoveAll();

	if( !host->LoadFile( path, text ))
		return false;

	int length = text.Count();

	text.AddToTail( '\0' ); // ends the last word
	lexer.Init( text.Base(), length );
	return true;
}

static bool ReadCell( CGbxLexer &lexer, int &value )
{
	gbx_token_t token;

	if( !lexer.Next( token ))
		return false;

	char *end;
	long number = strtol( token.text, &end, 10 );

	if( end == token.text || *end || number < 0 || number > SHRT_MAX )
		return false;

	value = (int)number;
	return true;
}

CGbxFont::CGbxFont() : m_iHeight( 0 ), m_bLoaded( false )
{
	memset( m_Glyphs, 0, sizeof( m_Glyphs ));
}

void CGbxFont::Clear()
{
	memset( m_Glyphs, 0, sizeof( m_Glyphs ));
	m_Name.Clear();
	m_iHeight = 0;
	m_bLoaded = false;
}

bool CGbxFont::Load( IGbxScriptHost *host, const char *name, bool required )
{
	CUtlVector<char> text;
	CGbxLexer lexer;
	char path[512];

	Clear();
	snprintf( path, sizeof( path ), "%s.dat", name );

	// also on failure, to name the missing font
	m_Name = name;

	if( !LoadWords( host, path, text, lexer ))
	{
		if( required )
			host->Diagnostic( GBX_ERROR, path, 0, "cannot read the font" );
		return false;
	}

	int tallest = 0;

	while( lexer.Peek( ))
	{
		if( !strcmp( lexer.Peek()->text, "cellsize" ))
		{
			gbx_token_t token;
			int width;

			lexer.Next( token );
			if( !ReadCell( lexer, width ) || !ReadCell( lexer, m_iHeight ))
				break;
			continue;
		}

		int line = lexer.Peek()->line;
		int code, cell[4];
		bool ok = ReadCell( lexer, code );

		for( int i = 0; ok && i < 4; i++ )
			ok = ReadCell( lexer, cell[i] );

		if( !ok || code > 255 )
		{
			host->Diagnostic( GBX_ERROR, path, line, "this is not a line of a font: code width height x y" );
			Clear();
			m_Name = name;
			return false;
		}

		gbx_glyph_t &glyph = m_Glyphs[code];

		glyph.w = (short)cell[0];
		glyph.h = (short)cell[1];
		glyph.x = (short)cell[2];
		glyph.y = (short)cell[3];

		if( cell[1] > tallest )
			tallest = cell[1];
	}

	if( m_iHeight <= 0 )
		m_iHeight = tallest;

	m_Name = name;
	m_bLoaded = m_iHeight > 0;

	if( !m_bLoaded )
		host->Diagnostic( GBX_ERROR, path, 0, "the font has no characters" );

	return m_bLoaded;
}

void CGbxPictures::Clear()
{
	m_Pictures.RemoveAll();
	m_Text.RemoveAll();
}

bool CGbxPictures::Load( IGbxScriptHost *host, const char *path )
{
	CGbxLexer lexer;
	gbx_token_t token;

	Clear();

	if( !LoadWords( host, path, m_Text, lexer ))
		return false; // a game need not have any

	while( lexer.Next( token ))
	{
		gbx_picture_t picture;
		gbx_token_t word;
		int line = token.line;
		bool ok = lexer.Next( word );

		picture.name = token.text;
		picture.texture = word.text;

		for( int i = 0; ok && i < 4; i++ )
		{
			char *end;

			ok = lexer.Next( word ) && word.line == line;
			if( !ok )
				break;

			picture.rect[i] = (float)strtod( word.text, &end );
			ok = end != word.text && !*end;
		}

		if( !ok )
		{
			host->Diagnostic( GBX_WARNING, path, line, "this is not a picture: name texture left top right bottom" );
			break; // out of step from here on, keep what was read
		}

		m_Pictures.AddToTail( picture );
	}

	return true;
}

int CGbxPictures::Find( const char *name, int length ) const
{
	for( int i = 0; i < m_Pictures.Count(); i++ )
	{
		if( !strncmp( m_Pictures[i].name, name, length ) && !m_Pictures[i].name[length] )
			return i;
	}

	return -1;
}
