/*
GbxPreprocessor.cpp - Gearbox GUI scripts: !define and !include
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

#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "generichash.h"
#include "GbxPreprocessor.h"

static const int MAX_INCLUDE_DEPTH = 16;
static const int MAX_EXPAND_DEPTH = 32;
static const int MIN_BUCKETS = 256;

static inline bool IsBlank( char c )
{
	return c == ' ' || c == '\t';
}

static inline bool IsNameStart( char c )
{
	return ( c >= 'A' && c <= 'Z' ) || ( c >= 'a' && c <= 'z' ) || c == '_';
}

static inline bool IsNameChar( char c )
{
	return IsNameStart( c ) || ( c >= '0' && c <= '9' );
}

static const char *SkipBlanks( const char *p, const char *end )
{
	while( p < end && IsBlank( *p ))
		p++;
	return p;
}

static const char *SkipWord( const char *p, const char *end )
{
	while( p < end && !IsBlank( *p ))
		p++;
	return p;
}

static const char *TrimRight( const char *start, const char *end )
{
	while( end > start && IsBlank( end[-1] ))
		end--;
	return end;
}

static bool IsWord( const char *start, const char *end, const char *word )
{
	size_t length = strlen( word );

	return (size_t)( end - start ) == length && !memcmp( start, word, length );
}

void CGbxSourceMap::Clear()
{
	m_Names.Purge();
	m_Files.Purge();
	m_Lines.Purge();
}

int CGbxSourceMap::AddFile( const char *name )
{
	int file = m_Files.AddToTail( m_Names.Count( ));

	m_Names.AddMultipleToTail( (int)strlen( name ) + 1, name );
	return file;
}

void CGbxSourceMap::AddLine( int file, int line )
{
	line_t entry = { file, line };

	m_Lines.AddToTail( entry );
}

const char *CGbxSourceMap::FileName( int file ) const
{
	return m_Names.Base() + m_Files[file];
}

const char *CGbxSourceMap::File( int line ) const
{
	return m_Lines.IsValidIndex( line - 1 ) ? FileName( m_Lines[line - 1].file ) : "";
}

int CGbxSourceMap::Line( int line ) const
{
	return m_Lines.IsValidIndex( line - 1 ) ? m_Lines[line - 1].line : line;
}

CGbxPreprocessor::CGbxPreprocessor( IGbxScriptHost *host, CUtlVector<char> &out, CGbxSourceMap &map ) :
	m_pHost( host ), m_Out( out ), m_Map( map ), m_iErrors( 0 )
{
}

bool CGbxPreprocessor::ProcessFile( const char *path )
{
	CUtlVector<char> data;

	if( !m_pHost->LoadFile( path, data ))
		return false;

	Process( m_Map.AddFile( path ), data.Base(), data.Count(), 0 );
	return true;
}

void CGbxPreprocessor::ProcessBuffer( const char *name, const char *data, int length )
{
	Process( m_Map.AddFile( name ), data, length, 0 );
}

void CGbxPreprocessor::Error( int file, int line, const char *fmt, ... )
{
	char message[512];
	va_list args;

	va_start( args, fmt );
	vsnprintf( message, sizeof( message ), fmt, args );
	va_end( args );

	m_iErrors++;
	m_pHost->Diagnostic( GBX_ERROR, m_Map.FileName( file ), line, message );
}

/*
=================
CGbxPreprocessor::ReadLine

Returns the line without its line break. A NUL ends the text, PS2 scripts end with one.
=================
*/
bool CGbxPreprocessor::ReadLine( cursor_t &cursor, const char *&start, const char *&end )
{
	const char *p = cursor.pos;

	if( p >= cursor.end || !*p )
		return false;

	start = p;
	while( p < cursor.end && *p != '\n' && *p )
		p++;

	end = ( p > start && p[-1] == '\r' ) ? p - 1 : p;

	if( p < cursor.end && *p == '\n' )
		cursor.pos = p + 1;
	else
		cursor.pos = cursor.end;

	cursor.line++;
	return true;
}

void CGbxPreprocessor::EndLine( int file, int line )
{
	m_Out.AddToTail( '\n' );
	m_Map.AddLine( file, line );
}

void CGbxPreprocessor::Process( int file, const char *data, int length, int depth )
{
	cursor_t cursor = { data, data + length, 0 };
	const char *start, *end;

	while( ReadLine( cursor, start, end ))
	{
		const char *p = SkipBlanks( start, end );

		if( p >= end || *p != '!' )
		{
			Expand( start, end, 0 );
			EndLine( file, cursor.line );
			continue;
		}

		int line = cursor.line;
		const char *word = p + 1;
		const char *wordEnd = SkipWord( word, end );

		EndLine( file, line );

		if( IsWord( word, wordEnd, "define" ))
		{
			const char *name = SkipBlanks( wordEnd, end );
			const char *nameEnd = SkipWord( name, end );
			const char *body = SkipBlanks( nameEnd, end );

			if( name == nameEnd )
			{
				Error( file, line, "!define without a name" );
				continue;
			}

			m_Scratch.RemoveAll();
			m_Scratch.AddMultipleToTail( (int)( TrimRight( body, end ) - body ), body );

			while( m_Scratch.Count() > 0 && m_Scratch.Tail() == '\\' )
			{
				m_Scratch.Tail() = ' ';

				if( !ReadLine( cursor, start, end ))
					break;

				EndLine( file, cursor.line );
				m_Scratch.AddMultipleToTail( (int)( TrimRight( start, end ) - start ), start );
			}

			Define( name, (int)( nameEnd - name ), m_Scratch.Base(), m_Scratch.Count( ));
		}
		else if( IsWord( word, wordEnd, "include" ))
		{
			const char *name = SkipBlanks( wordEnd, end );
			const char *nameEnd;

			if( name < end && *name == '"' )
			{
				name++;
				nameEnd = name;
				while( nameEnd < end && *nameEnd != '"' )
					nameEnd++;
			}
			else
			{
				nameEnd = SkipWord( name, end );
			}

			if( name == nameEnd )
				Error( file, line, "!include without a file name" );
			else
				Include( file, line, name, (int)( nameEnd - name ), depth );
		}
		else
		{
			Error( file, line, "unknown directive !%.*s", (int)( wordEnd - word ), word );
		}
	}
}

void CGbxPreprocessor::Include( int file, int line, const char *name, int length, int depth )
{
	if( depth >= MAX_INCLUDE_DEPTH )
	{
		Error( file, line, "!include nested too deep, does %.*s include itself?", length, name );
		return;
	}

	// look next to the including script first, then as written
	const char *includer = m_Map.FileName( file );
	const char *slash = strrchr( includer, '/' );
	int dirLength = slash ? (int)( slash + 1 - includer ) : 0;

	CUtlVector<char> path;
	CUtlVector<char> data;

	path.AddMultipleToTail( dirLength, includer );
	path.AddMultipleToTail( length, name );
	path.AddToTail( 0 );

	if( !m_pHost->LoadFile( path.Base(), data ))
	{
		path.RemoveMultiple( 0, dirLength );

		if( !dirLength || !m_pHost->LoadFile( path.Base(), data ))
		{
			Error( file, line, "cannot read included script %.*s", length, name );
			return;
		}
	}

	Process( m_Map.AddFile( path.Base( )), data.Base(), data.Count(), depth + 1 );
}

/*
=================
CGbxPreprocessor::Expand

A word starting with a digit is not a name: 2D stays 2D even if D is defined.
=================
*/
void CGbxPreprocessor::Expand( const char *p, const char *end, int depth )
{
	while( p < end )
	{
		const char *start = p;

		if( !IsNameChar( *p ))
		{
			while( p < end && !IsNameChar( *p ))
				p++;

			m_Out.AddMultipleToTail( (int)( p - start ), start );
			continue;
		}

		bool name = IsNameStart( *p );

		while( p < end && IsNameChar( *p ))
			p++;

		int index = name ? FindDefine( start, (int)( p - start )) : -1;

		if( index < 0 || m_Defines[index].active || depth >= MAX_EXPAND_DEPTH )
		{
			m_Out.AddMultipleToTail( (int)( p - start ), start );
			continue;
		}

		// nothing is defined while expanding, so m_Pool does not move
		const char *body = m_Pool.Base() + m_Defines[index].body;

		m_Defines[index].active = true;
		Expand( body, body + m_Defines[index].bodyLength, depth + 1 );
		m_Defines[index].active = false;
	}
}

void CGbxPreprocessor::Define( const char *name, const char *body )
{
	Define( name, (int)strlen( name ), body, (int)strlen( body ));
}

const char *CGbxPreprocessor::FindDefine( const char *name ) const
{
	int index = FindDefine( name, (int)strlen( name ));

	return index >= 0 ? m_Pool.Base() + m_Defines[index].body : NULL;
}

void CGbxPreprocessor::Define( const char *name, int nameLength, const char *body, int bodyLength )
{
	int index = FindDefine( name, nameLength );

	if( index < 0 )
	{
		define_t define = { };

		define.name = m_Pool.AddMultipleToTail( nameLength, name );
		define.nameLength = nameLength;
		m_Pool.AddToTail( 0 );

		index = m_Defines.AddToTail( define );

		if( m_Defines.Count() > m_Buckets.Count( ))
		{
			Rehash( m_Buckets.Count() ? m_Buckets.Count() * 2 : MIN_BUCKETS );
		}
		else
		{
			int bucket = HashString( name, nameLength ) & ( m_Buckets.Count() - 1 );

			m_Defines[index].next = m_Buckets[bucket];
			m_Buckets[bucket] = index;
		}
	}

	// a redefinition leaves the old body unused in the pool
	m_Defines[index].body = m_Pool.AddMultipleToTail( bodyLength, body );
	m_Defines[index].bodyLength = bodyLength;
	m_Pool.AddToTail( 0 );
}

int CGbxPreprocessor::FindDefine( const char *name, int length ) const
{
	if( !m_Buckets.Count( ))
		return -1;

	int index = m_Buckets[HashString( name, length ) & ( m_Buckets.Count() - 1 )];

	for( ; index >= 0; index = m_Defines[index].next )
	{
		const define_t &define = m_Defines[index];

		if( define.nameLength == length && !memcmp( m_Pool.Base() + define.name, name, length ))
			return index;
	}

	return -1;
}

void CGbxPreprocessor::Rehash( int buckets )
{
	m_Buckets.SetCount( buckets );

	for( int i = 0; i < buckets; i++ )
		m_Buckets[i] = -1;

	for( int i = 0; i < m_Defines.Count(); i++ )
	{
		define_t &define = m_Defines[i];
		int bucket = HashString( m_Pool.Base() + define.name, define.nameLength ) & ( buckets - 1 );

		define.next = m_Buckets[bucket];
		m_Buckets[bucket] = i;
	}
}
