/*
GbxGui.h - Gearbox GUI scripts: a script brought to life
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
#ifndef GBXGUI_H
#define GBXGUI_H

#include "GbxDocument.h"
#include "GbxFont.h"
#include "GbxGame.h"
#include "GbxPainter.h"

enum gbx_event_t
{
	GBX_EVENT_GET_FOCUS = 0,
	GBX_EVENT_LOSE_FOCUS,
	GBX_EVENT_WHILE_FOCUS,
	GBX_EVENT_ON_RENDER,
	GBX_EVENT_GET_HOT,
	GBX_EVENT_LOSE_HOT,
	GBX_EVENT_COUNT
};

// JUSTIFY LEFT, CENTER, RIGHT and VERTICAL TOP, CENTER, BOTTOM
enum
{
	GBX_JUSTIFY_START = 0,
	GBX_JUSTIFY_CENTER,
	GBX_JUSTIFY_END,
};

// gbx_visual_t::has
enum
{
	GBX_HAS_Z = 1 << 0,
	GBX_HAS_SCREEN_RECT = 1 << 1,
	GBX_HAS_COLOR = 1 << 2,         // COLOR_MODULATE
	GBX_HAS_TEXTURE = 1 << 3,
	GBX_HAS_TEXTURE_RECT = 1 << 4,
	GBX_HAS_BLEND = 1 << 5,         // BLEND_FUNC or MATERIAL_INFO's MATERIAL
	GBX_HAS_TINT = 1 << 6,          // MATERIAL_INFO's COLOR
	GBX_HAS_ROTATION = 1 << 7,
	GBX_HAS_CAPTION = 1 << 8,
	GBX_HAS_DRAWER = 1 << 9,        // GUI_CAPTION_DRAWER
	GBX_HAS_FRAME = 1 << 10,
	GBX_HAS_INPUT = 1 << 11,
	GBX_HAS_EVENT = 1 << 16,        // shifted by gbx_event_t
};

// values of CURRENT_ELEMENT_STATE
enum
{
	GBX_STATE_IDLE = 0,
	GBX_STATE_PRESSED = 2, // pointer button held on it and the pointer still over it
	GBX_STATE_HOT = 3,
	GBX_STATE_FOCUS = 4,
};

// GUI_FLAGS
enum
{
	GBX_FLAG_USE_CURSOR = 1 << 0,
	GBX_FLAG_USE_INPUT = 1 << 1,
	GBX_FLAG_BLOCK_CURSOR = 1 << 2, // GUIs below get no pointer
	GBX_FLAG_BLOCK_INPUT = 1 << 3,  // GUIs below get no keys
	GBX_FLAG_BLOCK_FRAME = 1 << 4,  // GUIs below are neither run nor drawn
	GBX_FLAG_PAUSE = 1 << 5,
	GBX_FLAG_UNIQUE = 1 << 6,       // opening it again returns the open one
	GBX_FLAG_DYNAMIC = 1 << 7,      // freed when closed
};

// an element's current state, or what a single block sets (see has)
struct gbx_visual_t
{
	int has;                 // GBX_HAS_*
	float z;                 // Z_PLANE, 0 is hidden
	bool hasScreenRect;
	bool hasTextureRect;     // else the whole texture
	float screenRect[4];     // left top right bottom
	float textureRect[4];
	float color[4];          // COLOR_MODULATE
	float tint[4];           // MATERIAL_INFO's COLOR
	float rotation;          // degrees about the centre of screenRect
	gbx_blend_t blend;
	bool solid;              // MATERIAL solid: filled with the colour
	int texture;             // TEXTURE node, or CGbxGui::NONE
	int frame;               // GUI_FRAME node, or CGbxGui::NONE
	int caption;             // GUI_CAPTION node, or CGbxGui::NONE
	float captionScale[2];
	float captionColors[8];  // focused, then unfocused
	float captionWrap;       // 0: no wrapping
	bool captionPlaced;      // set by a GUI_CAPTION_DRAWER
	int captionFont;         // 0 is the default font
	int captionJustify;      // GBX_JUSTIFY_*
	int captionVertical;
	float captionTruncate;   // single line cut at this width, 0: off
	bool captionShadow;      // DROPSHADOW
	int input;               // GUI_INPUT node, or CGbxGui::NONE
	int events[GBX_EVENT_COUNT]; // nodes, or CGbxGui::NONE
};

class CGbxGui;

// an action's arguments; past the last one they are empty, as with Cmd_Argv
class CGbxArgs
{
public:
	CGbxArgs( int argc, const char *const *argv ) : m_iArgc( argc ), m_ppArgv( argv ) { }

	int Argc() const { return m_iArgc; }
	const char *Argv( int i ) const { return i >= 0 && i < m_iArgc ? m_ppArgv[i] : ""; }

private:
	int m_iArgc;
	const char *const *m_ppArgv;
};

// carries out the GUI_ACTION_* commands that CGbxGui doesn't handle itself
class IGbxActions
{
public:
	// name is the full keyword, e.g. GUI_ACTION_PLAY_SOUND; false if unhandled
	virtual bool Action( CGbxGui &gui, const char *name, const CGbxArgs &args ) = 0;

protected:
	~IGbxActions() { }
};

/*
A loaded GUI script: variables, screens, elements, focus and pointer, commands and drawing.

- what a GUI_ELEMENT_STATE sets is written into the element and sticks; only COLOR_MODULATE is reset by a state without one
- a dependency uses the state with the highest DEPENDS_VALUE not above the value and the next one up, the first state written if either is missing
- commands run on the games' 60 Hz tick: each element in Z_PLANE order follows its dependencies, runs WHILE_FOCUS and ON_RENDER, follows them again and is drawn
- Z_PLANE 0 elements are not drawn and run no WHILE_FOCUS or ON_RENDER, but still follow their dependencies
- pointer clicks and the wheel go to the hot element and never move the focus
- setting a variable the script doesn't define creates it
*/
class CGbxGui
{
public:
	enum { NONE = -1 };

	CGbxGui();
	~CGbxGui();

	// overrides the dialect's virtual screen size
	void SetScreenSize( float width, float height );

	// default caption font, a path without extension; fonts/alphafont next to the script if unset
	void SetFont( const char *name );

	// host must outlive the GUI. false on script errors or when there are no screens
	bool Load( IGbxScriptHost *host, const char *script );
	void Unload();
	bool IsLoaded() const { return m_bLoaded; }
	const char *Script() const { return m_Script.Get(); }
	const CGbxDocument &Document() const { return m_Document; }

	int NumScreens() const { return m_Screens.Count(); }
	const char *ScreenName( int screen ) const { return m_Screens[screen].name; }
	int ScreenFirstElement( int screen ) const { return m_Screens[screen].firstElement; }
	int ScreenNumElements( int screen ) const { return m_Screens[screen].numElements; }
	int FindScreen( const char *name ) const;

	int NumElements() const { return m_Elements.Count(); }
	const char *ElementName( int element ) const { return m_Elements[element].name; }
	int ElementScreen( int element ) const { return m_Elements[element].screen; }
	int ElementNode( int element ) const { return m_Elements[element].node; }
	int FindElement( const char *name ) const; // the first one of that name

	// focusing another screen fades the current one out first, unless immediately. NONE clears the focus
	void SetFocus( int element, bool immediately = false );
	int Focus() const { return m_iFocus; }

	// shows a screen with nothing focused
	void Show( int screen );
	int Screen() const { return m_iScreen; }
	float Fade() const { return m_flFade; } // 0 to 1, PS2 captions fade with it

	// the games fade out once per run, when a screen goes to one on another background; GUIs given the same flag share it
	void ShareFade( bool *fadeLeft ) { m_pFadeLeft = fadeLeft; }

	int NumVariables() const { return m_Variables.Count(); }
	const char *VariableName( int variable ) const { return m_Variables[variable].name; }
	bool IsString( int variable ) const { return m_Variables[variable].kind >= VAR_STRING; }
	int FindVariable( const char *name ) const;
	float GetFloat( int variable ) const;
	void SetFloat( int variable, float value ); // clamped to MIN_VALUE..MAX_VALUE, or wrapped around with WRAP
	const char *GetString( int variable ) const;
	void SetString( int variable, const char *value );
	void AddFloat( int variable, float amount );
	void SetRunning( int variable, bool running );
	void Rewind( int variable );

	// does nothing if the script has no such variable
	void SetVariable( const char *name, const char *value );

	void SetActions( IGbxActions *actions ) { m_pActions = actions; }

	// NULL: variables that would be cvars stay plain variables. BindCvars looks again at which variables are cvars
	void SetGame( IGbxGame *game );
	void BindCvars();

	// name as GUI_INPUT has it (UP, X, START, ACCEPT); runs the focused element's entry for it, false if none. number goes to IN_KEY_NUMBER
	bool Key( const char *name, int player = 0, int number = 0 );

	// a script's GUI_ACTION or a GUI_ACTION_* keyword
	void Run( const char *action, int argc = 0, const char *const *argv = NULL );

	// a variable's text, a numeric variable printed into buffer, or the word itself
	const char *Text( const char *word, char *buffer, int size ) const;

	// a variable's value, a number as written, or def
	float Number( const char *word, float def = 0.0f ) const;

	bool IsLeavingScreen() const { return m_iPendingFocus != NONE; }

	// GUI_ACTION_EXIT ran: the owner should close the GUI
	bool IsExiting() const { return m_bExiting; }
	void Exit(); // runs ON_CLOSE
	void ClearExit() { m_bExiting = false; m_bRefresh = false; }
	bool WantsRefresh() const { return m_bRefresh; } // the exit was GUI_ACTION_REFRESH

	// NightFire's dialect
	bool HasPointer() const { return m_bPC; }
	int Flags() const { return m_iFlags; } // GBX_FLAG_*
	float VirtualWidth() const { return m_flScreenWidth; }
	float VirtualHeight() const { return m_flScreenHeight; }

	// script coordinates, negative: no pointer. button 0 is left, 1 right; wheel direction 1 is up, -1 down
	void SetPointer( float x, float y );
	void PointerButton( int button, bool down );
	void PointerWheel( int direction );
	void GetPointer( float &x, float &y ) const { x = m_flPointerX; y = m_flPointerY; }
	int Hot() const { return m_iHot; }
	int Captured() const { return m_iCaptured; } // the element a pointer button is held on

	// GBX_STATE_*
	int ElementState( int element ) const;

	// false if the element has no SCREEN_RECT
	bool ElementRect( int element, float *rect ) const;

	// time in seconds, from any starting point
	void Frame( double time );

	// x, y, width, height: the device area the virtual screen is stretched over
	void Draw( IGbxDevice *device, int x, int y, int width, int height );

	// draws GUI_CURSOR at the pointer, false if the script has none
	bool DrawCursor( IGbxDevice *device, int x, int y, int width, int height );

	// re-resolves the shown screen without running commands or advancing time
	void Refresh();

	// the device lost its images, or is a different one
	void ForgetImages();

	// for tests and tools. ResolveElement follows the element's dependencies, which changes it as drawing would
	void ResolveElement( int element, gbx_visual_t &visual );
	void ResolveScreen( int screen, gbx_visual_t &visual ) const;
	void FormatCaption( int caption, CUtlVector<char> &text ) const;

	// names without a directory are relative to the script; extension, if given, replaces the name's own
	void AssetPath( const char *name, const char *extension, char *out, int size ) const;

private:
	enum { VAR_FLOAT = 0, VAR_INTEGER, VAR_STRING, VAR_TEXTURE, VAR_MOVIE };

	struct variable_t
	{
		CUtlString made;   // holds name for variables created at runtime
		const char *name;
		int kind;          // VAR_*
		bool bounded;
		bool loop, wrap;
		int running;       // 1 forward, -1 backward, 0 stopped
		float value, min, max, lerpTime;
		double origin;     // m_flClock at the last rewind
		CUtlString string;
		const struct gbx_cvar_t *cvar; // NULL: no conversion
		CUtlString cvarName;           // empty: not a cvar
	};

	struct screen_t
	{
		const char *name;
		int node;
		int firstElement, numElements;
		float fadeIn, fadeOut;
	};

	struct element_t
	{
		const char *name;
		int node;
		int screen;
		bool isStatic;      // STATIC: never hot
		int flags;          // STATE_*
		bool rendered;      // had its turn in the current tick
		gbx_visual_t now;
		gbx_visual_t drawn; // copy of now taken at its turn, drawn later
	};

	enum { STATE_CAPTURED = 2, STATE_HOT = 4, STATE_FOCUS = 8 };

	struct font_t
	{
		CGbxFont *font;
		int image; // glyph sheet in m_Images
	};

	// the first definition of a name wins
	class CNames
	{
	public:
		void Clear();
		void Add( const char *name, int value );
		int Find( const char *name ) const; // NONE if not found

	private:
		struct entry_t
		{
			const char *name;
			int value, next;
		};

		enum { BUCKETS = 1024 };

		CUtlVector<entry_t> m_Entries;
		CUtlVector<int> m_Buckets;
	};

	struct textline_t
	{
		int first, end; // range of m_Items
		float width;
		bool cut;       // truncated, ends in three dots
	};

	// m_NodeLink of a TEXTURE that names variable v is LINK_VARIABLE - v
	enum
	{
		LINK_VARIABLE = -3,
	};

	struct action_t
	{
		const char *name;
		int node;
	};

	enum { MAX_ARGS = 16, MAX_DEPTH = 32 };

	struct image_t
	{
		CUtlString name;
		int handle, width, height;
		bool tried;
	};

	struct textitem_t
	{
		int kind;    // TEXT_*
		int code;    // character, or picture index
		float width; // unscaled
	};

	enum { TEXT_CHAR = 0, TEXT_SPACE, TEXT_PICTURE, TEXT_NEWLINE };
	enum { FADE_NONE = 0, FADE_OUT, FADE_IN };

	void Build();
	void AddVariable( int node, int kind );
	void AddScreen( int node );
	int AddImage( const char *name );
	int AddFont( const char *name, bool required );
	void Report( gbx_severity_t severity, int node, const char *fmt, ... ) const;
	void ReportOnce( const char *what, gbx_severity_t severity, int node, const char *fmt, ... );

	void PullCvar( int variable );
	void PushCvar( int variable );
	void StoreFloat( int variable, float value );
	void RunVariables();
	void SetSpecial( int variable, const char *text, float number );

	int FindAction( const char *name ) const;
	int VariableFor( const char *name, const char *value, int node );
	float Operand( const char *word ) const;
	void RunCommands( int parent, const CGbxArgs *params );
	void RunCommand( int command, const CGbxArgs *params );
	void CallAction( const char *name, const CGbxArgs &args, int node );
	bool OwnAction( const char *name, const CGbxArgs &args, int node );
	void CopyAttribute( const char *to, const char *from, const char *attribute, int node );
	void RunEvent( int element, gbx_event_t event );
	void RunNode( int node );
	bool Input( int element, const char *name, int player );
	void GiveFocus( int element, bool immediately );
	void SetFlags( int element, int set, int clear );
	void GetHot( int element );
	void LoseHot( int element );
	void Capture( int element );
	void LeaveScreen();
	void MovePointer();
	void Tick();
	void RenderScreen( bool run );
	void RenderElement( int element, bool run );

	void InitVisual( gbx_visual_t &visual ) const;
	void ReadBlock( int block, gbx_visual_t &visual ) const;
	void ReadCaption( int caption, gbx_visual_t &visual ) const;
	void ReadMaterial( int material, gbx_visual_t &visual ) const;
	void ReadDrawer( int drawer, gbx_visual_t &visual ) const;
	bool StateOf( int dependency, gbx_visual_t &settings ) const;
	void ApplySettings( gbx_visual_t &now, const gbx_visual_t &settings, bool strip ) const;
	void ApplyDependencies( int element );
	void ReadFloats( int node, float *out, int count ) const;
	void ReadColor( int node, int first, float *out ) const;

	void ShowScreen( int screen, bool immediately );
	int Background( int screen ) const;
	void DrawVisual( const gbx_visual_t &visual, bool focused );
	void DrawFrame( const gbx_visual_t &visual );
	void DrawCaption( const gbx_visual_t &visual, bool focused );
	void DrawText( const textline_t &line, float x, float y, const gbx_visual_t &visual, const float *color, bool pictures );
	void SplitText( const char *text, const CGbxFont &font );
	void BreakLines( const gbx_visual_t &visual, const CGbxFont &font, float wrap, float truncate );
	float Advance( const textitem_t &item, const gbx_visual_t &visual ) const;
	image_t *Image( int index );
	image_t *ImageByName( const char *name );
	image_t *ImageOfTexture( int texture );

	IGbxScriptHost *m_pHost;
	CGbxDocument m_Document;
	CGbxPictures m_Pictures;
	CGbxPainter m_Painter;
	bool m_bLoaded;
	bool m_bPC;        // NightFire's dialect
	bool m_bSizeGiven; // by SetScreenSize
	int m_iFlags;      // GUI_FLAGS

	CUtlString m_Script;
	CUtlString m_FontName;
	CUtlString m_AssetDir; // the script's directory, with the slash
	float m_flScreenWidth, m_flScreenHeight;

	CUtlVector<variable_t> m_Variables;
	CUtlVector<screen_t> m_Screens;
	CUtlVector<element_t> m_Elements;
	CUtlVector<image_t> m_Images;
	CUtlVector<font_t> m_Fonts; // 0 is the default caption font
	CUtlVector<action_t> m_Actions;
	CNames m_VariableNames, m_ActionNames, m_ElementNames;
	CUtlVector<CUtlString> m_Reported; // keys already given to ReportOnce
	CUtlVector<int> m_NodeLink; // per node: the variable of a GUI_DEPENDENCY, the image of a TEXTURE, the font of a FONT

	// variables the GUI writes itself, NONE where the script doesn't declare them
	int m_iVarElementState, m_iVarThisGeneric, m_iVarFocusName, m_iVarKeyNumber;

	IGbxActions *m_pActions;
	IGbxGame *m_pGame;
	int m_iDepth;        // action nesting
	double m_flTickDebt; // time not yet run as ticks
	double m_flClock;    // advances by one tick at a time
	unsigned int m_uRandom;

	int m_iFocus;
	int m_iHot;
	int m_iCaptured;
	int m_iButtons;      // pointer buttons held: bit 0 left, bit 1 right
	float m_flPointerX, m_flPointerY;
	int m_iPendingFocus; // gets the focus once the screen has faded out
	int m_iScreen;
	int m_iRendered;     // the screen m_Order belongs to
	int m_iFade;
	float m_flFade;
	bool m_bFadeLeft;   // unless ShareFade gives another
	bool *m_pFadeLeft;
	double m_flTime;
	bool m_bTimeKnown;
	bool m_bExiting, m_bRefresh;
	int m_iClose;        // ON_CLOSE node

	IGbxDevice *m_pDevice; // owner of the image handles

	CUtlVector<int> m_Order; // elements rendered in the last tick, bottom to top

	// drawing scratch
	CUtlVector<char> m_Text;
	CUtlVector<textitem_t> m_Items;
	CUtlVector<textline_t> m_Lines;
};

#endif // GBXGUI_H
