/*
 * Copyright 2026, BeMarkDown authors.
 * Distributed under the terms of the GNU General Public License v3.
 */


#include "MarkdownHighlighter.h"

#include <algorithm>

#include <stdlib.h>
#include <string.h>

#include <InterfaceDefs.h>

#include "CodeLanguages.h"
#include "MarkdownRenderer.h"
#include "MarkdownSyntax.h"


// Heading sizes, relative to the editor font.
static const float kHeadingScale[] = { 1.0f, 1.6f, 1.35f, 1.15f, 1.0f, 1.0f,
	1.0f };


static rgb_color
blend(rgb_color a, rgb_color b, float amount)
{
	rgb_color result;
	result.red = (uint8)(a.red + (b.red - a.red) * amount);
	result.green = (uint8)(a.green + (b.green - a.green) * amount);
	result.blue = (uint8)(a.blue + (b.blue - a.blue) * amount);
	result.alpha = 255;
	return result;
}


MarkdownHighlighter::MarkdownHighlighter()
	:
	fBaseFont(be_fixed_font),
	fHideMarkers(false)
{
	UpdateColors();
}


void
MarkdownHighlighter::SetBaseFont(const BFont& font)
{
	fBaseFont = font;
	fStyles.clear();
	fLastFlags.clear();
}


// Colors follow the system's document colors, so they also work with dark
// color schemes.
void
MarkdownHighlighter::UpdateColors()
{
	fTextColor = ui_color(B_DOCUMENT_TEXT_COLOR);
	rgb_color background = ui_color(B_DOCUMENT_BACKGROUND_COLOR);
	fBackgroundColor = background;
	bool dark = background.Brightness() < 128;

	fMarkerColor = blend(fTextColor, background, 0.55f);
	fQuoteColor = blend(fTextColor, background, 0.3f);
	fCodeColor = dark ? make_color(230, 140, 90) : make_color(160, 60, 0);
	fLinkColor = dark ? make_color(110, 170, 255) : make_color(0, 80, 200);

	// Code tokens inside ```language blocks
	for (int i = 0; i < 16; i++)
		fTokenColors[i] = fCodeColor;
	fTokenColors[kTokenPlain] = fTextColor;
	fTokenColors[kTokenComment] = blend(fTextColor, background, 0.45f);
	fTokenColors[kTokenKeyword] = dark
		? make_color(210, 140, 235) : make_color(140, 0, 150);
	fTokenColors[kTokenType] = dark
		? make_color(90, 205, 205) : make_color(0, 115, 125);
	fTokenColors[kTokenString] = dark
		? make_color(150, 215, 125) : make_color(20, 125, 20);
	fTokenColors[kTokenNumber] = dark
		? make_color(230, 140, 90) : make_color(170, 70, 0);
	fTokenColors[kTokenConstant] = dark
		? make_color(240, 125, 125) : make_color(175, 30, 30);
	fTokenColors[kTokenPreprocessor] = dark
		? make_color(215, 185, 95) : make_color(125, 95, 0);
	fTokenColors[kTokenVariable] = dark
		? make_color(120, 175, 255) : make_color(0, 85, 195);
	fTokenColors[kTokenFunction] = dark
		? make_color(165, 165, 255) : make_color(55, 55, 165);

	fStyles.clear();
	fLastFlags.clear();
}


// Internal flag for symbols drawn hidden; above the MarkdownSyntax flags.
static const uint32 kHidden = 1 << 24;


void
MarkdownHighlighter::SetHideMarkers(bool hide)
{
	fHideMarkers = hide;
	fLastFlags.clear();
}


text_run_array*
MarkdownHighlighter::Highlight(const char* text, int32 length,
	int32 revealStart, int32 revealEnd, int32 dirtyStart, int32 dirtyEnd,
	int32& rangeStart, int32& rangeEnd)
{
	if (length <= 0) {
		fLastFlags.clear();
		return NULL;
	}

	std::vector<uint32> flags(length);
	markdown_syntax_flags(text, length, (uint32_t*)&flags[0]);

	if (fHideMarkers) {
		for (int32 i = 0; i < length; i++) {
			if ((flags[i] & (kSyntaxMarker | kSyntaxURL)) != 0
				&& (flags[i] & kSyntaxRule) == 0
				&& (i < revealStart || i >= revealEnd))
				flags[i] |= kHidden;
		}
	}

	// Only restyle what changed since the last time: restyling the whole
	// text makes BTextView lay out and redraw everything, which is slow.
	// The changed part is what differs from the previous styles (compared
	// from both ends) plus the text edited since then.
	int32 start = 0;
	int32 end = length;
	if (!fLastFlags.empty()) {
		int32 lastLength = fLastFlags.size();
		int32 common = std::min(length, lastLength);
		int32 prefix = 0;
		while (prefix < common && flags[prefix] == fLastFlags[prefix])
			prefix++;
		int32 suffix = 0;
		while (suffix < common - prefix
			&& flags[length - 1 - suffix]
				== fLastFlags[lastLength - 1 - suffix])
			suffix++;
		start = prefix;
		end = length - suffix;
		if (dirtyStart < dirtyEnd) {
			start = std::min(start, dirtyStart);
			end = std::max(end, dirtyEnd);
		}
		start = std::max((int32)0, start);
		end = std::min(length, end);
	}
	fLastFlags.swap(flags);

	if (start >= end)
		return NULL;

	int32 count = 1;
	for (int32 i = start + 1; i < end; i++) {
		if (fLastFlags[i] != fLastFlags[i - 1])
			count++;
	}

	text_run_array* runs = BTextView::AllocRunArray(count);
	if (runs == NULL)
		return NULL;

	int32 run = 0;
	for (int32 i = start; i < end; i++) {
		if (i > start && fLastFlags[i] == fLastFlags[i - 1])
			continue;
		const Style& style = _StyleFor(fLastFlags[i]);
		runs->runs[run].offset = i - start;
		runs->runs[run].font = style.font;
		runs->runs[run].color = style.color;
		run++;
	}

	rangeStart = start;
	rangeEnd = end;
	return runs;
}


void
MarkdownHighlighter::Invalidate()
{
	fLastFlags.clear();
}


text_run_array*
MarkdownHighlighter::RunsFor(const std::vector<RenderedRun>& runs)
{
	if (runs.empty())
		return NULL;

	text_run_array* array = BTextView::AllocRunArray(runs.size());
	if (array == NULL)
		return NULL;

	for (size_t i = 0; i < runs.size(); i++) {
		const Style& style = _StyleFor(runs[i].flags);
		array->runs[i].offset = runs[i].offset;
		array->runs[i].font = style.font;
		array->runs[i].color = style.color;
	}
	return array;
}


const MarkdownHighlighter::Style&
MarkdownHighlighter::_StyleFor(uint32 flags)
{
	std::map<uint32, Style>::iterator found = fStyles.find(flags);
	if (found != fStyles.end())
		return found->second;

	Style style;
	style.font = fBaseFont;
	style.color = fTextColor;

	int level = syntax_heading_level(flags);
	if ((flags & (kSyntaxCode | kSyntaxTable)) != 0) {
		BFont fixed(be_fixed_font);
		fixed.SetSize(fBaseFont.Size());
		style.font = fixed;
	}
	if (level > 0)
		style.font.SetSize(fBaseFont.Size() * kHeadingScale[level]);

	uint16 face = 0;
	if (level > 0 || (flags & kSyntaxBold) != 0)
		face |= B_BOLD_FACE;
	if ((flags & (kSyntaxItalic | kSyntaxQuote)) != 0
		&& _HasItalic(style.font))
		face |= B_ITALIC_FACE;
	if ((flags & kSyntaxStrike) != 0)
		face |= B_STRIKEOUT_FACE;
	if (syntax_code_token(flags) == kTokenComment && _HasItalic(style.font))
		face |= B_ITALIC_FACE;
	if ((flags & kSyntaxLink) != 0 && (flags & kSyntaxMarker) == 0)
		face |= B_UNDERSCORE_FACE;
	if ((flags & kSyntaxListMarker) != 0)
		face |= B_BOLD_FACE;
	style.font.SetFace(face != 0 ? face : B_REGULAR_FACE);

	if ((flags & kHidden) != 0) {
		// A BTextView can't skip characters, so hidden symbols are drawn
		// tiny and in the background color. A line made only of hidden
		// symbols (like a ``` fence) shrinks to almost nothing.
		style.font.SetSize(1.0f);
		style.color = fBackgroundColor;
	} else if ((flags & (kSyntaxMarker | kSyntaxURL)) != 0)
		style.color = fMarkerColor;
	else if (syntax_code_token(flags) != kTokenNone)
		style.color = fTokenColors[syntax_code_token(flags)];
	else if ((flags & kSyntaxCode) != 0)
		style.color = fCodeColor;
	else if ((flags & (kSyntaxLink | kSyntaxListMarker)) != 0)
		style.color = fLinkColor;
	else if ((flags & kSyntaxQuote) != 0)
		style.color = fQuoteColor;

	return fStyles[flags] = style;
}


// Monospaced fonts often have no italic; asking for it would silently give
// another font, so italic is only used when the family has it.
bool
MarkdownHighlighter::_HasItalic(const BFont& font) const
{
	font_family family;
	font_style currentStyle;
	font.GetFamilyAndStyle(&family, &currentStyle);

	int32 count = count_font_styles(family);
	for (int32 i = 0; i < count; i++) {
		font_style style;
		uint16 face;
		uint32 flags;
		if (get_font_style(family, i, &style, &face, &flags) == B_OK
			&& (face & B_ITALIC_FACE) != 0)
			return true;
	}
	return false;
}
