/*
 * Copyright 2026, BeMarkDown authors.
 * Distributed under the terms of the GNU General Public License v3.
 */
#ifndef SAFE_SAVE_H
#define SAFE_SAVE_H


#include <SupportDefs.h>


// Writes data to the file at path without ever leaving it half written.
//
// The data first goes to a temporary file in the same folder. Only when all
// of it is on the disk does the temporary file take the place of the old
// one, in a single step: if the power fails, the disk is full or the app
// crashes while saving, the old file is still there, untouched.
//
// The permissions and attributes (type, icon...) of the old file are kept.
// When mimeType is given, it becomes the file's type. If the folder can't
// hold a temporary file (for example, the file can be written but the
// folder can't), the file is written in place, as before.
status_t save_file_safely(const char* path, const void* data, size_t length,
	const char* mimeType = NULL);


#endif	// SAFE_SAVE_H
