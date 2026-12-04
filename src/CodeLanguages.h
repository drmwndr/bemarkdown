/*
 * Copyright 2026, BeMarkDown authors.
 * Distributed under the terms of the GNU General Public License v3.
 */
#ifndef CODE_LANGUAGES_H
#define CODE_LANGUAGES_H


#include <stdint.h>

#include <set>
#include <string>
#include <vector>


// Syntax highlighting inside code blocks (```python ... ```).
//
// Each language is described by a small text file in the languages/
// folder, so that anyone can add one without writing C++. See
// docs/LANGUAGES.md for the format.


// Kinds of code tokens, stored in the kSyntaxToken bits of MarkdownSyntax.
enum CodeToken {
	kTokenNone			= 0,
	kTokenKeyword		= 1,
	kTokenType			= 2,
	kTokenString		= 3,
	kTokenComment		= 4,
	kTokenNumber		= 5,
	kTokenConstant		= 6,
	kTokenPreprocessor	= 7,
	kTokenVariable		= 8,
	kTokenFunction		= 9,

	// Plain text in a code block whose language is known, so it can be
	// drawn in the normal text color instead of the generic code color.
	kTokenPlain			= 15
};


struct CodeLanguage {
	std::string					name;
	std::vector<std::string>	aliases;
	std::set<std::string>		keywords;
	std::set<std::string>		types;
	std::set<std::string>		constants;
	std::vector<std::string>	lineComments;
	std::string					blockCommentStart;
	std::string					blockCommentEnd;
	std::string					stringDelimiters;
	std::vector<std::string>	longStrings;
	std::string					variablePrefixes;
	std::string					preprocessorPrefix;
	std::string					extraWordChars;
	bool						caseInsensitive;
	bool						markupTags;
	bool						multilineStrings;
	bool						functionCalls;

	CodeLanguage()
		:
		caseInsensitive(false),
		markupTags(false),
		multilineStrings(false),
		functionCalls(false)
	{
	}
};


// Reads every *.lang file of a folder. Languages loaded later replace
// earlier ones with the same alias, so a user's file can override a
// built-in one. Returns the number of languages read.
int load_code_languages(const char* directory);

// Finds a language by the name written after ``` (case is ignored).
const CodeLanguage* find_code_language(const char* name, size_t length);

// Every language that can be used, sorted by name, without the ones that
// a later file replaced.
std::vector<const CodeLanguage*> code_languages();

// Sets the token kind of every byte of text[start, end) in tokens, which
// must have room for end - start values.
void tokenize_code(const CodeLanguage& language, const char* text,
	int32_t start, int32_t end, uint8_t* tokens);


#endif	// CODE_LANGUAGES_H
