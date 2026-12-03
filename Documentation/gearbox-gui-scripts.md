# Gearbox GUI scripts

The menu language of Gearbox's console GUI, used by Half-Life for PlayStation 2 (2001) and 007 NightFire for PC (2002). `gbxgui/` implements it, `menus/GbxFrontend.cpp` connects it to the engine.

There are two dialects. A script with a `MATERIAL_INFO`, `GUI_CAPTION_DRAWER`, `GUI_FLAGS` or `GUI_CURSOR` block is NightFire's, any other is PS2's. Differences are marked in place and summed up in [Dialects](#dialects).

## Lexical rules

- Words are separated by blanks and line breaks. Line breaks mean nothing else.
- `#` starts a comment to the end of the line, anywhere outside a string.
- `"..."` is one word. There are no escapes, and a string never continues past its line: an unclosed one ends there.
- A NUL byte ends the script.
- Keywords are case sensitive.
- Numbers are decimal, with an optional sign, fraction, exponent and `f` suffix: `-1`, `0.5`, `0.9f`.
- Booleans are `TRUE`, `FALSE`, `YES`, `NO`.

### Preprocessor

A line whose first non-blank character is `!` is a directive:

| Directive | Effect |
|---|---|
| `!define NAME body` | The body runs to the end of the line, a trailing `\` continues it on the next one. Defining a name again replaces its body. |
| `!include file`, `!include "file"` | Inserts the file, looked up next to the including script first. Nests 16 deep. |

Macros replace whole words (`[A-Za-z_][A-Za-z0-9_]*`) everywhere, inside strings too: scripts localize with `TEXT "LOCALIZE_RESUME"`. Bodies are expanded again; a macro inside its own body is left as is.

## Structure

```
KEYWORD value...               property, takes a fixed number of values
KEYWORD ... END                block
EVENT GUI_COMMAND word... END  event, exactly one command
```

The number of values ends a property, not the line. An optional value is taken only if the next word fits its type, as the alpha of `COLOR_MODULATE r g b [a]`. The same keyword can mean different things in different blocks: `WRAP` is a boolean in a variable and a width in a caption.

The top level holds variables, `GUI_ACTION`, `GUI_SCREEN`, `GUI_FLAGS`, `GUI_CURSOR` and the `ON_CLOSE` event.

Shipped scripts have mistakes, so the parser goes on with a warning:

- An unknown word is skipped, an unknown `GUI_*` block is skipped up to its `END`.
- A block that cannot be inside the open one closes it.
- A `GUI_COMMAND` or `PARAMS` without `END` stops before the next `GUI_COMMAND`.
- An `END` with nothing open is ignored.

## Variables

```
GUI_VARIABLE_FLOAT
	NAME name
	INITIAL_VALUE n
	MIN_VALUE n
	MAX_VALUE n
	WRAP bool
	LERP_TIME seconds
	LOOP bool
	RUNNING bool
END
GUI_VARIABLE_INTEGER ... END                       NightFire, same keywords
GUI_VARIABLE_STRING NAME name VALUE "text" END
GUI_VARIABLE_TEXTURE NAME name TEXTURE file END    NightFire
GUI_VARIABLE_MOVIE                                 NightFire
	NAME name
	TEXTURE file
	LOOPING bool
	AUDIO bool
	EXCLUSIVE bool
END
```

- Variables belong to their script. The first definition of a name counts.
- `MIN_VALUE` and `MAX_VALUE` default to 0, so a number without them is always 0.
- A number is clamped to `MIN_VALUE`..`MAX_VALUE` when set. With `WRAP`, going below the minimum gives the maximum and going above the maximum gives the minimum. An integer drops its fraction.
- The start value is `INITIAL_VALUE`, or `MIN_VALUE` if `LERP_TIME` is set.
- A `LERP_TIME` variable that runs goes from the minimum to the maximum (or back, reversed) over `LERP_TIME` seconds, counted from its last rewind. At the end, `LOOP` starts over. Otherwise it stops: PS2 keeps the end value, NightFire falls back to the minimum. `GUI_ACTION_VCR_VARIABLE` drives it.
- Read as a number, a string is converted with `atof`. Read as text, a number prints as `%d` if whole, else `%f`.

### Console variables

A `FLOAT` or `STRING` variable named like a console variable is that console variable: reading takes its value, setting writes it, and `INITIAL_VALUE` doesn't matter. `INTEGER` variables are never bound.

In Xash3D FWGS, `gbxgui/GbxCvars.cpp` maps script names to the engine's console variables and units (name, scale and offset). Values the engine has no console variable for, such as PS2's `WhichPlayerPaused` or the cheat unlocks, are kept by the menu in `gbxgui.cfg`. Unmapped variables are bound when their name is lowercase with an underscore and the engine has that console variable.

### Variables the GUI writes

Only if the script declares them:

| Variable | Written | Value |
|---|---|---|
| `CURRENT_ELEMENT_STATE` | before an element follows its dependencies or runs its input | 0 idle, 2 pressed, 3 hot, 4 focused; the first that applies |
| `THIS_GENERIC` | before an element runs its input | the element's name |
| `CURRENT_GENERIC_FOCUS` | every tick | the focused element's name |
| `IN_KEY_NUMBER` | on every key | the key's number, see [Input](#input) |
| `THIS_MENU` | when the GUI opens | its script |

Pressed means a pointer button went down on the element and the pointer is still over it.

## Screens and elements

```
GUI_SCREEN
	NAME name
	FADE_IN_TIME seconds
	FADE_OUT_TIME seconds
	<element keywords: the background, stretched over the whole screen>
	GUI_GENERIC ... END
	...
END

GUI_GENERIC
	NAME name
	STATIC
	Z_PLANE z
	SCREEN_RECT left top right bottom | SCREEN_RECT_LTWH left top width height
	TEXTURE file
	TEXTURE_RECT left top right bottom
	BLEND_FUNC source dest
	COLOR_MODULATE r g b [a]
	MATERIAL_INFO ... END              NightFire
	GUI_CAPTION ... END
	GUI_CAPTION_DRAWER ... END         NightFire
	GUI_FRAME ... END                  NightFire
	GUI_INPUT ... END
	GUI_DEPENDENCY ... END             any number
	<events>
END
```

Coordinates are units of the virtual screen, which is 512×448 on PS2 and 640×480 in NightFire, with y down. It is stretched over the display.

| Keyword | Meaning |
|---|---|
| `NAME` | `GUI_ACTION_SET_FOCUS` finds the first element of a name |
| `STATIC` | never hot under the pointer |
| `Z_PLANE` | 1..99, drawn in ascending order, script order within a plane. 0 hides the element: not drawn, no `WHILE_FOCUS` or `ON_RENDER`, but it still follows its dependencies and can be hot |
| `SCREEN_RECT` | without one, nothing but a caption is drawn |
| `TEXTURE` | image file, or a texture or string variable naming one (`TEXTURE @var` too) |
| `TEXTURE_RECT` | texels; the whole image without it; a flipped rectangle mirrors |
| `BLEND_FUNC` | `GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA` blends, `GL_ONE GL_ONE` and `GL_SRC_ALPHA GL_ONE` add |
| `COLOR_MODULATE` | multiplies the picture; in NightFire its caption and frame too |

Colours: in `COLOR_MODULATE` and caption `COLORS`, a component up to 1 is a fraction and a larger one is out of 255. `MATERIAL_INFO`'s `COLOR` is always out of 255.

A file name without a directory is next to the script, one with a directory is a path of the game. Images load as `.png` and PS2 sounds as `.wav`, whatever extension the script gives (`buttons.psi`, `select.vag`).

### MATERIAL_INFO

NightFire's picture: a block in an element, a state or `GUI_CURSOR`.

| Keyword | Meaning |
|---|---|
| `MATERIAL name` | `frontend` blends, `spr_additive` adds, `solid` fills the rectangle with `COLOR`. `frontend2x`, `frontend_reverse` and `frontend_wrap` are drawn as `frontend`: what they changed is not known |
| `TEXTURE file` | as above |
| `TEXTURE_RECT l t r b`, `TEXTURE_RECT_LTWH l t w h` | texels |
| `COLOR r g b a` | out of 255 |
| `ROTATION degrees` | counter-clockwise about the centre of `SCREEN_RECT`; the texture turns with it |

## States

```
GUI_DEPENDENCY
	NAME variable
	STATE_SELECTION_LINEAR bool
	GUI_ELEMENT_STATE
		DEPENDS_VALUE n
		<element keywords>
	END
	...
END
```

- The variable's value picks two states: the lower one has the highest `DEPENDS_VALUE` not above the value, the upper one the lowest above it. A missing one is the first state written. States may be written in any order.
- The lower state is used, and what it lacks comes from the upper one. With `STATE_SELECTION_LINEAR`, what both have blends by where the value lies between them: `Z_PLANE` (whole numbers), rectangles, colours and rotation are interpolated, the rest is the lower state's.
- A state writes what it sets into the element, and that stays when a state that doesn't set it takes over. Only `COLOR_MODULATE` goes back to white under a state without one. A `GUI_CAPTION_DRAWER` is replaced whole.
- Event commands are the lower state's. With `STATE_SELECTION_LINEAR` they count only while the value is on that state, and the upper state's take over once the value reaches it, if the lower state has none.
- Dependencies apply in order. One on a variable the script doesn't define counts as 0.

## Captions

```
GUI_CAPTION
	TEXT "text"
	PARAMS variable... END
	SCALE x y                          PS2
	COLORS r g b a r g b a             PS2: with the focus, without
	WRAP x                             PS2: screen x where lines break
END

GUI_CAPTION_DRAWER                     NightFire
	FONT path                          without extension: gui/fonts/SerpentineMedium-20
	SCALE x y
	COLORS r g b a r g b a
	JUSTIFY LEFT | CENTER | RIGHT
	VERTICAL TOP | CENTER | BOTTOM
	WRAP width
	TRUNCATE width
	DROPSHADOW bool
	MATERIAL name                      unused
END
```

Text:

- Without `PARAMS` the text is shown as written, `%` included.
- With `PARAMS` it is a printf format. Each conversion takes the next word of `PARAMS` that names a variable; words that don't are skipped. The variable's type picks the conversion: `s` for strings, `d` for integers, the written one for floats (`%s` of a float prints `%g`). Flags, width and precision are kept, `%%` is `%`.
- `\n` or `\N` breaks the line, with no blank needed after it (`\nPress`).
- `\NAME` is a picture from `glyphs.txt` if it has one of that name, such as `\X_BUTTON`; it is centred on the line.

Layout:

- PS2: lines start at the top left of `SCREEN_RECT`. A line is the font's height times the `SCALE` y; a character advances its width times the `SCALE` x.
- NightFire: a line is `(int)(height × scale y)` and empty lines take no room. A character advances `(int)((width + 1) × scale x)`, and one the font lacks is drawn as its first glyph.
- NightFire: `WRAP` and `TRUNCATE` are widths from the left edge, and `JUSTIFY` aligns lines within that width, never within the rectangle. `VERTICAL` places the text within the rectangle's height.
- `WRAP` breaks before a word that would cross it; NightFire doesn't count the word's last character. `TRUNCATE` keeps one line and ends a cut one with `...`.
- `DROPSHADOW` draws black copies at −1, +1 and +2 units, with 0.2, 0.7 and 0.2 of the text's alpha.

### Fonts and pictures

A font is a sheet `name.png` and a table `name.dat`, NightFire's format (PS2 `.psf` fonts are converted to it):

```
cellsize 31 37           cell width, cell height = line height
32 7 37 31 0             code width height x y, one line per character
```

PS2 captions use `fonts/alphafont` next to the script. NightFire names the font in each drawer.

`glyphs.txt`, next to the script, lists the caption pictures that the PS2 game had built in:

```
# name     texture      left top right bottom (texels)
X_BUTTON   buttons.psi  107  87  125   106
```

## GUI_FRAME

NightFire, a frame of nine pieces:

```
GUI_FRAME
	MATERIAL name
	TEXTURE file
	BLOCKSIZE width height             corner size
	TEXTURE_RECT <9 × l t r b> END
	COLORS <9 × r g b a> END
	SCREEN_RECT_LTWH left top width height
END
```

- The pieces go clockwise from the top left corner, the centre last. Corners are `BLOCKSIZE`, edges and the centre stretch.
- `SCREEN_RECT_LTWH` is relative to the element's top left corner, and it alone gives the frame's size.
- The colours are multiplied by `COLOR_MODULATE`.

## GUI_CURSOR

NightFire, the mouse cursor:

```
GUI_CURSOR
	MATERIAL_INFO ... END
	HOTSPOT x y
	SIZE width height                  32 32 if not given
END
```

It is drawn at the pointer minus `HOTSPOT`, by the topmost GUI that has one. A GUI without `USE_CURSOR` hides the cursor of those below.

## Commands

```
GUI_COMMAND [test a b] action [argument...] END

GUI_ACTION
	NAME name
	GUI_COMMAND ... END
	...
END
```

- An action is a `GUI_ACTION` of the script or a built-in `GUI_ACTION_*`. The script's are looked up first. An unknown action does nothing.
- If `action` is a string variable whose value names an action, that action runs.
- A test as the first word runs the action only if it passes. `EQUALS`, `NOTEQUALS`, `LESSTHAN` and `GREATERTHAN` compare numbers: a word that starts with a digit, or `-` and a digit, is a number, any other is a variable's value. `STRINGSEQUAL` compares texts: a variable's text, or the word itself.
- In a `GUI_ACTION`, `$param0`..`$param9` stand for the caller's arguments. They are replaced as text anywhere in a word, inside quotes too.
- A command has up to 16 words, and calls nest up to 32 deep.

### Events

| Event | Runs when |
|---|---|
| `GET_FOCUS` | the element gets the focus |
| `LOSE_FOCUS` | it loses the focus |
| `WHILE_FOCUS` | every tick while it has the focus, except while its screen fades out |
| `ON_RENDER` | every tick, right before it is drawn |
| `GET_HOT`, `LOSE_HOT` | the pointer comes over it, leaves it (NightFire) |
| `ON_CLOSE` | top level: the GUI exits or is closed |

The element follows its dependencies just before an event, so the current state's command runs. An event takes one command; a `GUI_ACTION` holds more.

## Input

```
GUI_INPUT
	NAME GUI_COMMAND ... END
	...
END
```

- Keys go to the focused element only. The first entry that matches runs. `ANY` matches every key, so the entries after it never run.
- A key that arrives while the screen fades out is ignored.

| | Names | `IN_KEY_NUMBER` |
|---|---|---|
| PS2 | `UP` `DOWN` `LEFT` `RIGHT` `X` `CIRCLE` `SQUARE` `TRIANGLE` `LEFTSHOULDER1` `LEFTSHOULDER2` `RIGHTSHOULDER1` `RIGHTSHOULDER2` `L3` `R3` `SELECT` `START`; `P1_` or `P2_` in front matches one controller | the game's key number, below |
| NightFire | `UP` `DOWN` `LEFT` `RIGHT` `CANCEL` `ACCEPT` from keys; `CLICK` `RCLICK` `MWUP` `MWDOWN` from the pointer; `PAGEUP` `PAGEDOWN` never come | 11 up, 12 down, 13 left, 14 right, 15 cancel, 16 accept |

PS2 key numbers:

| Numbers | Keys |
|---|---|
| 0–127 | ASCII: 9 Tab, 13 Enter, 27 Escape, 32 space, 127 Backspace |
| 128–152 | 128–131 arrows, 132 Alt, 133 Ctrl, 134 Shift, 135–146 F1–F12, 147 Insert, 148 Delete, 149 Page Down, 150 Page Up, 151 Home, 152 End |
| 200–202, 207, 208 | mouse buttons 1–3, wheel down, wheel up |
| 210–225 | controller 1: up, down, left, right, triangle, X, square, circle, L1, L2, L3, R1, R2, R3, select, start |
| 310–325 | controller 2, the same |

### Pointer

NightFire, with `USE_CURSOR`:

- The hot element is the one under the pointer with the highest `Z_PLANE`, the first in the script on a tie, and never a `STATIC` one. It changes only when the pointer moves.
- A button going down captures the hot element. Released over it, the left button runs `CLICK` and the right one `RCLICK`. The wheel runs `MWUP` or `MWDOWN` on the hot element.
- The pointer never moves the focus; scripts do that in `GET_HOT`.

## Running

Commands run on a 60 Hz tick: scripts count frames, and a loading screen shows for exactly one. Each tick:

1. `LERP_TIME` variables and fades advance.
2. Each element of the shown screen, by `Z_PLANE` and then script order, follows its dependencies. Unless hidden, it then runs `WHILE_FOCUS` (if focused) and `ON_RENDER`, follows its dependencies again, and is drawn as it is then.

A state that shows a hidden element takes effect on the next tick. A command that switches screens ends the tick, and the new screen gets one of its own.

### Focus and screens

- One screen is shown and at most one of its elements has the focus. When a GUI opens, the element it is opened with gets the focus, by default the first one of the script.
- `GUI_ACTION_SET_FOCUS` runs `LOSE_FOCUS` on the old element and `GET_FOCUS` on the new one. It does nothing if the element already has the focus.
- Focusing an element of another screen switches to that screen at once. Only the first switch of a run between screens with different background textures fades: the old screen stays for its `FADE_OUT_TIME`, then the new one is shown.
- The fade is a value from 0 to 1. It rises over the screen's `FADE_IN_TIME` when a GUI opens and after that one fade out, and falls over `FADE_OUT_TIME` during it. PS2 multiplies caption alpha by it; nothing else fades, and NightFire doesn't use it.
- `GUI_ACTION_EXIT` closes the GUI: `ON_CLOSE` runs once, and the GUI goes away after the tick. Closing it from outside runs `ON_CLOSE` too.

### Several GUIs

NightFire stacks GUIs, the newest on top, and opens and closes them with `GUI_ACTION_DIALOG`. A `GUI_FLAGS` block lists a script's flags:

| Flag | Meaning |
|---|---|
| `USE_CURSOR` | takes the pointer and shows the cursor |
| `USE_INPUT` | asks the engine for the keyboard; Xash3D FWGS always sends it |
| `BLOCK_CURSOR` | GUIs below get no pointer |
| `BLOCK_INPUT` | GUIs below get no keys |
| `BLOCK_FRAME` | GUIs below neither run nor are drawn |
| `PAUSE` | pauses the game while shown; unused in Xash3D FWGS |
| `UNIQUE` | opening it again brings up the open one |
| `DYNAMIC` | freed once closed |

Opening a script that is already open opens another copy, unless it is `UNIQUE`; a closed one is reused.

PS2 shows one GUI at a time: the front end, or the pause menu during a game. `GUI_ACTION_SET_FRONT_END` and `GUI_ACTION_SET_PAUSE_MENU` choose the script and element they open with next.

## Built-in actions

| Action | Arguments | Effect |
|---|---|---|
| `GUI_ACTION_SET_FOCUS` | element | the name may be in a string variable |
| `GUI_ACTION_SET_VARIABLE` | variable value | the value as written. `NULL` empties a string, `RANDOM` is a random number between the minimum and the maximum (whole for an integer), `RANDOMINT` a whole one |
| `GUI_ACTION_ADD_VARIABLE` | variable amount | adds a number or a variable's value; to a string, appends the word |
| `GUI_ACTION_SET_VARIABLE_VARIABLE` | to from | copies a value; `from` may be a console variable |
| `GUI_ACTION_VCR_VARIABLE` | variable `PLAY` \| `REVERSE` \| `PAUSE` \| `REWIND` \| `FASTFORWARD` | runs a `LERP_TIME` variable forward or backward, or stops it. `REWIND` and `FASTFORWARD` restart its clock at the minimum or the maximum; `PLAY` doesn't, so scripts rewind first |
| `GUI_ACTION_COPY_ATTRIBUTE` | to from `SCREEN_RECT` | copies an element's current rectangle; nothing else can be copied |
| `GUI_ACTION_EXIT` | | closes the GUI |
| `GUI_ACTION_REFRESH` | | closes the GUI and loads it again |
| `GUI_ACTION_PLAY_SOUND` | file [volume] | the volume is unused |
| `GUI_ACTION_PRINTF` | text | to the console |
| `GUI_ACTION_EXECUTE` | `ADD` text [`QUOTED`], `ADDLINE` text [`QUOTED`], `SETCVAR` cvar value, `GETCVAR` cvar variable | `ADD` appends to a console line, `ADDLINE` appends and runs it; `QUOTED` puts the text in quotes. Text and values may be variables |
| `GUI_ACTION_SLIDER_HELPER` | `UPDATE` \| `V_UPDATE` \| `REFRESH` thumb min max value fraction [track] | `UPDATE` puts the thumb's left edge (`V_UPDATE`: top edge) at the pointer within the track element and sets value and fraction 0..1 from it. `REFRESH` sets the fraction from the value |
| `GUI_ACTION_TEXT_ENTRY_HELPER` | see below | edits a string variable |
| `GUI_ACTION_MOVIE_VARIABLE` | variable `UPDATE` \| `PLAY` \| `STOP` \| `FREE` | the variable is 0 none, 1 opened, 2 playing, 3 ended |
| `GUI_ACTION_DIALOG` | `OPENMENU` script, `CLOSEMENU` script, `SETVARIABLE` script variable value, `LOADACTION` action | NightFire; the script may be in a string variable such as `THIS_MENU`. `SETVARIABLE` loads the script if it isn't yet. `LOADACTION` has nothing to do |

`GUI_ACTION_TEXT_ENTRY_HELPER`:

| Sub-command | Effect |
|---|---|
| `SETPARAMS STYLE "words"` | what may be typed: `ALPHA` letters and space, `NUMERIC` digits, `FOREIGN` Latin-1 letters, combined. `IPADDRESS` (digits, `.`, `:`) and `PRINTABLE` stand alone. `NOWS` forbids spaces. `PUNCTUATION`, `SYMBOLS` and `CAPS` change nothing. No style: anything |
| `SETPARAMS LENGTH n` | longest text, up to 255 |
| `SETPARAMS NUMRANGE min max` | a `NUMERIC` entry is clamped to it when it ends, an empty one is the minimum |
| `BEGINENTRY variable` | starts editing. The variable shows the text with an `I` at the cursor. Typing inserts, Insert switches to overwriting, Backspace, Delete, Left, Right, Home and End edit |
| `ENDENTRY 1` \| `ENDENTRY 0` | ends editing, keeping the text or restoring the old one |
| `ISEDITING variable \| ANY result` | sets result to 1 while that variable is being edited, else 0 |

Enter and Escape still reach the focused element's `GUI_INPUT`, which ends the entry itself.

### Game actions

These belong to the game, not the language. Their sub-commands and the variables they write are listed in `gbxgui/GbxSystem.h` and `gbxgui/GbxNightfire.h`.

| Game | Actions |
|---|---|
| PS2 | `GUI_ACTION_APP_STRING` line (a console line of the PS2 engine; `GbxCvars.cpp` translates it), `GUI_ACTION_SET_FRONT_END` and `GUI_ACTION_SET_PAUSE_MENU` archive script [element], `GUI_ACTION_GAME_SAVE`, `GUI_ACTION_MEMORY_SAVE`, `GUI_ACTION_SYSTEM_IDENTIFY_STATE`, `GUI_ACTION_SYSTEM_SAVE_MANUAL_USE`, `GUI_ACTION_ADD_ON_STATE`, `GUI_ACTION_IS_DEVICE_CONNECTED`, `GUI_ACTION_BIND_HELPER`, `GUI_ACTION_SET_GAME`, `GUI_ACTION_SET_VOLUME`, `GUI_ACTION_VIBRATE`, `GUI_ACTION_DISPLAY_MODE`, `GUI_ACTION_MODIFY_VIEWPORT` |
| NightFire | `GUI_ACTION_BOND_SOUND` file (under `sound/`), `GUI_ACTION_KEY_CONFIG`, `GUI_ACTION_MAP_HELPER`, `GUI_ACTION_SAVE_LOAD_HELPER`, `GUI_ACTION_SERVER_OPTIONS`, `GUI_ACTION_BOT_HELPER`, `GUI_ACTION_GAMESPY`, `GUI_ACTION_MUSIC`, `GUI_SETTINGS_FILE`, `GUI_FILE_PARSER` |

## Dialects

| | PS2 | NightFire |
|---|---|---|
| Virtual screen | 512×448 | 640×480 |
| Pictures | `TEXTURE`, `TEXTURE_RECT`, `BLEND_FUNC` | `MATERIAL_INFO`, `GUI_FRAME` |
| Caption looks | in `GUI_CAPTION` | in `GUI_CAPTION_DRAWER` |
| Caption `WRAP` | screen x | width |
| `COLOR_MODULATE` | the picture | the picture, caption and frame |
| Fades | captions only | none |
| A finished `LERP_TIME` | stays at the end | falls back to the minimum |
| Input | controller buttons, two players | arrows, `ACCEPT`, `CANCEL` and the pointer |
| GUIs | one at a time | a stack of dialogs |

## Xash3D FWGS

- The interpreter is built only with `MAINUI_GBX_MENU_INTERPRETER`: the CMake option of that name, or `--enable-gbx-menu-interpreter` for waf.
- With `ui_gbxgui 1`, the default, a game directory with scripts gets them as its main menu and pause menu:

  | | Front end | Pause menu |
  |---|---|---|
  | PS2 | `gui/guidef.txt` | `gui/pausegui.txt`, `gui/dmpause.txt` in multiplayer |
  | NightFire | `gui/Scripts/Mainmenu/Nightfire.txt` | `gui/Scripts/Escapemenu/menu.txt`, `mpmenu.txt` in multiplayer |

- `menu_gbxgui [script [element]]` shows any script.
- PS2 keys:

  | Keys | Buttons |
  |---|---|
  | arrows, d-pad | `UP` `DOWN` `LEFT` `RIGHT` |
  | Enter, left mouse button | `X`, or `START` where `X` does nothing |
  | Space | `START`, or `X` where `START` does nothing |
  | Escape, Backspace, right mouse button | `TRIANGLE` |
  | Delete | `SQUARE` |
  | Tab | `SELECT` |
  | Page Up, Page Down, Home, End | `LEFTSHOULDER1`, `RIGHTSHOULDER1`, `LEFTSHOULDER2`, `RIGHTSHOULDER2` |
  | gamepad | buttons by position, not by label |

- NightFire keys: mouse, arrows, Enter for `ACCEPT`, Escape for `CANCEL`.
- Not done: movies end as soon as they start.
- Where the originals differ: numbers compare with a tolerance of 0.0001, setting a variable the script doesn't define creates it, and a missing `$paramN` is empty. The originals compare exactly, crash on an undefined variable, and keep `$paramN` as text. During the one fade out input waits and the element asked for gets the focus at its end; the games run its `GET_FOCUS` at once and then focus the new screen's last focused element.
