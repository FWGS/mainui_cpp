/*
GbxPreprocessor.h - Gearbox GUI scripts: !define and !include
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
#ifndef GBXPREPROCESSOR_H
#define GBXPREPROCESSOR_H

#include "GbxScript.h"

class CGbxSourceMap
{
public:
	void Clear();

	int AddFile( const char *name );
	void AddLine( int file, int line );

	int NumLines() const { return m_Lines.Count(); }
	const char *FileName( int file ) const;

	// line of the preprocessed text, 1-based
	const char *File( int line ) const;
	int Line( int line ) const;

private:
	struct line_t
	{
		int file;
		int line;
	};

	CUtlVector<char> m_Names;
	CUtlVector<int> m_Files; // offsets into m_Names
	CUtlVector<line_t> m_Lines;
};

// Macros are replaced as whole words, inside quoted strings too: scripts localize with TEXT "LOCALIZE_RESUME".
// Every input line gives one output line, directives an empty one, so preprocessed scripts pass unchanged.
class CGbxPreprocessor
{
public:
	CGbxPreprocessor( IGbxScriptHost *host, CUtlVector<char> &out, CGbxSourceMap &map );

	bool ProcessFile( const char *path );
	void ProcessBuffer( const char *name, const char *data, int length );

	void Define( const char *name, const char *body );
	const char *FindDefine( const char *name ) const;

	int NumErrors() const { return m_iErrors; }

private:
	struct define_t
	{
		int name, nameLength;
		int body, bodyLength;
		int next;    // in the same hash bucket
		bool active; // being expanded
	};

	struct cursor_t
	{
		const char *pos;
		const char *end;
		int line;
	};

	static bool ReadLine( cursor_t &cursor, const char *&start, const char *&end );

	void Process( int file, const char *data, int length, int depth );
	void Include( int file, int line, const char *name, int length, int depth );
	void Expand( const char *start, const char *end, int depth );
	void EndLine( int file, int line );
	void Error( int file, int line, const char *fmt, ... );

	void Define( const char *name, int nameLength, const char *body, int bodyLength );
	int FindDefine( const char *name, int length ) const;
	void Rehash( int buckets );

	IGbxScriptHost *m_pHost;
	CUtlVector<char> &m_Out;
	CGbxSourceMap &m_Map;

	CUtlVector<char> m_Pool; // names and bodies
	CUtlVector<define_t> m_Defines;
	CUtlVector<int> m_Buckets;
	CUtlVector<char> m_Scratch;

	int m_iErrors;
};

#endif // GBXPREPROCESSOR_H
