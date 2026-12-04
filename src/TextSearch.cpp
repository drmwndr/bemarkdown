/*
 * Copyright 2026, BeMarkDown authors.
 * Distributed under the terms of the GNU General Public License v3.
 */


#include "TextSearch.h"

#include <algorithm>
#include <string.h>

#ifdef __HAIKU__
#	include <UnicodeChar.h>
#endif


// Bytes 10xxxxxx continue a UTF-8 character: a match must not start or
// end on one of them.
static inline bool
is_continuation(const char* text, int32 length, int32 offset)
{
	return offset < length && ((uint8)text[offset] & 0xC0) == 0x80;
}


// Reads the character at offset and moves offset past it. A byte that is
// not valid UTF-8 is read as a character of its own, so it can still be
// found but never equals a real one.
static uint32
next_character(const char* text, int32 length, int32& offset)
{
	uint8 first = (uint8)text[offset];
	if (first < 0x80) {
		offset++;
		return first;
	}

	int32 extra = (first & 0xE0) == 0xC0 ? 1
		: (first & 0xF0) == 0xE0 ? 2
		: (first & 0xF8) == 0xF0 ? 3 : -1;
	if (extra < 0 || offset + extra >= length) {
		offset++;
		return 0x80000000 | first;
	}

	uint32 character = first & (0x3F >> extra);
	for (int32 i = 1; i <= extra; i++) {
		uint8 byte = (uint8)text[offset + i];
		if ((byte & 0xC0) != 0x80) {
			offset++;
			return 0x80000000 | first;
		}
		character = (character << 6) | (byte & 0x3F);
	}
	offset += extra + 1;
	return character;
}


static std::string
utf8(uint32 character)
{
	std::string bytes;
	if (character < 0x80)
		bytes += (char)character;
	else if (character < 0x800) {
		bytes += (char)(0xC0 | (character >> 6));
		bytes += (char)(0x80 | (character & 0x3F));
	} else if (character < 0x10000) {
		bytes += (char)(0xE0 | (character >> 12));
		bytes += (char)(0x80 | ((character >> 6) & 0x3F));
		bytes += (char)(0x80 | (character & 0x3F));
	} else {
		bytes += (char)(0xF0 | (character >> 18));
		bytes += (char)(0x80 | ((character >> 12) & 0x3F));
		bytes += (char)(0x80 | ((character >> 6) & 0x3F));
		bytes += (char)(0x80 | (character & 0x3F));
	}
	return bytes;
}


TextSearch::TextSearch()
	:
	fMode(kSearchPlainText),
	fMatchCase(false),
	fValid(false)
{
}


TextSearch::Status
TextSearch::SetTo(const char* pattern, int32 mode, bool matchCase)
{
	fMode = mode;
	fMatchCase = matchCase;
	fValid = false;
	fTokens.clear();
	fPlain = pattern;

	if (mode == kSearchRegex) {
		std::regex::flag_type flags = std::regex::ECMAScript
			| std::regex::multiline | std::regex_constants::__polynomial;
		if (!matchCase)
			flags |= std::regex::icase;
		try {
			fRegex.assign(_PrepareRegex(pattern), flags);
		} catch (...) {
			return kInvalidPattern;
		}
		fValid = fPlain.length() > 0;
		return kOK;
	}

	int32 length = strlen(pattern);
	int32 offset = 0;
	while (offset < length) {
		uint32 character = next_character(pattern, length, offset);
		Token token;
		token.character = 0;
		if (mode == kSearchWildcards && character == '*') {
			// "**" means the same as "*".
			if (!fTokens.empty()
				&& fTokens.back().type == Token::kAnySequence)
				continue;
			token.type = Token::kAnySequence;
		} else if (mode == kSearchWildcards && character == '?')
			token.type = Token::kAnyOne;
		else {
			token.type = Token::kChar;
			token.character = _Fold(character);
		}
		fTokens.push_back(token);
	}
	fValid = !fTokens.empty();
	return kOK;
}


TextSearch::Status
TextSearch::Find(const char* text, int32 length, int32 from, bool backwards,
	bool wrap, int32& start, int32& end) const
{
	if (!fValid)
		return kNotFound;

	from = std::max((int32)0, std::min(from, length));
	try {
		Status status;
		if (backwards) {
			status = _FindLastBefore(text, length, from, start, end);
			if (status == kNotFound && wrap)
				status = _FindLastBefore(text, length, length, start, end);
		} else {
			status = _FindForward(text, length, from, start, end);
			if (status == kNotFound && wrap)
				status = _FindForward(text, length, 0, start, end);
		}
		return status;
	} catch (...) {
		return kTooComplex;
	}
}


bool
TextSearch::MatchesAt(const char* text, int32 length, int32 start, int32 end,
	const char* replacement, std::string& replaced) const
{
	if (!fValid || start < 0 || end <= start || end > length)
		return false;

	try {
		if (fMode != kSearchRegex) {
			int32 matchEnd;
			if (!_MatchAt(text, length, start, matchEnd, false)
				|| matchEnd != end)
				return false;
			replaced = replacement;
			return true;
		}

		std::regex_constants::match_flag_type flags
			= std::regex_constants::match_continuous
				| std::regex_constants::match_not_null;
		if (start > 0)
			flags |= std::regex_constants::match_prev_avail;
		std::cmatch match;
		if (!std::regex_search(text + start, text + length, match, fRegex,
				flags))
			return false;
		int32 matchEnd = match[0].second - text;
		while (is_continuation(text, length, matchEnd))
			matchEnd++;
		if (matchEnd != end)
			return false;
		replaced = match.format(replacement);
		return true;
	} catch (...) {
		return false;
	}
}


TextSearch::Status
TextSearch::ReplaceAll(const char* text, int32 length, const char* replacement,
	std::string& result, int32& firstStart, int32& lastEnd,
	int32& count) const
{
	result.clear();
	firstStart = lastEnd = 0;
	count = 0;
	if (!fValid)
		return kNotFound;

	try {
		int32 copyFrom = 0;
		if (fMode != kSearchRegex) {
			int32 offset = 0;
			while (offset < length) {
				int32 end;
				if (is_continuation(text, length, offset)
					|| !_MatchAt(text, length, offset, end, false)) {
					offset++;
					continue;
				}
				if (count == 0)
					firstStart = copyFrom = offset;
				result.append(text + copyFrom, offset - copyFrom);
				result += replacement;
				copyFrom = lastEnd = end;
				count++;
				offset = end;
			}
		} else {
			// Empty matches are replaced too, so "^" can add text at the
			// start of every line.
			int32 offset = 0;
			while (offset <= length) {
				int32 start, end;
				std::cmatch match;
				if (!_RegexSearch(text, length, offset, start, end, true,
						&match))
					break;
				if (count == 0)
					firstStart = copyFrom = start;
				result.append(text + copyFrom, start - copyFrom);
				result += match.format(replacement);
				copyFrom = lastEnd = end;
				count++;

				if (end > start)
					offset = end;
				else {
					// Step over one character after an empty match.
					if (start >= length)
						break;
					offset = start + 1;
					while (is_continuation(text, length, offset))
						offset++;
				}
			}
		}
	} catch (...) {
		result.clear();
		count = 0;
		return kTooComplex;
	}

	return count > 0 ? kOK : kNotFound;
}


// std::regex works on bytes, but letters like "ç" take two or more bytes in
// UTF-8. So that "." and "ç+" work on whole characters, and "ç" also finds
// "Ç" when case doesn't matter, these are written out in bytes:
//   "."  becomes  one first byte followed by its continuation bytes
//   "ç"  becomes  (?:ç|Ç)
// Text inside [brackets] is left as it is.
std::string
TextSearch::_PrepareRegex(const char* pattern) const
{
	static const char* const kAnyCharacter
		= "(?:[^\\n\\r\\x80-\\xBF][\\x80-\\xBF]*)";

	std::string result;
	int32 length = strlen(pattern);
	bool inBracket = false;
	int32 offset = 0;
	while (offset < length) {
		char c = pattern[offset];
		if (c == '\\') {
			// An escape: copy it with the character after it.
			result += c;
			offset++;
			if (offset < length)
				result += pattern[offset++];
			continue;
		}
		if (inBracket) {
			if (c == ']')
				inBracket = false;
			result += c;
			offset++;
			continue;
		}
		if (c == '[') {
			inBracket = true;
			result += c;
			offset++;
			// A "]" right after "[" or "[^" is a character to look for.
			if (offset < length && pattern[offset] == '^')
				result += pattern[offset++];
			if (offset < length && pattern[offset] == ']')
				result += pattern[offset++];
			continue;
		}
		if (c == '.') {
			result += kAnyCharacter;
			offset++;
			continue;
		}
		if ((uint8)c < 0x80) {
			result += c;
			offset++;
			continue;
		}

		// A character of more than one byte.
		int32 characterStart = offset;
		uint32 character = next_character(pattern, length, offset);
		std::string bytes(pattern + characterStart, offset - characterStart);
		result += "(?:";
		result += bytes;
		if (!fMatchCase && (character & 0x80000000) == 0) {
			uint32 variants[2] = { _Fold(character), _Upper(character) };
			for (int32 i = 0; i < 2; i++) {
				if (variants[i] == character
					|| (i == 1 && variants[1] == variants[0]))
					continue;
				result += '|';
				result += utf8(variants[i]);
			}
		}
		result += ')';
	}
	return result;
}


/*static*/ std::string
TextSearch::EscapeRegex(const char* text)
{
	std::string escaped;
	for (const char* c = text; *c != '\0'; c++) {
		if (strchr("\\^$.|?*+()[]{}", *c) != NULL)
			escaped += '\\';
		escaped += *c;
	}
	return escaped;
}


// Finds the longest match of the plain text or wildcard pattern that starts
// exactly at start. Wildcards never go past the end of a line. Works like a
// small state machine: "active" holds the pattern positions reached so far.
bool
TextSearch::_MatchAt(const char* text, int32 length, int32 start, int32& end,
	bool allowEmpty) const
{
	size_t count = fTokens.size();

	// Quick case: plain text, same case.
	if (fMode == kSearchPlainText && fMatchCase) {
		if ((int32)fPlain.length() > length - start
			|| memcmp(text + start, fPlain.data(), fPlain.length()) != 0)
			return false;
		end = start + fPlain.length();
		return true;
	}

	std::vector<char> active(count + 1, 0);
	std::vector<char> next(count + 1, 0);

	// "*" may match nothing, so reaching it also reaches what follows.
	struct Closure {
		static void Apply(const std::vector<Token>& tokens,
			std::vector<char>& states)
		{
			for (size_t i = 0; i < tokens.size(); i++) {
				if (states[i] && tokens[i].type == Token::kAnySequence)
					states[i + 1] = 1;
			}
		}
	};

	active[0] = 1;
	Closure::Apply(fTokens, active);

	int32 best = active[count] ? start : -1;
	int32 offset = start;
	while (offset < length) {
		int32 after = offset;
		uint32 character = next_character(text, length, after);
		uint32 folded = _Fold(character);

		bool any = false;
		std::fill(next.begin(), next.end(), 0);
		for (size_t i = 0; i < count; i++) {
			if (!active[i])
				continue;
			const Token& token = fTokens[i];
			switch (token.type) {
				case Token::kChar:
					if (token.character == folded)
						next[i + 1] = any = 1;
					break;
				case Token::kAnyOne:
					if (character != '\n')
						next[i + 1] = any = 1;
					break;
				case Token::kAnySequence:
					if (character != '\n')
						next[i] = any = 1;
					break;
			}
		}
		if (!any)
			break;

		Closure::Apply(fTokens, next);
		active.swap(next);
		offset = after;
		if (active[count])
			best = offset;
	}

	if (best < 0 || (best == start && !allowEmpty))
		return false;
	end = best;
	return true;
}


// Searches for the regular expression from offset "from", keeping the text
// before it as context (for "^" and "\b"). Moves matches that cut a
// character in two to whole characters.
bool
TextSearch::_RegexSearch(const char* text, int32 length, int32 from,
	int32& start, int32& end, bool allowEmpty, std::cmatch* matchResult) const
{
	std::regex_constants::match_flag_type flags
		= std::regex_constants::match_default;
	if (!allowEmpty)
		flags |= std::regex_constants::match_not_null;

	while (from <= length) {
		std::regex_constants::match_flag_type searchFlags = flags;
		if (from > 0)
			searchFlags |= std::regex_constants::match_prev_avail;

		std::cmatch match;
		if (!std::regex_search(text + from, text + length, match, fRegex,
				searchFlags))
			return false;

		int32 matchStart = match[0].first - text;
		if (is_continuation(text, length, matchStart)) {
			from = matchStart + 1;
			continue;
		}
		int32 matchEnd = match[0].second - text;
		while (is_continuation(text, length, matchEnd))
			matchEnd++;

		start = matchStart;
		end = matchEnd;
		if (matchResult != NULL)
			*matchResult = match;
		return true;
	}
	return false;
}


TextSearch::Status
TextSearch::_FindForward(const char* text, int32 length, int32 from,
	int32& start, int32& end) const
{
	if (fMode == kSearchRegex)
		return _RegexSearch(text, length, from, start, end, false)
			? kOK : kNotFound;

	if (fMode == kSearchPlainText && fMatchCase) {
		const char* found = std::search(text + from, text + length,
			fPlain.begin(), fPlain.end());
		if (found == text + length)
			return kNotFound;
		start = found - text;
		end = start + fPlain.length();
		return kOK;
	}

	for (int32 offset = from; offset < length; offset++) {
		if (is_continuation(text, length, offset))
			continue;
		if (_MatchAt(text, length, offset, end, false)) {
			start = offset;
			return kOK;
		}
	}
	return kNotFound;
}


// The match that starts closest before "before".
TextSearch::Status
TextSearch::_FindLastBefore(const char* text, int32 length, int32 before,
	int32& start, int32& end) const
{
	if (fMode == kSearchRegex) {
		bool found = false;
		int32 offset = 0;
		int32 matchStart, matchEnd;
		while (_RegexSearch(text, length, offset, matchStart, matchEnd, false)
			&& matchStart < before) {
			start = matchStart;
			end = matchEnd;
			found = true;
			offset = matchEnd;
		}
		return found ? kOK : kNotFound;
	}

	for (int32 offset = before - 1; offset >= 0; offset--) {
		if (is_continuation(text, length, offset))
			continue;
		if (_MatchAt(text, length, offset, end, false)) {
			start = offset;
			return kOK;
		}
	}
	return kNotFound;
}


// The same letter in upper and lower case gives the same value, unless
// "Match case" is on.
uint32
TextSearch::_Fold(uint32 character) const
{
	if (fMatchCase || (character & 0x80000000) != 0)
		return character;
	if (character < 0x80) {
		if (character >= 'A' && character <= 'Z')
			return character + ('a' - 'A');
		return character;
	}
#ifdef __HAIKU__
	return BUnicodeChar::ToLower(character);
#else
	// Outside Haiku (only for testing): Latin letters with accents.
	if ((character >= 0xC0 && character <= 0xDE && character != 0xD7))
		return character + 0x20;
	if (character >= 0x100 && character <= 0x17F && character % 2 == 0
		&& character != 0x130 && character != 0x138)
		return character + 1;
	return character;
#endif
}


uint32
TextSearch::_Upper(uint32 character) const
{
#ifdef __HAIKU__
	return BUnicodeChar::ToUpper(character);
#else
	if (character >= 0xE0 && character <= 0xFE && character != 0xF7)
		return character - 0x20;
	if (character >= 0x101 && character <= 0x17F && character % 2 == 1
		&& character != 0x131 && character != 0x139)
		return character - 1;
	return character;
#endif
}
