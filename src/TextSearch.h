/*
 * Copyright 2026, BeMarkDown authors.
 * Distributed under the terms of the GNU General Public License v3.
 */
#ifndef TEXT_SEARCH_H
#define TEXT_SEARCH_H


#include <regex>
#include <string>
#include <vector>

#include <SupportDefs.h>


// How the text typed in the Find field is read.
enum SearchMode {
	kSearchPlainText	= 0,	// exactly as typed
	kSearchWildcards	= 1,	// * any characters on the line, ? one
	kSearchRegex		= 2		// regular expression (ECMAScript syntax)
};


// Finds and replaces text in a UTF-8 document. Offsets are in bytes, like
// in BTextView, and a match never starts or ends in the middle of a
// character.
class TextSearch {
public:
	enum Status {
		kOK,
		kNotFound,
		kInvalidPattern,	// the regular expression has an error
		kTooComplex			// the regular expression needs too much work
	};

								TextSearch();

			// Returns kOK, or kInvalidPattern for a regular expression with
			// an error.
			Status				SetTo(const char* pattern, int32 mode,
									bool matchCase);

			// First match that starts at or after from (or, backwards, that
			// starts before from). With wrap, continues from the other end
			// of the text. Empty matches are skipped.
			Status				Find(const char* text, int32 length,
									int32 from, bool backwards, bool wrap,
									int32& start, int32& end) const;

			// Whether [start, end) is exactly one match. If so, sets
			// replaced to what it should be replaced with ($1, $& and so on
			// are filled in for regular expressions).
			bool				MatchesAt(const char* text, int32 length,
									int32 start, int32 end,
									const char* replacement,
									std::string& replaced) const;

			// Replaces every match. Sets result to the text between the
			// start of the first match and the end of the last one (firstStart
			// and lastEnd), already replaced, and count to the number of
			// matches.
			Status				ReplaceAll(const char* text, int32 length,
									const char* replacement,
									std::string& result, int32& firstStart,
									int32& lastEnd, int32& count) const;

	// Escapes the characters that have a meaning in regular expressions.
	static	std::string			EscapeRegex(const char* text);

private:
			struct Token {
				enum { kChar, kAnyOne, kAnySequence } type;
				uint32			character;
			};

			bool				_MatchAt(const char* text, int32 length,
									int32 start, int32& end,
									bool allowEmpty) const;
			bool				_RegexSearch(const char* text, int32 length,
									int32 from, int32& start, int32& end,
									bool allowEmpty,
									std::cmatch* match = NULL) const;
			Status				_FindForward(const char* text, int32 length,
									int32 from, int32& start,
									int32& end) const;
			Status				_FindLastBefore(const char* text,
									int32 length, int32 before,
									int32& start, int32& end) const;
			std::string			_PrepareRegex(const char* pattern) const;
			uint32				_Fold(uint32 character) const;
			uint32				_Upper(uint32 character) const;

			int32				fMode;
			bool				fMatchCase;
			bool				fValid;
			std::vector<Token>	fTokens;
			std::string			fPlain;
			std::regex			fRegex;
};


#endif	// TEXT_SEARCH_H
