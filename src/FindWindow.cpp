/*
 * Copyright 2026, BeMarkDown authors.
 * Distributed under the terms of the GNU General Public License v3.
 */


#include "FindWindow.h"

#include <algorithm>

#include <Button.h>
#include <Catalog.h>
#include <CheckBox.h>
#include <LayoutBuilder.h>
#include <MenuField.h>
#include <MenuItem.h>
#include <PopUpMenu.h>
#include <StringView.h>
#include <TextControl.h>

#include "TextSearch.h"


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "FindWindow"


// Messages used only inside the Find window.
enum {
	kMsgFindButton		= 'fdbt',	// "action": which button
	kMsgFindModified	= 'fdmd'	// the Find text changed
};


FindWindow::FindWindow(BWindow* document, const BMessage& search,
	bool focusReplace)
	:
	BWindow(BRect(0, 0, 100, 100), B_TRANSLATE("Find and replace"),
		B_FLOATING_WINDOW_LOOK, B_FLOATING_SUBSET_WINDOW_FEEL,
		B_NOT_ZOOMABLE | B_NOT_MINIMIZABLE | B_NOT_V_RESIZABLE
			| B_ASYNCHRONOUS_CONTROLS | B_AUTO_UPDATE_SIZE_LIMITS
			| B_CLOSE_ON_ESCAPE),
	fDocument(document)
{
	fFindText = new BTextControl("find", B_TRANSLATE("Find:"),
		search.GetString("find", ""), NULL);
	fFindText->SetModificationMessage(new BMessage(kMsgFindModified));
	fReplaceText = new BTextControl("replace", B_TRANSLATE("Replace with:"),
		search.GetString("replace", ""), NULL);

	// The order of the items follows the SearchMode values.
	BPopUpMenu* modeMenu = new BPopUpMenu("mode");
	modeMenu->AddItem(new BMenuItem(B_TRANSLATE("Plain text"), NULL));
	modeMenu->AddItem(new BMenuItem(B_TRANSLATE("Wildcards (* and ?)"),
		NULL));
	modeMenu->AddItem(new BMenuItem(B_TRANSLATE("Regular expression"),
		NULL));
	BMenuItem* marked = modeMenu->ItemAt(
		search.GetInt32("mode", kSearchPlainText));
	if (marked == NULL)
		marked = modeMenu->ItemAt(0);
	marked->SetMarked(true);
	fModeField = new BMenuField("mode", B_TRANSLATE("Search as:"), modeMenu);

	fMatchCase = new BCheckBox("match case", B_TRANSLATE("Match case"), NULL);
	fMatchCase->SetValue(search.GetBool("match case", false)
		? B_CONTROL_ON : B_CONTROL_OFF);
	fWrap = new BCheckBox("wrap", B_TRANSLATE("Wrap around"), NULL);
	fWrap->SetValue(search.GetBool("wrap", true)
		? B_CONTROL_ON : B_CONTROL_OFF);
	fBackwards = new BCheckBox("backwards", B_TRANSLATE("Search backwards"),
		NULL);
	fBackwards->SetValue(search.GetBool("backwards", false)
		? B_CONTROL_ON : B_CONTROL_OFF);

	// Results like "Not found." appear here. It must not make the window
	// wider when the text is long.
	fStatus = new BStringView("status", "");
	fStatus->SetExplicitMinSize(BSize(10, B_SIZE_UNSET));

	BMessage* message = new BMessage(kMsgFindButton);
	message->AddInt32("action", kFindActionReplaceAll);
	fReplaceAllButton = new BButton("replace all",
		B_TRANSLATE("Replace all"), message);
	message = new BMessage(kMsgFindButton);
	message->AddInt32("action", kFindActionReplace);
	fReplaceButton = new BButton("replace", B_TRANSLATE("Replace"), message);
	message = new BMessage(kMsgFindButton);
	message->AddInt32("action", kFindActionFind);
	fFindButton = new BButton("find", B_TRANSLATE("Find"), message);

	BLayoutBuilder::Group<>(this, B_VERTICAL)
		.SetInsets(B_USE_WINDOW_SPACING)
		.AddGrid(B_USE_DEFAULT_SPACING, B_USE_SMALL_SPACING)
			.AddTextControl(fFindText, 0, 0)
			.AddTextControl(fReplaceText, 0, 1)
			.AddMenuField(fModeField, 0, 2)
			.Add(fMatchCase, 1, 3)
			.Add(fWrap, 1, 4)
			.Add(fBackwards, 1, 5)
		.End()
		.Add(fStatus)
		.AddGroup(B_HORIZONTAL)
			.AddGlue()
			.Add(fReplaceAllButton)
			.Add(fReplaceButton)
			.Add(fFindButton)
		.End();

	SetDefaultButton(fFindButton);
	_UpdateButtons();

	AddToSubset(document);

	// Near the top right corner of the document, wide enough to type.
	ResizeToPreferred();
	float width = std::max(Bounds().Width(),
		be_plain_font->StringWidth("M") * 34);
	ResizeTo(width, Bounds().Height());
	BRect frame = document->Frame();
	MoveTo(frame.right - width - 20, frame.top + 60);
	MoveOnScreen(B_MOVE_IF_PARTIALLY_OFFSCREEN);

	_Focus(focusReplace);
}


void
FindWindow::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgFindButton:
			_Send(message->GetInt32("action", kFindActionFind));
			break;

		case kMsgFindModified:
			_UpdateButtons();
			fStatus->SetText("");
			break;

		case kMsgFindStatus:
			fStatus->SetText(message->GetString("text", ""));
			break;

		case kMsgFindActivate:
		{
			const char* find;
			if (message->FindString("find", &find) == B_OK) {
				fFindText->SetText(find);
				_UpdateButtons();
			}
			fStatus->SetText("");
			if (message->GetBool("activate", true)) {
				Activate();
				_Focus(message->GetBool("focus replace", false));
			}
			break;
		}

		default:
			BWindow::MessageReceived(message);
			break;
	}
}


// Sends the whole search to the document window, which does the work and
// answers with kMsgFindStatus.
void
FindWindow::_Send(int32 action)
{
	if (fFindText->Text()[0] == '\0')
		return;

	int32 mode = fModeField->Menu()->FindMarkedIndex();
	BMessage message(kMsgFindAction);
	message.AddInt32("action", action);
	message.AddString("find", fFindText->Text());
	message.AddString("replace", fReplaceText->Text());
	message.AddInt32("mode", mode < 0 ? kSearchPlainText : mode);
	message.AddBool("match case", fMatchCase->Value() == B_CONTROL_ON);
	message.AddBool("wrap", fWrap->Value() == B_CONTROL_ON);
	message.AddBool("backwards", fBackwards->Value() == B_CONTROL_ON);

	fStatus->SetText("");
	fDocument.SendMessage(&message);
}


// Nothing to search for without text in the Find field.
void
FindWindow::_UpdateButtons()
{
	bool enabled = fFindText->Text()[0] != '\0';
	fFindButton->SetEnabled(enabled);
	fReplaceButton->SetEnabled(enabled);
	fReplaceAllButton->SetEnabled(enabled);
}


void
FindWindow::_Focus(bool replace)
{
	BTextControl* control = replace ? fReplaceText : fFindText;
	control->MakeFocus(true);
	control->TextView()->SelectAll();
}
