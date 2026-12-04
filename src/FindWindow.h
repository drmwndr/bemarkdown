/*
 * Copyright 2026, BeMarkDown authors.
 * Distributed under the terms of the GNU General Public License v3.
 */
#ifndef FIND_WINDOW_H
#define FIND_WINDOW_H


#include <Messenger.h>
#include <Window.h>


class BButton;
class BCheckBox;
class BMenuField;
class BStringView;
class BTextControl;


// Messages of Find and replace. The search itself is done by the document
// window (MainWindow), with TextSearch.
enum {
	kMsgShowFind		= 'shfd',	// Edit menu: Find…
	kMsgShowReplace		= 'shrp',	// Edit menu: Replace…
	kMsgFindNext		= 'fdnx',	// Edit menu: Find next
	kMsgFindPrevious	= 'fdpv',	// Edit menu: Find previous
	kMsgFindSelection	= 'fdsl',	// Edit menu: Find selection

	// Sent by the Find window to the document window, with "action" (one
	// of the kFindAction* values) and the search: "find", "replace",
	// "mode", "match case", "wrap", "backwards".
	kMsgFindAction		= 'fdac',
	// Reply with a short text to show at the bottom of the Find window.
	kMsgFindStatus		= 'fdst',
	// Sent to the Find window to show it again: "focus replace" (bool) and,
	// optionally, a new "find" text.
	kMsgFindActivate	= 'fdav'
};

enum {
	kFindActionFind			= 0,
	kFindActionReplace		= 1,
	kFindActionReplaceAll	= 2
};


// A small window with a normal tab that stays over its document, like the
// StyledEdit Find window. Closing it keeps the last search, so Find next
// still works.
class FindWindow : public BWindow {
public:
								FindWindow(BWindow* document,
									const BMessage& search,
									bool focusReplace);

	virtual	void				MessageReceived(BMessage* message);

private:
			void				_Send(int32 action);
			void				_UpdateButtons();
			void				_Focus(bool replace);

			BMessenger			fDocument;
			BTextControl*		fFindText;
			BTextControl*		fReplaceText;
			BMenuField*			fModeField;
			BCheckBox*			fMatchCase;
			BCheckBox*			fWrap;
			BCheckBox*			fBackwards;
			BStringView*		fStatus;
			BButton*			fFindButton;
			BButton*			fReplaceButton;
			BButton*			fReplaceAllButton;
};


#endif	// FIND_WINDOW_H
