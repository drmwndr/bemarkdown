/*
 * Copyright 2026, BeMarkDown authors.
 * Distributed under the terms of the GNU General Public License v3.
 */


#include "MarkdownRenderer.h"

#include <stdlib.h>
#include <string.h>

#include "CodeLanguages.h"
#include "MarkdownSyntax.h"
#include "md4c/md4c.h"


namespace {


static const char* const kBullet = "\xE2\x80\xA2 ";			// "• "
static const char* const kRuleChar = "\xE2\x94\x80";		// "─"
static const char* const kTableSeparator = " \xE2\x94\x82 ";	// " │ "
static const char* const kTableCross = "\xE2\x94\xBC";		// "┼"
static const int kRuleLength = 30;
static const char* const kIndent = "    ";


struct ListState {
	bool		ordered;
	unsigned	number;
	bool		tight;
};


struct Renderer {
	RenderedMarkdown&		result;

	std::vector<uint32_t>	flagStack;
	std::vector<ListState>	lists;
	int						quoteDepth;
	int						blankQuoteDepth;
	int						pendingBreaks;
	bool					itemStart;
	bool					inCodeBlock;
	size_t					codeStart;
	bool					keepLineBreaks;

	// A code block with a known language is collected, then written with
	// its code tokens colored.
	const CodeLanguage*		codeLanguage;
	std::string				code;

	// Tables are collected first, then written with aligned columns.
	bool					inTable;
	std::vector<std::vector<std::string> > rows;
	size_t					headerRows;
	bool					inHeader;

	Renderer(RenderedMarkdown& result)
		:
		result(result),
		quoteDepth(0),
		blankQuoteDepth(0),
		pendingBreaks(0),
		itemStart(false),
		inCodeBlock(false),
		codeStart(0),
		keepLineBreaks(true),
		codeLanguage(NULL),
		inTable(false),
		headerRows(0),
		inHeader(false)
	{
	}

	uint32_t Flags() const
	{
		uint32_t flags = 0;
		for (size_t i = 0; i < flagStack.size(); i++)
			flags |= flagStack[i];
		return flags;
	}

	void Append(const char* text, size_t length, uint32_t flags)
	{
		if (length == 0)
			return;
		if (result.runs.empty() || result.runs.back().flags != flags) {
			RenderedRun run = { (int32_t)result.text.size(), flags };
			if (!result.runs.empty()
				&& result.runs.back().offset == run.offset)
				result.runs.back().flags = flags;
			else
				result.runs.push_back(run);
		}
		result.text.append(text, length);
	}

	void Append(const char* text, uint32_t flags)
	{
		Append(text, strlen(text), flags);
	}

	// Quote lines and list indentation at the start of a line. The quote
	// bars aren't text: the preview draws them along the whole line, so
	// they go on when a long line wraps.
	void Prefix(bool blankLine)
	{
		// Blank lines only belong to the quotes they are inside of.
		int bars = blankLine ? blankQuoteDepth : quoteDepth;
		if (bars > 0) {
			RenderedQuoteLine line = { (int32_t)result.text.size(), bars };
			if (!result.quoteLines.empty()
				&& result.quoteLines.back().offset == line.offset)
				result.quoteLines.back() = line;
			else
				result.quoteLines.push_back(line);
		}
		if (blankLine)
			return;

		size_t depth = lists.size();
		if (itemStart && depth > 0)
			depth--;
		for (size_t i = 0; i < depth; i++)
			Append(kIndent, 0);
	}

	// Writes the line breaks owed before the next content.
	void Flush()
	{
		if (result.text.empty()) {
			pendingBreaks = 0;
			Prefix(false);
			itemStart = false;
			return;
		}
		if (pendingBreaks == 0)
			return;

		for (int i = 0; i < pendingBreaks; i++) {
			Append("\n", 0);
			Prefix(i < pendingBreaks - 1);
		}
		pendingBreaks = 0;
		itemStart = false;
	}

	void Break(int count)
	{
		if (pendingBreaks < count)
			pendingBreaks = count;
		blankQuoteDepth = quoteDepth;
	}

	void Text(MD_TEXTTYPE type, const char* text, size_t size);
	void WriteCode();
	void WriteTable();
};


static size_t
utf8_length(const std::string& text)
{
	size_t count = 0;
	for (size_t i = 0; i < text.size(); i++) {
		if (((unsigned char)text[i] & 0xC0) != 0x80)
			count++;
	}
	return count;
}


static void
append_utf8(std::string& out, unsigned long code)
{
	if (code == 0 || code > 0x10FFFF)
		code = 0xFFFD;
	if (code < 0x80)
		out += (char)code;
	else if (code < 0x800) {
		out += (char)(0xC0 | (code >> 6));
		out += (char)(0x80 | (code & 0x3F));
	} else if (code < 0x10000) {
		out += (char)(0xE0 | (code >> 12));
		out += (char)(0x80 | ((code >> 6) & 0x3F));
		out += (char)(0x80 | (code & 0x3F));
	} else {
		out += (char)(0xF0 | (code >> 18));
		out += (char)(0x80 | ((code >> 12) & 0x3F));
		out += (char)(0x80 | ((code >> 6) & 0x3F));
		out += (char)(0x80 | (code & 0x3F));
	}
}


// The most common HTML entities; others are shown as written.
static std::string
decode_entity(const char* text, size_t size)
{
	std::string entity(text, size);
	std::string out;

	if (size > 3 && entity[1] == '#') {
		bool hex = entity[2] == 'x' || entity[2] == 'X';
		unsigned long code = strtoul(entity.c_str() + (hex ? 3 : 2), NULL,
			hex ? 16 : 10);
		append_utf8(out, code);
		return out;
	}

	static const struct { const char* name; const char* value; } kEntities[] = {
		{ "&amp;", "&" }, { "&lt;", "<" }, { "&gt;", ">" },
		{ "&quot;", "\"" }, { "&apos;", "'" },
		{ "&nbsp;", "\xC2\xA0" }, { "&copy;", "\xC2\xA9" },
		{ "&mdash;", "\xE2\x80\x94" }, { "&ndash;", "\xE2\x80\x93" },
		{ "&hellip;", "\xE2\x80\xA6" }
	};
	for (size_t i = 0; i < sizeof(kEntities) / sizeof(kEntities[0]); i++) {
		if (entity == kEntities[i].name)
			return kEntities[i].value;
	}
	return entity;
}


void
Renderer::Text(MD_TEXTTYPE type, const char* text, size_t size)
{
	if (inTable) {
		if (rows.empty() || rows.back().empty())
			return;
		std::string& cell = rows.back().back();
		if (type == MD_TEXT_ENTITY)
			cell += decode_entity(text, size);
		else if (type == MD_TEXT_SOFTBR || type == MD_TEXT_BR)
			cell += ' ';
		else
			cell.append(text, size);
		return;
	}

	if (codeLanguage != NULL) {
		if (type == MD_TEXT_NULLCHAR)
			code += "\xEF\xBF\xBD";
		else
			code.append(text, size);
		return;
	}

	uint32_t flags = Flags();

	switch (type) {
		case MD_TEXT_BR:
			Break(1);
			return;

		case MD_TEXT_SOFTBR:
			if (keepLineBreaks) {
				Break(1);
				return;
			}
			Flush();
			Append(" ", flags);
			return;

		case MD_TEXT_NULLCHAR:
			Flush();
			Append("\xEF\xBF\xBD", flags);
			return;

		case MD_TEXT_ENTITY:
		{
			Flush();
			std::string decoded = decode_entity(text, size);
			Append(decoded.c_str(), decoded.size(), flags);
			return;
		}

		case MD_TEXT_HTML:
			flags |= kSyntaxMarker;
			break;

		default:
			break;
	}

	// Code blocks and raw HTML come with their own line breaks.
	size_t start = 0;
	for (size_t i = 0; i <= size; i++) {
		if (i < size && text[i] != '\n')
			continue;
		if (i > start) {
			Flush();
			Append(text + start, i - start, flags);
		}
		if (i < size)
			Break(1);
		start = i + 1;
	}
}


void
Renderer::WriteCode()
{
	std::vector<uint8_t> tokens(code.size() + 1);
	tokenize_code(*codeLanguage, code.c_str(), 0, code.size(), &tokens[0]);

	uint32_t base = Flags();
	size_t start = 0;
	for (size_t i = 0; i <= code.size(); i++) {
		bool lineEnd = i == code.size() || code[i] == '\n';
		if (!lineEnd && (i == start || tokens[i] == tokens[start]))
			continue;
		if (i > start) {
			Flush();
			uint8_t token = tokens[start] != kTokenNone
				? tokens[start] : (uint8_t)kTokenPlain;
			Append(code.c_str() + start, i - start,
				base | ((uint32_t)token << kSyntaxTokenShift));
		}
		if (lineEnd && i < code.size())
			Break(1);
		start = lineEnd ? i + 1 : i;
	}
	code.clear();
}


void
Renderer::WriteTable()
{
	std::vector<size_t> widths;
	for (size_t r = 0; r < rows.size(); r++) {
		for (size_t c = 0; c < rows[r].size(); c++) {
			if (widths.size() <= c)
				widths.push_back(0);
			size_t width = utf8_length(rows[r][c]);
			if (width > widths[c])
				widths[c] = width;
		}
	}

	for (size_t r = 0; r < rows.size(); r++) {
		Flush();
		uint32_t flags = kSyntaxTable | (r < headerRows ? kSyntaxBold : 0);
		for (size_t c = 0; c < widths.size(); c++) {
			if (c > 0)
				Append(kTableSeparator, kSyntaxTable | kSyntaxMarker);
			std::string cell = c < rows[r].size() ? rows[r][c] : "";
			cell.append(widths[c] - utf8_length(cell), ' ');
			Append(cell.c_str(), cell.size(), flags);
		}
		Break(1);

		if (r + 1 == headerRows) {
			Flush();
			std::string line;
			for (size_t c = 0; c < widths.size(); c++) {
				if (c > 0) {
					line += kRuleChar;
					line += kTableCross;
					line += kRuleChar;
				}
				for (size_t i = 0; i < widths[c]; i++)
					line += kRuleChar;
			}
			Append(line.c_str(), line.size(), kSyntaxTable | kSyntaxMarker);
			Break(1);
		}
	}
	rows.clear();
	headerRows = 0;
}


// #pragma mark - md4c callbacks


int
enter_block(MD_BLOCKTYPE type, void* detail, void* userData)
{
	Renderer& renderer = *(Renderer*)userData;

	switch (type) {
		case MD_BLOCK_QUOTE:
			// The bar is drawn from the line break before the quote's text.
			// Quoted text is in italics.
			renderer.quoteDepth++;
			renderer.flagStack.push_back(kSyntaxQuote);
			break;

		case MD_BLOCK_UL:
		case MD_BLOCK_OL:
		{
			ListState list;
			list.ordered = type == MD_BLOCK_OL;
			if (list.ordered) {
				MD_BLOCK_OL_DETAIL* ol = (MD_BLOCK_OL_DETAIL*)detail;
				list.number = ol->start;
				list.tight = ol->is_tight != 0;
			} else {
				list.number = 0;
				list.tight = ((MD_BLOCK_UL_DETAIL*)detail)->is_tight != 0;
			}
			if (!renderer.lists.empty())
				renderer.Break(1);
			renderer.lists.push_back(list);
			break;
		}

		case MD_BLOCK_LI:
		{
			ListState& list = renderer.lists.back();
			renderer.itemStart = true;
			renderer.Flush();
			renderer.itemStart = false;

			MD_BLOCK_LI_DETAIL* li = (MD_BLOCK_LI_DETAIL*)detail;
			std::string marker;
			if (list.ordered) {
				char number[16];
				snprintf(number, sizeof(number), "%u. ", list.number++);
				marker = number;
			} else
				marker = kBullet;
			if (li->is_task)
				marker += li->task_mark == ' ' ? "[ ] " : "[x] ";
			renderer.Append(marker.c_str(), marker.size(),
				kSyntaxListMarker);
			break;
		}

		case MD_BLOCK_HR:
		{
			renderer.Flush();
			std::string line;
			for (int i = 0; i < kRuleLength; i++)
				line += kRuleChar;
			renderer.Append(line.c_str(), line.size(),
				kSyntaxRule | kSyntaxMarker);
			break;
		}

		case MD_BLOCK_H:
		{
			unsigned level = ((MD_BLOCK_H_DETAIL*)detail)->level;
			renderer.Flush();
			renderer.flagStack.push_back(level << kSyntaxHeadingShift);
			break;
		}

		case MD_BLOCK_CODE:
		{
			renderer.Flush();
			renderer.codeStart = renderer.result.text.size();
			renderer.inCodeBlock = true;
			renderer.flagStack.push_back(kSyntaxCode);

			const MD_ATTRIBUTE& lang = ((MD_BLOCK_CODE_DETAIL*)detail)->lang;
			renderer.codeLanguage = lang.size > 0
				? find_code_language(lang.text, lang.size) : NULL;
			renderer.code.clear();
			break;
		}

		case MD_BLOCK_HTML:
		case MD_BLOCK_P:
			renderer.Flush();
			break;

		case MD_BLOCK_TABLE:
			renderer.Flush();
			renderer.inTable = true;
			break;

		case MD_BLOCK_THEAD:
			renderer.inHeader = true;
			break;

		case MD_BLOCK_TR:
			renderer.rows.push_back(std::vector<std::string>());
			if (renderer.inHeader)
				renderer.headerRows = renderer.rows.size();
			break;

		case MD_BLOCK_TH:
		case MD_BLOCK_TD:
			if (!renderer.rows.empty())
				renderer.rows.back().push_back(std::string());
			break;

		default:
			break;
	}
	return 0;
}


int
leave_block(MD_BLOCKTYPE type, void*, void* userData)
{
	Renderer& renderer = *(Renderer*)userData;

	switch (type) {
		case MD_BLOCK_QUOTE:
			renderer.quoteDepth--;
			renderer.flagStack.pop_back();
			renderer.Break(2);
			break;

		case MD_BLOCK_UL:
		case MD_BLOCK_OL:
			renderer.lists.pop_back();
			renderer.Break(renderer.lists.empty() ? 2 : 1);
			break;

		case MD_BLOCK_LI:
			renderer.Break(renderer.lists.back().tight ? 1 : 2);
			break;

		case MD_BLOCK_CODE:
			if (renderer.codeLanguage != NULL) {
				renderer.WriteCode();
				renderer.codeLanguage = NULL;
			}
			if (renderer.result.text.size() > renderer.codeStart) {
				RenderedCodeBlock block = { (int32_t)renderer.codeStart,
					(int32_t)renderer.result.text.size() };
				renderer.result.codeBlocks.push_back(block);
			}
			// fall through
		case MD_BLOCK_H:
			renderer.flagStack.pop_back();
			renderer.inCodeBlock = false;
			renderer.Break(2);
			break;

		case MD_BLOCK_HR:
		case MD_BLOCK_HTML:
			renderer.Break(2);
			break;

		case MD_BLOCK_P:
			// Paragraphs of a tight list item have no space between them.
			renderer.Break(!renderer.lists.empty()
				&& renderer.lists.back().tight ? 1 : 2);
			break;

		case MD_BLOCK_THEAD:
			renderer.inHeader = false;
			break;

		case MD_BLOCK_TABLE:
			renderer.inTable = false;
			renderer.WriteTable();
			renderer.Break(2);
			break;

		default:
			break;
	}
	return 0;
}


int
enter_span(MD_SPANTYPE type, void* detail, void* userData)
{
	Renderer& renderer = *(Renderer*)userData;
	uint32_t flags = 0;

	switch (type) {
		case MD_SPAN_EM:
			flags = kSyntaxItalic;
			break;
		case MD_SPAN_STRONG:
			flags = kSyntaxBold;
			break;
		case MD_SPAN_DEL:
			flags = kSyntaxStrike;
			break;
		case MD_SPAN_CODE:
			flags = kSyntaxCode;
			break;
		case MD_SPAN_A:
			flags = kSyntaxLink;
			break;
		case MD_SPAN_IMG:
			// Outside tables, an image gets a line of its own for the
			// preview to draw it on, followed by its description, which
			// stands in when the image can't be shown.
			if (!renderer.inTable) {
				renderer.Flush();
				if (!renderer.result.text.empty()
					&& renderer.result.text[renderer.result.text.size() - 1]
						!= '\n') {
					renderer.Append("\n", 0);
				}
				const MD_ATTRIBUTE& source
					= ((MD_SPAN_IMG_DETAIL*)detail)->src;
				RenderedImage image;
				image.offset = (int32_t)renderer.result.text.size();
				image.fallbackEnd = -1;
				image.source.assign(source.text, source.size);
				renderer.result.images.push_back(image);
				renderer.Append(" \n", 0);
				renderer.Append("[", kSyntaxMarker);
			}
			flags = kSyntaxLink;
			break;
		default:
			break;
	}

	renderer.flagStack.push_back(flags);
	return 0;
}


int
leave_span(MD_SPANTYPE type, void*, void* userData)
{
	Renderer& renderer = *(Renderer*)userData;
	renderer.flagStack.pop_back();
	if (type == MD_SPAN_IMG && !renderer.inTable) {
		renderer.Append("]", kSyntaxMarker);
		std::vector<RenderedImage>& images = renderer.result.images;
		for (size_t i = images.size(); i-- > 0;) {
			if (images[i].fallbackEnd < 0) {
				images[i].fallbackEnd = (int32_t)renderer.result.text.size();
				break;
			}
		}
		renderer.Append("\n", 0);
	}
	return 0;
}


int
text(MD_TEXTTYPE type, const MD_CHAR* text, MD_SIZE size, void* userData)
{
	((Renderer*)userData)->Text(type, text, size);
	return 0;
}


}	// namespace


bool
render_markdown(const char* text, int32_t length, RenderedMarkdown& result,
	bool keepLineBreaks)
{
	result.text.clear();
	result.runs.clear();
	result.images.clear();
	result.quoteLines.clear();
	result.codeBlocks.clear();

	Renderer renderer(result);
	renderer.keepLineBreaks = keepLineBreaks;

	MD_PARSER parser;
	memset(&parser, 0, sizeof(parser));
	parser.flags = MD_FLAG_PERMISSIVEURLAUTOLINKS | MD_FLAG_PERMISSIVEWWWAUTOLINKS
		| MD_FLAG_TABLES | MD_FLAG_STRIKETHROUGH | MD_FLAG_TASKLISTS;
	parser.enter_block = enter_block;
	parser.leave_block = leave_block;
	parser.enter_span = enter_span;
	parser.leave_span = leave_span;
	parser.text = ::text;

	return md_parse(text, length, &parser, &renderer) == 0;
}
