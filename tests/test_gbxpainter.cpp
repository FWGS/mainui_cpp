/*
test_gbxpainter.cpp - tests for the Gearbox GUI painter (gbxgui/GbxPainter)

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.
*/

#include "gbxfakes.h"

static void TestSpans()
{
	CGbxPainter::span_t s[CGbxPainter::MAX_SPANS];

	CHECK_INT( CGbxPainter::Spans( 0, 100, 0, 10, 16, s ), 1 );
	CHECK_INT( s[0].pos, 0 ); CHECK_INT( s[0].size, 100 );
	CHECK_INT( s[0].tex0, 0 ); CHECK_INT( s[0].tex1, 10 );
	CHECK_INT( s[0].clip0, 0 ); CHECK_INT( s[0].clip1, 100 );

	// half a texel in: drawn from whole texels, 5 pixels further out, and clipped
	CHECK_INT( CGbxPainter::Spans( 0, 100, 0.5f, 10.5f, 16, s ), 1 );
	CHECK_INT( s[0].pos, -5 ); CHECK_INT( s[0].size, 110 );
	CHECK_INT( s[0].tex0, 0 ); CHECK_INT( s[0].tex1, 11 );
	CHECK_INT( s[0].clip0, 0 ); CHECK_INT( s[0].clip1, 100 );

	// wraps at the end of the texture
	CHECK_INT( CGbxPainter::Spans( 0, 160, 8, 24, 16, s ), 2 );
	CHECK_INT( s[0].pos, 0 ); CHECK_INT( s[0].size, 80 ); CHECK_INT( s[0].tex0, 8 ); CHECK_INT( s[0].tex1, 16 );
	CHECK_INT( s[1].pos, 80 ); CHECK_INT( s[1].size, 80 ); CHECK_INT( s[1].tex0, 0 ); CHECK_INT( s[1].tex1, 8 );

	// entirely in the second repetition: moved back into the texture
	CHECK_INT( CGbxPainter::Spans( 0, 448, 128, 192, 128, s ), 1 );
	CHECK_INT( s[0].tex0, 0 ); CHECK_INT( s[0].tex1, 64 ); CHECK_INT( s[0].size, 448 );

	// negative texels wrap to the end of the texture
	CHECK_INT( CGbxPainter::Spans( 0, 80, -4, 4, 16, s ), 2 );
	CHECK_INT( s[0].tex0, 12 ); CHECK_INT( s[0].tex1, 16 ); CHECK_INT( s[0].pos, 0 ); CHECK_INT( s[0].size, 40 );
	CHECK_INT( s[1].tex0, 0 ); CHECK_INT( s[1].tex1, 4 ); CHECK_INT( s[1].pos, 40 );

	CHECK_INT( CGbxPainter::Spans( 0, 100, 10, 0, 16, s ), 1 );
	CHECK_INT( s[0].tex0, 10 ); CHECK_INT( s[0].tex1, 0 ); CHECK_INT( s[0].pos, 0 ); CHECK_INT( s[0].size, 100 );

	// right to left over the end: the piece first on the screen is the far one
	CHECK_INT( CGbxPainter::Spans( 0, 160, 24, 8, 16, s ), 2 );
	CHECK_INT( s[0].pos, 80 ); CHECK_INT( s[0].tex0, 16 ); CHECK_INT( s[0].tex1, 8 );
	CHECK_INT( s[1].pos, 0 ); CHECK_INT( s[1].tex0, 8 ); CHECK_INT( s[1].tex1, 0 );

	int n = CGbxPainter::Spans( 3.3f, 517.9f, 5.37f, 130.81f, 16, s );
	CHECK_INT( n, 9 );
	for( int i = 1; i < n; i++ )
		CHECK_INT( s[i].clip0, s[i - 1].clip1 );
	CHECK_INT( s[0].clip0, 3 );
	CHECK_INT( s[n - 1].clip1, 518 );

	// no length in texels: one texel stretched
	CHECK_INT( CGbxPainter::Spans( 10, 20, 3, 3, 16, s ), 1 );
	CHECK_INT( s[0].tex0, 3 ); CHECK_INT( s[0].tex1, 4 ); CHECK_INT( s[0].pos, 10 ); CHECK_INT( s[0].size, 10 );

	CHECK_INT( CGbxPainter::Spans( 10, 10, 0, 8, 16, s ), 0 );
	CHECK_INT( CGbxPainter::Spans( 0, 10, 0, 8, 0, s ), 0 );

	CHECK_INT( CGbxPainter::Spans( 0, 100, 0, 100000, 2, s ), CGbxPainter::MAX_SPANS );
}

static void TestPainter()
{
	CRecorder device;
	CGbxPainter painter;
	const float white[4] = { 1, 1, 1, 1 };

	// the 512 x 448 screen drawn at 100 50, twice as large
	painter.Begin( &device, 100, 50, 1024, 896, 512, 448 );

	const float rect[4] = { 10, 20, 110, 70 }, texels[4] = { 0, 0, 32, 16 };

	painter.Image( 7, 64, 64, rect, texels, white, GBX_BLEND_ALPHA );
	CHECK_INT( device.m_Draws.Count(), 1 );
	CHECK_INT( device.m_Draws[0].x, 120 ); CHECK_INT( device.m_Draws[0].y, 90 );
	CHECK_INT( device.m_Draws[0].w, 200 ); CHECK_INT( device.m_Draws[0].h, 100 );
	CHECK_INT( device.m_Draws[0].texels[2], 32 ); CHECK_INT( device.m_Draws[0].texels[3], 16 );
	// whole texels: only the screen's clip
	CHECK_INT( device.m_Draws[0].clip[0], 100 ); CHECK_INT( device.m_Draws[0].clip[2], 1024 );

	// reversed rectangle: same place, texels mirrored
	const float backwards[4] = { 110, 70, 10, 20 };

	painter.Image( 7, 64, 64, backwards, texels, white, GBX_BLEND_ADD );
	CHECK_INT( device.m_Draws.Count(), 2 );
	CHECK_INT( device.m_Draws[1].x, 120 ); CHECK_INT( device.m_Draws[1].w, 200 );
	CHECK_INT( device.m_Draws[1].texels[0], 32 ); CHECK_INT( device.m_Draws[1].texels[2], 0 );
	CHECK_INT( device.m_Draws[1].texels[1], 16 ); CHECK_INT( device.m_Draws[1].texels[3], 0 );
	CHECK( device.m_Draws[1].blend == GBX_BLEND_ADD );

	// empty, off-screen, transparent or without an image: not drawn
	const float nowhere[4] = { 0, 0, 0, 0 }, outside[4] = { 600, 0, 700, 100 }, clear[4] = { 1, 1, 1, 0 };

	painter.Image( 7, 64, 64, nowhere, texels, white, GBX_BLEND_ALPHA );
	painter.Image( 7, 64, 64, outside, texels, white, GBX_BLEND_ALPHA );
	painter.Image( 7, 64, 64, rect, texels, clear, GBX_BLEND_ALPHA );
	painter.Image( 0, 64, 64, rect, texels, white, GBX_BLEND_ALPHA );
	CHECK_INT( device.m_Draws.Count(), 2 );

	const float strip[4] = { 0, 0, 64, 64 }, moved[4] = { 0, 0.4f, 64, 64.4f };

	painter.Image( 7, 64, 64, strip, moved, white, GBX_BLEND_ALPHA );
	CHECK_INT( device.m_Draws.Count(), 4 ); // the last 0.4 texels wrap to the top of the texture
	CHECK_INT( device.m_Draws[2].texels[1], 0 ); CHECK_INT( device.m_Draws[2].texels[3], 64 );
	CHECK_INT( device.m_Draws[2].y, 50 - 1 ); CHECK_INT( device.m_Draws[2].h, 128 ); // 0.4 texels are 0.8 pixels here
	CHECK_INT( device.m_Draws[2].clip[1], 50 ); CHECK_INT( device.m_Draws[2].clip[3], 127 );
	CHECK_INT( device.m_Draws[3].texels[1], 0 ); CHECK_INT( device.m_Draws[3].texels[3], 1 );
	CHECK_INT( device.m_Draws[3].y, 177 ); CHECK_INT( device.m_Draws[3].h, 2 );
	CHECK_INT( device.m_Draws[3].clip[1], 177 ); CHECK_INT( device.m_Draws[3].clip[3], 1 );

	// clipped to the script's screen
	const float wide[4] = { -12, 5, 600, 105 };

	painter.Image( 7, 64, 64, wide, texels, white, GBX_BLEND_ALPHA );
	CHECK_INT( device.m_Draws[4].clip[0], 100 ); CHECK_INT( device.m_Draws[4].clip[2], 1024 );

	const float half[4] = { 0, 0, 256, 448 }, red[4] = { 1, 0, 0, 0.5f };

	painter.Fill( half, red );
	CHECK( device.m_Draws[5].fill );
	CHECK_INT( device.m_Draws[5].x, 100 ); CHECK_INT( device.m_Draws[5].w, 512 ); CHECK_INT( device.m_Draws[5].h, 896 );
	CHECK_INT( device.m_Draws[5].rgba[0], 255 ); CHECK_INT( device.m_Draws[5].rgba[3], 128 );
	painter.End();
}

static void TestTurnCorner()
{
	// counter-clockwise with y down: right turns to up
	float x, y;

	GbxTurnCorner( 0.0f, 1.0f, 1.0f, 0.0f, x, y );
	CHECK_NEAR( x, 0 ); CHECK_NEAR( y, -1 );
	GbxTurnCorner( 0.0f, 1.0f, 0.0f, -1.0f, x, y ); // and up to left
	CHECK_NEAR( x, -1 ); CHECK_NEAR( y, 0 );
	GbxTurnCorner( 0.6f, -0.8f, 0.6f * 3.0f + 0.8f * 4.0f, -0.8f * 3.0f + 0.6f * 4.0f, x, y ); // and back
	CHECK_NEAR( x, 3 ); CHECK_NEAR( y, 4 );
}

int main( void )
{
	static const test_t s_Tests[] = { TestSpans, TestPainter, TestTurnCorner };

	return RunTests( s_Tests );
}
