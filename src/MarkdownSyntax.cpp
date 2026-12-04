/*
 * Copyright 2026, BeMarkDown authors.
 * Distributed under the terms of the GNU General Public License v3.
 */


#include "MarkdownSyntax.h"

#include "CodeLanguages.h"

#include <ctype.h>
#include <string.h>

#include <vector>


namespace {


struct Analyzer {
	const char*	text;
	uint32_t*	flags;

	void Mark(int32_t start, int32_t end, uint32_t value)
	{
		for (int32_t i = start; i < end; i++)
			flags[i] |= value;
	}

	bool IsWordChar(int32_t start, int32_t end, int32_t i) const
	{
		return i >= start && i < end && (isalnum((unsigned char)text[i])
			|| (unsigned char)text[i] >= 0x80);
	}

	bool IsSpace(int32_t start, int32_t end, int32_t i) const
	{
		return i < start || i >= end || text[i] == ' ' || text[i] == '\t';
	}

	// Finds the next occurrence of marker in [from, end), skipping
	// backslash-escaped characters. Returns -1 when there is none.
	int32_t Find(int32_t from, int32_t end, const char* marker) const
	{
		int32_t length = strlen(marker);
		for (int32_t i = from; i + length <= end; i++) {
			if (text[i] == '\\') {
				i++;
				continue;
			}
			if (strncmp(text + i, marker, length) == 0)
				return i;
		}
		return -1;
	}

	void Inline(int32_t start, int32_t end, uint32_t base);
	bool Emphasis(int32_t start, int32_t end, int32_t& i, uint32_t base);
	bool Link(int32_t start, int32_t end, int32_t& i, uint32_t base);
	bool BareURL(int32_t start, int32_t end, int32_t& i, uint32_t base);
};


// Inline syntax inside [start, end), on top of the base flags.
void
Analyzer::Inline(int32_t start, int32_t end, uint32_t base)
{
	Mark(start, end, base);

	int32_t i = start;
	while (i < end) {
		char c = text[i];

		if (c == '\\' && i + 1 < end && ispunct((unsigned char)text[i + 1])) {
			Mark(i, i + 1, kSyntaxMarker);
			i += 2;
			continue;
		}

		if (c == '`') {
			int32_t count = 0;
			while (i + count < end && text[i + count] == '`')
				count++;
			// The code ends at the next run of exactly as many backticks.
			int32_t j = i + count;
			int32_t close = -1;
			while (j < end) {
				if (text[j] != '`') {
					j++;
					continue;
				}
				int32_t run = 0;
				while (j + run < end && text[j + run] == '`')
					run++;
				if (run == count) {
					close = j;
					break;
				}
				j += run;
			}
			if (close < 0) {
				i += count;
				continue;
			}
			Mark(i, close + count, kSyntaxCode);
			Mark(i, i + count, kSyntaxMarker);
			Mark(close, close + count, kSyntaxMarker);
			i = close + count;
			continue;
		}

		if ((c == '*' || c == '_' || c == '~') && Emphasis(start, end, i, base))
			continue;

		if ((c == '[' || (c == '!' && i + 1 < end && text[i + 1] == '['))
			&& Link(start, end, i, base))
			continue;

		if (c == '<' && i + 1 < end) {
			// Autolink: <https://example.com>
			int32_t close = Find(i + 1, end, ">");
			if (close > 0 && (strncmp(text + i + 1, "http://", 7) == 0
					|| strncmp(text + i + 1, "https://", 8) == 0
					|| strncmp(text + i + 1, "mailto:", 7) == 0)) {
				bool hasSpace = false;
				for (int32_t k = i + 1; k < close; k++) {
					if (text[k] == ' ')
						hasSpace = true;
				}
				if (!hasSpace) {
					Mark(i, i + 1, kSyntaxMarker);
					Mark(i + 1, close, kSyntaxLink);
					Mark(close, close + 1, kSyntaxMarker);
					i = close + 1;
					continue;
				}
			}
		}

		if ((c == 'h' || c == 'H') && BareURL(start, end, i, base))
			continue;

		i++;
	}
}


// **bold**, __bold__, *italic*, _italic_ and ~~strikethrough~~.
bool
Analyzer::Emphasis(int32_t start, int32_t end, int32_t& i, uint32_t base)
{
	char c = text[i];
	bool underscore = c == '_';

	// An underscore inside a word (snake_case) is not emphasis.
	if (underscore && IsWordChar(start, end, i - 1))
		return false;

	int32_t count = 0;
	while (i + count < end && text[i + count] == c)
		count++;

	if (c == '~') {
		if (count != 2)
			return false;
		int32_t close = Find(i + 2, end, "~~");
		if (close <= i + 2)
			return false;
		Mark(i, i + 2, kSyntaxMarker);
		Mark(close, close + 2, kSyntaxMarker);
		Inline(i + 2, close, base | kSyntaxStrike);
		i = close + 2;
		return true;
	}

	// The opening marker must be followed by text, not a space.
	if (IsSpace(start, end, i + count))
		return false;

	if (count >= 3) {
		char marker[4] = { c, c, c, '\0' };
		int32_t close = Find(i + 3, end, marker);
		if (close > i + 3 && !IsSpace(start, end, close - 1)
			&& (!underscore || !IsWordChar(start, end, close + 3))) {
			Mark(i, i + 3, kSyntaxMarker);
			Mark(close, close + 3, kSyntaxMarker);
			Inline(i + 3, close, base | kSyntaxBold | kSyntaxItalic);
			i = close + 3;
			return true;
		}
	}

	if (count >= 2) {
		char marker[3] = { c, c, '\0' };
		for (int32_t from = i + 2; from < end;) {
			int32_t close = Find(from, end, marker);
			if (close < 0)
				break;
			if (close > i + 2 && !IsSpace(start, end, close - 1)
				&& (!underscore || !IsWordChar(start, end, close + 2))) {
				Mark(i, i + 2, kSyntaxMarker);
				Mark(close, close + 2, kSyntaxMarker);
				Inline(i + 2, close, base | kSyntaxBold);
				i = close + 2;
				return true;
			}
			from = close + 1;
		}
	}

	// Single marker: the closing one must not be part of a double marker.
	char marker[2] = { c, '\0' };
	for (int32_t from = i + 1; from < end;) {
		int32_t close = Find(from, end, marker);
		if (close < 0)
			break;
		bool doubled = close + 1 < end && text[close + 1] == c;
		if (close > i + 1 && !doubled && !IsSpace(start, end, close - 1)
			&& (!underscore || !IsWordChar(start, end, close + 1))) {
			Mark(i, i + 1, kSyntaxMarker);
			Mark(close, close + 1, kSyntaxMarker);
			Inline(i + 1, close, base | kSyntaxItalic);
			i = close + 1;
			return true;
		}
		from = doubled ? close + 2 : close + 1;
	}

	return false;
}


// [text](address) and ![image description](address)
bool
Analyzer::Link(int32_t start, int32_t end, int32_t& i, uint32_t base)
{
	int32_t open = text[i] == '!' ? i + 1 : i;
	int32_t close = Find(open + 1, end, "]");
	if (close < 0 || close + 1 >= end || text[close + 1] != '(')
		return false;
	int32_t urlEnd = Find(close + 2, end, ")");
	if (urlEnd < 0)
		return false;

	Mark(i, open + 1, kSyntaxMarker);
	Inline(open + 1, close, base | kSyntaxLink);
	Mark(close, close + 2, kSyntaxMarker);
	Mark(close + 2, urlEnd, kSyntaxURL);
	Mark(urlEnd, urlEnd + 1, kSyntaxMarker);
	i = urlEnd + 1;
	return true;
}


// An address written directly in the text: https://example.com
bool
Analyzer::BareURL(int32_t start, int32_t end, int32_t& i, uint32_t)
{
	if (IsWordChar(start, end, i - 1))
		return false;

	int32_t length;
	if (end - i > 8 && strncasecmp(text + i, "https://", 8) == 0)
		length = 8;
	else if (end - i > 7 && strncasecmp(text + i, "http://", 7) == 0)
		length = 7;
	else
		return false;

	int32_t j = i + length;
	while (j < end && !isspace((unsigned char)text[j]) && text[j] != '<'
		&& text[j] != '>')
		j++;
	// Punctuation at the end usually belongs to the sentence.
	while (j > i + length && strchr(".,;:!?)", text[j - 1]) != NULL)
		j--;

	Mark(i, j, kSyntaxLink);
	i = j;
	return true;
}


int32_t
count_indent(const char* text, int32_t start, int32_t end)
{
	int32_t i = start;
	while (i < end && text[i] == ' ')
		i++;
	return i - start;
}


// Line made only of c (and spaces), at least minCount times.
bool
is_line_of(const char* text, int32_t start, int32_t end, char c,
	int32_t minCount, bool allowSpaces)
{
	int32_t count = 0;
	for (int32_t i = start; i < end; i++) {
		if (text[i] == c)
			count++;
		else if (text[i] == ' ' && (allowSpaces || count == 0 || i > start))
			continue;
		else
			return false;
	}
	return count >= minCount;
}


void
mark_code_tokens(const CodeLanguage* language, const char* text,
	int32_t start, int32_t end, uint32_t* flags)
{
	if (language == NULL || end <= start)
		return;

	std::vector<uint8_t> tokens(end - start);
	tokenize_code(*language, text, start, end, &tokens[0]);
	for (int32_t i = start; i < end; i++)
		flags[i] |= (uint32_t)(tokens[i - start] != kTokenNone
			? tokens[i - start] : kTokenPlain) << kSyntaxTokenShift;
}


}	// namespace


void
markdown_syntax_flags(const char* text, int32_t length, uint32_t* flags)
{
	memset(flags, 0, length * sizeof(uint32_t));

	Analyzer analyzer;
	analyzer.text = text;
	analyzer.flags = flags;

	bool inFence = false;
	char fenceChar = 0;
	int32_t fenceLength = 0;
	const CodeLanguage* fenceLanguage = NULL;
	int32_t fenceContent = 0;

	// The previous line, when it was a paragraph: a following "===" or
	// "---" line turns it into a heading.
	int32_t paragraphStart = -1;
	int32_t paragraphEnd = -1;

	int32_t lineStart = 0;
	while (lineStart <= length) {
		int32_t lineEnd = lineStart;
		while (lineEnd < length && text[lineEnd] != '\n')
			lineEnd++;

		int32_t indent = count_indent(text, lineStart, lineEnd);
		int32_t first = lineStart + indent;
		char c = first < lineEnd ? text[first] : '\0';
		bool wasParagraph = paragraphStart >= 0;
		paragraphStart = paragraphEnd = -1;

		if (inFence) {
			analyzer.Mark(lineStart, lineEnd, kSyntaxCode);
			int32_t run = 0;
			while (first + run < lineEnd && text[first + run] == fenceChar)
				run++;
			if (indent <= 3 && run >= fenceLength
				&& count_indent(text, first + run, lineEnd)
					== lineEnd - first - run) {
				analyzer.Mark(lineStart, lineEnd, kSyntaxMarker);
				inFence = false;
				mark_code_tokens(fenceLanguage, text, fenceContent,
					lineStart - 1, flags);
			}
		} else if (lineEnd == first) {
			// Empty line
		} else if (indent <= 3 && (c == '`' || c == '~')
			&& lineEnd - first >= 3 && text[first + 1] == c
			&& text[first + 2] == c) {
			// Opening of a fenced code block: ``` or ~~~
			inFence = true;
			fenceChar = c;
			fenceLength = 0;
			while (first + fenceLength < lineEnd
				&& text[first + fenceLength] == c)
				fenceLength++;
			analyzer.Mark(lineStart, lineEnd, kSyntaxCode | kSyntaxMarker);

			// The info string: ```python
			int32_t name = first + fenceLength;
			while (name < lineEnd && text[name] == ' ')
				name++;
			int32_t nameEnd = name;
			while (nameEnd < lineEnd && text[nameEnd] != ' '
				&& text[nameEnd] != '{' && text[nameEnd] != '\r')
				nameEnd++;
			fenceLanguage = nameEnd > name
				? find_code_language(text + name, nameEnd - name) : NULL;
			fenceContent = lineEnd + 1;
		} else if (indent <= 3 && c == '#') {
			int32_t level = 0;
			while (first + level < lineEnd && text[first + level] == '#')
				level++;
			if (level <= 6 && (first + level == lineEnd
					|| text[first + level] == ' ')) {
				uint32_t heading = level << kSyntaxHeadingShift;
				int32_t content = first + level;
				while (content < lineEnd && text[content] == ' ')
					content++;
				analyzer.Mark(lineStart, content, heading | kSyntaxMarker);
				analyzer.Inline(content, lineEnd, heading);
			} else {
				analyzer.Inline(lineStart, lineEnd, 0);
				paragraphStart = lineStart;
				paragraphEnd = lineEnd;
			}
		} else if (wasParagraph && indent <= 3 && (c == '=' || c == '-')
			&& is_line_of(text, first, lineEnd, c, 1, false)) {
			// Setext heading underline: the line above becomes a heading.
			uint32_t heading = (c == '=' ? 1 : 2) << kSyntaxHeadingShift;
			int32_t previousEnd = lineStart - 1;
			int32_t previousStart = previousEnd;
			while (previousStart > 0 && text[previousStart - 1] != '\n')
				previousStart--;
			analyzer.Mark(previousStart, previousEnd, heading);
			analyzer.Mark(lineStart, lineEnd, heading | kSyntaxMarker);
		} else if (indent <= 3 && (c == '-' || c == '*' || c == '_')
			&& is_line_of(text, first, lineEnd, c, 3, true)) {
			analyzer.Mark(lineStart, lineEnd, kSyntaxRule | kSyntaxMarker);
		} else if (indent <= 3 && c == '>') {
			int32_t content = first + 1;
			if (content < lineEnd && text[content] == ' ')
				content++;
			analyzer.Mark(lineStart, content, kSyntaxQuote | kSyntaxMarker);
			analyzer.Inline(content, lineEnd, kSyntaxQuote);
		} else {
			// List item: "- ", "* ", "+ ", "1. " or "1) "
			int32_t marker = 0;
			if ((c == '-' || c == '*' || c == '+')
				&& (first + 1 == lineEnd || text[first + 1] == ' '
					|| text[first + 1] == '\t')) {
				marker = 1;
			} else if (isdigit((unsigned char)c)) {
				int32_t digits = 0;
				while (first + digits < lineEnd
					&& isdigit((unsigned char)text[first + digits]))
					digits++;
				int32_t after = first + digits;
				if (digits <= 9 && after < lineEnd
					&& (text[after] == '.' || text[after] == ')')
					&& (after + 1 == lineEnd || text[after + 1] == ' '))
					marker = digits + 1;
			}

			if (marker > 0) {
				int32_t content = first + marker;
				analyzer.Mark(first, content, kSyntaxListMarker);
				while (content < lineEnd && text[content] == ' ')
					content++;
				// Task list: "- [ ] " or "- [x] "
				if (lineEnd - content >= 3 && text[content] == '['
					&& strchr(" xX", text[content + 1]) != NULL
					&& text[content + 2] == ']') {
					analyzer.Mark(content, content + 3, kSyntaxListMarker);
					content += 3;
				}
				analyzer.Inline(content, lineEnd, 0);
			} else {
				analyzer.Inline(lineStart, lineEnd, 0);
				paragraphStart = lineStart;
				paragraphEnd = lineEnd;
			}
		}

		lineStart = lineEnd + 1;
	}

	// A code block left open runs to the end of the text.
	if (inFence)
		mark_code_tokens(fenceLanguage, text, fenceContent, length, flags);
}
