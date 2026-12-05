/*
 * Copyright 2026, BeMarkDown authors.
 * Distributed under the terms of the GNU General Public License v3.
 */
#ifndef MARKDOWN_RENDERER_H
#define MARKDOWN_RENDERER_H


#include <stdint.h>

#include <string>
#include <vector>


// One stretch of rendered text that shares the same MarkdownSyntax flags,
// from offset to the start of the next run.
struct RenderedRun {
	int32_t		offset;
	uint32_t	flags;
};


// An image of the document. In the text it is a line holding one space at
// offset, followed by the image description "[...]" up to fallbackEnd,
// shown when the image can't be loaded. The preview keeps one of the two.
struct RenderedImage {
	int32_t		offset;
	int32_t		fallbackEnd;
	std::string	source;
};


// A line of text inside a quote, from offset to its line break, depth
// quotes deep. The preview draws the quote's bars and background along it.
struct RenderedQuoteLine {
	int32_t		offset;
	int32_t		depth;
};


// The text of a code block, from start to end. The preview draws a
// background behind it.
struct RenderedCodeBlock {
	int32_t		start;
	int32_t		end;
};


// Markdown rendered as plain text plus style runs, ready to be shown in a
// styled BTextView: the Markdown symbols are gone, lists get bullets and
// numbers, quotes are listed in quoteLines, tables are aligned, and every stretch of text
// carries the MarkdownSyntax flags (bold, heading level...) that say how
// to draw it. Parsing is done by md4c (GitHub flavored Markdown).
struct RenderedMarkdown {
	std::string					text;
	std::vector<RenderedRun>	runs;
	std::vector<RenderedImage>	images;
	std::vector<RenderedQuoteLine>	quoteLines;
	std::vector<RenderedCodeBlock>	codeBlocks;
};


// Standard Markdown joins the lines of a paragraph ("soft breaks"); with
// keepLineBreaks, every line break of the text is kept, like in a notepad.
bool render_markdown(const char* text, int32_t length,
	RenderedMarkdown& result, bool keepLineBreaks = true);


#endif	// MARKDOWN_RENDERER_H
