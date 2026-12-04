/*
 * Copyright 2026, BeMarkDown authors.
 * Distributed under the terms of the GNU General Public License v3.
 */
#ifndef MARKDOWN_HIGHLIGHTER_H
#define MARKDOWN_HIGHLIGHTER_H


#include <map>
#include <vector>

#include <Font.h>
#include <GraphicsDefs.h>
#include <TextView.h>


// Turns the syntax flags of a Markdown text into the fonts and colors used
// to show the formatting in the editor. Markdown symbols stay visible, in a
// lighter color.
class MarkdownHighlighter {
public:
								MarkdownHighlighter();

			void				SetBaseFont(const BFont& font);
			void				UpdateColors();

			// Hides the Markdown symbols, except in [revealStart, revealEnd)
			// passed to Highlight(), so the text reads like formatted text.
			void				SetHideMarkers(bool hide);

			// Styles the text and returns a run array for the part whose
			// style changed since the previous call, [rangeStart, rangeEnd),
			// with offsets relative to rangeStart. Returns NULL when nothing
			// changed. Free the result with BTextView::FreeRunArray().
			// [dirtyStart, dirtyEnd) is the text edited since the previous
			// call, which always needs new styles.
			text_run_array*		Highlight(const char* text, int32 length,
									int32 revealStart, int32 revealEnd,
									int32 dirtyStart, int32 dirtyEnd,
									int32& rangeStart, int32& rangeEnd);

			// Makes the next Highlight() style the whole text.
			void				Invalidate();

			// Run array for text rendered by render_markdown().
			text_run_array*		RunsFor(
									const std::vector<struct RenderedRun>&
										runs);

private:
			struct Style {
				BFont			font;
				rgb_color		color;
			};

			const Style&		_StyleFor(uint32 flags);
			bool				_HasItalic(const BFont& font) const;

			BFont				fBaseFont;
			bool				fHideMarkers;
			rgb_color			fBackgroundColor;
			rgb_color			fTextColor;
			rgb_color			fMarkerColor;
			rgb_color			fCodeColor;
			rgb_color			fLinkColor;
			rgb_color			fQuoteColor;
			rgb_color			fTokenColors[16];
			std::map<uint32, Style>	fStyles;
			std::vector<uint32>	fLastFlags;
};


#endif	// MARKDOWN_HIGHLIGHTER_H
