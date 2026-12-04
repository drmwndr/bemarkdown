/*
 * Copyright 2026, BeMarkDown authors.
 * Distributed under the terms of the GNU General Public License v3.
 */


#include "MarkdownPreview.h"

#include <algorithm>

#include <math.h>

#include "MarkdownRenderer.h"


MarkdownPreview::MarkdownPreview(const char* name)
	:
	BTextView(name),
	fKeepLineBreaks(true)
{
	MakeEditable(false);
	SetStylable(true);
	SetWordWrap(true);
	SetInsets(12, 12, 12, 12);
}


void
MarkdownPreview::MessageReceived(BMessage* message)
{
	if (message->what == B_COLORS_UPDATED) {
		fHighlighter.UpdateColors();
		Render(fMarkdown.String(), fMarkdown.Length());
	}
	BTextView::MessageReceived(message);
}


void
MarkdownPreview::SetBaseFont(const BFont& font)
{
	fHighlighter.SetBaseFont(font);
	Render(fMarkdown.String(), fMarkdown.Length());
}


void
MarkdownPreview::SetKeepLineBreaks(bool keep)
{
	if (keep == fKeepLineBreaks)
		return;
	fKeepLineBreaks = keep;
	Render(fMarkdown.String(), fMarkdown.Length());
}


void
MarkdownPreview::Render(const char* markdown, int32 length)
{
	if (markdown != fMarkdown.String())
		fMarkdown.SetTo(markdown, length);

	RenderedMarkdown rendered;
	render_markdown(fMarkdown.String(), fMarkdown.Length(), rendered,
		fKeepLineBreaks);

	// Keep the reading position while the text is replaced.
	BPoint scroll = Bounds().LeftTop();

	text_run_array* runs = fHighlighter.RunsFor(rendered.runs);
	SetText(rendered.text.c_str(), rendered.text.size(), runs);
	if (runs != NULL)
		FreeRunArray(runs);

	float range = std::max(0.0f,
		TextHeight(0, CountLines()) + 24 - Bounds().Height());
	ScrollTo(0, std::min(scroll.y, range));
}


void
MarkdownPreview::ScrollToFraction(float fraction)
{
	float height = TextHeight(0, CountLines()) + 24;
	float range = std::max(0.0f, height - Bounds().Height());
	ScrollTo(0, roundf(range * std::min(1.0f, std::max(0.0f, fraction))));
}
