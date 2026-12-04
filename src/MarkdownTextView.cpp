/*
 * Copyright 2026, BeMarkDown authors.
 * Distributed under the terms of the GNU General Public License v3.
 */


#include "MarkdownTextView.h"

#include <algorithm>

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

#include <InterfaceDefs.h>
#include <MessageRunner.h>
#include <Region.h>
#include <StringList.h>
#include <Window.h>

#include "Constants.h"


// Splits a line into its indentation, Markdown prefix of the given kind
// ("- ", "1. ", "> ", "## ") and the remaining text.
enum PrefixKind {
	kPrefixBullet,
	kPrefixNumber,
	kPrefixQuote,
	kPrefixHeading
};


// Counts the characters (not bytes) and the line breaks in text.
static void
count_text(const char* text, int32 length, int32& characters, int32& lines)
{
	characters = 0;
	lines = 0;
	for (int32 i = 0; i < length; i++) {
		if (((uint8)text[i] & 0xC0) != 0x80)
			characters++;
		if (text[i] == '\n')
			lines++;
	}
}


// Documents up to this size are restyled at once when the cursor moves to
// another line; larger ones after a short pause, to keep the cursor fast.
static const int32 kInstantHighlightLength = 256 * 1024;


static int32
indent_length(const BString& line)
{
	int32 i = 0;
	while (i < line.Length() && (line[i] == ' ' || line[i] == '\t'))
		i++;
	return i;
}


// Returns the length of the prefix of the given kind at the start of text,
// or 0 if there is none. For headings, level receives the number of '#'.
static int32
prefix_length(const char* text, PrefixKind kind, int* level = NULL)
{
	switch (kind) {
		case kPrefixBullet:
			if ((text[0] == '-' || text[0] == '*' || text[0] == '+')
				&& text[1] == ' ')
				return 2;
			return 0;

		case kPrefixNumber:
		{
			int32 i = 0;
			while (isdigit((unsigned char)text[i]))
				i++;
			if (i > 0 && (text[i] == '.' || text[i] == ')')
				&& text[i + 1] == ' ')
				return i + 2;
			return 0;
		}

		case kPrefixQuote:
			if (text[0] != '>')
				return 0;
			return text[1] == ' ' ? 2 : 1;

		case kPrefixHeading:
		{
			int32 i = 0;
			while (text[i] == '#' && i < 6)
				i++;
			if (i == 0 || (text[i] != ' ' && text[i] != '\0'))
				return 0;
			if (level != NULL)
				*level = i;
			return text[i] == ' ' ? i + 1 : i;
		}
	}
	return 0;
}


MarkdownTextView::MarkdownTextView(const char* name)
	:
	BTextView(name),
	fModified(false),
	fEditorFont(be_fixed_font),
	fShowFormatting(false),
	fHideMarkers(false),
	fRevealStart(-1),
	fRevealEnd(-1),
	fReplacing(false),
	fDirtyStart(INT32_MAX),
	fDirtyEnd(-1),
	fHighlightRunner(NULL),
	fScratchClipboard("x-vnd.BeMarkDown-format", true),
	fCharacterCount(0),
	fLineCacheOffset(0),
	fLineCacheLine(0)
{
	SetStylable(false);
	SetWordWrap(true);
	SetDoesUndo(true);
	SetInsets(8, 8, 8, 8);
	SetFontAndColor(&fEditorFont);
}


MarkdownTextView::~MarkdownTextView()
{
	delete fHighlightRunner;
}


void
MarkdownTextView::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgHighlight:
			_Highlight();
			break;

		case B_COLORS_UPDATED:
			fHighlighter.UpdateColors();
			_Highlight();
			BTextView::MessageReceived(message);
			break;

		default:
			BTextView::MessageReceived(message);
			break;
	}
}


// Enter in a list item starts the next item (see _ContinueList()).
void
MarkdownTextView::KeyDown(const char* bytes, int32 numBytes)
{
	uint32 mods = modifiers() & (B_SHIFT_KEY | B_COMMAND_KEY | B_CONTROL_KEY
		| B_OPTION_KEY);
	if (numBytes == 1 && bytes[0] == B_ENTER && mods == 0 && IsEditable()
		&& _ContinueList()) {
		return;
	}
	BTextView::KeyDown(bytes, numBytes);
}


void
MarkdownTextView::SetModified(bool modified)
{
	fModified = modified;
}


void
MarkdownTextView::SetEditorFont(const BFont& font)
{
	fEditorFont = font;
	fHighlighter.SetBaseFont(font);

	if (fShowFormatting)
		_Highlight();
	else
		SetFontAndColor(&fEditorFont);
}


void
MarkdownTextView::SetShowFormatting(bool show)
{
	if (show == fShowFormatting)
		return;

	fShowFormatting = show;
	if (show) {
		SetStylable(true);
		fHighlighter.Invalidate();
		_Highlight();
	} else {
		// Back to plain text: one font and color for everything.
		SetStylable(false);
		rgb_color color = ui_color(B_DOCUMENT_TEXT_COLOR);
		SetFontAndColor(&fEditorFont, B_FONT_ALL, &color);
	}
}


void
MarkdownTextView::ApplyFormat(uint32 command)
{
	switch (command) {
		case kMsgFormatBold:
			_ToggleInline("**");
			break;
		case kMsgFormatItalic:
			_ToggleInline("_");
			break;
		case kMsgFormatStrikethrough:
			_ToggleInline("~~");
			break;
		case kMsgFormatCode:
			_ToggleCode();
			break;
		case kMsgFormatHeading1:
			_ToggleHeading(1);
			break;
		case kMsgFormatHeading2:
			_ToggleHeading(2);
			break;
		case kMsgFormatHeading3:
			_ToggleHeading(3);
			break;
		case kMsgFormatBulletList:
		case kMsgFormatNumberedList:
		case kMsgFormatQuote:
			_ToggleLinePrefix(command);
			break;
		case kMsgFormatLink:
			_InsertLink();
			break;
		case kMsgFormatRule:
			_InsertRule();
			break;
		case kMsgFormatIndent:
			_ChangeIndent(true);
			break;
		case kMsgFormatOutdent:
			_ChangeIndent(false);
			break;
	}
}


void
MarkdownTextView::InsertText(const char* text, int32 length, int32 offset,
	const text_run_array* runs)
{
	// Like BTextView, which puts the text within the document.
	length = std::max((int32)0, length);
	offset = std::min(std::max((int32)0, offset), TextLength());

	BTextView::InsertText(text, length, offset, runs);
	fModified = true;

	int32 characters, lines;
	count_text(text, length, characters, lines);
	fCharacterCount += characters;
	if (offset < fLineCacheOffset) {
		fLineCacheOffset += length;
		fLineCacheLine += lines;
	}

	// Remember which text changed, in the new positions.
	if (fDirtyEnd >= offset)
		fDirtyEnd += length;
	fDirtyStart = std::min(fDirtyStart, offset);
	fDirtyEnd = std::max(fDirtyEnd, offset + length);

	if (Window() != NULL)
		Window()->PostMessage(kMsgTextChanged);

	if (fShowFormatting) {
		_ScheduleHighlight();
		return;
	}

	// Text typed into an empty document takes BTextView's initial style,
	// which can still be the system font. Make sure new text always uses
	// the editor font.
	if (length > 0) {
		BFont font;
		GetFontAndColor(offset, &font);
		font_family family;
		font_style style;
		font_family editorFamily;
		font_style editorStyle;
		font.GetFamilyAndStyle(&family, &style);
		fEditorFont.GetFamilyAndStyle(&editorFamily, &editorStyle);
		if (strcmp(family, editorFamily) != 0
			|| strcmp(style, editorStyle) != 0
			|| font.Size() != fEditorFont.Size())
			SetFontAndColor(&fEditorFont);
	}
}


void
MarkdownTextView::DeleteText(int32 fromOffset, int32 toOffset)
{
	// Like BTextView, which only deletes inside the document.
	int32 textLength = TextLength();
	fromOffset = std::min(std::max((int32)0, fromOffset), textLength);
	toOffset = std::min(std::max((int32)0, toOffset), textLength);
	if (fromOffset >= toOffset)
		return;

	// Count what goes away while it is still there.
	const char* text = Text();
	int32 characters, lines;
	count_text(text + fromOffset, toOffset - fromOffset, characters, lines);
	fCharacterCount = std::max((int32)0, fCharacterCount - characters);
	if (toOffset <= fLineCacheOffset) {
		fLineCacheOffset -= toOffset - fromOffset;
		fLineCacheLine -= lines;
	} else if (fromOffset < fLineCacheOffset) {
		int32 before;
		count_text(text + fromOffset, fLineCacheOffset - fromOffset,
			characters, before);
		fLineCacheOffset = fromOffset;
		fLineCacheLine -= before;
	}

	BTextView::DeleteText(fromOffset, toOffset);
	fModified = true;

	if (fDirtyEnd > toOffset)
		fDirtyEnd -= toOffset - fromOffset;
	else if (fDirtyEnd > fromOffset)
		fDirtyEnd = fromOffset;
	if (fDirtyStart > fromOffset)
		fDirtyStart = std::max(fromOffset,
			fDirtyStart - (toOffset - fromOffset));
	fDirtyStart = std::min(fDirtyStart, fromOffset);
	fDirtyEnd = std::max(fDirtyEnd, fromOffset);

	if (Window() != NULL)
		Window()->PostMessage(kMsgTextChanged);

	if (fShowFormatting)
		_ScheduleHighlight();
}


void
MarkdownTextView::ScrollTo(BPoint where)
{
	BTextView::ScrollTo(where);
	if (Window() != NULL)
		Window()->PostMessage(kMsgEditorScrolled);
}


float
MarkdownTextView::ScrollFraction()
{
	float height = TextHeight(0, CountLines()) + 16;
	float range = height - Bounds().Height();
	if (range <= 0)
		return 0;
	return std::min(1.0f, Bounds().top / range);
}


void
MarkdownTextView::GetLineAndColumn(int32 offset, int32& line, int32& column)
{
	const char* text = Text();
	offset = std::min(std::max((int32)0, offset), TextLength());

	// Walk from the known line to offset, forward or backward.
	int32 position = std::min(fLineCacheOffset, TextLength());
	int32 breaks = fLineCacheLine;
	for (; position < offset; position++) {
		if (text[position] == '\n')
			breaks++;
	}
	for (; position > offset; position--) {
		if (text[position - 1] == '\n')
			breaks--;
	}
	fLineCacheOffset = offset;
	fLineCacheLine = std::max((int32)0, breaks);
	line = fLineCacheLine + 1;

	column = 1;
	for (int32 i = offset; i > 0 && text[i - 1] != '\n'; i--) {
		if (((uint8)text[i - 1] & 0xC0) != 0x80)
			column++;
	}
}


// #pragma mark - Formatting display


void
MarkdownTextView::SetHideMarkers(bool hide)
{
	if (hide == fHideMarkers)
		return;

	fHideMarkers = hide;
	fHighlighter.SetHideMarkers(hide);
	_Highlight();
}


// When the cursor moves to another line, that line shows its Markdown
// symbols again so it can be edited, and the previous line hides them.
void
MarkdownTextView::Select(int32 startOffset, int32 endOffset)
{
	BTextView::Select(startOffset, endOffset);

	if (Window() != NULL)
		Window()->PostMessage(kMsgCaretMoved);
	if (!_IsActive())
		Invalidate();

	if (!fShowFormatting || !fHideMarkers || fReplacing)
		return;

	int32 start, end;
	GetSelection(&start, &end);
	int32 lineStart, lineEnd;
	_GetLineRange(start, end, lineStart, lineEnd);
	if (lineStart != fRevealStart || lineEnd != fRevealEnd) {
		if (TextLength() <= kInstantHighlightLength)
			_Highlight();
		else
			_ScheduleHighlight();
	}
}


// Highlighting runs shortly after typing pauses, not on every key press.
void
MarkdownTextView::_ScheduleHighlight()
{
	// Large documents take longer to analyze, so they wait for a longer
	// pause: 0.1 s, plus 0.1 s for each megabyte.
	bigtime_t delay = 100000 + TextLength() / 10;

	delete fHighlightRunner;
	BMessage message(kMsgHighlight);
	fHighlightRunner = new BMessageRunner(BMessenger(this), &message,
		delay, 1);
}


void
MarkdownTextView::_Highlight()
{
	if (!fShowFormatting)
		return;

	int32 length = TextLength();
	int32 dirtyStart = fDirtyStart;
	int32 dirtyEnd = fDirtyEnd;
	fDirtyStart = INT32_MAX;
	fDirtyEnd = -1;

	if (length == 0) {
		// Sets the style that the next typed text will get.
		rgb_color color = ui_color(B_DOCUMENT_TEXT_COLOR);
		SetFontAndColor(&fEditorFont, B_FONT_ALL, &color);
		fHighlighter.Invalidate();
		return;
	}

	// The lines with the cursor or selection keep their symbols visible.
	int32 start, end;
	GetSelection(&start, &end);
	_GetLineRange(start, end, fRevealStart, fRevealEnd);

	int32 rangeStart, rangeEnd;
	text_run_array* runs = fHighlighter.Highlight(Text(), length,
		fRevealStart, fRevealEnd + 1, dirtyStart, dirtyEnd, rangeStart,
		rangeEnd);
	if (runs == NULL)
		return;

	SetRunArray(rangeStart, rangeEnd, runs);
	FreeRunArray(runs);
}


// #pragma mark - Inline styles


// Wraps the selection in marker, or removes the marker when the selection
// is already wrapped in it. With no selection, inserts a pair of markers and
// puts the cursor between them.
void
MarkdownTextView::_ToggleInline(const char* marker)
{
	int32 start, end;
	GetSelection(&start, &end);

	const char* text = Text();
	int32 textLength = TextLength();
	int32 length = strlen(marker);

	// "**word**" with only "word" selected
	if (start >= length && end + length <= textLength
		&& strncmp(text + start - length, marker, length) == 0
		&& strncmp(text + end, marker, length) == 0) {
		BString inner = _TextRange(start, end);
		_Replace(start - length, end + length, inner, 0, inner.Length());
		return;
	}

	BString selection = _TextRange(start, end);

	// "**word**" selected including the markers
	if (selection.Length() >= 2 * length && selection.StartsWith(marker)
		&& selection.EndsWith(marker)) {
		BString inner;
		selection.CopyInto(inner, length, selection.Length() - 2 * length);
		_Replace(start, end, inner, 0, inner.Length());
		return;
	}

	BString result;
	result << marker << selection << marker;
	_Replace(start, end, result, length, length + selection.Length());
}


// Inline code for a selection inside one line, a fenced code block when the
// selection spans several lines.
void
MarkdownTextView::_ToggleCode()
{
	int32 start, end;
	GetSelection(&start, &end);

	BString selection = _TextRange(start, end);
	if (selection.FindFirst('\n') < 0) {
		_ToggleInline("`");
		return;
	}

	int32 lineStart, lineEnd;
	_GetLineRange(start, end, lineStart, lineEnd);
	BString block = _TextRange(lineStart, lineEnd);

	BString result;
	if (block.StartsWith("```\n") && block.EndsWith("\n```")
		&& block.Length() >= 8) {
		block.CopyInto(result, 4, block.Length() - 8);
	} else
		result << "```\n" << block << "\n```";

	_Replace(lineStart, lineEnd, result, 0, result.Length());
}


// Called for Enter. On a list item ("- ", "* ", "+ ", "1. ", "1) ",
// "- [ ] ") or a quote ("> "), starts the next line with the next marker,
// at the same indentation. Enter on an item with no text ends the list:
// the marker is removed. Returns false when Enter should just break the
// line.
bool
MarkdownTextView::_ContinueList()
{
	int32 start, end;
	GetSelection(&start, &end);
	if (start != end)
		return false;

	const char* text = Text();
	int32 length = TextLength();
	int32 lineStart = start;
	while (lineStart > 0 && text[lineStart - 1] != '\n')
		lineStart--;
	int32 lineEnd = start;
	while (lineEnd < length && text[lineEnd] != '\n')
		lineEnd++;

	BString line = _TextRange(lineStart, lineEnd);
	int32 indent = indent_length(line);
	const char* rest = line.String() + indent;
	int32 restLength = line.Length() - indent;

	int32 markerLength = 0;
	BString next;
	if (restLength >= 1 && rest[0] == '>') {
		markerLength = restLength >= 2 && rest[1] == ' ' ? 2 : 1;
		next = "> ";
	} else if (restLength >= 2 && (rest[0] == '-' || rest[0] == '*'
			|| rest[0] == '+') && rest[1] == ' ') {
		markerLength = 2;
		next << rest[0] << ' ';
		if (restLength >= 6 && rest[2] == '[' && rest[4] == ']'
			&& rest[5] == ' '
			&& (rest[3] == ' ' || rest[3] == 'x' || rest[3] == 'X')) {
			markerLength = 6;
			next << "[ ] ";
		}
	} else {
		int32 digits = 0;
		while (digits < restLength && digits < 9
			&& isdigit((unsigned char)rest[digits]))
			digits++;
		if (digits == 0 || digits + 1 >= restLength
			|| (rest[digits] != '.' && rest[digits] != ')')
			|| rest[digits + 1] != ' ')
			return false;
		markerLength = digits + 2;
		long number = atol(BString(rest, digits).String());
		next << (int32)(number + 1) << rest[digits] << ' ';
	}

	// With the cursor in the indentation or the marker, Enter works as usual.
	if (start - lineStart < indent + markerLength)
		return false;

	// An item with no text: end the list, leaving an empty line.
	BString itemText(rest + markerLength);
	itemText.Trim();
	if (itemText.IsEmpty()) {
		_Replace(lineStart, lineEnd, "", 0, 0);
		return true;
	}

	BString insert("\n");
	insert.Append(line.String(), indent).Append(next);
	_Replace(start, start, insert, insert.Length(), insert.Length());
	return true;
}


// Adds 4 spaces at the start of every selected line, or removes up to 4
// spaces (or one tab). In Markdown this nests list items and code.
void
MarkdownTextView::_ChangeIndent(bool increase)
{
	int32 start, end;
	GetSelection(&start, &end);
	int32 lineStart, lineEnd;
	_GetLineRange(start, end, lineStart, lineEnd);

	BStringList lines;
	_TextRange(lineStart, lineEnd).Split("\n", false, lines);

	BString result;
	int32 firstChange = 0;
	for (int32 i = 0; i < lines.CountStrings(); i++) {
		BString line = lines.StringAt(i);
		int32 change = 0;
		if (increase) {
			if (!line.IsEmpty() || lines.CountStrings() == 1) {
				line.Prepend("    ");
				change = 4;
			}
		} else if (line.StartsWith("\t")) {
			line.Remove(0, 1);
			change = -1;
		} else {
			int32 spaces = 0;
			while (spaces < 4 && spaces < line.Length() && line[spaces] == ' ')
				spaces++;
			line.Remove(0, spaces);
			change = -spaces;
		}
		if (i == 0)
			firstChange = change;
		if (i > 0)
			result << "\n";
		result << line;
	}

	if (result == _TextRange(lineStart, lineEnd))
		return;

	if (start == end) {
		// Keep the cursor where it was in the text of the line.
		int32 cursor = std::max(lineStart, start + firstChange) - lineStart;
		_Replace(lineStart, lineEnd, result, cursor, cursor);
	} else
		_Replace(lineStart, lineEnd, result, 0, result.Length());
}


// #pragma mark - Line styles


void
MarkdownTextView::_ToggleHeading(int level)
{
	int32 start, end;
	GetSelection(&start, &end);
	int32 lineStart, lineEnd;
	_GetLineRange(start, end, lineStart, lineEnd);

	BString prefix;
	prefix.Append('#', level).Append(" ");

	// On an empty line, just start the heading.
	if (lineStart == lineEnd) {
		_Replace(lineStart, lineEnd, prefix, prefix.Length(), prefix.Length());
		return;
	}

	BStringList lines;
	_TextRange(lineStart, lineEnd).Split("\n", false, lines);

	// Remove the heading when every line already has this level.
	bool allSameLevel = true;
	for (int32 i = 0; i < lines.CountStrings(); i++) {
		BString line = lines.StringAt(i);
		if (line.IsEmpty())
			continue;
		int lineLevel = 0;
		prefix_length(line.String(), kPrefixHeading, &lineLevel);
		if (lineLevel != level) {
			allSameLevel = false;
			break;
		}
	}

	for (int32 i = 0; i < lines.CountStrings(); i++) {
		BString line = lines.StringAt(i);
		if (line.IsEmpty())
			continue;
		line.Remove(0, prefix_length(line.String(), kPrefixHeading));
		if (!allSameLevel)
			line.Prepend(prefix);
		lines.Replace(i, line);
	}

	BString result = lines.Join("\n");
	if (start == end)
		_Replace(lineStart, lineEnd, result, result.Length(), result.Length());
	else
		_Replace(lineStart, lineEnd, result, 0, result.Length());
}


// Bulleted list, numbered list or quote, applied to every selected line.
void
MarkdownTextView::_ToggleLinePrefix(uint32 command)
{
	PrefixKind kind = command == kMsgFormatBulletList ? kPrefixBullet
		: command == kMsgFormatNumberedList ? kPrefixNumber : kPrefixQuote;

	int32 start, end;
	GetSelection(&start, &end);
	int32 lineStart, lineEnd;
	_GetLineRange(start, end, lineStart, lineEnd);

	// On an empty line, just start the list or quote.
	if (lineStart == lineEnd) {
		BString prefix = kind == kPrefixBullet ? "- "
			: kind == kPrefixNumber ? "1. " : "> ";
		_Replace(lineStart, lineEnd, prefix, prefix.Length(), prefix.Length());
		return;
	}

	BStringList lines;
	_TextRange(lineStart, lineEnd).Split("\n", false, lines);

	// Remove the prefix when every line already has it.
	bool allHavePrefix = true;
	for (int32 i = 0; i < lines.CountStrings(); i++) {
		BString line = lines.StringAt(i);
		if (line.IsEmpty())
			continue;
		if (prefix_length(line.String() + indent_length(line), kind) == 0) {
			allHavePrefix = false;
			break;
		}
	}

	int32 number = 1;
	for (int32 i = 0; i < lines.CountStrings(); i++) {
		BString line = lines.StringAt(i);
		if (line.IsEmpty())
			continue;

		int32 indent = indent_length(line);
		if (kind == kPrefixQuote) {
			indent = 0;
				// quotes always start at the beginning of the line
		}
		const char* rest = line.String() + indent;

		// A list item changes type instead of getting a second prefix.
		int32 remove = prefix_length(rest, kind);
		if (remove == 0 && kind != kPrefixQuote) {
			remove = prefix_length(rest, kind == kPrefixBullet
				? kPrefixNumber : kPrefixBullet);
		}
		line.Remove(indent, remove);

		if (!allHavePrefix) {
			BString prefix;
			if (kind == kPrefixBullet)
				prefix = "- ";
			else if (kind == kPrefixNumber)
				prefix.SetToFormat("%" B_PRId32 ". ", number++);
			else
				prefix = "> ";
			line.Insert(prefix, indent);
		}
		lines.Replace(i, line);
	}

	BString result = lines.Join("\n");
	if (start == end)
		_Replace(lineStart, lineEnd, result, result.Length(), result.Length());
	else
		_Replace(lineStart, lineEnd, result, 0, result.Length());
}


// #pragma mark - Insertions


void
MarkdownTextView::_InsertLink()
{
	int32 start, end;
	GetSelection(&start, &end);
	BString selection = _TextRange(start, end);

	BString result;
	if (selection.IsEmpty()) {
		// [|](https://)
		result = "[](https://)";
		_Replace(start, end, result, 1, 1);
	} else if (selection.StartsWith("http://")
		|| selection.StartsWith("https://")) {
		// The selection is the address: [|](address)
		result << "[](" << selection << ")";
		_Replace(start, end, result, 1, 1);
	} else {
		// The selection is the text: [text](https://), address selected
		result << "[" << selection << "](https://)";
		int32 urlStart = selection.Length() + 3;
		_Replace(start, end, result, urlStart, urlStart + 8);
	}
}


void
MarkdownTextView::InsertTable(int32 columns, int32 rows,
	const char* headerLabel)
{
	if (columns < 1 || rows < 1)
		return;

	int32 start, end;
	GetSelection(&start, &end);
	const char* text = Text();

	// A table needs to start on its own line, after an empty line.
	BString result;
	if (start > 0 && text[start - 1] != '\n')
		result << "\n\n";
	else if (start > 1 && text[start - 2] != '\n')
		result << "\n";
	int32 firstCell = result.Length() + 2;

	BString header("|");
	BString separator("|");
	BString emptyRow("|");
	int32 firstCellLength = 0;
	for (int32 column = 1; column <= columns; column++) {
		BString label(headerLabel);
		BString number;
		number << column;
		label.ReplaceFirst("%number%", number);
		if (column == 1)
			firstCellLength = label.Length();

		header << " " << label << " |";
		separator << " --- |";
		emptyRow << "  |";
	}
	result << header << "\n" << separator << "\n";
	for (int32 row = 0; row < rows; row++)
		result << emptyRow << "\n";

	// The first header cell is selected, ready to be typed over.
	_Replace(start, end, result, firstCell, firstCell + firstCellLength);
}


void
MarkdownTextView::InsertCodeBlock(const char* language)
{
	int32 start, end;
	GetSelection(&start, &end);

	BString fence("```");
	fence << language;

	if (start != end) {
		// Put the selected lines in the block, keeping them selected.
		int32 lineStart, lineEnd;
		_GetLineRange(start, end, lineStart, lineEnd);
		BString block = _TextRange(lineStart, lineEnd);
		BString result;
		result << fence << "\n" << block << "\n```";
		int32 blockStart = fence.Length() + 1;
		_Replace(lineStart, lineEnd, result, blockStart,
			blockStart + block.Length());
		return;
	}

	// An empty block on its own lines, with the cursor inside it.
	const char* text = Text();
	BString result;
	if (start > 0 && text[start - 1] != '\n')
		result << "\n";
	result << fence << "\n";
	int32 cursor = result.Length();
	result << "\n```";
	if (start >= TextLength() || text[start] != '\n')
		result << "\n";
	_Replace(start, end, result, cursor, cursor);
}


void
MarkdownTextView::_InsertRule()
{
	int32 start, end;
	GetSelection(&start, &end);
	const char* text = Text();

	// "---" right under a line of text would turn that line into a heading,
	// so the rule always gets an empty line before it.
	BString result;
	if (start > 0 && text[start - 1] != '\n')
		result << "\n\n";
	else if (start > 1 && text[start - 2] != '\n')
		result << "\n";
	result << "---\n";

	_Replace(start, end, result, result.Length(), result.Length());
}


// #pragma mark - Helpers


// Expands [start, end) to whole lines, without the final line break.
void
MarkdownTextView::_GetLineRange(int32 start, int32 end, int32& lineStart,
	int32& lineEnd) const
{
	const char* text = Text();
	int32 textLength = TextLength();

	lineStart = start;
	while (lineStart > 0 && text[lineStart - 1] != '\n')
		lineStart--;

	lineEnd = end;
	if (end > start && text[end - 1] == '\n')
		lineEnd = end - 1;
	while (lineEnd < textLength && text[lineEnd] != '\n')
		lineEnd++;
}


BString
MarkdownTextView::_TextRange(int32 start, int32 end) const
{
	return BString(Text() + start, end - start);
}


void
MarkdownTextView::Draw(BRect updateRect)
{
	BTextView::Draw(updateRect);

	int32 start, end;
	GetSelection(&start, &end);
	if (start == end || _IsActive())
		return;

	BRegion region;
	GetTextRegion(start, end, &region);
	rgb_color color = ui_color(B_CONTROL_HIGHLIGHT_COLOR);
	color.alpha = 96;

	PushState();
	SetDrawingMode(B_OP_ALPHA);
	SetBlendingMode(B_CONSTANT_ALPHA, B_ALPHA_OVERLAY);
	SetHighColor(color);
	FillRegion(&region);
	PopState();
}


void
MarkdownTextView::WindowActivated(bool active)
{
	BTextView::WindowActivated(active);
	Invalidate();
}


void
MarkdownTextView::MakeFocus(bool focus)
{
	BTextView::MakeFocus(focus);
	Invalidate();
}


// Whether BTextView itself shows the selection and the cursor.
bool
MarkdownTextView::_IsActive() const
{
	return Window() != NULL && Window()->IsActive() && IsFocus();
}


void
MarkdownTextView::ReplaceRange(int32 start, int32 end, const BString& text)
{
	_Replace(start, end, text, 0, text.Length());
}


// Replaces [start, end) with text as one undoable step, then selects
// [start + selectStart, start + selectEnd).
// BTextView only records pastes, cuts and typing for undo, so the new text is
// pasted from a private clipboard that does not touch the system clipboard.
void
MarkdownTextView::_Replace(int32 start, int32 end, const BString& text,
	int32 selectStart, int32 selectEnd)
{
	// Restyling in the middle of the replacement (from Select()) would
	// work on half-changed text: do it once, at the end.
	fReplacing = true;
	Select(start, end);

	if (text.IsEmpty()) {
		if (start != end)
			Clear();
	} else if (fScratchClipboard.Lock()) {
		fScratchClipboard.Clear();
		fScratchClipboard.Data()->AddData("text/plain", B_MIME_TYPE,
			text.String(), text.Length());
		fScratchClipboard.Commit();
		fScratchClipboard.Unlock();
		Paste(&fScratchClipboard);
	}

	Select(start + selectStart, start + selectEnd);
	fReplacing = false;

	if (fShowFormatting)
		_Highlight();
	ScrollToSelection();
}
