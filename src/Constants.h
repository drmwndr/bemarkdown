/*
 * Copyright 2026, BeMarkDown authors.
 * Distributed under the terms of the GNU General Public License v3.
 */
#ifndef CONSTANTS_H
#define CONSTANTS_H


#include <SupportDefs.h>


static const char* const kAppSignature = "application/x-vnd.BeMarkDown";
static const char* const kAppName = "BeMarkDown";
static const char* const kMarkdownMimeType = "text/markdown";
static const char* const kAppWebsite = "https://github.com/drmwndr/bemarkdown";
static const char* const kAppAuthor = "drmwndr (Francisco Malheiros)";
// License shown in the About window. To change the license, edit only
// this line (the license name is not translated).
static const char* const kAppLicense = "GNU General Public License, version 3";
static const int32 kFirstCopyrightYear = 2026;

// Files larger than this open only after a warning that editing may be slow.
static const off_t kLargeFileSize = 10 * 1024 * 1024;
// Files larger than this are not opened: the editor keeps the whole text in
// memory, and formatting needs several times its size.
static const off_t kMaxFileSize = 100 * 1024 * 1024;


// Message codes shared between the application and its windows.
enum {
	kMsgNewDocument		= 'nwdc',
	kMsgOpenDocument	= 'opdc',
	kMsgSave			= 'save',
	kMsgSaveAs			= 'svas',
	kMsgWindowClosed	= 'wncl',
	kMsgSetLanguage		= 'stlg',
	kMsgSetEditorFont	= 'stfn',
	kMsgSettingsChanged	= 'stch',
	kMsgToggleFormatting	= 'tgfm',
	kMsgToggleHideMarkers	= 'tghm',
	kMsgHighlight		= 'hilt',
	kMsgTogglePreview	= 'tgpv',
	kMsgToggleLineBreaks	= 'tglb',
	kMsgTextChanged		= 'txch',
	kMsgCaretMoved		= 'crmv',
	kMsgEditorScrolled	= 'edsc',
	kMsgUpdatePreview	= 'uppv',
	kMsgToggleOutline	= 'tgol',
	kMsgUpdateOutline	= 'upol',
	kMsgOutlineSelected	= 'olsl',
	kMsgShowPreferences	= 'pref',

	// Markdown formatting, sent by the Format menu and the toolbar.
	kMsgFormatBold			= 'fbld',
	kMsgFormatItalic		= 'fitl',
	kMsgFormatStrikethrough	= 'fstk',
	kMsgFormatCode			= 'fcod',
	kMsgFormatHeading1		= 'fhd1',
	kMsgFormatHeading2		= 'fhd2',
	kMsgFormatHeading3		= 'fhd3',
	kMsgFormatBulletList	= 'fbul',
	kMsgFormatNumberedList	= 'fnum',
	kMsgFormatQuote			= 'fquo',
	kMsgFormatLink			= 'flnk',
	kMsgFormatRule			= 'frul',
	kMsgFormatIndent		= 'find',
	kMsgFormatOutdent		= 'fout',
	kMsgFormatTable			= 'ftbl',	// opens the table dialog
	kMsgInsertTable			= 'intb',	// sent by the table dialog
	kMsgCodeLanguageMenu	= 'fclm',	// opens the list of code languages
	kMsgInsertCodeBlock		= 'incb'	// "language": name written after ```
};


// Fonts the editor can be displayed with (View menu).
enum EditorFontType {
	kEditorFontMonospaced	= 0,
	kEditorFontSerif		= 1,
	kEditorFontSansSerif	= 2
};


// Languages offered in the Preferences window (File > Preferences…).
// Each language is shown in its own name, so people can find theirs even
// when the interface is in another one.
// To add a language: add a line here and a locales/<code>.catkeys file.
struct LanguageEntry {
	const char*	code;
	const char*	name;
};

static const LanguageEntry kLanguages[] = {
	{ "en",		"English" },
	{ "es",		"Español" },
	{ "fr",		"Français" },
	{ "it",		"Italiano" },
	{ "ja",		"日本語" },
	{ "pt_BR",	"Português (Brasil)" },
};


#endif	// CONSTANTS_H
