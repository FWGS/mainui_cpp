/*
GbxLexer.h - Gearbox GUI scripts: splitting text into words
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
#ifndef GBXLEXER_H
#define GBXLEXER_H

struct gbx_token_t
{
	const char *text;  // points into the lexer's buffer
	int line;          // 1-based
	bool quoted;
	bool unterminated; // quoted string closed by the end of the line
};

// # comments run to the end of the line, even right after a word.
// Strings have no escapes and never cross a line break (NightFire has `SAVE "nightfire"" END`).
// A NUL ends the script. Words are terminated in place, so the buffer must outlive the tokens.
class CGbxLexer
{
public:
	CGbxLexer();

	// text[length] must be writable, it terminates the last word
	void Init( char *text, int length );

	bool Next( gbx_token_t &token );
	const gbx_token_t *Peek();

private:
	bool Scan( gbx_token_t &token );

	char *m_pPos;
	char *m_pEnd;
	int m_iLine;
	bool m_bInString;  // opening quote already consumed
	bool m_bInComment; // # already consumed

	gbx_token_t m_Peeked;
	bool m_bHavePeeked;
	bool m_bPeekedValid;
};

#endif // GBXLEXER_H
