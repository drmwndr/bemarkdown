/*
 * Copyright 2026, BeMarkDown authors.
 * Distributed under the terms of the GNU General Public License v3.
 */
#ifndef EDITOR_FONT_H
#define EDITOR_FONT_H


#include <Font.h>


// Returns the font used to display the text for one of the EditorFontType
// values. Only native Haiku fonts are used, at the size of the system font.
BFont editor_font(int32 type);


#endif	// EDITOR_FONT_H
