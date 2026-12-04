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
	kMsgFormatTable			= 'ftbl',	// opens the table dialog
	kMsgInsertTable			= 'intb'	// sent by the table dialog
};


// Fonts the editor can be displayed with (View menu).
enum EditorFontType {
	kEditorFontMonospaced	= 0,
	kEditorFontSerif		= 1,
	kEditorFontSansSerif	= 2
};


#endif	// CONSTANTS_H
