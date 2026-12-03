/*
GbxScript.h - Gearbox GUI scripts: what the script code needs from the outside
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
#ifndef GBXSCRIPT_H
#define GBXSCRIPT_H

#include "utlvector.h"

enum gbx_severity_t
{
	GBX_WARNING = 0,
	GBX_ERROR,
};

class IGbxScriptHost
{
public:
	// appends to out; scripts spell file names in any letter case
	virtual bool LoadFile( const char *path, CUtlVector<char> &out ) = 0;

	virtual void Diagnostic( gbx_severity_t severity, const char *file, int line, const char *message ) = 0;

protected:
	~IGbxScriptHost() { }
};

#endif // GBXSCRIPT_H
