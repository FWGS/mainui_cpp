/*
GbxDocument.h - Gearbox GUI scripts: a script read into a tree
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
#ifndef GBXDOCUMENT_H
#define GBXDOCUMENT_H

#include "GbxScript.h"
#include "GbxLexer.h"
#include "GbxPreprocessor.h"
#include "GbxSchema.h"

enum gbx_nodetype_t
{
	GBX_NODE_BLOCK = 0, // GUI_SCREEN ... END
	GBX_NODE_PROPERTY,  // SCREEN_RECT 0 0 512 448
	GBX_NODE_COMMAND,   // GUI_COMMAND PlayBeep 1.0 END
	GBX_NODE_EVENT,     // GET_FOCUS or a GUI_INPUT key, its only child is the command
	GBX_NODE_LIST,      // PARAMS a b END
	GBX_NODE_FLAG,      // a word in GUI_FLAGS
};

struct gbx_arg_t
{
	const char *text;
	bool quoted;
};

struct gbx_node_t
{
	const char *keyword;
	const gbx_keyword_t *def; // NULL for keys, flags, unknown blocks and the root
	gbx_nodetype_t type;
	int line;                 // of the preprocessed text, see CGbxDocument::Locate
	int firstArg, numArgs;
	int parent, firstChild, lastChild, nextSibling;
	bool terminated;          // closed by its own END
};

// Tolerates the mistakes of shipped scripts, with a warning: unknown words are skipped,
// GUI_COMMAND and PARAMS without END stop before the next GUI_COMMAND,
// and a block that cannot be nested in the open one closes it.
class CGbxDocument
{
public:
	enum
	{
		ROOT = 0,
		INVALID = -1,
	};

	CGbxDocument();

	// false on errors, warnings don't count
	bool LoadFile( IGbxScriptHost *host, const char *path );
	bool LoadBuffer( IGbxScriptHost *host, const char *name, const char *data, int length );
	void Clear();

	int NumNodes() const { return m_Nodes.Count(); }
	const gbx_node_t &Node( int node ) const { return m_Nodes[node]; }

	int FirstChild( int node ) const { return m_Nodes[node].firstChild; }
	int NextSibling( int node ) const { return m_Nodes[node].nextSibling; }
	const gbx_arg_t &Arg( int node, int i ) const { return m_Args[m_Nodes[node].firstArg + i]; }

	// these accept INVALID, so lookups chain: ArgString( FindChild( screen, "NAME" ), 0 )
	int FindChild( int node, const char *keyword, int after = INVALID ) const;
	int NumArgs( int node ) const { return node == INVALID ? 0 : m_Nodes[node].numArgs; }
	const char *ArgString( int node, int i, const char *def = "" ) const;
	float ArgFloat( int node, int i, float def = 0.0f ) const;

	void Locate( int node, const char *&file, int &line ) const;

	int NumErrors() const { return m_iErrors; }
	int NumWarnings() const { return m_iWarnings; }
	int NumTokens() const { return m_iTokens; }
	int NumSkippedTokens() const { return m_iSkipped; }

private:
	void Parse();
	void ParseBlock( int node, const gbx_block_t *block, int depth );
	void ParseKeyword( int parent, const gbx_keyword_t *keyword, const gbx_token_t &token, int depth );
	void ParseEvent( int parent, const gbx_keyword_t *keyword, const gbx_token_t &token );
	void ReadValues( int node, const gbx_keyword_t *keyword );
	void ReadList( int node );
	void SkipBlock( int parent, const gbx_token_t &token );
	void SkipList();
	int LevelsUpTo( int depth, const char *block ) const;

	bool Take( gbx_token_t &token );
	int AddNode( int parent, gbx_nodetype_t type, const gbx_keyword_t *def, const gbx_token_t &token );
	void AddArg( int node, const gbx_token_t &token );
	void Report( gbx_severity_t severity, int line, const char *fmt, ... );

	IGbxScriptHost *m_pHost;
	CUtlVector<char> m_Text; // preprocessed text, all strings of the tree point into it
	CGbxSourceMap m_Map;
	CGbxLexer m_Lexer;

	CUtlVector<gbx_node_t> m_Nodes;
	CUtlVector<gbx_arg_t> m_Args;

	enum
	{
		MAX_BLOCK_DEPTH = 64
	};

	const gbx_block_t *m_pOpen[MAX_BLOCK_DEPTH + 1]; // blocks being parsed, outermost first
	gbx_token_t m_Pending; // token that closed a nested block, handed back to an outer one
	bool m_bPending;
	int m_iUnwind; // blocks left to close before m_Pending is read again

	int m_iErrors;
	int m_iWarnings;
	int m_iTokens;
	int m_iSkipped;
};

#endif // GBXDOCUMENT_H
