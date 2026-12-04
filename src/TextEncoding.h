/*
 * Copyright 2026, BeMarkDown authors.
 * Distributed under the terms of the GNU General Public License v3.
 */
#ifndef TEXT_ENCODING_H
#define TEXT_ENCODING_H


#include <stddef.h>

#include <string>


// Haiku, and BeMarkDown, keep text in UTF-8. Files written by older or
// other systems may use another encoding, or have broken bytes; these
// functions find and fix that when a file is opened.


// Whether text is valid UTF-8. A null character is valid UTF-8, but the
// editor can't show it, so hasNull tells whether there is one.
bool is_valid_utf8(const char* text, size_t length, bool& hasNull);

// Copies text, replacing each byte that isn't part of valid UTF-8, and each
// null character, with the replacement character "�" (U+FFFD).
std::string sanitize_utf8(const char* text, size_t length);

// Converts text from Windows-1252, the encoding of most older Western
// European texts (it includes ISO-8859-1, "Latin-1"), to UTF-8. Null
// characters become "�".
std::string windows1252_to_utf8(const char* text, size_t length);


#endif	// TEXT_ENCODING_H
