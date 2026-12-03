/*
GbxDocument.cpp - Gearbox GUI scripts: a script read into a tree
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
#include <stdlib.h>
#include <string.h>
#include "GbxDocument.h"

static bool IsEnd( const gbx_token_t &token )
{
	return !token.quoted && !strcmp( token.text, "END" );
}

static bool StartsCommand( const gbx_token_t &token )
{
	return !token.quoted && !strcmp( token.text, "GUI_COMMAND" );
}

static const char *SkipDigits( const char *p, int &count )
{
	while( *p >= '0' && *p <= '9' )
	{
		p++;
		count++;
	}

	return p;
}

// decimal only, unlike strtod: no hex, inf or nan; some scripts write 0.9f
static bool IsNumber( const char *p )
{
	int digits = 0;

	if( *p == '-' || *p == '+' )
		p++;

	p = SkipDigits( p, digits );

	if( *p == '.' )
		p = SkipDigits( p + 1, digits );

	if( !digits )
		return false;

	if( *p == 'e' || *p == 'E' )
	{
		int exponentDigits = 0;

		p++;
		if( *p == '-' || *p == '+' )
			p++;

		p = SkipDigits( p, exponentDigits );

		if( !exponentDigits )
			return false;
	}

	if( *p == 'f' || *p == 'F' )
		p++;

	return !*p;
}

static bool IsBool( const char *text )
{
	static const char *const s_Words[] = { "TRUE", "FALSE", "YES", "NO" };

	for( size_t i = 0; i < V_ARRAYSIZE( s_Words ); i++ )
	{
		if( !strcmp( text, s_Words[i] ))
			return true;
	}

	return false;
}

static bool Fits( gbx_argtype_t type, const char *text )
{
	switch( type )
	{
	case GBX_ARG_NUMBER:
		return IsNumber( text );
	case GBX_ARG_BOOL:
		return IsBool( text );
	default:
		return true;
	}
}

static const char *TypeName( gbx_argtype_t type )
{
	switch( type )
	{
	case GBX_ARG_NUMBER:
		return "a number";
	case GBX_ARG_BOOL:
		return "TRUE or FALSE";
	default:
		return "a value";
	}
}

CGbxDocument::CGbxDocument() :
	m_pHost( NULL ), m_Pending(), m_bPending( false ), m_iUnwind( 0 ),
	m_iErrors( 0 ), m_iWarnings( 0 ), m_iTokens( 0 ), m_iSkipped( 0 )
{
}

void CGbxDocument::Clear()
{
	m_Text.Purge();
	m_Map.Clear();
	m_Nodes.Purge();
	m_Args.Purge();
	m_iErrors = m_iWarnings = m_iTokens = m_iSkipped = 0;
}

bool CGbxDocument::LoadFile( IGbxScriptHost *host, const char *path )
{
	Clear();
	m_pHost = host;

	CGbxPreprocessor preprocessor( host, m_Text, m_Map );

	if( !preprocessor.ProcessFile( path ))
	{
		m_iErrors++;
		host->Diagnostic( GBX_ERROR, path, 0, "cannot read the script" );
		return false;
	}

	m_iErrors += preprocessor.NumErrors();
	Parse();

	return m_iErrors == 0;
}

bool CGbxDocument::LoadBuffer( IGbxScriptHost *host, const char *name, const char *data, int length )
{
	Clear();
	m_pHost = host;

	CGbxPreprocessor preprocessor( host, m_Text, m_Map );

	preprocessor.ProcessBuffer( name, data, length );
	m_iErrors += preprocessor.NumErrors();
	Parse();

	return m_iErrors == 0;
}

int CGbxDocument::FindChild( int node, const char *keyword, int after ) const
{
	if( node == INVALID )
		return INVALID;

	int child = after == INVALID ? m_Nodes[node].firstChild : m_Nodes[after].nextSibling;

	for( ; child != INVALID; child = m_Nodes[child].nextSibling )
	{
		if( !strcmp( m_Nodes[child].keyword, keyword ))
			return child;
	}

	return INVALID;
}

const char *CGbxDocument::ArgString( int node, int i, const char *def ) const
{
	return i >= 0 && i < NumArgs( node ) ? Arg( node, i ).text : def;
}

float CGbxDocument::ArgFloat( int node, int i, float def ) const
{
	if( i < 0 || i >= NumArgs( node ))
		return def;

	const char *text = Arg( node, i ).text;

	return IsNumber( text ) ? (float)atof( text ) : def;
}

void CGbxDocument::Locate( int node, const char *&file, int &line ) const
{
	file = m_Map.File( m_Nodes[node].line );
	line = m_Map.Line( m_Nodes[node].line );
}

void CGbxDocument::Report( gbx_severity_t severity, int line, const char *fmt, ... )
{
	char message[512];
	va_list args;

	va_start( args, fmt );
	vsnprintf( message, sizeof( message ), fmt, args );
	va_end( args );

	if( severity == GBX_ERROR )
		m_iErrors++;
	else
		m_iWarnings++;

	m_pHost->Diagnostic( severity, m_Map.File( line ), m_Map.Line( line ), message );
}

bool CGbxDocument::Take( gbx_token_t &token )
{
	if( !m_Lexer.Next( token ))
		return false;

	m_iTokens++;

	if( token.unterminated )
		Report( GBX_WARNING, token.line, "the string \"%s\" is not closed, it ends with the line", token.text );

	return true;
}

int CGbxDocument::AddNode( int parent, gbx_nodetype_t type, const gbx_keyword_t *def, const gbx_token_t &token )
{
	gbx_node_t node;

	node.keyword = token.text;
	node.def = def;
	node.type = type;
	node.line = token.line;
	node.firstArg = m_Args.Count();
	node.numArgs = 0;
	node.parent = parent;
	node.firstChild = node.lastChild = node.nextSibling = INVALID;
	node.terminated = false;

	int index = m_Nodes.AddToTail( node );

	if( parent != INVALID )
	{
		if( m_Nodes[parent].lastChild != INVALID )
			m_Nodes[m_Nodes[parent].lastChild].nextSibling = index;
		else
			m_Nodes[parent].firstChild = index;

		m_Nodes[parent].lastChild = index;
	}

	return index;
}

// the args of a node are contiguous: add them all before the next AddNode
void CGbxDocument::AddArg( int node, const gbx_token_t &token )
{
	gbx_arg_t arg = { token.text, token.quoted };

	m_Args.AddToTail( arg );
	m_Nodes[node].numArgs++;
}

void CGbxDocument::Parse()
{
	int length = m_Text.Count();

	// the lexer terminates the last word at m_Text[length]
	m_Text.AddToTail( 0 );
	m_Lexer.Init( m_Text.Base(), length );

	m_bPending = false;
	m_iUnwind = 0;

	gbx_token_t root = { "", 0, false, false };

	AddNode( INVALID, GBX_NODE_BLOCK, NULL, root );
	ParseBlock( ROOT, &g_GbxTopLevel, 0 );
}

/*
=================
CGbxDocument::LevelsUpTo

Number of open blocks to close to reach one that can hold this block, 0 if none can
=================
*/
int CGbxDocument::LevelsUpTo( int depth, const char *block ) const
{
	for( int i = depth - 1; i >= 0; i-- )
	{
		const gbx_keyword_t *keyword = GbxFindKeyword( m_pOpen[i], block );

		if( keyword && keyword->kind == GBX_KW_BLOCK )
			return depth - i;
	}

	return 0;
}

void CGbxDocument::ParseBlock( int node, const gbx_block_t *block, int depth )
{
	m_pOpen[depth] = block;

	for( ;; )
	{
		gbx_token_t token;

		if( m_bPending )
		{
			token = m_Pending;
			m_bPending = false;
		}
		else if( !Take( token ))
		{
			break;
		}

		if( !token.quoted )
		{
			if( IsEnd( token ))
			{
				if( node != ROOT )
				{
					m_Nodes[node].terminated = true;
					return;
				}

				m_iSkipped++;
				Report( GBX_WARNING, token.line, "END with nothing to close" );
				continue;
			}

			const gbx_keyword_t *keyword = GbxFindKeyword( block, token.text );

			if( keyword )
			{
				if( keyword->kind == GBX_KW_BLOCK && depth >= MAX_BLOCK_DEPTH )
				{
					Report( GBX_ERROR, token.line, "%s is nested too deep", token.text );
					SkipBlock( node, token );
				}
				else
				{
					ParseKeyword( node, keyword, token, depth );

					if( m_iUnwind > 0 && --m_iUnwind > 0 )
						return;
				}
				continue;
			}

			// only an outer block can hold this one, so this block lost its END
			int levels = LevelsUpTo( depth, token.text );

			if( levels > 0 )
			{
				Report( GBX_WARNING, token.line, "%s cannot be inside %s, which is closed here: its END is missing", token.text, block->name );
				m_Pending = token;
				m_bPending = true;
				m_iUnwind = levels;
				return;
			}

			if( block->flags & GBX_BLOCK_KEYS )
			{
				const gbx_token_t *next = m_Lexer.Peek();

				if( next && StartsCommand( *next ))
				{
					ParseEvent( node, NULL, token );
					continue;
				}
			}

			if( block->flags & GBX_BLOCK_FLAGS )
			{
				AddNode( node, GBX_NODE_FLAG, NULL, token );
				continue;
			}

			// skip to the list's own END, it must not close this block
			if( GbxIsListKeyword( token.text ))
			{
				Report( GBX_WARNING, token.line, "%s is out of place in %s, skipped up to its END", token.text, block->name );
				m_iSkipped++;
				SkipList();
				continue;
			}

			if( GbxLooksLikeBlock( token.text ))
			{
				Report( GBX_WARNING, token.line, "%s is not known inside %s, skipped up to its END", token.text, block->name );
				SkipBlock( node, token );
				continue;
			}
		}

		m_iSkipped++;
		Report( GBX_WARNING, token.line, token.quoted ? "\"%s\" means nothing in %s, skipped" : "%s means nothing in %s, skipped", token.text, block->name );
	}

	if( node != ROOT )
		Report( GBX_ERROR, m_Nodes[node].line, "%s is not closed, the script ends before its END", m_Nodes[node].keyword );
}

void CGbxDocument::ParseKeyword( int parent, const gbx_keyword_t *keyword, const gbx_token_t &token, int depth )
{
	switch( keyword->kind )
	{
	case GBX_KW_PROPERTY:
		ReadValues( AddNode( parent, GBX_NODE_PROPERTY, keyword, token ), keyword );
		break;
	case GBX_KW_BLOCK:
		ParseBlock( AddNode( parent, GBX_NODE_BLOCK, keyword, token ), keyword->block, depth + 1 );
		break;
	case GBX_KW_EVENT:
		ParseEvent( parent, keyword, token );
		break;
	case GBX_KW_COMMAND:
		ReadList( AddNode( parent, GBX_NODE_COMMAND, keyword, token ));
		break;
	case GBX_KW_LIST:
		ReadList( AddNode( parent, GBX_NODE_LIST, keyword, token ));
		break;
	}
}

void CGbxDocument::ParseEvent( int parent, const gbx_keyword_t *keyword, const gbx_token_t &token )
{
	int node = AddNode( parent, GBX_NODE_EVENT, keyword, token );
	const gbx_token_t *next = m_Lexer.Peek();

	if( !next || !StartsCommand( *next ))
	{
		Report( GBX_WARNING, token.line, "%s is not followed by a GUI_COMMAND", token.text );
		return;
	}

	gbx_token_t command;

	Take( command );
	ReadList( AddNode( node, GBX_NODE_COMMAND, NULL, command ));
}

void CGbxDocument::ReadValues( int node, const gbx_keyword_t *keyword )
{
	for( int i = 0; i < keyword->maxArgs; i++ )
	{
		const gbx_token_t *next = m_Lexer.Peek();

		if( !next || IsEnd( *next ))
			break;

		if( i >= keyword->minArgs && !Fits( keyword->argType, next->text ))
			break;

		gbx_token_t token;

		Take( token );
		AddArg( node, token );
	}

	const gbx_node_t &n = m_Nodes[node];

	if( n.numArgs < keyword->minArgs )
	{
		Report( GBX_WARNING, n.line, "%s wants %d values, there are %d", n.keyword, keyword->minArgs, n.numArgs );
		return;
	}

	for( int i = 0; i < n.numArgs; i++ )
	{
		if( !Fits( keyword->argType, Arg( node, i ).text ))
			Report( GBX_WARNING, n.line, "%s wants %s, not \"%s\"", n.keyword, TypeName( keyword->argType ), Arg( node, i ).text );
	}
}

/*
=================
CGbxDocument::ReadList

Without an END the list stops before the next GUI_COMMAND
=================
*/
void CGbxDocument::ReadList( int node )
{
	for( ;; )
	{
		const gbx_token_t *next = m_Lexer.Peek();

		if( !next || StartsCommand( *next ))
		{
			Report( GBX_WARNING, m_Nodes[node].line, "%s has no END", m_Nodes[node].keyword );
			return;
		}

		gbx_token_t token;

		Take( token );

		if( IsEnd( token ))
		{
			m_Nodes[node].terminated = true;
			return;
		}

		AddArg( node, token );
	}
}

void CGbxDocument::SkipList()
{
	for( ;; )
	{
		const gbx_token_t *next = m_Lexer.Peek();

		if( !next || StartsCommand( *next ))
			return;

		gbx_token_t token;

		Take( token );
		m_iSkipped++;

		if( IsEnd( token ))
			return;
	}
}

/*
=================
CGbxDocument::SkipBlock

Keeps an empty node for the block. Nesting is guessed from words that look like blocks.
=================
*/
void CGbxDocument::SkipBlock( int parent, const gbx_token_t &opening )
{
	int node = AddNode( parent, GBX_NODE_BLOCK, NULL, opening );
	int level = 1;
	gbx_token_t token;

	while( Take( token ))
	{
		m_iSkipped++;

		if( token.quoted )
			continue;

		if( IsEnd( token ))
		{
			if( --level == 0 )
			{
				m_Nodes[node].terminated = true;
				return;
			}
		}
		else if( GbxIsListKeyword( token.text ))
		{
			SkipList();
		}
		else if( GbxLooksLikeBlock( token.text ))
		{
			level++;
		}
	}

	Report( GBX_ERROR, opening.line, "%s is not closed, the script ends before its END", opening.text );
}
