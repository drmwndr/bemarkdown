/*
 * Copyright 2026, BeMarkDown authors.
 * Distributed under the terms of the GNU General Public License v3.
 */
#ifndef MARKDOWN_SYNTAX_H
#define MARKDOWN_SYNTAX_H


#include <stdint.h>


// Syntax flags for one byte of Markdown text. A byte can carry several:
// "**_word_**" has kSyntaxBold | kSyntaxItalic on "word".
enum {
	kSyntaxBold			= 1 << 0,
	kSyntaxItalic		= 1 << 1,
	kSyntaxStrike		= 1 << 2,
	kSyntaxCode			= 1 << 3,	// inline code and code blocks
	kSyntaxLink			= 1 << 4,	// the visible text of a link
	kSyntaxURL			= 1 << 5,	// the address of a link
	kSyntaxMarker		= 1 << 6,	// Markdown punctuation: # * _ ` > ~ [ ]
	kSyntaxQuote		= 1 << 7,
	kSyntaxListMarker	= 1 << 8,	// "-", "*", "+", "1." starting a list item
	kSyntaxRule			= 1 << 9,	// horizontal rule
	kSyntaxTable		= 1 << 10,	// table text (preview only)

	// Heading level 1-6, stored in bits 12-14.
	kSyntaxHeadingShift	= 12,
	kSyntaxHeadingMask	= 7 << kSyntaxHeadingShift,

	// Code token kind (a CodeToken) inside fenced code blocks, bits 16-19.
	kSyntaxTokenShift	= 16,
	kSyntaxTokenMask	= 15 << kSyntaxTokenShift
};


static inline int
syntax_heading_level(uint32_t flags)
{
	return (flags & kSyntaxHeadingMask) >> kSyntaxHeadingShift;
}


static inline int
syntax_code_token(uint32_t flags)
{
	return (flags & kSyntaxTokenMask) >> kSyntaxTokenShift;
}


// Fills flags[0 .. length - 1] with the syntax flags of each byte of text.
// The analysis is line based and forgiving, made for highlighting while
// typing, not for rendering: it covers ATX and setext headings, emphasis,
// strikethrough, inline code, fenced code blocks, links, autolinks, quotes,
// lists, task lists and horizontal rules.
void markdown_syntax_flags(const char* text, int32_t length, uint32_t* flags);


#endif	// MARKDOWN_SYNTAX_H
