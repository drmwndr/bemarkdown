/*
 * Copyright 2026, BeMarkDown authors.
 * Distributed under the terms of the GNU General Public License v3.
 */


#include "MainWindow.h"

#include <Alert.h>
#include <Application.h>
#include <Button.h>
#include <Catalog.h>
#include <ControlLook.h>
#include <Directory.h>
#include <File.h>
#include <FilePanel.h>
#include <Font.h>
#include <GroupLayout.h>
#include <GroupView.h>
#include <LayoutBuilder.h>
#include <Menu.h>
#include <MenuBar.h>
#include <MenuItem.h>
#include <MessageRunner.h>
#include <NodeInfo.h>
#include <Path.h>
#include <Roster.h>
#include <ScrollView.h>
#include <SeparatorView.h>
#include <SpaceLayoutItem.h>
#include <StringView.h>
#include <String.h>

#include <algorithm>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "App.h"
#include "Constants.h"
#include "EditorFont.h"
#include "MarkdownPreview.h"
#include "MarkdownTextView.h"
#include "SafeSave.h"
#include "TableDialog.h"
#include "TextEncoding.h"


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
	fFontMenu(NULL),
	fShowFormattingItem(NULL),
	fHideMarkersItem(NULL),
	fShowPreviewItem(NULL),
	fLineBreaksItem(NULL),
	fPreviewRunner(NULL),
	fSavePanel(NULL),
	fHasRef(false),
	fQuitAfterSave(false)
{
	fTextView = new MarkdownTextView("editor");
	// Rendered Markdown, on the right of the split view.
	fPreview = new MarkdownPreview("preview");
	fPreviewScroll = new BScrollView("previewScroll", fPreview,
		B_WILL_DRAW | B_FRAME_EVENTS, false, true, B_NO_BORDER);

	// Status bar under the editor: cursor line and column.
	fStatusView = new BStringView("status", "");
	BFont statusFont(be_plain_font);
	statusFont.SetSize(ceilf(statusFont.Size() * 0.9f));
	fStatusView->SetFont(&statusFont);
	fCountView = new BStringView("count", "");
	fCountView->SetFont(&statusFont);
	fCountView->SetAlignment(B_ALIGN_RIGHT);

	BScrollView* scrollView = new BScrollView("scroll", fTextView,
		B_WILL_DRAW | B_FRAME_EVENTS, false, true, B_NO_BORDER);

	BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
		.Add(_BuildMenuBar())
		.Add(_BuildToolBar())
		.Add(new BSeparatorView(B_HORIZONTAL))
		.AddSplit(B_HORIZONTAL, 0, 1.0f)
			// The status bar belongs to the editor column only.
			.AddGroup(B_VERTICAL, 0, 1.0f)
				.Add(scrollView)
				.Add(new BSeparatorView(B_HORIZONTAL))
				.AddGroup(B_HORIZONTAL, 0)
					.SetInsets(B_USE_HALF_ITEM_INSETS, 2,
						B_USE_HALF_ITEM_INSETS, 2)
					.Add(fStatusView)
					.AddGlue()
					.Add(fCountView)
				.End()
			.End()
			.Add(fPreviewScroll, 1.0f)
		.End();

	_UpdateStatus();

	_ApplySettings();

	if (ref != NULL)
		_Load(*ref);

	fTextView->MakeFocus(true);
}


MainWindow::~MainWindow()
{
	delete fPreviewRunner;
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

		case kMsgFormatBold:
		case kMsgFormatItalic:
		case kMsgFormatStrikethrough:
		case kMsgFormatCode:
		case kMsgFormatHeading1:
		case kMsgFormatHeading2:
		case kMsgFormatHeading3:
		case kMsgFormatBulletList:
		case kMsgFormatNumberedList:
		case kMsgFormatQuote:
		case kMsgFormatLink:
		case kMsgFormatRule:
			fTextView->ApplyFormat(message->what);
			fTextView->MakeFocus(true);
			break;

		case kMsgFormatTable:
		{
			// The popup opens at the mouse, like a menu.
			BPoint where;
			uint32 buttons;
			fTextView->GetMouse(&where, &buttons, false);
			fTextView->ConvertToScreen(&where);
			(new TableDialog(this, where))->Show();
			break;
		}

		case kMsgInsertTable:
			fTextView->InsertTable(message->GetInt32("columns", 3),
				message->GetInt32("rows", 2),
				B_TRANSLATE_COMMENT("Column %number%",
					"Header of a new table; %number% is the column number"));
			fTextView->MakeFocus(true);
			break;

		case kMsgTextChanged:
			_SchedulePreviewUpdate();
			_UpdateStatus();
			break;

		case kMsgCaretMoved:
			_UpdateStatus();
			break;

		case kMsgUpdatePreview:
			if (!fPreviewScroll->IsHidden(fPreviewScroll)) {
				fPreview->Render(fTextView->Text(), fTextView->TextLength());
				fPreview->ScrollToFraction(fTextView->ScrollFraction());
			}
			break;

		case kMsgEditorScrolled:
			if (!fPreviewScroll->IsHidden(fPreviewScroll))
				fPreview->ScrollToFraction(fTextView->ScrollFraction());
			break;

		case kMsgSettingsChanged:
			_ApplySettings();
			break;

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


// Line and column of the cursor, counted from 1. Lines are the lines of
// the text, not the ones wrapped by the window width; the column counts
// characters, not bytes.
void
MainWindow::_UpdateStatus()
{
	int32 start, end;
	fTextView->GetSelection(&start, &end);
	int32 line, column;
	fTextView->GetLineAndColumn(end, line, column);

	BString status(B_TRANSLATE("Line %line%, column %column%"));
	BString number;
	number << line;
	status.ReplaceFirst("%line%", number);
	number = "";
	number << column;
	status.ReplaceFirst("%column%", number);

	if (status != fStatusView->Text())
		fStatusView->SetText(status);

	// Total characters of the document (not bytes), on the right.
	int32 characters = fTextView->CountCharacters();
	BString count(B_TRANSLATE("%count% characters"));
	number = "";
	number << characters;
	count.ReplaceFirst("%count%", number);
	if (count != fCountView->Text())
		fCountView->SetText(count);
}


// The preview is rendered again shortly after typing pauses.
void
MainWindow::_SchedulePreviewUpdate()
{
	if (fPreviewScroll->IsHidden(fPreviewScroll))
		return;

	// Large documents take longer to render, so they wait for a longer
	// pause: 0.15 s, plus 0.2 s for each megabyte.
	bigtime_t delay = 150000 + fTextView->TextLength() / 5;

	delete fPreviewRunner;
	BMessage message(kMsgUpdatePreview);
	fPreviewRunner = new BMessageRunner(BMessenger(this), &message, delay, 1);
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

	menuBar->AddItem(_BuildFormatMenu());
	menuBar->AddItem(_BuildViewMenu());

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


BMenu*
MainWindow::_BuildFormatMenu()
{
	// Shortcuts use the Command key (Alt by default on Haiku).
	BMenu* menu = new BMenu(B_TRANSLATE("Format"));
	menu->AddItem(new BMenuItem(B_TRANSLATE("Bold"),
		new BMessage(kMsgFormatBold), 'B'));
	menu->AddItem(new BMenuItem(B_TRANSLATE("Italic"),
		new BMessage(kMsgFormatItalic), 'I'));
	menu->AddItem(new BMenuItem(B_TRANSLATE("Strikethrough"),
		new BMessage(kMsgFormatStrikethrough), 'X', B_SHIFT_KEY));
	menu->AddItem(new BMenuItem(B_TRANSLATE("Code"),
		new BMessage(kMsgFormatCode), 'C', B_SHIFT_KEY));
	menu->AddSeparatorItem();
	menu->AddItem(new BMenuItem(B_TRANSLATE("Heading 1"),
		new BMessage(kMsgFormatHeading1), '1'));
	menu->AddItem(new BMenuItem(B_TRANSLATE("Heading 2"),
		new BMessage(kMsgFormatHeading2), '2'));
	menu->AddItem(new BMenuItem(B_TRANSLATE("Heading 3"),
		new BMessage(kMsgFormatHeading3), '3'));
	menu->AddSeparatorItem();
	menu->AddItem(new BMenuItem(B_TRANSLATE("Bulleted list"),
		new BMessage(kMsgFormatBulletList), 'L', B_SHIFT_KEY));
	menu->AddItem(new BMenuItem(B_TRANSLATE("Numbered list"),
		new BMessage(kMsgFormatNumberedList), 'N', B_SHIFT_KEY));
	menu->AddItem(new BMenuItem(B_TRANSLATE("Quote"),
		new BMessage(kMsgFormatQuote), 'Q', B_SHIFT_KEY));
	menu->AddSeparatorItem();
	menu->AddItem(new BMenuItem(B_TRANSLATE("Link"),
		new BMessage(kMsgFormatLink), 'K'));
	menu->AddItem(new BMenuItem(B_TRANSLATE("Horizontal rule"),
		new BMessage(kMsgFormatRule)));
	menu->AddItem(new BMenuItem(B_TRANSLATE("Table…"),
		new BMessage(kMsgFormatTable), 'T', B_SHIFT_KEY));
	return menu;
}


BMenu*
MainWindow::_BuildViewMenu()
{
	BMenu* menu = new BMenu(B_TRANSLATE("View"));

	fShowFormattingItem = new BMenuItem(B_TRANSLATE("Show formatting"),
		new BMessage(kMsgToggleFormatting), 'F', B_SHIFT_KEY);
	fShowFormattingItem->SetTarget(be_app);
	menu->AddItem(fShowFormattingItem);

	fHideMarkersItem = new BMenuItem(B_TRANSLATE("Hide Markdown symbols"),
		new BMessage(kMsgToggleHideMarkers), 'H', B_SHIFT_KEY);
	fHideMarkersItem->SetTarget(be_app);
	menu->AddItem(fHideMarkersItem);
	menu->AddSeparatorItem();

	fShowPreviewItem = new BMenuItem(B_TRANSLATE("Show preview"),
		new BMessage(kMsgTogglePreview), 'P', B_SHIFT_KEY);
	fShowPreviewItem->SetTarget(be_app);
	menu->AddItem(fShowPreviewItem);

	fLineBreaksItem = new BMenuItem(B_TRANSLATE("Keep line breaks in preview"),
		new BMessage(kMsgToggleLineBreaks));
	fLineBreaksItem->SetTarget(be_app);
	menu->AddItem(fLineBreaksItem);
	menu->AddSeparatorItem();

	// The font only changes how the text is displayed, never the file.
	fFontMenu = new BMenu(B_TRANSLATE("Font"));
	fFontMenu->SetRadioMode(true);

	const char* labels[] = {
		B_TRANSLATE("Monospaced"),
		B_TRANSLATE("Serif"),
		B_TRANSLATE("Sans serif")
	};
	const int32 fonts[] = {
		kEditorFontMonospaced,
		kEditorFontSerif,
		kEditorFontSansSerif
	};
	for (int32 i = 0; i < 3; i++) {
		BMessage* message = new BMessage(kMsgSetEditorFont);
		message->AddInt32("font", fonts[i]);
		BMenuItem* item = new BMenuItem(labels[i], message);
		item->SetTarget(be_app);
		fFontMenu->AddItem(item);
	}

	menu->AddItem(fFontMenu);
	return menu;
}


void
MainWindow::_ApplySettings()
{
	const Settings& settings = static_cast<App*>(be_app)->AppSettings();
	int32 type = settings.EditorFont();

	fTextView->SetEditorFont(editor_font(type));

	// The preview reads better in a proportional font: monospaced is only
	// used for code there.
	fPreview->SetBaseFont(editor_font(type == kEditorFontMonospaced
		? kEditorFontSansSerif : type));

	bool previewHidden = fPreviewScroll->IsHidden(fPreviewScroll);
	if (settings.ShowPreview() && previewHidden) {
		fPreviewScroll->Show();
		fPreview->Render(fTextView->Text(), fTextView->TextLength());
	} else if (!settings.ShowPreview() && !previewHidden)
		fPreviewScroll->Hide();
	fPreview->SetKeepLineBreaks(settings.KeepLineBreaks());
	if (fShowPreviewItem != NULL)
		fShowPreviewItem->SetMarked(settings.ShowPreview());
	if (fLineBreaksItem != NULL) {
		fLineBreaksItem->SetMarked(settings.KeepLineBreaks());
		fLineBreaksItem->SetEnabled(settings.ShowPreview());
	}
	fTextView->SetHideMarkers(settings.HideMarkers());
	fTextView->SetShowFormatting(settings.ShowFormatting());

	BMenuItem* item = fFontMenu != NULL ? fFontMenu->ItemAt(type) : NULL;
	if (item != NULL)
		item->SetMarked(true);
	if (fShowFormattingItem != NULL)
		fShowFormattingItem->SetMarked(settings.ShowFormatting());
	if (fHideMarkersItem != NULL) {
		// Only meaningful while the formatting is shown.
		fHideMarkersItem->SetMarked(settings.HideMarkers());
		fHideMarkersItem->SetEnabled(settings.ShowFormatting());
	}
}


// The toolbar uses short text labels drawn with the style they apply, in
// the spirit of the BeOS editors. Each button has a tooltip.
BView*
MainWindow::_BuildToolBar()
{
	BGroupView* toolBar = new BGroupView("toolbar", B_HORIZONTAL, 0);
	BGroupLayout* layout = toolBar->GroupLayout();
	layout->SetInsets(B_USE_HALF_ITEM_INSETS, 2, B_USE_HALF_ITEM_INSETS, 2);

	_AddToolButton(layout, "H1", kMsgFormatHeading1,
		B_TRANSLATE("Heading 1"), be_bold_font);
	_AddToolButton(layout, "H2", kMsgFormatHeading2,
		B_TRANSLATE("Heading 2"), be_bold_font);
	_AddToolButton(layout, "H3", kMsgFormatHeading3,
		B_TRANSLATE("Heading 3"), be_bold_font);
	layout->AddView(new BSeparatorView(B_VERTICAL));

	BFont italic(be_plain_font);
	italic.SetFace(B_ITALIC_FACE);
	BFont strikeout(be_plain_font);
	strikeout.SetFace(B_STRIKEOUT_FACE);

	_AddToolButton(layout, "B", kMsgFormatBold, B_TRANSLATE("Bold"),
		be_bold_font);
	_AddToolButton(layout, "I", kMsgFormatItalic, B_TRANSLATE("Italic"),
		&italic);
	_AddToolButton(layout, "S", kMsgFormatStrikethrough,
		B_TRANSLATE("Strikethrough"), &strikeout);
	_AddToolButton(layout, "</>", kMsgFormatCode, B_TRANSLATE("Code"),
		be_fixed_font);
	layout->AddView(new BSeparatorView(B_VERTICAL));

	_AddToolButton(layout, "•", kMsgFormatBulletList,
		B_TRANSLATE("Bulleted list"));
	_AddToolButton(layout, "1.", kMsgFormatNumberedList,
		B_TRANSLATE("Numbered list"));
	_AddToolButton(layout, "“", kMsgFormatQuote, B_TRANSLATE("Quote"));
	layout->AddView(new BSeparatorView(B_VERTICAL));

	_AddToolButton(layout, B_TRANSLATE("Link"), kMsgFormatLink,
		B_TRANSLATE("Link"));
	_AddToolButton(layout, "—", kMsgFormatRule,
		B_TRANSLATE("Horizontal rule"));
	_AddToolButton(layout, B_TRANSLATE("Table"), kMsgFormatTable,
		B_TRANSLATE("Table"));

	layout->AddItem(BSpaceLayoutItem::CreateGlue());
	return toolBar;
}


void
MainWindow::_AddToolButton(BGroupLayout* layout, const char* label,
	uint32 command, const char* toolTip, const BFont* font)
{
	BButton* button = new BButton(label, new BMessage(command));
	button->SetFlat(true);
	button->SetFlags(button->Flags() & ~B_NAVIGABLE);
	button->SetToolTip(toolTip);

	BFont buttonFont(font != NULL ? font : be_plain_font);
	button->SetFont(&buttonFont);

	// BButton is wide by default; toolbar buttons fit their label.
	font_height height;
	buttonFont.GetHeight(&height);
	float minWidth = ceilf((height.ascent + height.descent) * 1.8f);
	float width = ceilf(buttonFont.StringWidth(label))
		+ 2 * be_control_look->DefaultLabelSpacing();
	button->SetExplicitSize(BSize(std::max(width, minWidth), B_SIZE_UNSET));

	layout->AddView(button);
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

	if (!_ConfirmFileSize(ref, size))
		return B_CANCELED;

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

	// The editor works in UTF-8. Text in another encoding, broken bytes
	// and null characters are fixed first, with the user's consent when
	// the text changes visibly.
	bool hasNull = false;
	bool changed = false;
	std::string fixed;
	if (!is_valid_utf8(buffer, bytesRead, hasNull)) {
		int32 choice = _AskEncoding(ref);
		if (choice == 0) {
			free(buffer);
			return B_CANCELED;
		}
		fixed = choice == 2 ? windows1252_to_utf8(buffer, bytesRead)
			: sanitize_utf8(buffer, bytesRead);
		changed = true;
	} else if (hasNull) {
		fixed = sanitize_utf8(buffer, bytesRead);
		changed = true;
	}

	if (changed)
		fTextView->SetText(fixed.data(), fixed.size());
	else
		fTextView->SetText(buffer, bytesRead);
	free(buffer);

	fRef = ref;
	fHasRef = true;
	// A fixed text differs from the file: saving writes it in UTF-8.
	fTextView->SetModified(changed);
	_UpdateTitle();

	be_roster->AddToRecentDocuments(&fRef, kAppSignature);
	return B_OK;
}


// Refuses files too large for the editor, and asks before opening large
// ones. Returns whether the file should be opened.
bool
MainWindow::_ConfirmFileSize(const entry_ref& ref, off_t size)
{
	if (size <= kLargeFileSize)
		return true;

	BString megabytes;
	megabytes.SetToFormat("%.1f", size / (1024.0 * 1024.0));

	if (size > kMaxFileSize) {
		BString text(B_TRANSLATE("\"%name%\" is too large to open "
			"(%size% MB). BeMarkDown opens files of up to %limit% MB."));
		BString limit;
		limit << (int32)(kMaxFileSize / (1024 * 1024));
		text.ReplaceFirst("%name%", ref.name);
		text.ReplaceFirst("%size%", megabytes);
		text.ReplaceFirst("%limit%", limit);

		BAlert* alert = new BAlert(kAppName, text.String(), B_TRANSLATE("OK"),
			NULL, NULL, B_WIDTH_AS_USUAL, B_STOP_ALERT);
		alert->SetShortcut(0, B_ESCAPE);
		alert->Go();
		return false;
	}

	BString text(B_TRANSLATE("\"%name%\" is a large file (%size% MB). "
		"Editing it may be slow.\n\nOpen it anyway?"));
	text.ReplaceFirst("%name%", ref.name);
	text.ReplaceFirst("%size%", megabytes);

	BAlert* alert = new BAlert(kAppName, text.String(), B_TRANSLATE("Cancel"),
		B_TRANSLATE("Open"), NULL, B_WIDTH_AS_USUAL, B_WARNING_ALERT);
	alert->SetShortcut(0, B_ESCAPE);
	return alert->Go() == 1;
}


// Asks what to do with a file that is not in UTF-8. Returns 0 to cancel,
// 1 to open it as it is and 2 to convert it from Windows-1252.
int32
MainWindow::_AskEncoding(const entry_ref& ref)
{
	BString text(B_TRANSLATE("\"%name%\" is not in UTF-8, the text encoding "
		"BeMarkDown uses. It was probably written in an older encoding.\n\n"
		"Convert it from Western (Windows-1252, Latin-1)? Accented letters "
		"are then shown correctly, and the file is saved in UTF-8.\n\n"
		"Opened as it is, the characters that can't be read are shown as "
		"�."));
	text.ReplaceFirst("%name%", ref.name);

	BAlert* alert = new BAlert(kAppName, text.String(), B_TRANSLATE("Cancel"),
		B_TRANSLATE("Open as it is"), B_TRANSLATE("Convert"),
		B_WIDTH_AS_USUAL, B_OFFSET_SPACING, B_WARNING_ALERT);
	alert->SetShortcut(0, B_ESCAPE);
	return alert->Go();
}


status_t
MainWindow::_Save()
{
	if (!fHasRef) {
		_SaveAs();
		return B_OK;
	}

	// The file is written safely: until the new text is completely on the
	// disk, the old file stays as it was. It is also marked as Markdown, so
	// Tracker shows the right icon and opens it with BeMarkDown.
	BPath path(&fRef);
	status_t status = path.InitCheck();
	if (status == B_OK) {
		status = save_file_safely(path.Path(), fTextView->Text(),
			fTextView->TextLength(), kMarkdownMimeType);
	}
	if (status != B_OK) {
		_ShowError(B_TRANSLATE("Could not save the file."), status);
		return status;
	}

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

	// Over this window, and always fully on screen.
	BWindow* panel = fSavePanel->Window();
	if (panel->Lock()) {
		panel->CenterIn(Frame());
		panel->MoveOnScreen(B_MOVE_IF_PARTIALLY_OFFSCREEN);
		panel->Unlock();
	}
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
