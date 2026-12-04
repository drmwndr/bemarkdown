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
	kMsgSetLanguage		= 'stlg'
};


#endif	// CONSTANTS_H
