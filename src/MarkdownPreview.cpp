/*
 * Copyright 2026, BeMarkDown authors.
 * Distributed under the terms of the GNU General Public License v3.
 */


#include "MarkdownPreview.h"

#include <algorithm>

#include <ctype.h>
#include <math.h>
#include <stdlib.h>

#include <Bitmap.h>
#include <Path.h>
#include <TranslationUtils.h>

#include "MarkdownRenderer.h"


// Images are shown at most this tall, and never wider than the preview.
static const float kMaxImageHeight = 800;

// Quotes and code blocks get a background of the text color, this
// transparent (0-255), so it works with light and dark color schemes.
static const uint8 kCodeShade = 16;
static const uint8 kQuoteShade = 12;
static const uint8 kQuoteBarShade = 70;


// Where an offset of the rendered text is once the text of the images
// before it was removed.
static int32
shifted_offset(int32 offset, const std::vector<RenderedImage>& images,
	const std::vector<int32>& removed)
{
	int32 shift = 0;
	for (size_t i = 0; i < images.size(); i++) {
		if (images[i].offset < offset)
			shift += removed[i];
	}
	return std::max((int32)0, offset - shift);
}


MarkdownPreview::MarkdownPreview(const char* name)
	:
	BTextView(name),
	fRenderedWidth(0),
	fKeepLineBreaks(true)
{
	MakeEditable(false);
	SetStylable(true);
	SetWordWrap(true);
	SetInsets(12, 12, 12, 12);
}


MarkdownPreview::~MarkdownPreview()
{
	_ClearImageCache();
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

	// Each image keeps either its line, made as tall as the picture, or its
	// description. Work from the last one, so the offsets of the others
	// don't move while text is removed.
	fImages.clear();
	fRenderedWidth = TextRect().Width();
	float maxWidth = std::max(16.0f, fRenderedWidth - 4);
	std::vector<int32> removed(rendered.images.size(), 0);
	std::vector<ShownImage> shown(rendered.images.size());
	for (size_t i = rendered.images.size(); i-- > 0;) {
		const RenderedImage& image = rendered.images[i];
		BBitmap* bitmap = image.fallbackEnd > image.offset
			? _LoadImage(image.source) : NULL;
		shown[i].bitmap = bitmap;
		if (bitmap == NULL) {
			Delete(image.offset, image.offset + 2);
			removed[i] = 2;
			continue;
		}

		Delete(image.offset + 1, image.fallbackEnd);
		removed[i] = image.fallbackEnd - image.offset - 1;

		BRect bounds = bitmap->Bounds();
		float width = bounds.Width() + 1;
		float height = bounds.Height() + 1;
		float scale = std::min(1.0f,
			std::min(maxWidth / width, kMaxImageHeight / height));
		shown[i].offset = image.offset;
		shown[i].width = floorf(width * scale);
		shown[i].height = floorf(height * scale);

		// A space in a font this big makes the line as tall as the image.
		BFont font(be_plain_font);
		font.SetSize(100);
		font_height fontHeight;
		font.GetHeight(&fontHeight);
		float perPoint = (fontHeight.ascent + fontHeight.descent
			+ fontHeight.leading) / 100;
		font.SetSize(std::max(1.0f, ceilf(shown[i].height / perPoint)));
		SetFontAndColor(image.offset, image.offset + 1, &font, B_FONT_SIZE);
	}

	// Text removed before an image moved it up.
	int32 shift = 0;
	for (size_t i = 0; i < shown.size(); i++) {
		if (shown[i].bitmap != NULL) {
			shown[i].offset -= shift;
			fImages.push_back(shown[i]);
		}
		shift += removed[i];
	}

	// Quote lines go up to their line break, code blocks to their end.
	const char* text = Text();
	int32 textLength = TextLength();
	fQuoteLines.clear();
	for (size_t i = 0; i < rendered.quoteLines.size(); i++) {
		Block line;
		line.start = std::min(textLength, shifted_offset(
			rendered.quoteLines[i].offset, rendered.images, removed));
		line.end = line.start;
		while (line.end < textLength && text[line.end] != '\n')
			line.end++;
		line.depth = rendered.quoteLines[i].depth;
		fQuoteLines.push_back(line);
	}
	fCodeBlocks.clear();
	for (size_t i = 0; i < rendered.codeBlocks.size(); i++) {
		Block block;
		block.start = std::min(textLength, shifted_offset(
			rendered.codeBlocks[i].start, rendered.images, removed));
		block.end = std::min(textLength, shifted_offset(
			rendered.codeBlocks[i].end, rendered.images, removed));
		// The last line break ends the last line, it isn't a line itself.
		if (block.end > block.start && text[block.end - 1] == '\n')
			block.end--;
		block.depth = 0;
		fCodeBlocks.push_back(block);
	}

	float range = std::max(0.0f,
		TextHeight(0, CountLines()) + 24 - Bounds().Height());
	ScrollTo(0, std::min(scroll.y, range));
	if (!fImages.empty() || !fQuoteLines.empty() || !fCodeBlocks.empty())
		Invalidate();
}


void
MarkdownPreview::Draw(BRect updateRect)
{
	BTextView::Draw(updateRect);
	_DrawBlocks(updateRect);

	if (fImages.empty())
		return;

	SetDrawingMode(B_OP_ALPHA);
	SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
	float left = TextRect().left + 2;
	for (size_t i = 0; i < fImages.size(); i++) {
		const ShownImage& image = fImages[i];
		float lineHeight;
		BPoint where = PointAt(image.offset, &lineHeight);
		BRect frame(left, where.y + 2, left + image.width - 1,
			where.y + 2 + image.height - 1);
		if (frame.Intersects(updateRect)) {
			DrawBitmap(image.bitmap, image.bitmap->Bounds(), frame,
				B_FILTER_BITMAP_BILINEAR);
		}
	}
	SetDrawingMode(B_OP_COPY);
}


// Draws a light background behind code blocks and quotes, and the quote
// bars along every line of the quote, wrapped lines included. The text is
// already drawn: the shades are see-through tints of the text color, so the
// text stays readable under them.
void
MarkdownPreview::_DrawBlocks(BRect updateRect)
{
	if (fQuoteLines.empty() && fCodeBlocks.empty())
		return;

	rgb_color color = ui_color(B_DOCUMENT_TEXT_COLOR);
	BRect textRect = TextRect();
	float left = textRect.left - 9;
	float right = textRect.right + 6;

	PushState();
	SetDrawingMode(B_OP_ALPHA);
	SetBlendingMode(B_CONSTANT_ALPHA, B_ALPHA_OVERLAY);

	for (size_t i = 0; i < fCodeBlocks.size(); i++) {
		const Block& block = fCodeBlocks[i];
		float height;
		float top = PointAt(block.start, &height).y - 2;
		BPoint last = PointAt(block.end, &height);
		BRect frame(left, top, right, last.y + height + 1);
		if (!frame.Intersects(updateRect))
			continue;
		color.alpha = kCodeShade;
		SetHighColor(color);
		FillRect(frame);
	}

	for (size_t i = 0; i < fQuoteLines.size(); i++) {
		const Block& line = fQuoteLines[i];
		float height;
		float top = PointAt(line.start, &height).y;
		BPoint last = PointAt(line.end, &height);
		BRect frame(left, top, right, last.y + height - 1);
		if (!frame.Intersects(updateRect))
			continue;
		color.alpha = kQuoteShade;
		SetHighColor(color);
		FillRect(frame);
		color.alpha = kQuoteBarShade;
		SetHighColor(color);
		for (int32 depth = 0; depth < line.depth; depth++) {
			float x = left + depth * 4;
			FillRect(BRect(x, frame.top, x + 1, frame.bottom));
		}
	}

	PopState();
}


void
MarkdownPreview::FrameResized(float width, float height)
{
	BTextView::FrameResized(width, height);

	// Images are fitted to the width: fit them again.
	if (!fImages.empty() && fabsf(TextRect().Width() - fRenderedWidth) > 1)
		Render(fMarkdown.String(), fMarkdown.Length());
}


void
MarkdownPreview::SetBaseDirectory(const char* path)
{
	BString directory(path != NULL ? path : "");
	if (directory == fBaseDirectory)
		return;

	fBaseDirectory = directory;
	_ClearImageCache();
	Render(fMarkdown.String(), fMarkdown.Length());
}


// Loads a local image (a path relative to the document's folder, an
// absolute path or a file:// address). Images from the internet are not
// downloaded. Images are kept until the folder changes, NULL included, so
// a missing file isn't looked for again at every key press.
BBitmap*
MarkdownPreview::_LoadImage(const std::string& source)
{
	std::map<std::string, BBitmap*>::iterator found
		= fImageCache.find(source);
	if (found != fImageCache.end())
		return found->second;

	BString path(source.c_str());
	if (path.StartsWith("file://"))
		path.Remove(0, 7);

	BBitmap* bitmap = NULL;
	if (!path.IsEmpty() && path.FindFirst("://") < 0) {
		// Undo the %20 style escapes of spaces and other characters.
		BString decoded;
		for (int32 i = 0; i < path.Length(); i++) {
			if (path[i] == '%' && i + 2 < path.Length()
				&& isxdigit((unsigned char)path[i + 1])
				&& isxdigit((unsigned char)path[i + 2])) {
				char hex[3] = { path[i + 1], path[i + 2], 0 };
				decoded << (char)strtol(hex, NULL, 16);
				i += 2;
			} else
				decoded << path[i];
		}

		BPath fullPath;
		if (decoded.StartsWith("/"))
			fullPath.SetTo(decoded.String());
		else if (!fBaseDirectory.IsEmpty())
			fullPath.SetTo(fBaseDirectory.String(), decoded.String());
		if (fullPath.InitCheck() == B_OK)
			bitmap = BTranslationUtils::GetBitmapFile(fullPath.Path());
	}

	fImageCache[source] = bitmap;
	return bitmap;
}


void
MarkdownPreview::_ClearImageCache()
{
	std::map<std::string, BBitmap*>::iterator it;
	for (it = fImageCache.begin(); it != fImageCache.end(); ++it)
		delete it->second;
	fImageCache.clear();
	fImages.clear();
}


void
MarkdownPreview::ScrollToFraction(float fraction)
{
	float height = TextHeight(0, CountLines()) + 24;
	float range = std::max(0.0f, height - Bounds().Height());
	ScrollTo(0, roundf(range * std::min(1.0f, std::max(0.0f, fraction))));
}
