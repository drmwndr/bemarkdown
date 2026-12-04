/*
 * Copyright 2026, BeMarkDown authors.
 * Distributed under the terms of the GNU General Public License v3.
 */


#include "CodeLanguages.h"

#include <ctype.h>
#include <dirent.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

#include <algorithm>
#include <map>


namespace {


std::vector<CodeLanguage*>& languages()
{
	static std::vector<CodeLanguage*> sLanguages;
	return sLanguages;
}


std::map<std::string, const CodeLanguage*>& aliases()
{
	static std::map<std::string, const CodeLanguage*> sAliases;
	return sAliases;
}


std::string
lowercase(std::string text)
{
	for (size_t i = 0; i < text.size(); i++)
		text[i] = tolower((unsigned char)text[i]);
	return text;
}


std::string
trim(const std::string& text)
{
	size_t start = text.find_first_not_of(" \t\r");
	if (start == std::string::npos)
		return "";
	size_t end = text.find_last_not_of(" \t\r");
	return text.substr(start, end - start + 1);
}


std::vector<std::string>
split_words(const std::string& text)
{
	std::vector<std::string> words;
	size_t i = 0;
	while (i < text.size()) {
		while (i < text.size() && isspace((unsigned char)text[i]))
			i++;
		size_t start = i;
		while (i < text.size() && !isspace((unsigned char)text[i]))
			i++;
		if (i > start)
			words.push_back(text.substr(start, i - start));
	}
	return words;
}


bool
read_language(const char* path, CodeLanguage& language)
{
	FILE* file = fopen(path, "r");
	if (file == NULL)
		return false;

	char buffer[4096];
	while (fgets(buffer, sizeof(buffer), file) != NULL) {
		std::string line = trim(buffer);
		while (!line.empty() && (line[line.size() - 1] == '\n'))
			line.erase(line.size() - 1);
		if (line.empty() || line[0] == '#')
			continue;

		size_t equals = line.find('=');
		if (equals == std::string::npos)
			continue;
		std::string key = lowercase(trim(line.substr(0, equals)));
		std::string value = trim(line.substr(equals + 1));
		std::vector<std::string> words = split_words(value);

		if (key == "name")
			language.name = value;
		else if (key == "aliases") {
			for (size_t i = 0; i < words.size(); i++)
				language.aliases.push_back(lowercase(words[i]));
		} else if (key == "keywords")
			language.keywords.insert(words.begin(), words.end());
		else if (key == "types")
			language.types.insert(words.begin(), words.end());
		else if (key == "constants")
			language.constants.insert(words.begin(), words.end());
		else if (key == "line_comment")
			language.lineComments.insert(language.lineComments.end(),
				words.begin(), words.end());
		else if (key == "block_comment" && words.size() == 2) {
			language.blockCommentStart = words[0];
			language.blockCommentEnd = words[1];
		} else if (key == "strings") {
			for (size_t i = 0; i < words.size(); i++)
				language.stringDelimiters += words[i];
		} else if (key == "long_strings") {
			language.longStrings.insert(language.longStrings.end(),
				words.begin(), words.end());
		} else if (key == "variables") {
			for (size_t i = 0; i < words.size(); i++)
				language.variablePrefixes += words[i];
		} else if (key == "multiline_strings")
			language.multilineStrings = lowercase(value) == "yes";
		else if (key == "function_calls")
			language.functionCalls = lowercase(value) == "yes";
		else if (key == "preprocessor")
			language.preprocessorPrefix = value;
		else if (key == "word_chars") {
			for (size_t i = 0; i < words.size(); i++)
				language.extraWordChars += words[i];
		}
		else if (key == "case_insensitive")
			language.caseInsensitive = lowercase(value) == "yes";
		else if (key == "markup_tags")
			language.markupTags = lowercase(value) == "yes";
	}
	fclose(file);

	if (language.caseInsensitive) {
		std::set<std::string>* sets[] = { &language.keywords,
			&language.types, &language.constants };
		for (int s = 0; s < 3; s++) {
			std::set<std::string> lower;
			for (std::set<std::string>::iterator it = sets[s]->begin();
					it != sets[s]->end(); ++it)
				lower.insert(lowercase(*it));
			sets[s]->swap(lower);
		}
	}

	return !language.aliases.empty();
}


bool
starts_with(const char* text, int32_t position, int32_t end,
	const std::string& prefix)
{
	if (prefix.empty() || position + (int32_t)prefix.size() > end)
		return false;
	return strncmp(text + position, prefix.c_str(), prefix.size()) == 0;
}


bool
compare_names(const CodeLanguage* a, const CodeLanguage* b)
{
	return lowercase(a->name) < lowercase(b->name);
}


}	// namespace


int
load_code_languages(const char* directory)
{
	DIR* dir = opendir(directory);
	if (dir == NULL)
		return 0;

	std::vector<std::string> files;
	while (struct dirent* entry = readdir(dir)) {
		size_t length = strlen(entry->d_name);
		if (length > 5 && strcmp(entry->d_name + length - 5, ".lang") == 0)
			files.push_back(entry->d_name);
	}
	closedir(dir);
	std::sort(files.begin(), files.end());

	int count = 0;
	for (size_t i = 0; i < files.size(); i++) {
		std::string path = std::string(directory) + "/" + files[i];
		CodeLanguage* language = new CodeLanguage;
		if (!read_language(path.c_str(), *language)) {
			delete language;
			continue;
		}
		languages().push_back(language);
		for (size_t a = 0; a < language->aliases.size(); a++)
			aliases()[language->aliases[a]] = language;
		count++;
	}
	return count;
}


const CodeLanguage*
find_code_language(const char* name, size_t length)
{
	std::map<std::string, const CodeLanguage*>::iterator found
		= aliases().find(lowercase(std::string(name, length)));
	return found != aliases().end() ? found->second : NULL;
}


std::vector<const CodeLanguage*>
code_languages()
{
	std::set<const CodeLanguage*> used;
	std::map<std::string, const CodeLanguage*>::iterator it;
	for (it = aliases().begin(); it != aliases().end(); ++it)
		used.insert(it->second);

	std::vector<const CodeLanguage*> list(used.begin(), used.end());
	std::sort(list.begin(), list.end(), compare_names);
	return list;
}


void
tokenize_code(const CodeLanguage& language, const char* text, int32_t start,
	int32_t end, uint8_t* tokens)
{
	memset(tokens, kTokenNone, end - start);

	bool inBlockComment = false;
	bool lineStart = true;
	int32_t i = start;

	#define MARK(from, to, token) \
		memset(tokens + (from) - start, (token), (to) - (from))

	while (i < end) {
		char c = text[i];

		if (inBlockComment) {
			int32_t close = i;
			while (close < end
				&& !starts_with(text, close, end, language.blockCommentEnd))
				close++;
			int32_t stop = std::min(end,
				close + (int32_t)language.blockCommentEnd.size());
			MARK(i, stop, kTokenComment);
			i = stop;
			inBlockComment = false;
			continue;
		}

		if (c == '\n') {
			lineStart = true;
			i++;
			continue;
		}
		if (c == ' ' || c == '\t') {
			i++;
			continue;
		}

		int32_t lineEnd = i;
		while (lineEnd < end && text[lineEnd] != '\n')
			lineEnd++;

		// "#include <stdio.h>": the whole line
		if (lineStart && starts_with(text, i, end,
				language.preprocessorPrefix)) {
			MARK(i, lineEnd, kTokenPreprocessor);
			i = lineEnd;
			continue;
		}
		lineStart = false;

		bool comment = false;
		for (size_t k = 0; k < language.lineComments.size(); k++) {
			if (starts_with(text, i, end, language.lineComments[k])) {
				comment = true;
				break;
			}
		}
		if (comment) {
			MARK(i, lineEnd, kTokenComment);
			i = lineEnd;
			continue;
		}

		// Python's """docstrings""": open and close with the same text
		bool longString = false;
		for (size_t k = 0; k < language.longStrings.size(); k++) {
			const std::string& quote = language.longStrings[k];
			if (!starts_with(text, i, end, quote))
				continue;
			int32_t j = i + quote.size();
			while (j < end && !starts_with(text, j, end, quote))
				j++;
			int32_t stop = std::min(end, j + (int32_t)quote.size());
			MARK(i, stop, kTokenString);
			i = stop;
			longString = true;
			break;
		}
		if (longString)
			continue;

		if (starts_with(text, i, end, language.blockCommentStart)) {
			MARK(i, i + language.blockCommentStart.size(), kTokenComment);
			i += language.blockCommentStart.size();
			inBlockComment = true;
			continue;
		}

		if (strchr(language.stringDelimiters.c_str(), c) != NULL && c != 0) {
			int32_t limit = language.multilineStrings ? end : lineEnd;
			int32_t j = i + 1;
			while (j < limit && text[j] != c) {
				if (text[j] == '\\')
					j++;
				j++;
			}
			int32_t stop = std::min(limit, j + 1);
			MARK(i, stop, kTokenString);
			i = stop;
			continue;
		}

		bool previousIsWord = i > start
			&& (isalnum((unsigned char)text[i - 1]) || text[i - 1] == '_');

		// $HOME, ${name}, $(VAR) and Ruby's @name
		if (c != 0 && strchr(language.variablePrefixes.c_str(), c) != NULL
			&& i + 1 < end) {
			int32_t j = i + 1;
			char open = text[j];
			if (open == '{' || open == '(') {
				char close = open == '{' ? '}' : ')';
				while (j < lineEnd && text[j] != close)
					j++;
				j = std::min(lineEnd, j + 1);
			} else {
				while (j < end && (text[j] == c || text[j] == '#'
						|| text[j] == '?' || text[j] == '!')
						&& j == i + 1)
					j++;
				while (j < end && (isalnum((unsigned char)text[j])
						|| text[j] == '_'))
					j++;
			}
			if (j > i + 1) {
				MARK(i, j, kTokenVariable);
				i = j;
				continue;
			}
		}

		if (isdigit((unsigned char)c) && !previousIsWord) {
			int32_t j = i;
			while (j < end && (isalnum((unsigned char)text[j])
					|| text[j] == '.' || text[j] == '_'))
				j++;
			MARK(i, j, kTokenNumber);
			i = j;
			continue;
		}

		// <tag and </tag in HTML and XML
		if (language.markupTags && c == '<') {
			int32_t j = i + 1;
			if (j < end && (text[j] == '/' || text[j] == '!'))
				j++;
			int32_t nameStart = j;
			while (j < end && (isalnum((unsigned char)text[j])
					|| text[j] == '-' || text[j] == ':'))
				j++;
			if (j > nameStart) {
				MARK(i, j, kTokenKeyword);
				i = j;
				continue;
			}
		}

		bool wordChar = isalpha((unsigned char)c) || c == '_'
			|| (unsigned char)c >= 0x80;
		if (wordChar && !previousIsWord) {
			int32_t j = i;
			while (j < end && (isalnum((unsigned char)text[j])
					|| text[j] == '_' || (unsigned char)text[j] >= 0x80
					|| (text[j] != 0 && strchr(
						language.extraWordChars.c_str(), text[j]) != NULL)))
				j++;
			std::string word(text + i, j - i);
			if (language.caseInsensitive)
				word = lowercase(word);

			uint8_t token = kTokenNone;
			if (language.keywords.count(word) > 0)
				token = kTokenKeyword;
			else if (language.types.count(word) > 0)
				token = kTokenType;
			else if (language.constants.count(word) > 0)
				token = kTokenConstant;
			if (token == kTokenNone && language.functionCalls) {
				int32_t next = j;
				while (next < lineEnd && text[next] == ' ')
					next++;
				if (next < lineEnd && text[next] == '(')
					token = kTokenFunction;
			}
			if (token != kTokenNone)
				MARK(i, j, token);
			i = j;
			continue;
		}

		i++;
	}

	#undef MARK
}
