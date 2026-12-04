/*
 * Copyright 2026, BeMarkDown authors.
 * Distributed under the terms of the GNU General Public License v3.
 */


#include "MarkdownTextView.h"


MarkdownTextView::MarkdownTextView(const char* name)
	:
	BTextView(name),
	fModified(false)
{
	SetStylable(false);
	SetWordWrap(true);
	SetDoesUndo(true);
	SetInsets(8, 8, 8, 8);
	SetFontAndColor(be_fixed_font);
}


void
MarkdownTextView::SetModified(bool modified)
{
	fModified = modified;
}


void
MarkdownTextView::InsertText(const char* text, int32 length, int32 offset,
	const text_run_array* runs)
{
	BTextView::InsertText(text, length, offset, runs);
	fModified = true;
}


void
MarkdownTextView::DeleteText(int32 fromOffset, int32 toOffset)
{
	BTextView::DeleteText(fromOffset, toOffset);
	fModified = true;
}
