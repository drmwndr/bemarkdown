/*
 * Copyright 2026, BeMarkDown authors.
 * Distributed under the terms of the GNU General Public License v3.
 */


#include "MainWindow.h"

#include <Alert.h>
#include <Application.h>
#include <Catalog.h>
#include <Directory.h>
#include <File.h>
#include <FilePanel.h>
#include <LayoutBuilder.h>
#include <Menu.h>
#include <MenuBar.h>
#include <MenuItem.h>
#include <NodeInfo.h>
#include <Roster.h>
#include <ScrollView.h>
#include <String.h>

#include <stdlib.h>
#include <string.h>

#include "App.h"
#include "Constants.h"
#include "MarkdownTextView.h"


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "MainWindow"


// Languages offered in the Language menu. Each language is shown in its own
// name, so people can find theirs even when the interface is in another one.
// To add a language: add a line here and a locales/<code>.catkeys file.
struct LanguageEntry {
	const char*	code;
	const char*	name;
};

static const LanguageEntry kLanguages[] = {
	{ "en",		"English" },
	{ "es",		"Español" },
	{ "fr",		"Français" },
	{ "pt_BR",	"Português (Brasil)" },
};


MainWindow::MainWindow(BRect frame, const entry_ref* ref)
	:
	BWindow(frame, B_TRANSLATE("Untitled"), B_DOCUMENT_WINDOW,
		B_ASYNCHRONOUS_CONTROLS | B_AUTO_UPDATE_SIZE_LIMITS),
	fSavePanel(NULL),
	fHasRef(false),
	fQuitAfterSave(false)
{
	fTextView = new MarkdownTextView("editor");
	BScrollView* scrollView = new BScrollView("scroll", fTextView,
		B_WILL_DRAW | B_FRAME_EVENTS, false, true, B_NO_BORDER);

	BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
		.Add(_BuildMenuBar())
		.Add(scrollView);

	if (ref != NULL)
		_Load(*ref);

	fTextView->MakeFocus(true);
}


MainWindow::~MainWindow()
{
	delete fSavePanel;
}


void
MainWindow::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgSave:
			_Save();
			break;

		case kMsgSaveAs:
			_SaveAs();
			break;

		case B_SAVE_REQUESTED:
		{
			// Sent by the save panel with the chosen folder and file name.
			entry_ref directoryRef;
			const char* name;
			if (message->FindRef("directory", &directoryRef) != B_OK
				|| message->FindString("name", &name) != B_OK)
				break;

			BDirectory directory(&directoryRef);
			BEntry entry(&directory, name);
			if (entry.GetRef(&fRef) != B_OK)
				break;

			fHasRef = true;
			if (_Save() == B_OK && fQuitAfterSave)
				PostMessage(B_QUIT_REQUESTED);
			break;
		}

		case B_CANCEL:
			// The save panel was closed without saving.
			fQuitAfterSave = false;
			break;

		default:
			BWindow::MessageReceived(message);
			break;
	}
}


bool
MainWindow::QuitRequested()
{
	if (fTextView->IsModified()) {
		BString text(B_TRANSLATE("Save changes to \"%name%\" before closing?"));
		text.ReplaceFirst("%name%", Title());

		BAlert* alert = new BAlert(kAppName, text.String(),
			B_TRANSLATE("Cancel"), B_TRANSLATE("Don't save"),
			B_TRANSLATE("Save"), B_WIDTH_AS_USUAL, B_OFFSET_SPACING,
			B_WARNING_ALERT);
		alert->SetShortcut(0, B_ESCAPE);

		switch (alert->Go()) {
			case 0:
				// Cancel: keep the window open.
				return false;

			case 1:
				// Don't save: close and lose the changes.
				break;

			case 2:
				if (!fHasRef) {
					// No file yet: ask where to save, then close.
					fQuitAfterSave = true;
					_SaveAs();
					return false;
				}
				if (_Save() != B_OK)
					return false;
				break;
		}
	}

	be_app->PostMessage(kMsgWindowClosed);
	return true;
}


BMenuBar*
MainWindow::_BuildMenuBar()
{
	BMenuBar* menuBar = new BMenuBar("menubar");

	// File
	BMenu* menu = new BMenu(B_TRANSLATE("File"));
	BMenuItem* item = new BMenuItem(B_TRANSLATE("New"),
		new BMessage(kMsgNewDocument), 'N');
	item->SetTarget(be_app);
	menu->AddItem(item);

	item = new BMenuItem(B_TRANSLATE("Open…"),
		new BMessage(kMsgOpenDocument), 'O');
	item->SetTarget(be_app);
	menu->AddItem(item);

	menu->AddSeparatorItem();
	menu->AddItem(new BMenuItem(B_TRANSLATE("Save"),
		new BMessage(kMsgSave), 'S'));
	menu->AddItem(new BMenuItem(B_TRANSLATE("Save as…"),
		new BMessage(kMsgSaveAs), 'S', B_SHIFT_KEY));

	menu->AddSeparatorItem();
	item = new BMenuItem(B_TRANSLATE("About BeMarkDown"),
		new BMessage(B_ABOUT_REQUESTED));
	item->SetTarget(be_app);
	menu->AddItem(item);

	menu->AddSeparatorItem();
	menu->AddItem(new BMenuItem(B_TRANSLATE("Close"),
		new BMessage(B_QUIT_REQUESTED), 'W'));

	item = new BMenuItem(B_TRANSLATE("Quit"),
		new BMessage(B_QUIT_REQUESTED), 'Q');
	item->SetTarget(be_app);
	menu->AddItem(item);
	menuBar->AddItem(menu);

	// Edit: BTextView already knows how to handle these standard messages.
	menu = new BMenu(B_TRANSLATE("Edit"));
	menu->AddItem(new BMenuItem(B_TRANSLATE("Undo"),
		new BMessage(B_UNDO), 'Z'));
	menu->AddSeparatorItem();
	menu->AddItem(new BMenuItem(B_TRANSLATE("Cut"),
		new BMessage(B_CUT), 'X'));
	menu->AddItem(new BMenuItem(B_TRANSLATE("Copy"),
		new BMessage(B_COPY), 'C'));
	menu->AddItem(new BMenuItem(B_TRANSLATE("Paste"),
		new BMessage(B_PASTE), 'V'));
	menu->AddSeparatorItem();
	menu->AddItem(new BMenuItem(B_TRANSLATE("Select all"),
		new BMessage(B_SELECT_ALL), 'A'));
	menu->SetTargetForItems(fTextView);
	menuBar->AddItem(menu);

	// Language
	menu = new BMenu(B_TRANSLATE("Language"));
	menu->SetRadioMode(true);

	const BString& current
		= static_cast<App*>(be_app)->AppSettings().Language();

	BMessage* message = new BMessage(kMsgSetLanguage);
	message->AddString("language", "");
	item = new BMenuItem(B_TRANSLATE("System language"), message);
	item->SetTarget(be_app);
	item->SetMarked(current.IsEmpty());
	menu->AddItem(item);
	menu->AddSeparatorItem();

	for (size_t i = 0; i < sizeof(kLanguages) / sizeof(kLanguages[0]); i++) {
		message = new BMessage(kMsgSetLanguage);
		message->AddString("language", kLanguages[i].code);
		item = new BMenuItem(kLanguages[i].name, message);
		item->SetTarget(be_app);
		item->SetMarked(current == kLanguages[i].code);
		menu->AddItem(item);
	}
	menuBar->AddItem(menu);

	return menuBar;
}


status_t
MainWindow::_Load(const entry_ref& ref)
{
	BFile file(&ref, B_READ_ONLY);
	status_t status = file.InitCheck();
	off_t size = 0;
	if (status == B_OK)
		status = file.GetSize(&size);
	if (status != B_OK) {
		_ShowError(B_TRANSLATE("Could not open the file."), status);
		return status;
	}

	char* buffer = (char*)malloc(size + 1);
	if (buffer == NULL) {
		_ShowError(B_TRANSLATE("Could not open the file."), B_NO_MEMORY);
		return B_NO_MEMORY;
	}

	ssize_t bytesRead = file.Read(buffer, size);
	if (bytesRead < 0) {
		free(buffer);
		_ShowError(B_TRANSLATE("Could not open the file."), bytesRead);
		return bytesRead;
	}

	fTextView->SetText(buffer, bytesRead);
	free(buffer);

	fRef = ref;
	fHasRef = true;
	fTextView->SetModified(false);
	_UpdateTitle();

	be_roster->AddToRecentDocuments(&fRef, kAppSignature);
	return B_OK;
}


status_t
MainWindow::_Save()
{
	if (!fHasRef) {
		_SaveAs();
		return B_OK;
	}

	BFile file(&fRef, B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
	status_t status = file.InitCheck();
	if (status == B_OK) {
		ssize_t written = file.Write(fTextView->Text(),
			fTextView->TextLength());
		if (written < 0)
			status = written;
		else if (written != fTextView->TextLength())
			status = B_IO_ERROR;
	}
	if (status != B_OK) {
		_ShowError(B_TRANSLATE("Could not save the file."), status);
		return status;
	}

	// Mark the file as Markdown, so Tracker shows the right icon and opens
	// it with BeMarkDown.
	BNodeInfo nodeInfo(&file);
	nodeInfo.SetType(kMarkdownMimeType);

	fTextView->SetModified(false);
	_UpdateTitle();

	be_roster->AddToRecentDocuments(&fRef, kAppSignature);
	return B_OK;
}


void
MainWindow::_SaveAs()
{
	if (fSavePanel == NULL) {
		BMessenger target(this);
		fSavePanel = new BFilePanel(B_SAVE_PANEL, &target);
	}

	BString name;
	if (fHasRef)
		name = fRef.name;
	else
		name.SetToFormat("%s.md", B_TRANSLATE("Untitled"));
	fSavePanel->SetSaveText(name.String());
	fSavePanel->Show();
}


void
MainWindow::_UpdateTitle()
{
	if (fHasRef)
		SetTitle(fRef.name);
	else
		SetTitle(B_TRANSLATE("Untitled"));
}


void
MainWindow::_ShowError(const char* text, status_t error)
{
	BString message(text);
	message << "\n\n" << strerror(error);

	BAlert* alert = new BAlert(kAppName, message.String(), B_TRANSLATE("OK"),
		NULL, NULL, B_WIDTH_AS_USUAL, B_STOP_ALERT);
	alert->SetShortcut(0, B_ESCAPE);
	alert->Go(NULL);
}
