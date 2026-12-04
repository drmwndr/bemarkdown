/*
 * Copyright 2026, BeMarkDown authors.
 * Distributed under the terms of the GNU General Public License v3.
 */


#include "Settings.h"

#include <File.h>
#include <FindDirectory.h>
#include <Message.h>
#include <Path.h>

#include "Constants.h"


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
	:
	fEditorFont(kEditorFontMonospaced),
	fShowFormatting(false),
	fHideMarkers(true),
	fShowPreview(false),
	fKeepLineBreaks(true),
	fShowOutline(false)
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
	SetEditorFont(archive.GetInt32("editor font", kEditorFontMonospaced));
	fShowFormatting = archive.GetBool("show formatting", false);
	fHideMarkers = archive.GetBool("hide markers", true);
	fShowPreview = archive.GetBool("show preview", false);
	fKeepLineBreaks = archive.GetBool("keep line breaks", true);
	fShowOutline = archive.GetBool("show outline", false);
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
	archive.AddInt32("editor font", fEditorFont);
	archive.AddBool("show formatting", fShowFormatting);
	archive.AddBool("hide markers", fHideMarkers);
	archive.AddBool("show preview", fShowPreview);
	archive.AddBool("keep line breaks", fKeepLineBreaks);
	archive.AddBool("show outline", fShowOutline);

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


void
Settings::SetEditorFont(int32 font)
{
	if (font < kEditorFontMonospaced || font > kEditorFontSansSerif)
		font = kEditorFontMonospaced;
	fEditorFont = font;
}
