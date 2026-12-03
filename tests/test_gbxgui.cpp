/*
test_gbxgui.cpp - tests for the Gearbox GUI runtime and its drawing (gbxgui/GbxGui)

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

static const char *kTestScript =
	"GUI_VARIABLE_FLOAT NAME anim MIN_VALUE 0 MAX_VALUE 1 LERP_TIME 2 LOOP TRUE RUNNING TRUE END\n"
	"GUI_VARIABLE_FLOAT NAME once MIN_VALUE 0 MAX_VALUE 1 LERP_TIME 1 LOOP FALSE RUNNING FALSE END\n"
	"GUI_VARIABLE_FLOAT NAME pick MIN_VALUE -1 MAX_VALUE 5 INITIAL_VALUE -1 END\n"
	"GUI_VARIABLE_FLOAT NAME slot MIN_VALUE 0 MAX_VALUE 9 INITIAL_VALUE 2 END\n"
	"GUI_VARIABLE_STRING NAME Info VALUE \"\\X_BUTTON Go\" END\n"
	"GUI_VARIABLE_FLOAT NAME anim MIN_VALUE 5 MAX_VALUE 6 END\n"
	"GUI_SCREEN\n"
	"	NAME First\n"
	"	FADE_IN_TIME 0.5\n"
	"	FADE_OUT_TIME 0.25\n"
	"	TEXTURE Back.psi\n"
	"	TEXTURE_RECT 0 0 512 448\n"
	"	GUI_GENERIC\n"
	"		NAME First_A\n"
	"		Z_PLANE 10\n"
	"		GUI_CAPTION TEXT \"Ab\" SCALE 2.0 1.5 COLORS 1.0 0.5 0.0 1.0 0.5 0.5 0.5 0.75 END\n"
	"		SCREEN_RECT 60 160 150 245\n"
	"	END\n"
	"	GUI_GENERIC\n"
	"		NAME Slide\n"
	"		Z_PLANE 5\n"
	"		TEXTURE glow.psi\n"
	"		BLEND_FUNC GL_ONE GL_ONE\n"
	"		TEXTURE_RECT 0 0 64 64\n"
	"		GUI_DEPENDENCY\n"
	"			NAME anim\n"
	"			STATE_SELECTION_LINEAR TRUE\n"
	"			GUI_ELEMENT_STATE DEPENDS_VALUE 1.0 SCREEN_RECT 400 0 500 100 COLOR_MODULATE 1 1 1 END\n"
	"			GUI_ELEMENT_STATE DEPENDS_VALUE 0.0 SCREEN_RECT 0 0 100 100 COLOR_MODULATE 1 1 1 END\n"
	"			GUI_ELEMENT_STATE DEPENDS_VALUE 0.5 SCREEN_RECT 200 0 300 100 COLOR_MODULATE 0.5 0.5 0.5 END\n"
	"		END\n"
	"	END\n"
	"	GUI_GENERIC\n"
	"		NAME Cursor\n"
	"		Z_PLANE 2\n"
	"		TEXTURE dot.psi\n"
	"		GUI_DEPENDENCY\n"
	"			NAME pick\n"
	"			STATE_SELECTION_LINEAR FALSE\n"
	"			GUI_ELEMENT_STATE DEPENDS_VALUE 0.0 SCREEN_RECT 10 10 20 20 END\n"
	"			GUI_ELEMENT_STATE DEPENDS_VALUE 2.0 SCREEN_RECT 30 30 40 40 TEXTURE other.psi END\n"
	"		END\n"
	"	END\n"
	"	GUI_GENERIC\n"
	"		NAME Words\n"
	"		Z_PLANE 10\n"
	"		SCREEN_RECT 100 300 0 0\n"
	"		GUI_DEPENDENCY\n"
	"			NAME pick\n"
	"			STATE_SELECTION_LINEAR FALSE\n"
	"			GUI_ELEMENT_STATE DEPENDS_VALUE -1.0 SCREEN_RECT -2000 300 0 0 END\n"
	"			GUI_ELEMENT_STATE DEPENDS_VALUE 3.0\n"
	"				SCREEN_RECT 100 300 0 0\n"
	"				GUI_CAPTION TEXT \"AA AA AA\\nA\" WRAP 150 END\n"
	"			END\n"
	"			GUI_ELEMENT_STATE DEPENDS_VALUE 4.0\n"
	"				SCREEN_RECT 100 300 0 0\n"
	"				GUI_CAPTION TEXT \"%s\" PARAMS Info END END\n"
	"			END\n"
	"		END\n"
	"	END\n"
	"	GUI_GENERIC\n"
	"		NAME Lost\n"
	"		Z_PLANE 1\n"
	"		SCREEN_RECT 0 0 10 10\n"
	"		TEXTURE missing.psi\n"
	"		BLEND_FUNC GL_ZERO GL_ONE\n"
	"		GUI_DEPENDENCY NAME nobody STATE_SELECTION_LINEAR FALSE GUI_ELEMENT_STATE DEPENDS_VALUE 0.0 END END\n"
	"	END\n"
	"END\n"
	"GUI_SCREEN\n"
	"	NAME Second\n"
	"	FADE_IN_TIME 0.5\n"
	"	GUI_GENERIC NAME Second_A Z_PLANE 1 SCREEN_RECT 0 0 64 64 TEXTURE dot.psi END\n"
	"	GUI_GENERIC\n"
	"		NAME Numbers\n"
	"		Z_PLANE 1\n"
	"		GUI_CAPTION TEXT \"Slot %.0f of %3.0f%%, %s and %s\" PARAMS slot slot Info nobody END END\n"
	"	END\n"
	"END\n";

static const char *kTestGlyphs =
	"# name texture left top right bottom\n"
	"X_BUTTON buttons.psi 10 20 28 38\n"
	"n_BUTTON buttons.psi 0 0 10 10 # a name that starts like a line break\n";

static void LoadTestGui( CTestHost &host, CGbxGui &gui )
{
	host.AddFile( "gui/test.txt", kTestScript );
	host.AddFile( "gui/fonts/alphafont.dat", kTestFont );
	host.AddFile( "gui/glyphs.txt", kTestGlyphs );
	CHECK( gui.Load( &host, "gui/test.txt" ));
}

static void TestModel()
{
	CTestHost host;
	CGbxGui gui;
	gbx_visual_t v;
	char path[128];

	LoadTestGui( host, gui );

	CHECK_INT( gui.NumScreens(), 2 );
	CHECK_INT( gui.NumElements(), 7 );
	CHECK_INT( gui.NumVariables(), 5 );
	CHECK_STR( gui.ScreenName( 1 ), "Second" );
	CHECK_INT( gui.ScreenFirstElement( 1 ), 5 );
	CHECK_INT( gui.ScreenNumElements( 0 ), 5 );
	CHECK_INT( gui.FindElement( "Slide" ), 1 );
	CHECK_INT( gui.ElementScreen( gui.FindElement( "Second_A" )), 1 );
	CHECK_INT( gui.FindElement( "slide" ), CGbxGui::NONE );
	CHECK_INT( gui.FindScreen( "Second" ), 1 );

	CHECK( host.Reported( "variable anim is defined again" ));
	CHECK( host.Reported( "GUI_DEPENDENCY on nobody" ));
	CHECK( host.Reported( "BLEND_FUNC GL_ZERO GL_ONE is not one this code knows" ));
	CHECK_INT( host.m_iErrors, 0 );

	int anim = gui.FindVariable( "anim" ), pick = gui.FindVariable( "pick" ), info = gui.FindVariable( "Info" );

	CHECK_NEAR( gui.GetFloat( anim ), 0 );
	CHECK_NEAR( gui.GetFloat( pick ), -1 ); // INITIAL_VALUE
	CHECK( gui.IsString( info ) && !gui.IsString( pick ));
	CHECK_STR( gui.GetString( info ), "\\X_BUTTON Go" );
	gui.SetFloat( pick, 99 );
	CHECK_NEAR( gui.GetFloat( pick ), 5 ); // MAX_VALUE
	gui.SetFloat( pick, -99 );
	CHECK_NEAR( gui.GetFloat( pick ), -1 );
	gui.SetString( pick, "3" );
	CHECK_NEAR( gui.GetFloat( pick ), 3 );
	gui.SetString( info, "12" );
	CHECK_NEAR( gui.GetFloat( info ), 12 );
	CHECK_NEAR( gui.GetFloat( CGbxGui::NONE ), 0 );
	CHECK_STR( gui.GetString( 12345 ), "" );

	gui.ResolveElement( gui.FindElement( "First_A" ), v );
	CHECK_NEAR( v.z, 10 );
	CHECK( v.hasScreenRect && !v.hasTextureRect );
	CHECK_NEAR( v.screenRect[0], 60 ); CHECK_NEAR( v.screenRect[3], 245 );
	CHECK( v.texture == CGbxGui::NONE && v.caption != CGbxGui::NONE );
	CHECK_NEAR( v.captionScale[0], 2 ); CHECK_NEAR( v.captionScale[1], 1.5 );
	CHECK_NEAR( v.captionColors[1], 0.5 ); CHECK_NEAR( v.captionColors[7], 0.75 );
	CHECK_NEAR( v.color[3], 1 );

	// linear: interpolated between the nearest states, whatever their order in the script
	int slide = gui.FindElement( "Slide" );

	gui.SetFloat( anim, 0 );
	gui.ResolveElement( slide, v );
	CHECK_NEAR( v.screenRect[0], 0 ); CHECK_NEAR( v.screenRect[2], 100 ); CHECK_NEAR( v.color[0], 1 );
	CHECK( v.blend == GBX_BLEND_ADD && v.hasTextureRect );
	gui.SetFloat( anim, 0.25f );
	gui.ResolveElement( slide, v );
	CHECK_NEAR( v.screenRect[0], 100 ); CHECK_NEAR( v.screenRect[2], 200 ); CHECK_NEAR( v.color[0], 0.75 );
	gui.SetFloat( anim, 0.5f );
	gui.ResolveElement( slide, v );
	CHECK_NEAR( v.screenRect[0], 200 ); CHECK_NEAR( v.color[0], 0.5 );
	gui.SetFloat( anim, 0.75f );
	gui.ResolveElement( slide, v );
	CHECK_NEAR( v.screenRect[0], 300 ); CHECK_NEAR( v.color[0], 0.75 );
	gui.SetFloat( anim, 1 );
	gui.ResolveElement( slide, v );
	CHECK_NEAR( v.screenRect[0], 400 ); CHECK_NEAR( v.screenRect[1], 0 );

	// stepped: the highest state reached, the first one below it; what it lacks
	// (TEXTURE here) comes from the next state up
	int cursor = gui.FindElement( "Cursor" );
	const CGbxDocument &doc = gui.Document();

	CHECK_STR( doc.ArgString( gui.ElementNode( cursor ), 0 ), "" );
	gui.SetFloat( pick, -1 );
	gui.ResolveElement( cursor, v );
	CHECK( v.hasScreenRect );
	CHECK_NEAR( v.screenRect[0], 10 );
	gui.SetFloat( pick, 0 );
	gui.ResolveElement( cursor, v );
	CHECK_NEAR( v.screenRect[0], 10 );
	CHECK_STR( doc.ArgString( v.texture, 0 ), "other.psi" );
	gui.SetFloat( pick, 1.9f );
	gui.ResolveElement( cursor, v );
	CHECK_NEAR( v.screenRect[0], 10 );
	gui.SetFloat( pick, 2 );
	gui.ResolveElement( cursor, v );
	CHECK_NEAR( v.screenRect[0], 30 );
	CHECK_STR( doc.ArgString( v.texture, 0 ), "other.psi" );
	gui.SetFloat( pick, 5 );
	gui.ResolveElement( cursor, v );
	CHECK_NEAR( v.screenRect[0], 30 );

	gui.ResolveElement( gui.FindElement( "Lost" ), v );
	CHECK( v.blend == GBX_BLEND_ALPHA );

	gui.ResolveScreen( 0, v );
	CHECK_NEAR( v.screenRect[2], 512 ); CHECK_NEAR( v.screenRect[3], 448 );
	CHECK_STR( doc.ArgString( v.texture, 0 ), "Back.psi" );
	gui.ResolveScreen( 1, v );
	CHECK( v.texture == CGbxGui::NONE );

	// printf formats; an undefined variable prints as nothing
	CUtlVector<char> text;

	gui.SetString( info, "\\X_BUTTON Go" );
	gui.FormatCaption( doc.FindChild( gui.ElementNode( gui.FindElement( "Numbers" )), "GUI_CAPTION" ), text );
	CHECK_STR( text.Base(), "Slot 2 of   2%, \\X_BUTTON Go and " );
	gui.FormatCaption( doc.FindChild( gui.ElementNode( gui.FindElement( "First_A" )), "GUI_CAPTION" ), text );
	CHECK_STR( text.Base(), "Ab" );

	gui.AssetPath( "HL.psi", ".png", path, sizeof( path ));
	CHECK_STR( path, "gui/HL.png" );
	gui.AssetPath( "gui/frontend/i_box.png", ".png", path, sizeof( path ));
	CHECK_STR( path, "gui/frontend/i_box.png" );
	gui.AssetPath( "gui\\fonts\\Conduit-20", ".dat", path, sizeof( path ));
	CHECK_STR( path, "gui/fonts/Conduit-20.dat" );
	gui.AssetPath( "select.vag", NULL, path, sizeof( path ));
	CHECK_STR( path, "gui/select.vag" );
}

static void TestTime()
{
	CTestHost host;
	CGbxGui gui;

	LoadTestGui( host, gui );

	int anim = gui.FindVariable( "anim" ), once = gui.FindVariable( "once" );
	double now = 100.0;

	// LERP_TIME 2: half way after a second
	gui.Frame( now );
	for( int i = 0; i < 20; i++ )
		gui.Frame( now += 0.05 );
	CHECK_NEAR( gui.GetFloat( anim ), 0.5 );
	CHECK_NEAR( gui.GetFloat( once ), 0 ); // not RUNNING
	for( int i = 0; i < 25; i++ )
		gui.Frame( now += 0.05 );
	CHECK_NEAR( gui.GetFloat( anim ), 14.0 / 120.0 ); // restarts from 0 in the frame that finds it past the end

	gui.SetRunning( once, true );
	for( int i = 0; i < 30; i++ )
		gui.Frame( now += 0.05 );
	CHECK_NEAR( gui.GetFloat( once ), 1 );
	gui.Rewind( once );
	CHECK_NEAR( gui.GetFloat( once ), 0 );
	gui.SetRunning( once, false );

	// a long stall counts as one 0.1 s frame
	float before = gui.GetFloat( anim );
	gui.Frame( now += 60.0 );
	CHECK_NEAR( gui.GetFloat( anim ) - before, 0.05 );

	CHECK_INT( gui.Screen(), CGbxGui::NONE );
	gui.SetFocus( gui.FindElement( "First_A" ));
	CHECK_INT( gui.Screen(), 0 );
	CHECK_INT( gui.Focus(), 0 );
	CHECK_NEAR( gui.Fade(), 0 );
	for( int i = 0; i < 5; i++ )
		gui.Frame( now += 0.05 );
	CHECK_NEAR( gui.Fade(), 0.5 );
	for( int i = 0; i < 6; i++ )
		gui.Frame( now += 0.05 );
	CHECK_NEAR( gui.Fade(), 1 );

	// same screen: no fade
	gui.SetFocus( gui.FindElement( "Slide" ));
	CHECK_INT( gui.Focus(), 1 );
	CHECK_NEAR( gui.Fade(), 1 );

	// another screen: the focus moves after FADE_OUT_TIME
	int second = gui.FindElement( "Second_A" );

	gui.SetFocus( second );
	CHECK_INT( gui.Screen(), 0 );
	CHECK_INT( gui.Focus(), 1 );
	for( int i = 0; i < 3; i++ )
		gui.Frame( now += 0.05 );
	CHECK_INT( gui.Screen(), 0 );
	CHECK_NEAR( gui.Fade(), 0.4 );
	for( int i = 0; i < 3; i++ )
		gui.Frame( now += 0.05 );
	CHECK_INT( gui.Screen(), 1 );
	CHECK_INT( gui.Focus(), second );
	for( int i = 0; i < 11; i++ )
		gui.Frame( now += 0.05 );
	CHECK_NEAR( gui.Fade(), 1 );

	// that was the run's one fade: switching back is immediate and keeps the fade as it is
	gui.SetFocus( 0 );
	CHECK_INT( gui.Screen(), 0 );
	CHECK_NEAR( gui.Fade(), 1 );
	gui.SetFocus( second, true );
	CHECK_INT( gui.Screen(), 1 );
	CHECK_NEAR( gui.Fade(), 1 );

	gui.SetFocus( CGbxGui::NONE );
	CHECK_INT( gui.Focus(), CGbxGui::NONE );
	CHECK_INT( gui.Screen(), 1 );
}

static void TestDrawing()
{
	CTestHost host;
	CGbxGui gui;
	CRecorder device;

	LoadTestGui( host, gui );
	device.SetSize( "gui/Back.png", 512, 512 );
	device.SetSize( "gui/fonts/alphafont.png", 256, 256 );
	device.SetSize( "gui/buttons.png", 128, 128 );

	int pick = gui.FindVariable( "pick" ), anim = gui.FindVariable( "anim" );

	// no focus, no screen
	gui.Refresh();
	gui.Draw( &device, 0, 0, 1024, 896 );
	CHECK_INT( device.m_Draws.Count(), 0 );

	gui.SetFocus( gui.FindElement( "Slide" ), true );

	// the captions fade in when a GUI opens
	gui.Frame( 0.0 );
	for( int i = 1; i <= 6; i++ )
		gui.Frame( i * 0.1 );

	gui.SetFloat( pick, 2 );
	gui.SetFloat( anim, 0.25f );
	gui.Refresh();
	gui.Draw( &device, 0, 0, 1024, 896 );

	int back = device.Handle( "gui/Back.png" ), glow = device.Handle( "gui/glow.png" );
	int other = device.Handle( "gui/other.png" ), font = device.Handle( "gui/fonts/alphafont.png" );

	CHECK( back && glow && other && font );
	CHECK( !device.Handle( "gui/dot.png" )); // replaced by the state's texture before it was needed
	CHECK( host.Reported( "cannot load the texture missing.psi (looked for gui/missing.png)" ));
	CHECK_INT( device.m_Draws[0].image, back );
	CHECK_INT( device.m_Draws[0].w, 1024 ); CHECK_INT( device.m_Draws[0].h, 896 );
	CHECK_INT( device.m_Draws[0].texels[2], 512 ); CHECK_INT( device.m_Draws[0].texels[3], 448 );

	// by Z_PLANE: the cursor (2), the glow (5), the caption (10)
	CHECK_INT( device.m_Draws[1].image, other );
	CHECK_INT( device.m_Draws[1].x, 60 ); CHECK_INT( device.m_Draws[1].w, 20 );
	CHECK_INT( device.m_Draws[2].image, glow );
	CHECK_INT( device.m_Draws[2].x, 200 ); CHECK_INT( device.m_Draws[2].w, 200 );
	CHECK( device.m_Draws[2].blend == GBX_BLEND_ADD );
	CHECK_INT( device.m_Draws[2].rgba[0], 191 ); // COLOR_MODULATE half way to 0.5
	CHECK_INT( device.m_Draws[3].image, font );

	// "Ab" at 60 160, SCALE 2 1.5, on a screen twice as large
	CHECK_INT( device.Count( font ), 2 );
	const draw_t &A = device.Nth( font, 0 ), &b = device.Nth( font, 1 );

	CHECK_INT( A.x, 120 ); CHECK_INT( A.y, 320 ); CHECK_INT( A.w, 32 ); CHECK_INT( A.h, 60 );
	CHECK_INT( A.texels[0], 0 ); CHECK_INT( A.texels[2], 8 ); CHECK_INT( A.texels[3], 20 );
	CHECK_INT( b.x, 152 ); CHECK_INT( b.w, 24 ); CHECK_INT( b.texels[0], 8 ); CHECK_INT( b.texels[2], 14 );
	// not focused: the second of the COLORS
	CHECK_INT( A.rgba[0], 128 ); CHECK_INT( A.rgba[3], 191 );
	// clipped half a texel inside, so the neighbouring glyphs on the sheet don't show
	CHECK_INT( A.clip[0], 122 ); CHECK_INT( A.clip[1], 322 ); CHECK_INT( A.clip[2], 28 ); CHECK_INT( A.clip[3], 57 );

	// focused: the first of the COLORS
	device.m_Draws.RemoveAll();
	gui.SetFocus( gui.FindElement( "First_A" ));
	gui.Refresh();
	gui.Draw( &device, 0, 0, 1024, 896 );
	CHECK_INT( device.Nth( font, 0 ).rgba[0], 255 ); CHECK_INT( device.Nth( font, 0 ).rgba[1], 128 );
	CHECK_INT( device.Nth( font, 0 ).rgba[2], 0 ); CHECK_INT( device.Nth( font, 0 ).rgba[3], 255 );

	// "AA AA AA\nA" from 100 with WRAP 150: breaks between words and at \n
	device.m_Draws.RemoveAll();
	gui.SetFloat( pick, 3 );
	gui.Refresh();
	gui.Draw( &device, 0, 0, 512, 448 );
	CHECK_INT( device.Count( font ), 2 + 7 );
	CHECK_INT( device.Nth( font, 2 ).x, 100 ); CHECK_INT( device.Nth( font, 2 ).y, 300 );
	CHECK_INT( device.Nth( font, 3 ).x, 108 );
	CHECK_INT( device.Nth( font, 4 ).x, 120 ); CHECK_INT( device.Nth( font, 4 ).y, 300 ); // 100 + 8 + 8 + 4, ends at 136
	CHECK_INT( device.Nth( font, 6 ).x, 100 ); CHECK_INT( device.Nth( font, 6 ).y, 320 ); // would end at 156
	CHECK_INT( device.Nth( font, 8 ).x, 100 ); CHECK_INT( device.Nth( font, 8 ).y, 340 );
	CHECK_INT( device.Nth( font, 8 ).rgba[0], 255 ); // no COLORS: white

	// "\X_BUTTON Go": a glyph from buttons.psi, then the text
	device.m_Draws.RemoveAll();
	gui.SetFloat( pick, 4 );
	gui.Refresh();
	gui.Draw( &device, 0, 0, 512, 448 );

	int buttons = device.Handle( "gui/buttons.png" );

	CHECK_INT( device.Count( buttons ), 1 );
	const draw_t &button = device.Nth( buttons, 0 );

	CHECK_INT( button.x, 100 ); CHECK_INT( button.w, 18 ); CHECK_INT( button.h, 18 );
	CHECK_INT( button.y, 301 ); // centred in the 20 high line
	CHECK_INT( button.texels[0], 10 ); CHECK_INT( button.texels[1], 20 ); CHECK_INT( button.texels[2], 28 ); CHECK_INT( button.texels[3], 38 );
	CHECK_INT( button.rgba[0], 255 ); CHECK_INT( button.rgba[1], 255 );
	CHECK_INT( device.Count( font ), 2 + 2 );
	CHECK_INT( device.Nth( font, 2 ).x, 100 + 18 + 4 ); // G, after the glyph and a blank
	CHECK_INT( device.Nth( font, 2 ).texels[0], 30 );

	// fading: captions take it as alpha, nothing else changes
	device.m_Draws.RemoveAll();
	gui.SetFocus( CGbxGui::NONE );
	gui.SetFocus( gui.FindElement( "Second_A" ), true );
	gui.SetFocus( 0 ); // the run's one fade: Second has no FADE_OUT_TIME, First comes in over half a second
	gui.Frame( 0.7 );
	gui.Refresh();
	gui.Draw( &device, 0, 0, 512, 448 );
	CHECK_NEAR( gui.Fade(), 0.1667 ); // the fade out of no time takes one of the six ticks
	CHECK_INT( device.Nth( back, 0 ).rgba[3], 255 );
	CHECK_INT( device.Nth( font, 0 ).rgba[3], 43 );

	int fills = 0;

	for( int i = 0; i < device.m_Draws.Count(); i++ )
		fills += device.m_Draws[i].fill;
	CHECK_INT( fills, 0 );

	int loads = device.m_iLoads;

	gui.Refresh();
	gui.Draw( &device, 0, 0, 512, 448 );
	CHECK_INT( device.m_iLoads, loads );
	gui.ForgetImages();
	gui.Refresh();
	gui.Draw( &device, 0, 0, 512, 448 );
	CHECK( device.m_iLoads > loads );
}

static const char *kFadeScript =
	"GUI_SCREEN NAME Plain FADE_IN_TIME 0.5 FADE_OUT_TIME 0.25 TEXTURE Back.psi GUI_GENERIC NAME P Z_PLANE 1 END END\n"
	"GUI_SCREEN NAME Same FADE_IN_TIME 0.5 FADE_OUT_TIME 0.25 TEXTURE Back.psi GUI_GENERIC NAME S Z_PLANE 1 END END\n"
	"GUI_SCREEN NAME Other FADE_IN_TIME 0.5 FADE_OUT_TIME 0.25 TEXTURE other.psi GUI_GENERIC NAME O Z_PLANE 1 END END\n";

static void TestFades()
{
	CTestHost host;
	CGbxGui gui, later;
	bool fadeLeft = true;

	host.AddFile( "gui/fade.txt", kFadeScript );
	gui.ShareFade( &fadeLeft );
	later.ShareFade( &fadeLeft );
	CHECK( gui.Load( &host, "gui/fade.txt" ));
	CHECK( later.Load( &host, "gui/fade.txt" ));

	gui.SetFocus( gui.FindElement( "P" ), true );
	gui.SetFocus( gui.FindElement( "S" ));
	CHECK_INT( gui.Screen(), 1 ); // the same background: at once
	CHECK( fadeLeft );

	gui.SetFocus( gui.FindElement( "O" ));
	CHECK_INT( gui.Screen(), 1 ); // fading out
	CHECK( !fadeLeft );

	later.SetFocus( later.FindElement( "P" ), true );
	later.SetFocus( later.FindElement( "O" ));
	CHECK_INT( later.Screen(), 2 ); // the other GUI had the fade
}

static const char *kPointerScript =
	"GUI_FLAGS USE_CURSOR USE_INPUT BLOCK_CURSOR BLOCK_INPUT DYNAMIC END\n"
	"GUI_CURSOR\n"
	"	MATERIAL_INFO MATERIAL frontend TEXTURE gui/frontend/cursor.png TEXTURE_RECT 0 0 32 32 COLOR 255 255 255 255 END\n"
	"	HOTSPOT 2 3\n"
	"	SIZE 32 32\n"
	"END\n"
	"ON_CLOSE GUI_COMMAND GUI_ACTION_SET_VARIABLE closed 1 END\n"
	"GUI_VARIABLE_FLOAT NAME CURRENT_ELEMENT_STATE INITIAL_VALUE 0 MIN_VALUE 0 MAX_VALUE 4 END\n"
	"GUI_VARIABLE_STRING NAME THIS_GENERIC VALUE \"\" END\n"
	"GUI_VARIABLE_FLOAT NAME hilite INITIAL_VALUE 0 MIN_VALUE 0 MAX_VALUE 1 END\n"
	"GUI_VARIABLE_FLOAT NAME clicks INITIAL_VALUE 0 MIN_VALUE 0 MAX_VALUE 100000 END\n"
	"GUI_VARIABLE_FLOAT NAME seen INITIAL_VALUE 0 MIN_VALUE 0 MAX_VALUE 9 END\n"
	"GUI_VARIABLE_FLOAT NAME CB_STATE INITIAL_VALUE 0 MIN_VALUE 0 MAX_VALUE 5 END\n"
	"GUI_VARIABLE_FLOAT NAME check_a INITIAL_VALUE 1 MIN_VALUE 0 MAX_VALUE 1 END\n"
	"GUI_VARIABLE_FLOAT NAME check_b INITIAL_VALUE 0 MIN_VALUE 0 MAX_VALUE 1 END\n"
	"GUI_VARIABLE_FLOAT NAME closed INITIAL_VALUE 0 MIN_VALUE 0 MAX_VALUE 1 END\n"
	"GUI_VARIABLE_FLOAT NAME there INITIAL_VALUE 0 MIN_VALUE 0 MAX_VALUE 1 END\n"
	"GUI_VARIABLE_FLOAT NAME where INITIAL_VALUE 0 MIN_VALUE 0 MAX_VALUE 3 END\n"
	"GUI_VARIABLE_FLOAT NAME dice INITIAL_VALUE 0 MIN_VALUE 3 MAX_VALUE 8 END\n"
	"GUI_VARIABLE_FLOAT NAME stuck INITIAL_VALUE 4 END\n"
	"GUI_VARIABLE_INTEGER NAME whole INITIAL_VALUE 0 MIN_VALUE 0 MAX_VALUE 10 END\n"
	"GUI_VARIABLE_STRING NAME word VALUE \"ab\" END\n"
	"GUI_VARIABLE_STRING NAME which VALUE \"Tick\" END\n"
	"GUI_VARIABLE_TEXTURE NAME pic TEXTURE gui/frontend/one.png END\n"
	"GUI_ACTION\n"
	"	NAME UpdateCheckState\n"
	"	GUI_COMMAND GUI_ACTION_SET_VARIABLE CB_STATE 0 END\n"
	"	GUI_COMMAND EQUALS $param0 1 GUI_ACTION_ADD_VARIABLE CB_STATE 3 END\n"
	"	GUI_COMMAND EQUALS CURRENT_ELEMENT_STATE 3 GUI_ACTION_ADD_VARIABLE CB_STATE 1 END\n"
	"	GUI_COMMAND EQUALS CURRENT_ELEMENT_STATE 2 GUI_ACTION_ADD_VARIABLE CB_STATE 2 END\n"
	"END\n"
	"GUI_ACTION NAME Tick GUI_COMMAND GUI_ACTION_ADD_VARIABLE clicks 1000 END END\n"
	"GUI_SCREEN\n"
	"	NAME Main\n"
	"	MATERIAL_INFO MATERIAL frontend TEXTURE gui/frontend/back.png COLOR 255 255 255 255 END\n"
	"	GUI_GENERIC\n"
	"		NAME button\n"
	"		SCREEN_RECT_LTWH 100 200 200 40\n"
	"		Z_PLANE 10\n"
	"		GET_HOT GUI_COMMAND GUI_ACTION_SET_VARIABLE hilite 1 END\n"
	"		LOSE_HOT GUI_COMMAND GUI_ACTION_SET_VARIABLE hilite 0 END\n"
	"		ON_RENDER GUI_COMMAND GUI_ACTION_SET_VARIABLE_VARIABLE seen CURRENT_ELEMENT_STATE END\n"
	"		GUI_CAPTION TEXT \"GO ON\" END\n"
	"		GUI_CAPTION_DRAWER FONT gui/fonts/big SCALE 0.5 0.5 MATERIAL frontend COLORS 255 128 0 255 0 128 255 128 JUSTIFY CENTER VERTICAL CENTER TRUNCATE 200 END\n"
	"		GUI_DEPENDENCY\n"
	"			NAME CURRENT_ELEMENT_STATE\n"
	"			STATE_SELECTION_LINEAR FALSE\n"
	"			GUI_ELEMENT_STATE DEPENDS_VALUE 0.0\n"
	"				GUI_CAPTION_DRAWER FONT gui/fonts/big SCALE 0.5 0.5 MATERIAL frontend COLORS 255 128 0 255 0 128 255 128 JUSTIFY CENTER VERTICAL CENTER TRUNCATE 200 END\n"
	"			END\n"
	"			GUI_ELEMENT_STATE DEPENDS_VALUE 2.0\n"
	"				GUI_CAPTION_DRAWER FONT gui/fonts/big SCALE 0.5 0.5 COLORS 0 0 0 255 0 0 0 255 END\n"
	"			END\n"
	"			GUI_ELEMENT_STATE DEPENDS_VALUE 3.0\n"
	"				GUI_CAPTION_DRAWER FONT gui/fonts/big SCALE 0.5 0.5 COLORS 255 255 255 255 255 255 255 255 DROPSHADOW YES JUSTIFY RIGHT VERTICAL BOTTOM TRUNCATE 200 END\n"
	"			END\n"
	"			GUI_ELEMENT_STATE DEPENDS_VALUE 4.0\n"
	"				GUI_CAPTION_DRAWER FONT gui/fonts/big SCALE 0.5 0.5 COLORS 255 128 0 255 0 128 255 128 JUSTIFY CENTER VERTICAL CENTER TRUNCATE 14 END\n"
	"			END\n"
	"		END\n"
	"		GUI_INPUT\n"
	"			CLICK GUI_COMMAND GUI_ACTION_ADD_VARIABLE clicks 1 END\n"
	"			ACCEPT GUI_COMMAND GUI_ACTION_ADD_VARIABLE clicks 10 END\n"
	"		END\n"
	"	END\n"
	"	GUI_GENERIC\n"
	"		NAME under\n"
	"		SCREEN_RECT_LTWH 0 0 640 480\n"
	"		Z_PLANE 1\n"
	"		GUI_INPUT\n"
	"			CLICK GUI_COMMAND GUI_ACTION_ADD_VARIABLE clicks 100 END\n"
	"			RCLICK GUI_COMMAND GUI_ACTION_SET_FOCUS THIS_GENERIC END\n"
	"			MWUP GUI_COMMAND which END\n"
	"			ANY GUI_COMMAND GUI_ACTION_ADD_VARIABLE clicks 10000 END\n"
	"			CANCEL GUI_COMMAND GUI_ACTION_ADD_VARIABLE clicks 7 END\n"
	"		END\n"
	"	END\n"
	"	GUI_GENERIC\n"
	"		NAME twin\n"
	"		SCREEN_RECT_LTWH 0 400 50 50\n"
	"		Z_PLANE 1\n"
	"	END\n"
	"	GUI_GENERIC\n"
	"		NAME shade\n"
	"		STATIC\n"
	"		SCREEN_RECT_LTWH 0 0 640 480\n"
	"		Z_PLANE 20\n"
	"		MATERIAL_INFO MATERIAL solid COLOR 0 0 0 128 END\n"
	"	END\n"
	"	GUI_GENERIC\n"
	"		NAME picture\n"
	"		STATIC\n"
	"		SCREEN_RECT 10 10 74 74\n"
	"		Z_PLANE 5\n"
	"		MATERIAL_INFO MATERIAL spr_additive TEXTURE @pic TEXTURE_RECT_LTWH 8 8 16 16 COLOR 255 255 255 255 ROTATION 90 END\n"
	"		GUI_DEPENDENCY\n"
	"			NAME hilite\n"
	"			STATE_SELECTION_LINEAR TRUE\n"
	"			GUI_ELEMENT_STATE DEPENDS_VALUE 0.0 MATERIAL_INFO COLOR 255 255 255 0 END END\n"
	"			GUI_ELEMENT_STATE DEPENDS_VALUE 1.0 MATERIAL_INFO COLOR 255 255 255 255 END END\n"
	"		END\n"
	"	END\n"
	"	GUI_GENERIC\n"
	"		NAME box\n"
	"		STATIC\n"
	"		SCREEN_RECT_LTWH 300 300 100 50\n"
	"		Z_PLANE 6\n"
	"		COLOR_MODULATE 255 255 255 255\n"
	"		GUI_FRAME\n"
	"			MATERIAL frontend\n"
	"			TEXTURE gui/frontend/box.png\n"
	"			BLOCKSIZE 2 2\n"
	"			TEXTURE_RECT 0 0 32 32 16 16 32 32 32 0 0 32 16 16 32 32 32 32 0 0 16 16 32 32 0 32 32 0 16 16 32 32 16 16 32 32 END\n"
	"			COLORS 0 0 0 255 0 0 0 255 0 0 0 255 0 0 0 255 0 0 0 255 0 0 0 255 0 0 0 255 0 0 0 255 255 0 0 128 END\n"
	"			SCREEN_RECT_LTWH -2 -2 104 54\n"
	"		END\n"
	"	END\n"
	"	GUI_GENERIC\n"
	"		NAME check_a_box\n"
	"		SCREEN_RECT_LTWH 500 100 16 16\n"
	"		Z_PLANE 10\n"
	"		MATERIAL_INFO MATERIAL frontend TEXTURE gui/frontend/chk.png COLOR 255 255 255 255 TEXTURE_RECT_LTWH 32 0 32 32 END\n"
	"		GUI_DEPENDENCY NAME CB_STATE STATE_SELECTION_LINEAR FALSE\n"
	"			GUI_ELEMENT_STATE DEPENDS_VALUE 0.0 MATERIAL_INFO TEXTURE_RECT_LTWH 32 0 32 32 END END\n"
	"			GUI_ELEMENT_STATE DEPENDS_VALUE 1.0 MATERIAL_INFO TEXTURE_RECT_LTWH 32 32 32 32 END END\n"
	"			GUI_ELEMENT_STATE DEPENDS_VALUE 2.0 MATERIAL_INFO TEXTURE_RECT_LTWH 96 0 32 32 END END\n"
	"			GUI_ELEMENT_STATE DEPENDS_VALUE 3.0 MATERIAL_INFO TEXTURE_RECT_LTWH 0 0 32 32 END END\n"
	"			GUI_ELEMENT_STATE DEPENDS_VALUE 4.0 MATERIAL_INFO TEXTURE_RECT_LTWH 0 32 32 32 END END\n"
	"			GUI_ELEMENT_STATE DEPENDS_VALUE 5.0 MATERIAL_INFO TEXTURE_RECT_LTWH 64 0 32 32 END END\n"
	"		END\n"
	"		ON_RENDER GUI_COMMAND UpdateCheckState check_a END\n"
	"		GUI_INPUT CLICK GUI_COMMAND GUI_ACTION_SET_VARIABLE check_a 0 END END\n"
	"	END\n"
	"	GUI_GENERIC\n"
	"		NAME check_b_box\n"
	"		SCREEN_RECT_LTWH 500 130 16 16\n"
	"		Z_PLANE 10\n"
	"		MATERIAL_INFO MATERIAL frontend TEXTURE gui/frontend/chk.png COLOR 255 255 255 255 TEXTURE_RECT_LTWH 32 0 32 32 END\n"
	"		GUI_DEPENDENCY NAME CB_STATE STATE_SELECTION_LINEAR FALSE\n"
	"			GUI_ELEMENT_STATE DEPENDS_VALUE 0.0 MATERIAL_INFO TEXTURE_RECT_LTWH 32 0 32 32 END END\n"
	"			GUI_ELEMENT_STATE DEPENDS_VALUE 1.0 MATERIAL_INFO TEXTURE_RECT_LTWH 32 32 32 32 END END\n"
	"			GUI_ELEMENT_STATE DEPENDS_VALUE 2.0 MATERIAL_INFO TEXTURE_RECT_LTWH 96 0 32 32 END END\n"
	"			GUI_ELEMENT_STATE DEPENDS_VALUE 3.0 MATERIAL_INFO TEXTURE_RECT_LTWH 0 0 32 32 END END\n"
	"			GUI_ELEMENT_STATE DEPENDS_VALUE 4.0 MATERIAL_INFO TEXTURE_RECT_LTWH 0 32 32 32 END END\n"
	"			GUI_ELEMENT_STATE DEPENDS_VALUE 5.0 MATERIAL_INFO TEXTURE_RECT_LTWH 64 0 32 32 END END\n"
	"		END\n"
	"		ON_RENDER GUI_COMMAND UpdateCheckState check_b END\n"
	"	END\n"
	"	GUI_GENERIC\n"
	"		NAME ghost\n"
	"		STATIC\n"
	"		SCREEN_RECT_LTWH 600 0 8 8\n"
	"		Z_PLANE 0\n"
	"		MATERIAL_INFO MATERIAL frontend TEXTURE gui/frontend/ghost.png END\n"
	"		ON_RENDER GUI_COMMAND GUI_ACTION_ADD_VARIABLE clicks 0.001 END\n"
	"		GUI_DEPENDENCY NAME there STATE_SELECTION_LINEAR FALSE\n"
	"			GUI_ELEMENT_STATE DEPENDS_VALUE 0.0 Z_PLANE 0 END\n"
	"			GUI_ELEMENT_STATE DEPENDS_VALUE 1.0 Z_PLANE 7 END\n"
	"		END\n"
	"	END\n"
	"	GUI_GENERIC\n"
	"		NAME sticky\n"
	"		STATIC\n"
	"		SCREEN_RECT 1 1 2 2\n"
	"		Z_PLANE 3\n"
	"		COLOR_MODULATE 255 255 255 128\n"
	"		GUI_DEPENDENCY NAME where STATE_SELECTION_LINEAR FALSE\n"
	"			GUI_ELEMENT_STATE DEPENDS_VALUE 0.0 SCREEN_RECT 10 10 20 20 END\n"
	"			GUI_ELEMENT_STATE DEPENDS_VALUE 1.0 Z_PLANE 4 END\n"
	"			GUI_ELEMENT_STATE DEPENDS_VALUE 2.0 Z_PLANE 5 END\n"
	"			GUI_ELEMENT_STATE DEPENDS_VALUE 3.0 SCREEN_RECT 30 30 40 40 COLOR_MODULATE 255 0 0 255 END\n"
	"		END\n"
	"	END\n"
	"END\n";

// G, O and N are 8 wide, a blank 4, a dot 2; lines are 20 high
static const char *kBigFont =
	"cellsize 10 20\r\n"
	"32 4 20 30 0\r\n"
	"46 2 20 40 0\r\n"
	"71 8 20 0 0\r\n"
	"78 8 20 10 0\r\n"
	"79 8 20 20 0\r\n";

static void TestPointerDialect()
{
	CTestHost host;
	CTestActions game;
	CGbxGui gui;
	CRecorder device;
	gbx_visual_t v;
	double now = 5.0;

	host.AddFile( "gui/Scripts/main.txt", kPointerScript );
	host.AddFile( "gui/fonts/big.dat", kBigFont );
	CHECK( gui.Load( &host, "gui/Scripts/main.txt" ));
	CHECK_INT( host.m_iErrors, 0 ); // the default font is not needed, the captions name theirs
	gui.SetActions( &game );
	device.SetSize( "gui/frontend/back.png", 640, 480 );
	device.SetSize( "gui/frontend/one.png", 32, 32 );
	device.SetSize( "gui/frontend/two.png", 32, 32 );
	device.SetSize( "gui/frontend/box.png", 32, 32 );
	device.SetSize( "gui/frontend/chk.png", 128, 64 );
	device.SetSize( "gui/frontend/ghost.png", 8, 8 );
	device.SetSize( "gui/frontend/cursor.png", 32, 32 );
	device.SetSize( "gui/fonts/big.png", 256, 256 );

	CHECK( gui.HasPointer( ));
	CHECK_INT( gui.Flags(), GBX_FLAG_USE_CURSOR | GBX_FLAG_USE_INPUT | GBX_FLAG_BLOCK_CURSOR | GBX_FLAG_BLOCK_INPUT | GBX_FLAG_DYNAMIC );
	CHECK_NEAR( gui.VirtualWidth(), 640 ); CHECK_NEAR( gui.VirtualHeight(), 480 );

	int button = gui.FindElement( "button" ), under = gui.FindElement( "under" ), picture = gui.FindElement( "picture" );
	int twin = gui.FindElement( "twin" ), sticky = gui.FindElement( "sticky" );
	int hilite = gui.FindVariable( "hilite" ), clicks = gui.FindVariable( "clicks" ), seen = gui.FindVariable( "seen" );
	int where = gui.FindVariable( "where" );

	gui.SetFocus( twin, true );
	gui.Frame( now );

	// hot: the highest Z_PLANE under the pointer, the first written on a tie, never STATIC
	CHECK_INT( gui.Hot(), CGbxGui::NONE );
	gui.SetPointer( 150, 220 );
	CHECK_INT( gui.Hot(), button );
	CHECK_INT( gui.ElementState( button ), GBX_STATE_HOT );
	CHECK_NEAR( gui.GetFloat( hilite ), 1 ); // GET_HOT
	gui.SetPointer( 5, 5 );
	CHECK_INT( gui.Hot(), under );
	CHECK_NEAR( gui.GetFloat( hilite ), 0 ); // LOSE_HOT
	gui.SetPointer( 5, 420 );
	CHECK_INT( gui.Hot(), under );
	gui.SetPointer( -1, -1 );
	CHECK_INT( gui.Hot(), CGbxGui::NONE );

	gui.PointerButton( 0, true );
	gui.PointerButton( 0, false );
	CHECK_NEAR( gui.GetFloat( clicks ), 0 ); // on nothing
	gui.SetPointer( 150, 220 );
	gui.PointerButton( 0, true );
	CHECK_INT( gui.Captured(), button );
	CHECK_INT( gui.ElementState( button ), GBX_STATE_PRESSED );
	CHECK_NEAR( gui.GetFloat( clicks ), 0 ); // a click is counted on release
	gui.PointerButton( 0, false );
	CHECK_NEAR( gui.GetFloat( clicks ), 1 );
	CHECK_INT( gui.Captured(), CGbxGui::NONE );
	CHECK_INT( gui.ElementState( button ), GBX_STATE_HOT );

	// released elsewhere: no click, and nothing else gets hot while captured
	gui.PointerButton( 0, true );
	gui.SetPointer( 5, 5 );
	CHECK_INT( gui.Hot(), CGbxGui::NONE );
	CHECK_INT( gui.ElementState( button ), GBX_STATE_IDLE );
	gui.SetPointer( 150, 220 );
	CHECK_INT( gui.ElementState( button ), GBX_STATE_PRESSED );
	gui.SetPointer( 5, 5 );
	gui.PointerButton( 0, false );
	CHECK_NEAR( gui.GetFloat( clicks ), 1 );
	gui.SetPointer( 6, 5 );
	CHECK_INT( gui.Hot(), under );
	gui.PointerButton( 0, true );
	gui.PointerButton( 0, false );
	CHECK_NEAR( gui.GetFloat( clicks ), 101 );

	CHECK( !gui.Key( "ACCEPT" )); // keys go to the focus only: the twin, which has no GUI_INPUT
	CHECK_NEAR( gui.GetFloat( clicks ), 101 );

	// RCLICK: THIS_GENERIC is the element whose input runs
	gui.PointerButton( 1, true );
	gui.PointerButton( 1, false );
	CHECK_INT( gui.Focus(), under );
	CHECK_INT( gui.ElementState( under ), GBX_STATE_HOT ); // hot wins over focus
	gui.SetPointer( -1, -1 );
	CHECK_INT( gui.ElementState( under ), GBX_STATE_FOCUS );
	CHECK( gui.Key( "CANCEL" ));
	CHECK_NEAR( gui.GetFloat( clicks ), 10101 ); // ANY is written before CANCEL and takes it

	// the wheel goes to the hot element; MWUP runs the action that the variable `which` names
	gui.PointerWheel( 1 );
	CHECK_NEAR( gui.GetFloat( clicks ), 10101 );
	gui.SetPointer( 6, 5 );
	gui.PointerWheel( 1 );
	CHECK_NEAR( gui.GetFloat( clicks ), 11101 );
	gui.SetPointer( -1, -1 );
	gui.SetFocus( twin, true );

	// CURRENT_ELEMENT_STATE: 0 idle, 2 pressed, 3 hot, 4 focused
	gui.ResolveElement( button, v );
	CHECK( v.captionPlaced && !v.captionShadow );
	CHECK_INT( v.captionJustify, GBX_JUSTIFY_CENTER ); CHECK_INT( v.captionVertical, GBX_JUSTIFY_CENTER );
	CHECK_INT( v.captionFont, 1 );
	CHECK_NEAR( v.captionColors[1], 128 / 255.0 ); CHECK_NEAR( v.captionScale[0], 0.5 ); CHECK_NEAR( v.captionTruncate, 200 );
	gui.Frame( now += 0.05 );
	CHECK_NEAR( gui.GetFloat( seen ), 0 );
	gui.SetPointer( 150, 220 );
	gui.ResolveElement( button, v );
	CHECK( v.captionShadow );
	CHECK_INT( v.captionJustify, GBX_JUSTIFY_END ); CHECK_INT( v.captionVertical, GBX_JUSTIFY_END );
	gui.Frame( now += 0.05 );
	CHECK_NEAR( gui.GetFloat( seen ), 3 );
	gui.PointerButton( 0, true );
	gui.ResolveElement( button, v );
	CHECK_NEAR( v.captionColors[0], 0 );
	CHECK_INT( v.captionJustify, GBX_JUSTIFY_START ); // a state's drawer replaces the whole drawer
	CHECK_NEAR( v.captionTruncate, 0 ); CHECK( !v.captionShadow );
	gui.Frame( now += 0.05 );
	CHECK_NEAR( gui.GetFloat( seen ), 2 );
	gui.SetPointer( -1, -1 );
	gui.PointerButton( 0, false );
	gui.SetFocus( button, true );
	gui.Frame( now += 0.05 );
	CHECK_NEAR( gui.GetFloat( seen ), 4 );
	CHECK( gui.Key( "ACCEPT" ));
	CHECK_NEAR( gui.GetFloat( clicks ), 11111 );
	gui.SetFocus( twin, true );
	gui.Frame( now += 0.05 );

	// a state's MATERIAL_INFO changes only what it names; colours interpolate
	gui.SetFloat( hilite, 0.5f );
	gui.ResolveElement( picture, v );
	CHECK( v.blend == GBX_BLEND_ADD && !v.solid && v.hasTextureRect );
	CHECK_NEAR( v.textureRect[0], 8 ); CHECK_NEAR( v.textureRect[2], 24 ); CHECK_NEAR( v.textureRect[3], 24 );
	CHECK_NEAR( v.tint[0], 1 ); CHECK_NEAR( v.tint[3], 0.5 ); CHECK_NEAR( v.rotation, 90 );
	gui.ResolveElement( gui.FindElement( "shade" ), v );
	CHECK( v.solid );
	CHECK_NEAR( v.tint[3], 128 / 255.0 );

	// the current state and the next one up are applied; what neither has keeps its last value
	gui.ResolveElement( sticky, v );
	CHECK_NEAR( v.screenRect[0], 10 ); CHECK_NEAR( v.z, 4 ); // the first state's rectangle, and Z_PLANE from the next one up
	CHECK_NEAR( v.color[3], 1 ); // a state without COLOR_MODULATE drops the element's
	gui.SetFloat( where, 1 );
	gui.ResolveElement( sticky, v );
	CHECK_NEAR( v.screenRect[0], 10 ); CHECK_NEAR( v.z, 4 );
	gui.SetFloat( where, 3 );
	gui.ResolveElement( sticky, v );
	CHECK_NEAR( v.screenRect[0], 30 ); CHECK_NEAR( v.color[1], 0 );
	CHECK_NEAR( v.z, 4 ); // nothing above: the first state stands in, and it says nothing of Z_PLANE
	gui.SetFloat( where, 2 );
	gui.ResolveElement( sticky, v );
	CHECK_NEAR( v.screenRect[0], 30 ); CHECK_NEAR( v.z, 5 ); CHECK_NEAR( v.color[1], 0 ); // colour from the state above
	gui.SetFloat( where, 1 );
	gui.ResolveElement( sticky, v );
	CHECK_NEAR( v.screenRect[0], 30 ); // not back to 10: neither state has a rectangle
	CHECK_NEAR( v.z, 4 ); CHECK_NEAR( v.color[1], 1 );

	gui.SetFloat( hilite, 1 );
	gui.Frame( now += 0.05 );
	gui.Draw( &device, 0, 0, 640, 480 );

	int back = device.Handle( "gui/frontend/back.png" ), one = device.Handle( "gui/frontend/one.png" );
	int box = device.Handle( "gui/frontend/box.png" ), font = device.Handle( "gui/fonts/big.png" );
	int chk = device.Handle( "gui/frontend/chk.png" );

	CHECK( back && one && box && font && chk );
	CHECK_INT( device.m_Draws[0].image, back );
	CHECK_INT( device.m_Draws[0].w, 640 ); CHECK_INT( device.m_Draws[0].h, 480 );

	// this device can't turn pictures: drawn unturned
	CHECK_INT( device.Count( one ), 1 );
	CHECK_INT( device.Nth( one, 0 ).x, 10 ); CHECK_INT( device.Nth( one, 0 ).w, 64 );
	CHECK_INT( device.Nth( one, 0 ).texels[0], 8 ); CHECK_INT( device.Nth( one, 0 ).texels[2], 24 );
	CHECK( device.Nth( one, 0 ).blend == GBX_BLEND_ADD );
	CHECK_NEAR( device.Nth( one, 0 ).degrees, 0 );

	CRecorder turner;

	turner.m_bTurns = true;
	turner.SetSize( "gui/frontend/one.png", 32, 32 );
	gui.Draw( &turner, 0, 0, 640, 480 );
	CHECK_INT( turner.Count( turner.Handle( "gui/frontend/one.png" )), 1 );
	CHECK_NEAR( turner.Nth( turner.Handle( "gui/frontend/one.png" ), 0 ).degrees, 90 );
	CHECK_INT( turner.Nth( turner.Handle( "gui/frontend/one.png" ), 0 ).x, 10 );
	CHECK_INT( turner.Nth( turner.Handle( "gui/frontend/one.png" ), 0 ).w, 64 );
	CHECK_INT( turner.Nth( turner.Handle( "gui/frontend/one.png" ), 0 ).texels[2], 24 );

	// nine pieces around 298 298 .. 402 352, clockwise from the top left, the middle last
	CHECK_INT( device.Count( box ), 9 );
	CHECK_INT( device.Nth( box, 0 ).x, 298 ); CHECK_INT( device.Nth( box, 0 ).y, 298 );
	CHECK_INT( device.Nth( box, 0 ).w, 2 ); CHECK_INT( device.Nth( box, 0 ).h, 2 );
	CHECK_INT( device.Nth( box, 0 ).texels[2], 32 );
	CHECK_INT( device.Nth( box, 1 ).x, 300 ); CHECK_INT( device.Nth( box, 1 ).w, 100 ); CHECK_INT( device.Nth( box, 1 ).h, 2 );
	CHECK_INT( device.Nth( box, 2 ).x, 400 ); CHECK_INT( device.Nth( box, 2 ).texels[0], 32 ); CHECK_INT( device.Nth( box, 2 ).texels[2], 0 );
	CHECK_INT( device.Nth( box, 3 ).x, 400 ); CHECK_INT( device.Nth( box, 3 ).y, 300 ); CHECK_INT( device.Nth( box, 3 ).h, 50 );
	CHECK_INT( device.Nth( box, 4 ).y, 350 ); CHECK_INT( device.Nth( box, 6 ).x, 298 ); CHECK_INT( device.Nth( box, 7 ).y, 300 );
	CHECK_INT( device.Nth( box, 8 ).x, 300 ); CHECK_INT( device.Nth( box, 8 ).w, 100 ); CHECK_INT( device.Nth( box, 8 ).h, 50 );
	CHECK_INT( device.Nth( box, 8 ).rgba[0], 255 ); CHECK_INT( device.Nth( box, 8 ).rgba[3], 128 );
	CHECK_INT( device.Nth( box, 0 ).rgba[0], 0 ); CHECK_INT( device.Nth( box, 0 ).rgba[3], 255 );

	// both boxes look at CB_STATE, which each one's ON_RENDER sets just before it is drawn
	CHECK_INT( device.Count( chk ), 2 );
	CHECK_INT( device.Nth( chk, 0 ).y, 100 ); CHECK_INT( device.Nth( chk, 0 ).texels[0], 0 ); // ticked
	CHECK_INT( device.Nth( chk, 1 ).y, 130 ); CHECK_INT( device.Nth( chk, 1 ).texels[0], 32 ); // not

	// "GO ON" at half size advances by width + 1 in whole units: 4 4 2 4 4, 18 wide, 10 high;
	// centred in TRUNCATE 200 and the 40 high rectangle; not focused: the second of the COLORS
	CHECK_INT( device.Count( font ), 4 );
	CHECK_INT( device.Nth( font, 0 ).x, 191 ); CHECK_INT( device.Nth( font, 0 ).y, 215 ); CHECK_INT( device.Nth( font, 0 ).h, 10 );
	CHECK_INT( device.Nth( font, 0 ).texels[0], 0 ); CHECK_INT( device.Nth( font, 0 ).texels[2], 9 ); CHECK_INT( device.Nth( font, 0 ).texels[3], 20 );
	CHECK_INT( device.Nth( font, 0 ).rgba[0], 0 ); CHECK_INT( device.Nth( font, 0 ).rgba[2], 255 ); CHECK_INT( device.Nth( font, 0 ).rgba[3], 128 );
	CHECK_INT( device.Nth( font, 1 ).x, 195 );
	CHECK_INT( device.Nth( font, 2 ).x, 191 + 4 + 4 + 2 );

	// the solid shade has the highest Z_PLANE
	const draw_t &shade = device.m_Draws[device.m_Draws.Count() - 1];

	CHECK( shade.fill );
	CHECK_INT( shade.w, 640 ); CHECK_INT( shade.rgba[3], 128 );

	// hot: at the right bottom, DROPSHADOW draws three black copies first, the first up and left
	device.m_Draws.RemoveAll();
	gui.SetPointer( 150, 220 );
	gui.Frame( now += 0.05 );
	gui.Draw( &device, 0, 0, 640, 480 );
	CHECK_INT( device.Count( font ), 16 );
	CHECK_INT( device.Nth( font, 0 ).x, 281 ); CHECK_INT( device.Nth( font, 0 ).y, 229 );
	CHECK_INT( device.Nth( font, 0 ).rgba[0], 0 ); CHECK_INT( device.Nth( font, 0 ).rgba[3], 51 );
	CHECK_INT( device.Nth( font, 4 ).x, 283 ); CHECK_INT( device.Nth( font, 4 ).rgba[3], 178 );
	CHECK_INT( device.Nth( font, 8 ).x, 284 );
	CHECK_INT( device.Nth( font, 12 ).x, 282 ); CHECK_INT( device.Nth( font, 12 ).y, 230 ); CHECK_INT( device.Nth( font, 12 ).rgba[0], 255 );

	// pressed: a drawer without JUSTIFY, at the left top
	device.m_Draws.RemoveAll();
	gui.PointerButton( 0, true );
	gui.Frame( now += 0.05 );
	gui.Draw( &device, 0, 0, 640, 480 );
	CHECK_INT( device.Count( font ), 4 );
	CHECK_INT( device.Nth( font, 0 ).x, 100 ); CHECK_INT( device.Nth( font, 0 ).y, 200 );
	gui.SetPointer( -1, -1 );
	gui.PointerButton( 0, false );

	// focused: the first of the COLORS; TRUNCATE 14 leaves "GO" and three dots, 13 wide
	device.m_Draws.RemoveAll();
	gui.SetFocus( button, true );
	gui.Frame( now += 0.05 );
	gui.Draw( &device, 0, 0, 640, 480 );
	CHECK_INT( device.Count( font ), 5 );
	CHECK_INT( device.Nth( font, 0 ).x, 101 ); // 100 and (14 - 13) / 2
	CHECK_INT( device.Nth( font, 0 ).rgba[0], 255 ); CHECK_INT( device.Nth( font, 0 ).rgba[1], 128 ); CHECK_INT( device.Nth( font, 0 ).rgba[3], 255 );
	CHECK_INT( device.Nth( font, 2 ).texels[0], 40 ); // a dot
	CHECK_INT( device.Nth( font, 4 ).x - device.Nth( font, 2 ).x, 2 );
	gui.SetFocus( twin, true );

	// Z_PLANE 0: not drawn, ON_RENDER not run
	float before = gui.GetFloat( clicks );

	CHECK_INT( device.Count( device.Handle( "gui/frontend/ghost.png" )), 0 );
	gui.Frame( now += 0.05 );
	CHECK_NEAR( gui.GetFloat( clicks ), before );
	gui.SetVariable( "there", "1" );
	gui.Frame( now += 0.05 );
	device.m_Draws.RemoveAll();
	gui.Draw( &device, 0, 0, 640, 480 );
	CHECK_INT( device.Count( device.Handle( "gui/frontend/ghost.png" )), 1 );
	CHECK( gui.GetFloat( clicks ) > before );
	CHECK_INT( device.Count( chk ), 2 );
	gui.SetVariable( "there", "0" );
	gui.Frame( now += 0.05 );
	gui.Frame( now += 0.05 );
	device.m_Draws.RemoveAll();
	gui.Draw( &device, 0, 0, 640, 480 );
	CHECK_INT( device.Count( device.Handle( "gui/frontend/ghost.png" )), 0 );

	// HOTSPOT 2 3 at the pointer
	device.m_Draws.RemoveAll();
	CHECK( !gui.DrawCursor( &device, 0, 0, 640, 480 )); // the pointer is off the screen
	gui.SetPointer( 320, 240 );
	CHECK( gui.DrawCursor( &device, 0, 0, 640, 480 ));
	CHECK_INT( device.m_Draws.Count(), 1 );
	CHECK_INT( device.m_Draws[0].x, 318 ); CHECK_INT( device.m_Draws[0].y, 237 ); CHECK_INT( device.m_Draws[0].w, 32 );
	gui.SetPointer( -1, -1 );

	word_t other[] = { "pic", "gui/frontend/two.png" }, nothing[] = { "pic", "NULL" };

	device.m_Draws.RemoveAll();
	gui.SetFloat( hilite, 1 );
	gui.Frame( now += 0.05 );
	gui.Run( "GUI_ACTION_SET_VARIABLE", 2, other );
	gui.Draw( &device, 0, 0, 640, 480 );
	CHECK_INT( device.Count( one ), 0 );
	CHECK_INT( device.Count( device.Handle( "gui/frontend/two.png" )), 1 );
	device.m_Draws.RemoveAll();
	gui.Run( "GUI_ACTION_SET_VARIABLE", 2, nothing );
	gui.Draw( &device, 0, 0, 640, 480 );
	CHECK_INT( device.Count( device.Handle( "gui/frontend/two.png" )), 0 );

	// no MIN_VALUE or MAX_VALUE: the range is 0 to 0; INTEGER truncates; ADD appends to text
	word_t stuck[] = { "stuck", "9" }, whole[] = { "whole", "2.7" }, more[] = { "word", "cd" }, roll[] = { "dice", "RANDOMINT" };

	CHECK_NEAR( gui.GetFloat( gui.FindVariable( "stuck" )), 0 );
	gui.Run( "GUI_ACTION_SET_VARIABLE", 2, stuck );
	CHECK_NEAR( gui.GetFloat( gui.FindVariable( "stuck" )), 0 );
	gui.Run( "GUI_ACTION_SET_VARIABLE", 2, whole );
	CHECK_NEAR( gui.GetFloat( gui.FindVariable( "whole" )), 2 );
	gui.Run( "GUI_ACTION_ADD_VARIABLE", 2, more );
	CHECK_STR( gui.GetString( gui.FindVariable( "word" )), "abcd" );

	for( int i = 0; i < 50; i++ )
	{
		gui.Run( "GUI_ACTION_SET_VARIABLE", 2, roll );

		float value = gui.GetFloat( gui.FindVariable( "dice" ));

		CHECK( value >= 3.0f && value <= 8.0f && value == (float)(int)value );
	}

	// ON_CLOSE runs on the first GUI_ACTION_EXIT only
	CHECK( !gui.IsExiting( ));
	gui.Run( "GUI_ACTION_EXIT" );
	CHECK( gui.IsExiting( ));
	CHECK_NEAR( gui.GetFloat( gui.FindVariable( "closed" )), 1 );
	gui.SetVariable( "closed", "0" );
	gui.Run( "GUI_ACTION_EXIT" );
	CHECK_NEAR( gui.GetFloat( gui.FindVariable( "closed" )), 0 );

	CHECK_INT( host.m_iErrors, 0 );
	CHECK_INT( host.m_iWarnings, 0 );
}

static void TestBroken()
{
	CTestHost host;
	CGbxGui gui;
	CRecorder device;

	host.AddFile( "bare.txt", "GUI_SCREEN NAME Only GUI_GENERIC NAME A Z_PLANE 1 SCREEN_RECT 1 2 3 4 GUI_CAPTION TEXT \"\\X_BUTTON %s %d %\" END END END" );
	CHECK( gui.Load( &host, "bare.txt" ));
	CHECK_INT( host.m_iErrors, 0 ); // the font is only needed when a caption is drawn
	gui.SetFocus( 0, true );
	gui.Draw( &device, 0, 0, 640, 480 );
	gui.Draw( &device, 0, 0, 640, 480 );
	CHECK_INT( device.m_Draws.Count(), 0 );
	CHECK_INT( host.TimesReported( "a caption needs the font fonts/alphafont, which cannot be read" ), 1 );

	CUtlVector<char> text;
	gui.FormatCaption( gui.Document().FindChild( gui.ElementNode( 0 ), "GUI_CAPTION" ), text );
	CHECK_STR( text.Base(), "\\X_BUTTON %s %d %" ); // no PARAMS: the text as written

	CTestHost host2;
	CGbxGui empty;

	host2.AddFile( "empty.txt", "GUI_VARIABLE_FLOAT NAME x END" );
	CHECK( !empty.Load( &host2, "empty.txt" ));
	CHECK( !empty.Load( &host2, "nothere.txt" ));
	empty.SetFocus( 0 );
	empty.Frame( 1.0 );
	empty.Draw( &device, 0, 0, 640, 480 );
	CHECK_INT( device.m_Draws.Count(), 0 );

	CTestHost host3;
	CGbxFont font;

	host3.AddFile( "bad.dat", "cellsize 10 20\n65 8 twenty 0 0\n" );
	CHECK( !font.Load( &host3, "bad" ));
	CHECK( host3.Reported( "bad.dat:2: error: this is not a line of a font" ));

	CGbxPictures pictures;

	host3.AddFile( "pics.txt", "A a.psi 0 0 8 8\nB b.psi 0 0\nC c.psi 0 0 8 8\n" );
	CHECK( pictures.Load( &host3, "pics.txt" ));
	CHECK_INT( pictures.Count(), 1 );
	CHECK_INT( pictures.Find( "A", 1 ), 0 );
	CHECK_INT( pictures.Find( "AB", 2 ), -1 );
	CHECK( host3.Reported( "pics.txt:2: warning: this is not a picture" ));
}

static const char *kActionScript =
	"GUI_VARIABLE_FLOAT NAME a MIN_VALUE 0 MAX_VALUE 100 END\n"
	"GUI_VARIABLE_FLOAT NAME b MIN_VALUE 0 MAX_VALUE 100 INITIAL_VALUE 3 END\n"
	"GUI_VARIABLE_FLOAT NAME hits MIN_VALUE 0 MAX_VALUE 100000 END\n"
	"GUI_VARIABLE_FLOAT NAME limit MIN_VALUE 1 MAX_VALUE 5 INITIAL_VALUE 4 WRAP TRUE END\n"
	"GUI_VARIABLE_FLOAT NAME timer MIN_VALUE 0 MAX_VALUE 1 LERP_TIME 1 END\n"
	"GUI_VARIABLE_STRING NAME Info END\n"
	"GUI_VARIABLE_STRING NAME Other VALUE \"other text\" END\n"
	"GUI_ACTION\n"
	"	NAME Beep\n"
	"	GUI_COMMAND GUI_ACTION_PLAY_SOUND select.vag $param0 END\n"
	"END\n"
	"GUI_ACTION\n"
	"	NAME Enter\n"
	"	# $param0 == a number, $param1 == a text\n"
	"	GUI_COMMAND GUI_ACTION_SET_VARIABLE Info $param1 END\n"
	"	GUI_COMMAND LESSTHAN $param0 3 GUI_ACTION_SET_VARIABLE a $param0 END\n"
	"	GUI_COMMAND GUI_ACTION_APP_STRING \"map $param1 now\" END\n"
	"	GUI_COMMAND Beep 0.5 END\n"
	"	GUI_COMMAND GUI_ACTION_SET_GAME $param2 $param3 END\n"
	"END\n"
	"GUI_ACTION\n"
	"	NAME Compare\n"
	"	GUI_COMMAND EQUALS a 2 GUI_ACTION_ADD_VARIABLE hits 1 END\n"
	"	GUI_COMMAND NOTEQUALS a 2 GUI_ACTION_ADD_VARIABLE hits 10 END\n"
	"	GUI_COMMAND GREATERTHAN a b GUI_ACTION_ADD_VARIABLE hits 100 END\n"
	"	GUI_COMMAND LESSTHAN a b GUI_ACTION_ADD_VARIABLE hits 1000 END\n"
	"	GUI_COMMAND EQUALS a 2 END\n"
	"	GUI_COMMAND EQUALS a END\n"
	"	GUI_COMMAND END\n"
	"END\n"
	"GUI_ACTION NAME Forever GUI_COMMAND Forever END END\n"
	"GUI_ACTION\n"
	"	NAME Odd\n"
	"	GUI_COMMAND NoSuchAction 1 END\n"
	"	GUI_COMMAND GUI_ACTION_GAME_SAVE \"Frobnicate\" END\n"
	"	GUI_COMMAND GUI_ACTION_GAME_SAVE \"Frobnicate\" END\n"
	"	GUI_COMMAND GUI_ACTION_SET_FOCUS Nowhere END\n"
	"	GUI_COMMAND GUI_ACTION_VCR_VARIABLE timer EJECT END\n"
	"	GUI_COMMAND GUI_ACTION_SET_VARIABLE fresh 7 END\n"
	"	GUI_COMMAND GUI_ACTION_SET_VARIABLE Label \"some words\" END\n"
	"	GUI_COMMAND GUI_ACTION_ADD_VARIABLE fresh 100 END\n"
	"	GUI_COMMAND GUI_ACTION_SET_VARIABLE_VARIABLE Copy Label END\n"
	"	GUI_COMMAND GUI_ACTION_SET_VARIABLE_VARIABLE a nothing END\n"
	"	GUI_COMMAND GUI_ACTION_COPY_ATTRIBUTE E E COLORS END\n"
	"END\n"
	"GUI_ACTION NAME Forever GUI_COMMAND GUI_ACTION_EXIT END END\n"
	"GUI_SCREEN\n"
	"	NAME S\n"
	"	GUI_GENERIC NAME E Z_PLANE 1 SCREEN_RECT 1 2 3 4 END\n"
	"	GUI_GENERIC NAME F Z_PLANE 1 SCREEN_RECT 10 20 30 40\n"
	"		GUI_DEPENDENCY NAME a STATE_SELECTION_LINEAR FALSE\n"
	"			GUI_ELEMENT_STATE DEPENDS_VALUE 0.0 SCREEN_RECT 10 20 30 40 END\n"
	"			GUI_ELEMENT_STATE DEPENDS_VALUE 50.0 SCREEN_RECT 5 5 5 5 END\n"
	"		END\n"
	"	END\n"
	"	GUI_GENERIC NAME G Z_PLANE 1 END\n"
	"END\n";

static void TestActions()
{
	CTestHost host;
	CTestActions game;
	CGbxGui gui;

	host.AddFile( "gui/act.txt", kActionScript );
	host.AddFile( "gui/fonts/alphafont.dat", kTestFont );
	CHECK( gui.Load( &host, "gui/act.txt" ));
	CHECK( host.Reported( "action Forever is defined again" ));
	gui.SetActions( &game );

	int a = gui.FindVariable( "a" ), hits = gui.FindVariable( "hits" ), info = gui.FindVariable( "Info" );
	int limit = gui.FindVariable( "limit" ), timer = gui.FindVariable( "timer" );

	word_t enter[] = { "2", "c0a0" };

	gui.Run( "Enter", 2, enter );
	CHECK_STR( gui.GetString( info ), "c0a0" );
	CHECK_NEAR( gui.GetFloat( a ), 2 ); // LESSTHAN 2 3
	CHECK_INT( game.Count( "GUI_ACTION_APP_STRING|map c0a0 now" ), 1 ); // inside the quotes too, still one argument
	CHECK_INT( game.Count( "GUI_ACTION_PLAY_SOUND|select.vag|0.5" ), 1 ); // an action calling an action
	CHECK_INT( game.Count( "GUI_ACTION_SET_GAME||" ), 1 ); // arguments nobody gave are empty

	word_t again[] = { "5", "x y" };

	gui.Run( "Enter", 2, again );
	CHECK_STR( gui.GetString( info ), "x y" );
	CHECK_NEAR( gui.GetFloat( a ), 2 ); // 5 is not less than 3
	CHECK_INT( game.Count( "GUI_ACTION_APP_STRING|map x y now" ), 1 );

	gui.Run( "Compare" ); // a 2, b 3
	CHECK_NEAR( gui.GetFloat( hits ), 1 + 1000 );
	gui.SetFloat( a, 3 );
	gui.Run( "Compare" ); // equal to b: neither greater nor less
	CHECK_NEAR( gui.GetFloat( hits ), 1001 + 10 );
	gui.SetFloat( a, 7 );
	gui.Run( "Compare" );
	CHECK_NEAR( gui.GetFloat( hits ), 1011 + 10 + 100 );
	CHECK( host.Reported( "EQUALS without two things to compare" ));

	word_t set[] = { "a", "9" }, clear[] = { "Info" }, add[] = { "limit", "1" }, back[] = { "limit", "-1" };
	word_t far[] = { "a", "1000" }, copy[] = { "Info", "Other" }, number[] = { "a", "b" };

	gui.Run( "GUI_ACTION_SET_VARIABLE", 2, set );
	CHECK_NEAR( gui.GetFloat( a ), 9 );
	gui.Run( "GUI_ACTION_SET_VARIABLE", 1, clear );
	CHECK_STR( gui.GetString( info ), "" );
	gui.Run( "GUI_ACTION_ADD_VARIABLE", 2, add ); // 4, limits 1 to 5, WRAP
	CHECK_NEAR( gui.GetFloat( limit ), 5 );
	gui.Run( "GUI_ACTION_ADD_VARIABLE", 2, add );
	CHECK_NEAR( gui.GetFloat( limit ), 1 );
	gui.Run( "GUI_ACTION_ADD_VARIABLE", 2, back );
	CHECK_NEAR( gui.GetFloat( limit ), 5 );
	gui.Run( "GUI_ACTION_ADD_VARIABLE", 2, far ); // no WRAP: stops at MAX_VALUE
	CHECK_NEAR( gui.GetFloat( a ), 100 );
	gui.Run( "GUI_ACTION_SET_VARIABLE_VARIABLE", 2, copy );
	CHECK_STR( gui.GetString( info ), "other text" );
	gui.Run( "GUI_ACTION_SET_VARIABLE_VARIABLE", 2, number );
	CHECK_NEAR( gui.GetFloat( a ), 3 );

	word_t play[] = { "timer", "PLAY" }, pause[] = { "timer", "PAUSE" }, rewind[] = { "timer", "REWIND" };

	gui.Frame( 0.0 );
	gui.Frame( 0.05 );
	CHECK_NEAR( gui.GetFloat( timer ), 0 );
	gui.Run( "GUI_ACTION_VCR_VARIABLE", 2, rewind );
	gui.Run( "GUI_ACTION_VCR_VARIABLE", 2, play );
	gui.Frame( 0.10 );
	gui.Frame( 0.15 );
	CHECK_NEAR( gui.GetFloat( timer ), 0.1 );
	gui.Run( "GUI_ACTION_VCR_VARIABLE", 2, pause );
	gui.Frame( 0.20 );
	CHECK_NEAR( gui.GetFloat( timer ), 0.1 );

	// PAUSE doesn't stop the clock: PLAY jumps to the time since REWIND
	gui.Run( "GUI_ACTION_VCR_VARIABLE", 2, play );
	gui.Frame( 0.25 );
	CHECK_NEAR( gui.GetFloat( timer ), 0.2 );
	gui.Run( "GUI_ACTION_VCR_VARIABLE", 2, pause );
	gui.Run( "GUI_ACTION_VCR_VARIABLE", 2, rewind );
	CHECK_NEAR( gui.GetFloat( timer ), 0 );

	gbx_visual_t v;
	word_t hand[] = { "F", "E", "SCREEN_RECT" }, onward[] = { "G", "F", "SCREEN_RECT" }, none[] = { "E", "G", "SCREEN_RECT" };

	gui.SetFloat( a, 0 );
	gui.Run( "GUI_ACTION_COPY_ATTRIBUTE", 3, onward ); // G goes where F is
	gui.ResolveElement( gui.FindElement( "G" ), v );
	CHECK( v.hasScreenRect );
	CHECK_NEAR( v.screenRect[0], 10 ); CHECK_NEAR( v.screenRect[3], 40 );
	gui.Run( "GUI_ACTION_COPY_ATTRIBUTE", 3, hand );   // F goes where E is, until its state puts it back
	gui.ResolveElement( gui.FindElement( "F" ), v );
	CHECK_NEAR( v.screenRect[0], 10 );
	gui.SetFloat( a, 50 );
	gui.ResolveElement( gui.FindElement( "F" ), v );
	CHECK_NEAR( v.screenRect[0], 5 );
	gui.Run( "GUI_ACTION_COPY_ATTRIBUTE", 3, onward ); // and now where a state has put F
	gui.ResolveElement( gui.FindElement( "G" ), v );
	CHECK_NEAR( v.screenRect[0], 5 );
	gui.Run( "GUI_ACTION_COPY_ATTRIBUTE", 3, none );   // E has no state to override it
	gui.ResolveElement( gui.FindElement( "E" ), v );
	CHECK_NEAR( v.screenRect[0], 5 ); CHECK_NEAR( v.screenRect[3], 5 );

	gui.Run( "Forever" );
	CHECK( host.Reported( "commands run each other without end, stopped at Forever" ));
	CHECK( !gui.IsExiting( )); // the first definition of Forever stayed

	// each problem is reported once
	gui.Run( "Odd" );
	gui.Run( "Odd" );
	CHECK_INT( host.TimesReported( "NoSuchAction is not an action" ), 1 );
	CHECK_INT( host.TimesReported( "GUI_ACTION_GAME_SAVE Frobnicate is not done yet" ), 1 );
	CHECK_INT( game.Count( "GUI_ACTION_GAME_SAVE|Frobnicate" ), 4 ); // the game was asked every time
	CHECK_INT( host.TimesReported( "there is no element Nowhere" ), 1 );
	CHECK_INT( host.TimesReported( "EJECT is not PLAY, REVERSE, PAUSE, REWIND or FASTFORWARD" ), 1 );
	CHECK_INT( host.TimesReported( "there is no variable nothing" ), 1 );
	CHECK_INT( host.TimesReported( "only SCREEN_RECT can be copied, not COLORS" ), 1 );

	// variables set without a definition are created, numbers or text, without limits
	CHECK_INT( host.TimesReported( "variable fresh is not defined by the script" ), 1 );
	CHECK_NEAR( gui.GetFloat( gui.FindVariable( "fresh" )), 107 ); // set to 7, + 100, both times
	CHECK( gui.IsString( gui.FindVariable( "Label" )));
	CHECK_STR( gui.GetString( gui.FindVariable( "Label" )), "some words" );
	CHECK_STR( gui.GetString( gui.FindVariable( "Copy" )), "some words" );
	CHECK_STR( gui.VariableName( gui.FindVariable( "Copy" )), "Copy" );
	CHECK_INT( host.m_iErrors, 1 ); // the endless action

	gui.SetActions( NULL );
	gui.Run( "Beep" );
	CHECK( host.Reported( "GUI_ACTION_PLAY_SOUND select.vag is not done yet" ));
}

static const char *kFocusScript =
	"GUI_VARIABLE_FLOAT NAME got MIN_VALUE 0 MAX_VALUE 1000 END\n"
	"GUI_VARIABLE_FLOAT NAME lost MIN_VALUE 0 MAX_VALUE 1000 END\n"
	"GUI_VARIABLE_FLOAT NAME ticks MIN_VALUE 0 MAX_VALUE 100000 END\n"
	"GUI_VARIABLE_FLOAT NAME renders MIN_VALUE 0 MAX_VALUE 100000 END\n"
	"GUI_VARIABLE_FLOAT NAME mode MIN_VALUE 0 MAX_VALUE 5 END\n"
	"GUI_VARIABLE_FLOAT NAME keys MIN_VALUE 0 MAX_VALUE 100000 END\n"
	"GUI_VARIABLE_STRING NAME Where END\n"
	"GUI_ACTION\n"
	"	NAME Go\n"
	"	GUI_COMMAND GUI_ACTION_PLAY_SOUND select.vag 1.0 END\n"
	"	GUI_COMMAND GUI_ACTION_SET_FOCUS $param0 END\n"
	"END\n"
	"GUI_SCREEN\n"
	"	NAME One\n"
	"	FADE_OUT_TIME 0.25\n"
	"	TEXTURE One.psi\n"
	"	GUI_GENERIC\n"
	"		NAME A\n"
	"		Z_PLANE 1\n"
	"		GET_FOCUS GUI_COMMAND GUI_ACTION_ADD_VARIABLE got 1 END\n"
	"		LOSE_FOCUS GUI_COMMAND GUI_ACTION_ADD_VARIABLE lost 1 END\n"
	"		WHILE_FOCUS GUI_COMMAND GUI_ACTION_ADD_VARIABLE ticks 1 END\n"
	"		GUI_INPUT\n"
	"			DOWN GUI_COMMAND Go B END\n"
	"			P2_X GUI_COMMAND GUI_ACTION_ADD_VARIABLE keys 100 END\n"
	"			X GUI_COMMAND Go Far END\n"
	"			P1_SQUARE GUI_COMMAND GUI_ACTION_ADD_VARIABLE keys 10 END\n"
	"		END\n"
	"	END\n"
	"	GUI_GENERIC\n"
	"		NAME B\n"
	"		Z_PLANE 1\n"
	"		GET_FOCUS GUI_COMMAND GUI_ACTION_SET_VARIABLE Where \"at B\" END\n"
	"		WHILE_FOCUS GUI_COMMAND GUI_ACTION_ADD_VARIABLE ticks 100 END\n"
	"		GUI_INPUT\n"
	"			UP GUI_COMMAND Go A END\n"
	"			ANY GUI_COMMAND GUI_ACTION_ADD_VARIABLE keys 1 END\n"
	"		END\n"
	"		GUI_DEPENDENCY\n"
	"			NAME mode\n"
	"			STATE_SELECTION_LINEAR FALSE\n"
	"			GUI_ELEMENT_STATE\n"
	"				DEPENDS_VALUE 0.0\n"
	"				WHILE_FOCUS GUI_COMMAND GUI_ACTION_ADD_VARIABLE ticks 100 END\n"
	"				GUI_INPUT\n"
	"					UP GUI_COMMAND Go A END\n"
	"					ANY GUI_COMMAND GUI_ACTION_ADD_VARIABLE keys 1 END\n"
	"				END\n"
	"			END\n"
	"			GUI_ELEMENT_STATE\n"
	"				DEPENDS_VALUE 1.0\n"
	"				WHILE_FOCUS GUI_COMMAND END\n"
	"				GUI_INPUT\n"
	"					UP GUI_COMMAND GUI_ACTION_EXIT END\n"
	"				END\n"
	"			END\n"
	"			GUI_ELEMENT_STATE\n"
	"				DEPENDS_VALUE 2.0\n"
	"				GUI_INPUT\n"
	"				END\n"
	"			END\n"
	"		END\n"
	"	END\n"
	"	GUI_GENERIC\n"
	"		NAME Watcher\n"
	"		Z_PLANE 1\n"
	"		GUI_DEPENDENCY NAME mode STATE_SELECTION_LINEAR FALSE\n"
	"			GUI_ELEMENT_STATE DEPENDS_VALUE 0.0\n"
	"				ON_RENDER GUI_COMMAND GUI_ACTION_ADD_VARIABLE renders 1 END\n"
	"			END\n"
	"			GUI_ELEMENT_STATE DEPENDS_VALUE 2.0\n"
	"				ON_RENDER GUI_COMMAND END\n"
	"			END\n"
	"		END\n"
	"	END\n"
	"	GUI_GENERIC\n"
	"		NAME Bouncer\n"
	"		Z_PLANE 1\n"
	"		GET_FOCUS GUI_COMMAND GUI_ACTION_SET_FOCUS B END\n"
	"	END\n"
	"END\n"
	"GUI_SCREEN\n"
	"	NAME Two\n"
	"	GUI_GENERIC\n"
	"		NAME Far\n"
	"		Z_PLANE 1\n"
	"		GET_FOCUS GUI_COMMAND GUI_ACTION_SET_VARIABLE Where \"far away\" END\n"
	"		GUI_INPUT\n"
	"			TRIANGLE GUI_COMMAND Go A END\n"
	"		END\n"
	"	END\n"
	"END\n";

static void TestFocusAndInput()
{
	CTestHost host;
	CTestActions game;
	CGbxGui gui;
	bool fadeLeft = true;
	double now = 10.0;

	host.AddFile( "gui/focus.txt", kFocusScript );
	host.AddFile( "gui/fonts/alphafont.dat", kTestFont );
	gui.ShareFade( &fadeLeft );
	CHECK( gui.Load( &host, "gui/focus.txt" ));
	gui.SetActions( &game );

	int got = gui.FindVariable( "got" ), lost = gui.FindVariable( "lost" ), ticks = gui.FindVariable( "ticks" );
	int renders = gui.FindVariable( "renders" ), mode = gui.FindVariable( "mode" ), keys = gui.FindVariable( "keys" );
	int where = gui.FindVariable( "Where" );
	int A = gui.FindElement( "A" ), B = gui.FindElement( "B" ), Far = gui.FindElement( "Far" );

	// no focus: keys do nothing
	CHECK( !gui.Key( "DOWN" ));

	// GET_FOCUS runs once when the focus arrives
	gui.SetFocus( A, true );
	CHECK_NEAR( gui.GetFloat( got ), 1 );
	gui.SetFocus( A );
	CHECK_NEAR( gui.GetFloat( got ), 1 );
	CHECK_NEAR( gui.GetFloat( lost ), 0 );

	// WHILE_FOCUS and ON_RENDER run at 60 Hz whatever the frame rate
	gui.Frame( now );
	for( int i = 0; i < 20; i++ )
		gui.Frame( now += 0.05 );
	CHECK_NEAR( gui.GetFloat( ticks ), 60 );
	CHECK_NEAR( gui.GetFloat( renders ), 60 );
	for( int i = 0; i < 200; i++ )
		gui.Frame( now += 0.005 );
	CHECK_NEAR( gui.GetFloat( ticks ), 120 );
	gui.Frame( now += 30.0 ); // a stall counts as 0.1 s
	CHECK_NEAR( gui.GetFloat( ticks ), 126 );

	CHECK( gui.Key( "DOWN" ));
	CHECK_INT( gui.Focus(), B );
	CHECK_NEAR( gui.GetFloat( lost ), 1 );
	CHECK_STR( gui.GetString( where ), "at B" );
	CHECK_INT( game.Count( "GUI_ACTION_PLAY_SOUND|select.vag|1.0" ), 1 );
	CHECK( gui.Key( "UP" ));
	CHECK_INT( gui.Focus(), A );
	CHECK_NEAR( gui.GetFloat( got ), 2 );

	// P1_ and P2_ name one controller's buttons, plain names any controller's
	CHECK( gui.Key( "SQUARE" ));
	CHECK_NEAR( gui.GetFloat( keys ), 10 );
	CHECK( !gui.Key( "SQUARE", 1 ));
	CHECK( gui.Key( "X", 1 ));
	CHECK_NEAR( gui.GetFloat( keys ), 110 );
	CHECK( !gui.Key( "CIRCLE" ));

	// ANY matches every key: entries after it are never reached
	gui.Key( "DOWN" );
	CHECK( gui.Key( "CIRCLE" ));
	CHECK_NEAR( gui.GetFloat( keys ), 111 );

	// a state's input and events replace the element's own
	float before = gui.GetFloat( ticks );

	gui.Frame( now += 0.05 );
	CHECK_NEAR( gui.GetFloat( ticks ) - before, 300 ); // one WHILE_FOCUS: 3 ticks of 100
	gui.SetFloat( mode, 1 );
	before = gui.GetFloat( ticks );
	gui.Frame( now += 0.05 );
	CHECK_NEAR( gui.GetFloat( ticks ) - before, 0 ); // `WHILE_FOCUS GUI_COMMAND END`
	CHECK( gui.Key( "UP" ));
	CHECK_INT( gui.Focus(), B );
	CHECK( gui.IsExiting( )); // GUI_ACTION_EXIT
	gui.ClearExit();
	CHECK( !gui.Key( "CIRCLE" )); // the state's GUI_INPUT has no ANY
	gui.SetFloat( mode, 2 );
	gui.Frame( now += 0.05 );
	CHECK( !gui.Key( "UP" )); // an empty GUI_INPUT

	// state 2 has no WHILE_FOCUS: state 1's empty one stays
	before = gui.GetFloat( ticks );
	gui.Frame( now += 0.05 );
	CHECK_NEAR( gui.GetFloat( ticks ) - before, 0 );
	before = gui.GetFloat( renders );
	gui.Frame( now += 0.05 );
	CHECK_NEAR( gui.GetFloat( renders ) - before, 0 ); // this state has an ON_RENDER that does nothing

	// to another screen: focus, GET_FOCUS and input wait for the fade out
	gui.SetFloat( mode, 0 );
	gui.Frame( now += 0.05 );
	gui.Key( "UP" );
	CHECK_INT( gui.Focus(), A );
	before = gui.GetFloat( ticks );
	CHECK( gui.Key( "X" ));
	CHECK( gui.IsLeavingScreen( ));
	CHECK_INT( gui.Focus(), A );
	CHECK_INT( gui.Screen(), 0 );
	CHECK_STR( gui.GetString( where ), "at B" );
	CHECK( !gui.Key( "DOWN" ));
	gui.Frame( now += 0.05 );
	gui.Frame( now += 0.05 );
	CHECK_NEAR( gui.GetFloat( ticks ) - before, 0 ); // no WHILE_FOCUS on the way out
	CHECK_NEAR( gui.GetFloat( lost ), 2 );
	for( int i = 0; i < 4; i++ )
		gui.Frame( now += 0.05 );
	CHECK( !gui.IsLeavingScreen( ));
	CHECK_INT( gui.Screen(), 1 );
	CHECK_INT( gui.Focus(), Far );
	CHECK_NEAR( gui.GetFloat( lost ), 3 );
	CHECK_STR( gui.GetString( where ), "far away" );

	// Two has no FADE_OUT_TIME: back at once
	CHECK( gui.Key( "TRIANGLE" ));
	CHECK_INT( gui.Focus(), A );
	CHECK_INT( gui.Screen(), 0 );

	// SetFocus on this screen while it fades out cancels the fade
	fadeLeft = true;
	gui.Key( "X" );
	CHECK( gui.IsLeavingScreen( ));
	gui.SetFocus( B );
	CHECK( !gui.IsLeavingScreen( ));
	CHECK_INT( gui.Focus(), B );
	for( int i = 0; i < 10; i++ )
		gui.Frame( now += 0.05 );
	CHECK_INT( gui.Screen(), 0 );
	CHECK_NEAR( gui.Fade(), 1 );

	// Show() leaves nothing focused; an unknown screen is ignored
	gui.Show( 1 );
	CHECK_INT( gui.Screen(), 1 );
	CHECK_INT( gui.Focus(), CGbxGui::NONE );
	CHECK( !gui.Key( "TRIANGLE" ));
	gui.Show( 99 );
	CHECK_INT( gui.Screen(), 1 );
	gui.SetFocus( B, true );

	// GET_FOCUS may pass the focus on
	gui.SetFocus( gui.FindElement( "Bouncer" ));
	CHECK_INT( gui.Focus(), B );

	// SET_FOCUS to the element a text variable names
	word_t point[] = { "Where", "A" }, there[] = { "Where" };

	gui.Run( "GUI_ACTION_SET_VARIABLE", 2, point );
	gui.Run( "Go", 1, there );
	CHECK_INT( gui.Focus(), A );
	CHECK_INT( host.m_iErrors, 0 );
}

int main( void )
{
	static const test_t s_Tests[] = { TestModel, TestTime, TestDrawing, TestFades, TestActions, TestFocusAndInput, TestPointerDialect, TestBroken };

	return RunTests( s_Tests );
}
