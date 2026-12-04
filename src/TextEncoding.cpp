/*
 * Copyright 2026, BeMarkDown authors.
 * Distributed under the terms of the GNU General Public License v3.
 */


#include "TextEncoding.h"

#include <stdint.h>


static const char* const kReplacement = "\xEF\xBF\xBD";	// "�"


// Length of the valid UTF-8 character at text[i], or 0 when the bytes there
// are not one. Overlong forms, surrogates and values past U+10FFFF are not
// valid.
static size_t
utf8_char_length(const uint8_t* text, size_t i, size_t length)
{
	uint8_t c = text[i];
	if (c < 0x80)
		return 1;

	size_t count;
	uint8_t min = 0x80;
	uint8_t max = 0xBF;
	if (c >= 0xC2 && c <= 0xDF)
		count = 2;
	else if (c >= 0xE0 && c <= 0xEF) {
		count = 3;
		if (c == 0xE0)
			min = 0xA0;		// overlong
		else if (c == 0xED)
			max = 0x9F;		// surrogates
	} else if (c >= 0xF0 && c <= 0xF4) {
		count = 4;
		if (c == 0xF0)
			min = 0x90;		// overlong
		else if (c == 0xF4)
			max = 0x8F;		// past U+10FFFF
	} else
		return 0;

	if (i + count > length)
		return 0;
	if (text[i + 1] < min || text[i + 1] > max)
		return 0;
	for (size_t k = 2; k < count; k++) {
		if (text[i + k] < 0x80 || text[i + k] > 0xBF)
			return 0;
	}
	return count;
}


bool
is_valid_utf8(const char* text, size_t length, bool& hasNull)
{
	const uint8_t* bytes = (const uint8_t*)text;
	hasNull = false;
	size_t i = 0;
	while (i < length) {
		size_t count = utf8_char_length(bytes, i, length);
		if (count == 0)
			return false;
		if (bytes[i] == 0)
			hasNull = true;
		i += count;
	}
	return true;
}


std::string
sanitize_utf8(const char* text, size_t length)
{
	const uint8_t* bytes = (const uint8_t*)text;
	std::string result;
	result.reserve(length);

	size_t i = 0;
	while (i < length) {
		size_t count = utf8_char_length(bytes, i, length);
		if (count == 0 || bytes[i] == 0) {
			result += kReplacement;
			i++;
			continue;
		}
		result.append(text + i, count);
		i += count;
	}
	return result;
}


// Windows-1252 differs from ISO-8859-1 only in 0x80-0x9F. The five codes
// it leaves unused keep their ISO-8859-1 meaning, like web browsers do.
static const uint16_t kWindows1252[32] = {
	0x20AC, 0x0081, 0x201A, 0x0192, 0x201E, 0x2026, 0x2020, 0x2021,
	0x02C6, 0x2030, 0x0160, 0x2039, 0x0152, 0x008D, 0x017D, 0x008F,
	0x0090, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2013, 0x2014,
	0x02DC, 0x2122, 0x0161, 0x203A, 0x0153, 0x009D, 0x017E, 0x0178
};


std::string
windows1252_to_utf8(const char* text, size_t length)
{
	const uint8_t* bytes = (const uint8_t*)text;
	std::string result;
	result.reserve(length + length / 8);

	for (size_t i = 0; i < length; i++) {
		uint32_t code = bytes[i];
		if (code == 0) {
			result += kReplacement;
			continue;
		}
		if (code >= 0x80 && code <= 0x9F)
			code = kWindows1252[code - 0x80];

		if (code < 0x80)
			result += (char)code;
		else if (code < 0x800) {
			result += (char)(0xC0 | (code >> 6));
			result += (char)(0x80 | (code & 0x3F));
		} else {
			result += (char)(0xE0 | (code >> 12));
			result += (char)(0x80 | ((code >> 6) & 0x3F));
			result += (char)(0x80 | (code & 0x3F));
		}
	}
	return result;
}
