/*
 * Copyright 2026, BeMarkDown authors.
 * Distributed under the terms of the GNU General Public License v3.
 */
#ifndef MARKDOWN_PREVIEW_H
#define MARKDOWN_PREVIEW_H


#include <String.h>
#include <TextView.h>

#include <map>
#include <string>
#include <vector>

#include "MarkdownHighlighter.h"


// The right column of the split view: the Markdown rendered with native
// fonts and colors, read only (the text can still be selected and copied).
class BBitmap;


class MarkdownPreview : public BTextView {
public:
								MarkdownPreview(const char* name);
	virtual						~MarkdownPreview();

	virtual	void				MessageReceived(BMessage* message);
	virtual	void				Draw(BRect updateRect);
	virtual	void				FrameResized(float width, float height);

			// Folder that relative image paths start from (the document's
			// folder). Empty for a document that was never saved.
			void				SetBaseDirectory(const char* path);

			void				SetBaseFont(const BFont& font);
			void				SetKeepLineBreaks(bool keep);
			void				Render(const char* markdown, int32 length);

			// Scrolls to the same relative position as the editor, from 0
			// (top) to 1 (bottom).
			void				ScrollToFraction(float fraction);

private:
			struct ShownImage {
				int32			offset;
				BBitmap*		bitmap;
				float			width;
				float			height;
			};

			struct Block {
				int32			start;
				int32			end;
				int32			depth;
			};

			void				_DrawBlocks(BRect updateRect);
			BBitmap*			_LoadImage(const std::string& source);
			void				_ClearImageCache();

			MarkdownHighlighter	fHighlighter;
			BString				fBaseDirectory;
			std::map<std::string, BBitmap*> fImageCache;
			std::vector<ShownImage>	fImages;
			std::vector<Block>	fQuoteLines;
			std::vector<Block>	fCodeBlocks;
			float				fRenderedWidth;
			BString				fMarkdown;
			bool				fKeepLineBreaks;
};


#endif	// MARKDOWN_PREVIEW_H
