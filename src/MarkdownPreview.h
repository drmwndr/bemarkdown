/*
 * Copyright 2026, BeMarkDown authors.
 * Distributed under the terms of the GNU General Public License v3.
 */
#ifndef MARKDOWN_PREVIEW_H
#define MARKDOWN_PREVIEW_H


#include <TextView.h>

#include "MarkdownHighlighter.h"


// The right column of the split view: the Markdown rendered with native
// fonts and colors, read only (the text can still be selected and copied).
class MarkdownPreview : public BTextView {
public:
								MarkdownPreview(const char* name);

	virtual	void				MessageReceived(BMessage* message);

			void				SetBaseFont(const BFont& font);
			void				SetKeepLineBreaks(bool keep);
			void				Render(const char* markdown, int32 length);

			// Scrolls to the same relative position as the editor, from 0
			// (top) to 1 (bottom).
			void				ScrollToFraction(float fraction);

private:
			MarkdownHighlighter	fHighlighter;
			BString				fMarkdown;
			bool				fKeepLineBreaks;
};


#endif	// MARKDOWN_PREVIEW_H
