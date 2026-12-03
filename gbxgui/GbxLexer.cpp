/*
GbxLexer.cpp - Gearbox GUI scripts: splitting text into words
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

#include <stddef.h>
#include "GbxLexer.h"

CGbxLexer::CGbxLexer() :
	m_pPos( NULL ), m_pEnd( NULL ), m_iLine( 1 ), m_bInString( false ), m_bInComment( false ),
	m_Peeked(), m_bHavePeeked( false ), m_bPeekedValid( false )
{
}

void CGbxLexer::Init( char *text, int length )
{
	m_pPos = text;
	m_pEnd = text + length;
	m_iLine = 1;
	m_bInString = false;
	m_bInComment = false;
	m_bHavePeeked = false;
	m_bPeekedValid = false;
	*m_pEnd = 0;
}

bool CGbxLexer::Next( gbx_token_t &token )
{
	if( m_bHavePeeked )
	{
		m_bHavePeeked = false;
		token = m_Peeked;
		return m_bPeekedValid;
	}

	return Scan( token );
}

const gbx_token_t *CGbxLexer::Peek()
{
	if( !m_bHavePeeked )
	{
		m_bPeekedValid = Scan( m_Peeked );
		m_bHavePeeked = true;
	}

	return m_bPeekedValid ? &m_Peeked : NULL;
}

bool CGbxLexer::Scan( gbx_token_t &token )
{
	char *p = m_pPos;

	if( !m_bInString )
	{
		while( p < m_pEnd )
		{
			unsigned char c = (unsigned char)*p;

			if( c == 0 )
			{
				p = m_pEnd;
				break;
			}

			if( c == '\n' )
			{
				m_bInComment = false;
				m_iLine++;
			}
			else if( !m_bInComment && c == '#' )
			{
				m_bInComment = true;
			}
			else if( !m_bInComment && c > ' ' )
			{
				if( c != '"' )
					break;

				m_bInString = true;
				p++;
				break;
			}

			p++;
		}

		if( !m_bInString && p >= m_pEnd )
		{
			m_pPos = m_pEnd;
			return false;
		}
	}

	token.text = p;
	token.line = m_iLine;
	token.unterminated = false;

	if( m_bInString )
	{
		char *start = p;

		m_bInString = false;
		token.quoted = true;

		while( p < m_pEnd && *p != '"' && *p != '\n' && *p != 0 )
			p++;

		if( p < m_pEnd && *p == '"' )
		{
			*p++ = 0;
		}
		else
		{
			token.unterminated = true;

			if( p > start && p[-1] == '\r' )
				p[-1] = 0;

			if( p < m_pEnd && *p == '\n' )
			{
				m_iLine++;
				*p++ = 0;
			}
			else
			{
				p = m_pEnd;
			}
		}
	}
	else
	{
		token.quoted = false;

		while( p < m_pEnd && (unsigned char)*p > ' ' && *p != '"' && *p != '#' )
			p++;

		if( p < m_pEnd && *p == 0 )
		{
			p = m_pEnd;
		}
		else if( p < m_pEnd )
		{
			// the character that ended the word is overwritten, remember what it started
			switch( *p )
			{
			case '"':
				m_bInString = true;
				break;
			case '#':
				m_bInComment = true;
				break;
			case '\n':
				m_iLine++;
				break;
			}

			*p++ = 0;
		}
	}

	m_pPos = p;
	return true;
}
