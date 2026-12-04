/*
 * Copyright 2026, BeMarkDown authors.
 * Distributed under the terms of the GNU General Public License v3.
 */


#include "EditorFont.h"

#include <string.h>

#include "Constants.h"


// Serif families that come with Haiku, in order of preference.
static const char* const kSerifFamilies[] = {
	"Noto Serif",
	"DejaVu Serif",
	NULL
};


static bool
font_family_installed(const char* family)
{
	int32 count = count_font_families();
	for (int32 i = 0; i < count; i++) {
		font_family name;
		uint32 flags;
		if (get_font_family(i, &name, &flags) == B_OK
			&& strcmp(name, family) == 0)
			return true;
	}
	return false;
}


BFont
editor_font(int32 type)
{
	switch (type) {
		case kEditorFontSerif:
		{
			BFont font(be_plain_font);
			for (int32 i = 0; kSerifFamilies[i] != NULL; i++) {
				if (font_family_installed(kSerifFamilies[i])) {
					font.SetFamilyAndFace(kSerifFamilies[i], B_REGULAR_FACE);
					break;
				}
			}
			return font;
		}

		case kEditorFontSansSerif:
			return BFont(be_plain_font);

		case kEditorFontMonospaced:
		default:
		{
			// Same size as the other choices, so switching doesn't jump.
			BFont font(be_fixed_font);
			font.SetSize(be_plain_font->Size());
			return font;
		}
	}
}
