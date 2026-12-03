/*
GbxPainter.h - Gearbox GUI scripts: drawing in the coordinates scripts use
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
#ifndef GBXPAINTER_H
#define GBXPAINTER_H

#include "GbxDevice.h"

/*
Draws in script coordinates. Scripts ask for fractional and repeating texel
rectangles: these are cut into one piece per texture repetition, each drawn from
whole texels and clipped to where the fractional ones would land.
Rectangles are left, top, right, bottom; a reversed screen rectangle mirrors the picture.
*/
class CGbxPainter
{
public:
	CGbxPainter();

	// x, y, width, height: the pixels the script's screen is stretched over
	void Begin( IGbxDevice *device, int x, int y, int width, int height, float screenWidth, float screenHeight );
	void End();

	// rotation: degrees about the middle of rect, for devices that can turn pictures
	void Image( int image, int imageWidth, int imageHeight, const float rect[4], const float texels[4], const float rgba[4], gbx_blend_t blend, float rotation = 0.0f );
	void Fill( const float rect[4], const float rgba[4] );

	// one axis of a rectangle cut into device draws, public for the tests
	struct span_t
	{
		int pos, size;    // pixels the device stretches tex0..tex1 over
		int tex0, tex1;   // whole texels, tex1 < tex0 when mirrored
		int clip0, clip1; // the visible part of pos..pos+size
	};

	enum { MAX_SPANS = 64 };

	// pixel0 < pixel1, texel0 and texel1 in any order, returns the number of spans
	static int Spans( float pixel0, float pixel1, float texel0, float texel1, int size, span_t *spans );

private:
	void Clip( int x0, int y0, int x1, int y1 );

	IGbxDevice *m_pDevice;
	int m_iX, m_iY, m_iWidth, m_iHeight;
	float m_flScaleX, m_flScaleY;
	int m_iClip[4]; // the device's current clip: x0 y0 x1 y1
};

#endif // GBXPAINTER_H
