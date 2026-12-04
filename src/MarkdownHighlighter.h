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

			// Returns a run array for the whole text, to be freed with
			// BTextView::FreeRunArray(), or NULL if text is empty.
			text_run_array*		Highlight(const char* text, int32 length,
									int32 revealStart = 0,
									int32 revealEnd = 0);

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
			std::map<uint32, Style>	fStyles;
};


#endif	// MARKDOWN_HIGHLIGHTER_H
