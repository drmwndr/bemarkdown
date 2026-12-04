/*
 * Copyright 2026, BeMarkDown authors.
 * Distributed under the terms of the GNU General Public License v3.
 */
#ifndef MARKDOWN_TEXT_VIEW_H
#define MARKDOWN_TEXT_VIEW_H


#include <Clipboard.h>
#include <String.h>
#include <TextView.h>

#include "MarkdownHighlighter.h"


class BMessageRunner;


// The editing area: a plain text editor that keeps track of whether the
// document was modified and knows how to apply Markdown formatting to the
// selected text.
class MarkdownTextView : public BTextView {
public:
								MarkdownTextView(const char* name);
	virtual						~MarkdownTextView();

	virtual	void				MessageReceived(BMessage* message);
	virtual	void				KeyDown(const char* bytes, int32 numBytes);

			bool				IsModified() const { return fModified; }
			void				SetModified(bool modified);

			// The font the whole text is displayed with.
			void				SetEditorFont(const BFont& font);

			// Shows headings, emphasis, code, links... with fonts and colors,
			// keeping the Markdown symbols visible. Display only: the file
			// stays plain text.
			void				SetShowFormatting(bool show);
			bool				ShowFormatting() const
									{ return fShowFormatting; }

			// With formatting shown, hides the Markdown symbols everywhere
			// except on the lines being edited.
			void				SetHideMarkers(bool hide);

	virtual	void				Select(int32 startOffset, int32 endOffset);

	// BTextView hides the selection while the window is not active. Find
	// and replace selects text from its own window, so the selection is
	// drawn lightly then.
	virtual	void				Draw(BRect updateRect);
	virtual	void				WindowActivated(bool active);
	virtual	void				MakeFocus(bool focus = true);

	// Scrolling tells the window, so the preview can follow.
			using BTextView::ScrollTo;
	virtual	void				ScrollTo(BPoint where);

			// From 0 (top) to 1 (bottom).
			float				ScrollFraction();

			// Characters (not bytes) in the whole text. Kept up to date while
			// the text changes, so asking is instant.
			int32				CountCharacters() const
									{ return fCharacterCount; }

			// Line and column of offset, counted from 1. Lines are the lines
			// of the text, not the ones wrapped by the window width; the
			// column counts characters, not bytes. Only the text between the
			// last asked offset and this one is read, so following the
			// cursor stays fast in long documents.
			void				GetLineAndColumn(int32 offset, int32& line,
									int32& column);

			// Applies one of the kMsgFormat* commands from Constants.h to the
			// current selection. Each command can be undone in one step.
			void				ApplyFormat(uint32 command);

			// Inserts an empty table at the cursor. headerLabel is the text
			// of the header cells, with %number% for the column number.
			void				InsertTable(int32 columns, int32 rows,
									const char* headerLabel);

			// Inserts a fenced code block for a language (```python), or
			// puts the selected lines inside one.
			void				InsertCodeBlock(const char* language);

			// Replaces [start, end) with text, as one step for Undo, and
			// selects the new text. Used by Find and replace.
			void				ReplaceRange(int32 start, int32 end,
									const BString& text);

protected:
	virtual	void				InsertText(const char* text, int32 length,
									int32 offset, const text_run_array* runs);
	virtual	void				DeleteText(int32 fromOffset, int32 toOffset);

private:
			// Inline styles: **bold**, _italic_, ~~strikethrough~~, `code`
			void				_ToggleInline(const char* marker);
			void				_ToggleCode();
			void				_ChangeIndent(bool increase);
			bool				_ContinueList();

			// Line styles: headings, lists and quotes
			void				_ToggleHeading(int level);
			void				_ToggleLinePrefix(uint32 command);

			bool				_IsActive() const;
			void				_ScheduleHighlight();
			void				_Highlight();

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
			bool				fShowFormatting;
			bool				fHideMarkers;
			int32				fRevealStart;
			int32				fRevealEnd;
			bool				fReplacing;
			int32				fDirtyStart;
			int32				fDirtyEnd;
			MarkdownHighlighter	fHighlighter;
			BMessageRunner*		fHighlightRunner;
			BClipboard			fScratchClipboard;

			int32				fCharacterCount;
			// A known line: the text before fLineCacheOffset has
			// fLineCacheLine line breaks.
			int32				fLineCacheOffset;
			int32				fLineCacheLine;
};


#endif	// MARKDOWN_TEXT_VIEW_H
