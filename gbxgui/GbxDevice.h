/*
GbxDevice.h - Gearbox GUI scripts: what the GUI needs to put pictures on the screen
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
#ifndef GBXDEVICE_H
#define GBXDEVICE_H

enum gbx_blend_t
{
	GBX_BLEND_ALPHA = 0, // BLEND_FUNC GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA, the default
	GBX_BLEND_ADD,       // BLEND_FUNC GL_ONE GL_ONE
};

// c, s: cosine and sine of the angle; dx, dy: corner offset from the middle.
// Screen y points down, so this turns counter-clockwise; pass -s to turn back
inline void GbxTurnCorner( float c, float s, float dx, float dy, float &x, float &y )
{
	x = c * dx + s * dy;
	y = -s * dx + c * dy;
}

// Whole pixels, stretched images and one clip rectangle; CGbxPainter does tiling and subpixel placement
class IGbxDevice
{
public:
	// 0 on failure
	virtual int LoadImage( const char *path, int &width, int &height ) = 0;

	// texels: left, top, right, bottom; right < left or bottom < top mirrors
	virtual void DrawImage( int image, int x, int y, int w, int h, const int texels[4], const unsigned char rgba[4], gbx_blend_t blend ) = 0;

	// counter-clockwise about the middle; false if unsupported, the picture is then drawn upright
	virtual bool DrawImageTurned( int image, int x, int y, int w, int h, const int texels[4], const unsigned char rgba[4], gbx_blend_t blend, float degrees )
	{
		(void)image; (void)x; (void)y; (void)w; (void)h; (void)texels; (void)rgba; (void)blend; (void)degrees;
		return false;
	}

	// alpha blended
	virtual void FillRect( int x, int y, int w, int h, const unsigned char rgba[4] ) = 0;

	virtual void SetClip( int x, int y, int w, int h ) = 0;
	virtual void ClearClip() = 0;

protected:
	~IGbxDevice() { }
};

#endif // GBXDEVICE_H
