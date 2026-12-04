/*
 * Copyright 2026, BeMarkDown authors.
 * Distributed under the terms of the GNU General Public License v3.
 */
#ifndef MARKDOWN_TEXT_VIEW_H
#define MARKDOWN_TEXT_VIEW_H


#include <Clipboard.h>
#include <String.h>
#include <TextView.h>


// The editing area: a plain text editor that keeps track of whether the
// document was modified and knows how to apply Markdown formatting to the
// selected text.
class MarkdownTextView : public BTextView {
public:
								MarkdownTextView(const char* name);

			bool				IsModified() const { return fModified; }
			void				SetModified(bool modified);

			// The font the whole text is displayed with.
			void				SetEditorFont(const BFont& font);

			// Applies one of the kMsgFormat* commands from Constants.h to the
			// current selection. Each command can be undone in one step.
			void				ApplyFormat(uint32 command);

protected:
	virtual	void				InsertText(const char* text, int32 length,
									int32 offset, const text_run_array* runs);
	virtual	void				DeleteText(int32 fromOffset, int32 toOffset);

private:
			// Inline styles: **bold**, _italic_, ~~strikethrough~~, `code`
			void				_ToggleInline(const char* marker);
			void				_ToggleCode();

			// Line styles: headings, lists and quotes
			void				_ToggleHeading(int level);
			void				_ToggleLinePrefix(uint32 command);

			void				_InsertLink();
			void				_InsertRule();

			void				_GetLineRange(int32 start, int32 end,
									int32& lineStart, int32& lineEnd) const;
			BString				_TextRange(int32 start, int32 end) const;
			void				_Replace(int32 start, int32 end,
									const BString& text, int32 selectStart,
									int32 selectEnd);

			bool				fModified;
			BFont				fEditorFont;
			BClipboard			fScratchClipboard;
};


#endif	// MARKDOWN_TEXT_VIEW_H
