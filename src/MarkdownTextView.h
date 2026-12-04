/*
 * Copyright 2026, BeMarkDown authors.
 * Distributed under the terms of the GNU General Public License v3.
 */
#ifndef MARKDOWN_TEXT_VIEW_H
#define MARKDOWN_TEXT_VIEW_H


#include <TextView.h>


// The editing area. For now it is a plain text editor that keeps track of
// whether the document was modified; later steps add the Markdown
// formatting features here.
class MarkdownTextView : public BTextView {
public:
								MarkdownTextView(const char* name);

			bool				IsModified() const { return fModified; }
			void				SetModified(bool modified);

protected:
	virtual	void				InsertText(const char* text, int32 length,
									int32 offset, const text_run_array* runs);
	virtual	void				DeleteText(int32 fromOffset, int32 toOffset);

private:
			bool				fModified;
};


#endif	// MARKDOWN_TEXT_VIEW_H
