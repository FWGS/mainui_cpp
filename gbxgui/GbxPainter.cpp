/*
GbxPainter.cpp - Gearbox GUI scripts: drawing in the coordinates scripts use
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
#include <math.h>
#include <stddef.h>
#include "GbxPainter.h"

// texel positions closer than this to a whole number are taken as whole
static const double kTexelSlack = 1.0 / 1024.0;

static int RoundPixel( double x )
{
	return (int)floor( x + 0.5 );
}

static unsigned char ToByte( float f )
{
	if( !( f > 0.0f )) // also catches NaN
		return 0;
	if( f >= 1.0f )
		return 255;
	// exact in double, so x87 and SSE builds round halves alike
	return (unsigned char)( f * 255.0 + 0.5 );
}

template <class T>
static void Exchange( T &a, T &b )
{
	T c = a;
	a = b;
	b = c;
}

CGbxPainter::CGbxPainter() :
	m_pDevice( NULL ), m_iX( 0 ), m_iY( 0 ), m_iWidth( 0 ), m_iHeight( 0 ),
	m_flScaleX( 1.0f ), m_flScaleY( 1.0f )
{
	m_iClip[0] = m_iClip[1] = m_iClip[2] = m_iClip[3] = 0;
}

void CGbxPainter::Begin( IGbxDevice *device, int x, int y, int width, int height, float screenWidth, float screenHeight )
{
	m_pDevice = device;
	m_iX = x;
	m_iY = y;
	m_iWidth = width > 0 ? width : 0;
	m_iHeight = height > 0 ? height : 0;
	m_flScaleX = screenWidth > 0.0f ? m_iWidth / screenWidth : 1.0f;
	m_flScaleY = screenHeight > 0.0f ? m_iHeight / screenHeight : 1.0f;

	// pictures may hang over the edge of the script's screen, which can be narrower than the real one
	m_iClip[0] = m_iX;
	m_iClip[1] = m_iY;
	m_iClip[2] = m_iX + m_iWidth;
	m_iClip[3] = m_iY + m_iHeight;

	if( m_pDevice )
		m_pDevice->SetClip( m_iX, m_iY, m_iWidth, m_iHeight );
}

void CGbxPainter::End()
{
	if( m_pDevice )
		m_pDevice->ClearClip();
	m_pDevice = NULL;
}

void CGbxPainter::Clip( int x0, int y0, int x1, int y1 )
{
	if( x0 == m_iClip[0] && y0 == m_iClip[1] && x1 == m_iClip[2] && y1 == m_iClip[3] )
		return;

	m_iClip[0] = x0;
	m_iClip[1] = y0;
	m_iClip[2] = x1;
	m_iClip[3] = y1;
	m_pDevice->SetClip( x0, y0, x1 - x0, y1 - y0 );
}

// pixel0..pixel1 shows texel0..texel1 of a texture that repeats every size texels
int CGbxPainter::Spans( float pixel0, float pixel1, float texel0, float texel1, int size, span_t *spans )
{
	if( size <= 0 || !( pixel1 > pixel0 ))
		return 0;

	bool mirrored = texel1 < texel0;
	double lo = mirrored ? texel1 : texel0;
	double hi = mirrored ? texel0 : texel1;

	if( hi - lo < kTexelSlack )
	{
		// no length in texels: one texel stretched over the rectangle
		int texel = (int)floor( lo + kTexelSlack ) % size;

		if( texel < 0 )
			texel += size;

		spans[0].pos = spans[0].clip0 = RoundPixel( pixel0 );
		spans[0].clip1 = RoundPixel( pixel1 );
		spans[0].size = spans[0].clip1 - spans[0].pos;
		spans[0].tex0 = texel;
		spans[0].tex1 = texel + 1;
		return spans[0].size > 0 ? 1 : 0;
	}

	double perTexel = ((double)pixel1 - pixel0 ) / ( hi - lo );
	int first = (int)floor(( lo + kTexelSlack ) / size );
	int last = (int)ceil(( hi - kTexelSlack ) / size ) - 1;
	int count = 0;

	for( int k = first; k <= last && count < MAX_SPANS; k++ )
	{
		// the wanted texels of this repetition, and the whole texels around them
		double base = (double)k * size;
		double from = lo > base ? lo : base;
		double to = hi < base + size ? hi : base + size;
		int whole0 = (int)floor( from - base + kTexelSlack );
		int whole1 = (int)ceil( to - base - kTexelSlack );

		if( whole1 > size )
			whole1 = size;
		if( whole0 >= whole1 )
			whole0 = whole1 - 1;
		if( whole0 < 0 )
			whole0 = 0;

		double a, b, clipA, clipB;

		if( mirrored )
		{
			a = pixel1 - ( base + whole1 - lo ) * perTexel;
			b = pixel1 - ( base + whole0 - lo ) * perTexel;
			clipA = pixel1 - ( to - lo ) * perTexel;
			clipB = pixel1 - ( from - lo ) * perTexel;
		}
		else
		{
			a = pixel0 + ( base + whole0 - lo ) * perTexel;
			b = pixel0 + ( base + whole1 - lo ) * perTexel;
			clipA = pixel0 + ( from - lo ) * perTexel;
			clipB = pixel0 + ( to - lo ) * perTexel;
		}

		span_t &span = spans[count];

		span.pos = RoundPixel( a );
		span.size = RoundPixel( b ) - span.pos;
		span.tex0 = mirrored ? whole1 : whole0;
		span.tex1 = mirrored ? whole0 : whole1;
		span.clip0 = RoundPixel( clipA );
		span.clip1 = RoundPixel( clipB );

		if( span.size > 0 && span.clip1 > span.clip0 )
			count++;
	}

	return count;
}

void CGbxPainter::Image( int image, int imageWidth, int imageHeight, const float rect[4], const float texels[4], const float rgba[4], gbx_blend_t blend, float rotation )
{
	float left = rect[0], top = rect[1], right = rect[2], bottom = rect[3];
	float u0 = texels[0], v0 = texels[1], u1 = texels[2], v1 = texels[3];
	unsigned char color[4] = { ToByte( rgba[0] ), ToByte( rgba[1] ), ToByte( rgba[2] ), ToByte( rgba[3] ) };

	if( !m_pDevice || !image || !color[3] )
		return;

	if( right < left )
	{
		Exchange( left, right );
		Exchange( u0, u1 );
	}

	if( bottom < top )
	{
		Exchange( top, bottom );
		Exchange( v0, v1 );
	}

	float x0 = m_iX + left * m_flScaleX, x1 = m_iX + right * m_flScaleX;
	float y0 = m_iY + top * m_flScaleY, y1 = m_iY + bottom * m_flScaleY;
	int viewX1 = m_iX + m_iWidth, viewY1 = m_iY + m_iHeight;

	if( !( x1 > x0 ) || !( y1 > y0 ))
		return;

	// a turned picture is one piece and may reach out of its rectangle
	rotation = fmodf( rotation, 360.0f );

	if( rotation != 0.0f )
	{
		const int piece[4] = { RoundPixel( u0 ), RoundPixel( v0 ), RoundPixel( u1 ), RoundPixel( v1 ) };
		int px = RoundPixel( x0 ), py = RoundPixel( y0 );

		Clip( m_iX, m_iY, viewX1, viewY1 );

		if( m_pDevice->DrawImageTurned( image, px, py, RoundPixel( x1 ) - px, RoundPixel( y1 ) - py, piece, color, blend, rotation ))
			return;
	}

	if( x1 <= m_iX || y1 <= m_iY || x0 >= viewX1 || y0 >= viewY1 )
		return;

	span_t across[MAX_SPANS], down[MAX_SPANS];
	int numAcross = Spans( x0, x1, u0, u1, imageWidth, across );
	int numDown = Spans( y0, y1, v0, v1, imageHeight, down );

	for( int j = 0; j < numDown; j++ )
	{
		const span_t &y = down[j];

		for( int i = 0; i < numAcross; i++ )
		{
			const span_t &x = across[i];
			int clip[4] = { x.clip0, y.clip0, x.clip1, y.clip1 };

			if( clip[0] < m_iX )
				clip[0] = m_iX;
			if( clip[1] < m_iY )
				clip[1] = m_iY;
			if( clip[2] > viewX1 )
				clip[2] = viewX1;
			if( clip[3] > viewY1 )
				clip[3] = viewY1;

			if( clip[0] >= clip[2] || clip[1] >= clip[3] )
				continue;

			// uncut pieces share the screen's clip, which spares most device clip changes
			if( x.clip0 <= x.pos && x.clip1 >= x.pos + x.size && y.clip0 <= y.pos && y.clip1 >= y.pos + y.size )
				Clip( m_iX, m_iY, viewX1, viewY1 );
			else
				Clip( clip[0], clip[1], clip[2], clip[3] );

			int piece[4] = { x.tex0, y.tex0, x.tex1, y.tex1 };

			m_pDevice->DrawImage( image, x.pos, y.pos, x.size, y.size, piece, color, blend );
		}
	}
}

void CGbxPainter::Fill( const float rect[4], const float rgba[4] )
{
	unsigned char color[4] = { ToByte( rgba[0] ), ToByte( rgba[1] ), ToByte( rgba[2] ), ToByte( rgba[3] ) };

	if( !m_pDevice || !color[3] )
		return;

	int x0 = RoundPixel( m_iX + ( rect[0] < rect[2] ? rect[0] : rect[2] ) * m_flScaleX );
	int x1 = RoundPixel( m_iX + ( rect[0] < rect[2] ? rect[2] : rect[0] ) * m_flScaleX );
	int y0 = RoundPixel( m_iY + ( rect[1] < rect[3] ? rect[1] : rect[3] ) * m_flScaleY );
	int y1 = RoundPixel( m_iY + ( rect[1] < rect[3] ? rect[3] : rect[1] ) * m_flScaleY );

	if( x1 <= x0 || y1 <= y0 )
		return;

	Clip( m_iX, m_iY, m_iX + m_iWidth, m_iY + m_iHeight );
	m_pDevice->FillRect( x0, y0, x1 - x0, y1 - y0, color );
}
