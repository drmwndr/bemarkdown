/*
 * Copyright 2026, BeMarkDown authors.
 * Distributed under the terms of the GNU General Public License v3.
 */


#include "Settings.h"

#include <File.h>
#include <FindDirectory.h>
#include <Message.h>
#include <Path.h>


static const char* const kSettingsFileName = "BeMarkDown_settings";


static status_t
settings_path(BPath& path)
{
	status_t status = find_directory(B_USER_SETTINGS_DIRECTORY, &path);
	if (status != B_OK)
		return status;
	return path.Append(kSettingsFileName);
}


Settings::Settings()
{
}


status_t
Settings::Load()
{
	BPath path;
	status_t status = settings_path(path);
	if (status != B_OK)
		return status;

	BFile file(path.Path(), B_READ_ONLY);
	status = file.InitCheck();
	if (status != B_OK)
		return status;

	BMessage archive;
	status = archive.Unflatten(&file);
	if (status != B_OK)
		return status;

	fLanguage = archive.GetString("language", "");
	return B_OK;
}


status_t
Settings::Save() const
{
	BPath path;
	status_t status = settings_path(path);
	if (status != B_OK)
		return status;

	BMessage archive;
	archive.AddString("language", fLanguage);

	BFile file(path.Path(), B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
	status = file.InitCheck();
	if (status != B_OK)
		return status;

	return archive.Flatten(&file);
}


void
Settings::SetLanguage(const char* language)
{
	fLanguage = language != NULL ? language : "";
}
