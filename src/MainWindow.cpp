/*
 * Copyright 2026, BeMarkDown authors.
 * Distributed under the terms of the GNU General Public License v3.
 */


#include "MainWindow.h"

#include <Alert.h>
#include <Application.h>
#include <Beep.h>
#include <Bitmap.h>
#include <Button.h>
#include <Catalog.h>
#include <ControlLook.h>
#include <Directory.h>
#include <File.h>
#include <FilePanel.h>
#include <Font.h>
#include <GroupLayout.h>
#include <GroupView.h>
#include <IconUtils.h>
#include <LayoutBuilder.h>
#include <ListItem.h>
#include <ListView.h>
#include <Menu.h>
#include <PopUpMenu.h>
#include <MenuBar.h>
#include <MenuItem.h>
#include <Messenger.h>
#include <MessageRunner.h>
#include <NodeInfo.h>
#include <Path.h>
#include <Resources.h>
#include <Roster.h>
#include <ScrollView.h>
#include <SeparatorView.h>
#include <SpaceLayoutItem.h>
#include <StringView.h>
#include <String.h>
#include <ToolTip.h>

#include <algorithm>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "App.h"
#include "CodeLanguages.h"
#include "Constants.h"
#include "EditorFont.h"
#include "FindWindow.h"
#include "MarkdownPreview.h"
#include "MarkdownTextView.h"
#include "SafeSave.h"
#include "TableDialog.h"
#include "TextEncoding.h"
#include "TextSearch.h"


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "MainWindow"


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
	fOutlineList(NULL),
	fOutlineScroll(NULL),
	fShowOutlineItem(NULL),
	fOutlineRunner(NULL),
	fSavePanel(NULL),
	fHasRef(false),
	fQuitAfterSave(false),
	fLoadFailed(false),
	fSearchMode(kSearchPlainText),
	fMatchCase(false),
	fWrapAround(true),
	fSearchBackwards(false)
{
	fTextView = new MarkdownTextView("editor");
	// Rendered Markdown, on the right of the split view.
	fPreview = new MarkdownPreview("preview");
	fPreviewScroll = new BScrollView("previewScroll", fPreview,
		B_WILL_DRAW | B_FRAME_EVENTS, false, true, B_NO_BORDER);

	// Outline of the headings, on the left; hidden until asked for.
	fOutlineList = new BListView("outline");
	fOutlineList->SetSelectionMessage(new BMessage(kMsgOutlineSelected));
	fOutlineScroll = new BScrollView("outlineScroll", fOutlineList,
		B_WILL_DRAW | B_FRAME_EVENTS, false, true, B_NO_BORDER);
	fOutlineScroll->SetExplicitMinSize(BSize(be_plain_font->StringWidth(
		"MMMMMMMMMMMM"), B_SIZE_UNSET));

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
			.Add(fOutlineScroll, 0.35f)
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
	fOutlineScroll->Hide();

	_ApplySettings();

	if (ref != NULL)
		fLoadFailed = _Load(*ref) != B_OK;

	fTextView->MakeFocus(true);
}


MainWindow::~MainWindow()
{
	// The Find window belongs to this document.
	if (fFindWindow.IsValid())
		fFindWindow.SendMessage(B_QUIT_REQUESTED);
	delete fPreviewRunner;
	delete fOutlineRunner;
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
		case kMsgFormatIndent:
		case kMsgFormatOutdent:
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

		case kMsgCodeLanguageMenu:
		{
			BView* source = NULL;
			if (message->FindPointer("source", (void**)&source) == B_OK)
				_ShowCodeLanguages(source);
			break;
		}

		case kMsgInsertCodeBlock:
			fTextView->InsertCodeBlock(message->GetString("language", ""));
			fTextView->MakeFocus(true);
			break;

		case kMsgInsertTable:
			fTextView->InsertTable(message->GetInt32("columns", 3),
				message->GetInt32("rows", 2),
				B_TRANSLATE_COMMENT("Column %number%",
					"Header of a new table; %number% is the column number"));
			fTextView->MakeFocus(true);
			break;

		case kMsgTextChanged:
			_SchedulePreviewUpdate();
			_ScheduleOutlineUpdate();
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

		case kMsgUpdateOutline:
			_UpdateOutline();
			break;

		case kMsgOutlineSelected:
		{
			int32 index = fOutlineList->CurrentSelection();
			if (index >= 0 && index < (int32)fOutlineOffsets.size()) {
				int32 offset = fOutlineOffsets[index];
				fTextView->Select(offset, offset);
				fTextView->ScrollToSelection();
				fTextView->MakeFocus(true);
			}
			break;
		}

		case kMsgEditorScrolled:
			if (!fPreviewScroll->IsHidden(fPreviewScroll))
				fPreview->ScrollToFraction(fTextView->ScrollFraction());
			break;

		case kMsgSettingsChanged:
			_ApplySettings();
			break;

		case kMsgShowFind:
		case kMsgShowReplace:
			_ShowFind(message->what == kMsgShowReplace);
			break;

		case kMsgFindNext:
		case kMsgFindPrevious:
			if (fFindText.IsEmpty())
				_ShowFind(false);
			else
				_Search(kFindActionFind, message->what == kMsgFindPrevious);
			break;

		case kMsgFindSelection:
			_FindSelection();
			break;

		case kMsgFindAction:
			// From the Find window: remember the search, then do it.
			fFindText = message->GetString("find", "");
			fReplaceText = message->GetString("replace", "");
			fSearchMode = message->GetInt32("mode", kSearchPlainText);
			fMatchCase = message->GetBool("match case", false);
			fWrapAround = message->GetBool("wrap", true);
			fSearchBackwards = message->GetBool("backwards", false);
			_Search(message->GetInt32("action", kFindActionFind),
				fSearchBackwards);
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


void
MainWindow::_ScheduleOutlineUpdate()
{
	if (fOutlineScroll->IsHidden(fOutlineScroll))
		return;

	delete fOutlineRunner;
	BMessage message(kMsgUpdateOutline);
	fOutlineRunner = new BMessageRunner(BMessenger(this), &message, 300000, 1);
}


void
MainWindow::_ShowOutline(bool show)
{
	if (show == !fOutlineScroll->IsHidden(fOutlineScroll))
		return;

	if (show) {
		fOutlineScroll->Show();
		_UpdateOutline();
	} else
		fOutlineScroll->Hide();
	if (fShowOutlineItem != NULL)
		fShowOutlineItem->SetMarked(show);
}


// Lists the headings of the document ("# Title" up to "###### Title"),
// indented by level. Lines inside fenced code blocks are skipped, so a
// "# comment" in a shell script is not taken for a heading.
void
MainWindow::_UpdateOutline()
{
	std::vector<int32> offsets;
	std::vector<BString> titles;

	const char* text = fTextView->Text();
	int32 length = fTextView->TextLength();
	bool inFence = false;
	char fenceChar = 0;
	for (int32 lineStart = 0; lineStart < length;) {
		int32 lineEnd = lineStart;
		while (lineEnd < length && text[lineEnd] != '\n')
			lineEnd++;

		int32 i = lineStart;
		int32 spaces = 0;
		while (i < lineEnd && text[i] == ' ' && spaces < 4) {
			i++;
			spaces++;
		}

		if (spaces < 4 && i + 2 < lineEnd && (text[i] == '`' || text[i] == '~')
			&& text[i + 1] == text[i] && text[i + 2] == text[i]) {
			if (!inFence) {
				inFence = true;
				fenceChar = text[i];
			} else if (text[i] == fenceChar)
				inFence = false;
		} else if (!inFence && spaces < 4) {
			int32 level = 0;
			while (i + level < lineEnd && text[i + level] == '#' && level < 7)
				level++;
			int32 titleStart = i + level;
			if (level >= 1 && level <= 6 && (titleStart == lineEnd
					|| text[titleStart] == ' ' || text[titleStart] == '\t')) {
				BString title(text + titleStart, lineEnd - titleStart);
				title.Trim();
				// "## Title ##": the closing marks are not part of it.
				while (title.EndsWith("#"))
					title.Truncate(title.Length() - 1);
				title.Trim();
				if (!title.IsEmpty()) {
					BString item;
					item.Append(' ', (level - 1) * 4).Append(title);
					titles.push_back(item);
					offsets.push_back(lineStart);
				}
			}
		}
		lineStart = lineEnd + 1;
	}

	fOutlineOffsets = offsets;
	if (titles == fOutlineTitles)
		return;

	// The headings changed: fill the list again, keeping its scroll.
	fOutlineTitles = titles;
	float scroll = fOutlineList->Bounds().top;
	fOutlineList->SetSelectionMessage(NULL);
	for (int32 i = fOutlineList->CountItems() - 1; i >= 0; i--)
		delete fOutlineList->RemoveItem(i);
	for (size_t i = 0; i < titles.size(); i++)
		fOutlineList->AddItem(new BStringItem(titles[i].String()));
	fOutlineList->ScrollTo(0, scroll);
	fOutlineList->SetSelectionMessage(new BMessage(kMsgOutlineSelected));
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
	item = new BMenuItem(B_TRANSLATE("Preferences…"),
		new BMessage(kMsgShowPreferences), ',');
	item->SetTarget(be_app);
	menu->AddItem(item);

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
	// They go to the view that has the focus (the editor, or the preview
	// for copying). Don't target fTextView here: it is not in the window
	// yet, so the target would be invalid and Haiku would send the
	// messages to the window, which ignores them (issue #54).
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
	menu->SetTargetForItems(BMessenger(NULL, this));

	// Find and replace, with the usual Haiku shortcuts. These go to the
	// window, not to the text view.
	menu->AddSeparatorItem();
	menu->AddItem(new BMenuItem(B_TRANSLATE("Find…"),
		new BMessage(kMsgShowFind), 'F'));
	menu->AddItem(new BMenuItem(B_TRANSLATE("Find next"),
		new BMessage(kMsgFindNext), 'G'));
	menu->AddItem(new BMenuItem(B_TRANSLATE("Find previous"),
		new BMessage(kMsgFindPrevious), 'G', B_SHIFT_KEY));
	menu->AddItem(new BMenuItem(B_TRANSLATE("Find selection"),
		new BMessage(kMsgFindSelection), 'E'));
	menu->AddItem(new BMenuItem(B_TRANSLATE("Replace…"),
		new BMessage(kMsgShowReplace), 'R'));
	menuBar->AddItem(menu);

	menuBar->AddItem(_BuildFormatMenu());
	menuBar->AddItem(_BuildViewMenu());

	return menuBar;
}


BMenu*
MainWindow::_BuildFormatMenu()
{
	// Shortcuts use the Command key (Alt by default on Haiku).
	// Same order as the toolbar.
	BMenu* menu = new BMenu(B_TRANSLATE("Format"));
	menu->AddItem(new BMenuItem(B_TRANSLATE("Heading 1"),
		new BMessage(kMsgFormatHeading1), '1'));
	menu->AddItem(new BMenuItem(B_TRANSLATE("Heading 2"),
		new BMessage(kMsgFormatHeading2), '2'));
	menu->AddItem(new BMenuItem(B_TRANSLATE("Heading 3"),
		new BMessage(kMsgFormatHeading3), '3'));
	menu->AddSeparatorItem();
	menu->AddItem(new BMenuItem(B_TRANSLATE("Bold"),
		new BMessage(kMsgFormatBold), 'B'));
	menu->AddItem(new BMenuItem(B_TRANSLATE("Italic"),
		new BMessage(kMsgFormatItalic), 'I'));
	menu->AddItem(new BMenuItem(B_TRANSLATE("Strikethrough"),
		new BMessage(kMsgFormatStrikethrough), 'X', B_SHIFT_KEY));
	menu->AddSeparatorItem();
	menu->AddItem(new BMenuItem(B_TRANSLATE("Link"),
		new BMessage(kMsgFormatLink), 'K'));
	// Not Alt+Shift+Q: Haiku treats any Alt+Q as Quit, even with Shift,
	// before looking at the menus (issue #54). B as in "blockquote".
	menu->AddItem(new BMenuItem(B_TRANSLATE("Quote"),
		new BMessage(kMsgFormatQuote), 'B', B_SHIFT_KEY));
	menu->AddItem(new BMenuItem(B_TRANSLATE("Code"),
		new BMessage(kMsgFormatCode), 'C', B_SHIFT_KEY));
	menu->AddSeparatorItem();
	menu->AddItem(new BMenuItem(B_TRANSLATE("Decrease indent"),
		new BMessage(kMsgFormatOutdent), '['));
	menu->AddItem(new BMenuItem(B_TRANSLATE("Increase indent"),
		new BMessage(kMsgFormatIndent), ']'));
	menu->AddSeparatorItem();
	menu->AddItem(new BMenuItem(B_TRANSLATE("Bulleted list"),
		new BMessage(kMsgFormatBulletList), 'L', B_SHIFT_KEY));
	menu->AddItem(new BMenuItem(B_TRANSLATE("Numbered list"),
		new BMessage(kMsgFormatNumberedList), 'N', B_SHIFT_KEY));
	menu->AddSeparatorItem();
	menu->AddItem(new BMenuItem(B_TRANSLATE("Table…"),
		new BMessage(kMsgFormatTable), 'T', B_SHIFT_KEY));
	menu->AddItem(new BMenuItem(B_TRANSLATE("Horizontal rule"),
		new BMessage(kMsgFormatRule)));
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

	fShowOutlineItem = new BMenuItem(B_TRANSLATE("Show outline"),
		new BMessage(kMsgToggleOutline), 'O', B_SHIFT_KEY);
	fShowOutlineItem->SetTarget(be_app);
	menu->AddItem(fShowOutlineItem);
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
	_ShowOutline(settings.ShowOutline());
	if (fShowOutlineItem != NULL)
		fShowOutlineItem->SetMarked(settings.ShowOutline());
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


// A narrow flat button with a small arrow pointing down, placed next to a
// toolbar button to open a menu of choices for it.
class MenuArrowButton : public BButton {
public:
	MenuArrowButton(BMessage* message)
		:
		BButton("menu arrow", NULL, message)
	{
		SetFlat(true);
		SetFlags(Flags() & ~B_NAVIGABLE);
	}

	virtual void Draw(BRect updateRect)
	{
		BButton::Draw(updateRect);

		BRect bounds = Bounds();
		float size = ceilf(bounds.Width() * 0.6f);
		BRect arrow(0, 0, size, size);
		arrow.OffsetTo(floorf(bounds.left + (bounds.Width() - size) / 2),
			floorf(bounds.top + (bounds.Height() - size) / 2));
		rgb_color base = ui_color(B_PANEL_BACKGROUND_COLOR);
		be_control_look->DrawArrowShape(this, arrow, updateRect, base,
			BControlLook::B_DOWN_ARROW, 0, B_DARKEN_MAX_TINT);
	}
};


// A tooltip that is exactly as big as its text. Haiku's standard text
// tooltip (BTextToolTip) uses a BTextView, which can leave a lot of empty
// space after and around short texts like "New".
class LabelToolTip : public BToolTip {
public:
	LabelToolTip(const char* text)
	{
		fView = new LabelView(text);
	}

	virtual ~LabelToolTip()
	{
		delete fView;
	}

	virtual BView* View() const
	{
		return fView;
	}

private:
	class LabelView : public BStringView {
	public:
		LabelView(const char* text)
			:
			BStringView("tool tip text", text)
		{
		}

		virtual void AttachedToWindow()
		{
			BStringView::AttachedToWindow();
			AdoptParentColors();
		}
	};

	BStringView*	fView;
};


// The toolbar buttons show vector icons in the style of classic BeOS
// icons. The icons are drawn by artwork/make_toolbar_icons.py and stored in
// the application's resources. Each button has a tooltip.
BView*
MainWindow::_BuildToolBar()
{
	BGroupView* toolBar = new BGroupView("toolbar", B_HORIZONTAL, 0);
	BGroupLayout* layout = toolBar->GroupLayout();
	layout->SetInsets(B_USE_HALF_ITEM_INSETS, 2, B_USE_HALF_ITEM_INSETS, 2);

	_AddToolButton(layout, "new", kMsgNewDocument, B_TRANSLATE("New"),
		be_app);
	_AddToolButton(layout, "open", kMsgOpenDocument, B_TRANSLATE("Open"),
		be_app);
	_AddToolButton(layout, "save", kMsgSave, B_TRANSLATE("Save"));
	layout->AddView(new BSeparatorView(B_VERTICAL));

	_AddToolButton(layout, "heading1", kMsgFormatHeading1,
		B_TRANSLATE("Heading 1"));
	_AddToolButton(layout, "heading2", kMsgFormatHeading2,
		B_TRANSLATE("Heading 2"));
	_AddToolButton(layout, "heading3", kMsgFormatHeading3,
		B_TRANSLATE("Heading 3"));
	layout->AddView(new BSeparatorView(B_VERTICAL));

	_AddToolButton(layout, "bold", kMsgFormatBold, B_TRANSLATE("Bold"));
	_AddToolButton(layout, "italic", kMsgFormatItalic,
		B_TRANSLATE("Italic"));
	_AddToolButton(layout, "strikethrough", kMsgFormatStrikethrough,
		B_TRANSLATE("Strikethrough"));
	layout->AddView(new BSeparatorView(B_VERTICAL));
	_AddToolButton(layout, "link", kMsgFormatLink, B_TRANSLATE("Link"));
	_AddToolButton(layout, "quote", kMsgFormatQuote, B_TRANSLATE("Quote"));
	_AddToolButton(layout, "code", kMsgFormatCode, B_TRANSLATE("Code"));
	_AddMenuArrow(layout, kMsgCodeLanguageMenu,
		B_TRANSLATE("Code block in a language"));
	layout->AddView(new BSeparatorView(B_VERTICAL));

	_AddToolButton(layout, "outdent", kMsgFormatOutdent,
		B_TRANSLATE("Decrease indent"));
	_AddToolButton(layout, "indent", kMsgFormatIndent,
		B_TRANSLATE("Increase indent"));
	layout->AddView(new BSeparatorView(B_VERTICAL));

	_AddToolButton(layout, "bullets", kMsgFormatBulletList,
		B_TRANSLATE("Bulleted list"));
	_AddToolButton(layout, "numbers", kMsgFormatNumberedList,
		B_TRANSLATE("Numbered list"));
	layout->AddView(new BSeparatorView(B_VERTICAL));

	_AddToolButton(layout, "table", kMsgFormatTable, B_TRANSLATE("Table"));
	_AddToolButton(layout, "rule", kMsgFormatRule,
		B_TRANSLATE("Horizontal rule"));

	layout->AddItem(BSpaceLayoutItem::CreateGlue());
	return toolBar;
}


// Adds a flat button showing the vector icon named "toolbar:<iconName>"
// from the resources. The icon grows with the system font size (24 pixels
// at the default 12 point font). If the icon can't be loaded, the button
// shows its tooltip text instead, so it is still usable.
void
MainWindow::_AddToolButton(BGroupLayout* layout, const char* iconName,
	uint32 command, const char* toolTip, BHandler* target)
{
	BButton* button = new BButton(iconName, NULL, new BMessage(command));
	button->SetFlat(true);
	button->SetFlags(button->Flags() & ~B_NAVIGABLE);
	LabelToolTip* tip = new LabelToolTip(toolTip);
	button->SetToolTip(tip);
	tip->ReleaseReference();
	if (target != NULL)
		button->SetTarget(target);

	int32 size = std::max((int32)16,
		(int32)roundf(24.0f * be_plain_font->Size() / 12.0f));

	BString resourceName("toolbar:");
	resourceName << iconName;
	size_t dataSize = 0;
	const void* data = NULL;
	BResources* resources = be_app->AppResources();
	if (resources != NULL) {
		data = resources->LoadResource(B_VECTOR_ICON_TYPE,
			resourceName.String(), &dataSize);
	}

	BBitmap icon(BRect(0, 0, size - 1, size - 1), 0, B_RGBA32);
	if (data != NULL && icon.InitCheck() == B_OK
		&& BIconUtils::GetVectorIcon((const uint8*)data, dataSize, &icon)
			== B_OK) {
		// SetIcon() keeps its own copy of the bitmap.
		button->SetIcon(&icon);
		float spacing = ceilf(be_control_look->DefaultLabelSpacing() * 0.75f);
		button->SetExplicitSize(BSize(size + 2 * spacing,
			size + 2 * spacing));
	} else
		button->SetLabel(toolTip);

	layout->AddView(button);
}


// Adds a narrow arrow button, as tall as the toolbar buttons, that opens a
// menu for the button before it.
void
MainWindow::_AddMenuArrow(BGroupLayout* layout, uint32 command,
	const char* toolTip)
{
	MenuArrowButton* button = new MenuArrowButton(new BMessage(command));
	LabelToolTip* tip = new LabelToolTip(toolTip);
	button->SetToolTip(tip);
	tip->ReleaseReference();

	int32 size = std::max((int32)16,
		(int32)roundf(24.0f * be_plain_font->Size() / 12.0f));
	float spacing = ceilf(be_control_look->DefaultLabelSpacing() * 0.75f);
	button->SetExplicitSize(BSize(ceilf(size / 2.0f) + spacing,
		size + 2 * spacing));
	layout->AddView(button);
}


// Shows the languages that have syntax highlighting under the arrow button.
// Choosing one sends kMsgInsertCodeBlock with its name.
void
MainWindow::_ShowCodeLanguages(BView* source)
{
	BPopUpMenu* menu = new BPopUpMenu("code languages", false, false);
	std::vector<const CodeLanguage*> list = code_languages();
	for (size_t i = 0; i < list.size(); i++) {
		const CodeLanguage* language = list[i];
		BMessage* message = new BMessage(kMsgInsertCodeBlock);
		message->AddString("language", language->aliases.empty()
			? language->name.c_str() : language->aliases[0].c_str());
		menu->AddItem(new BMenuItem(language->name.c_str(), message));
	}
	if (list.empty()) {
		BMenuItem* item = new BMenuItem(
			B_TRANSLATE("No languages found"), NULL);
		item->SetEnabled(false);
		menu->AddItem(item);
	}
	menu->SetTargetForItems(this);
	menu->SetAsyncAutoDestruct(true);

	BPoint where = source->Bounds().LeftBottom() + BPoint(0, 1);
	source->ConvertToScreen(&where);
	menu->Go(where, true, true, true);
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
		// Text in an older encoding never has null bytes; a file that is
		// not UTF-8 and has them is a program, an image or other binary
		// data, which no conversion turns into readable text.
		if (memchr(buffer, '\0', bytesRead) != NULL) {
			free(buffer);
			BString text(B_TRANSLATE("\"%name%\" doesn't look like a text "
				"file, so it was not opened."));
			text.ReplaceFirst("%name%", ref.name);
			BAlert* alert = new BAlert(kAppName, text.String(),
				B_TRANSLATE("OK"), NULL, NULL, B_WIDTH_AS_USUAL,
				B_STOP_ALERT);
			alert->SetShortcut(0, B_ESCAPE);
			alert->Go();
			return B_BAD_DATA;
		}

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

	// Images with relative paths are found next to the document.
	BPath directory;
	if (fHasRef) {
		BPath path(&fRef);
		if (path.InitCheck() == B_OK)
			path.GetParent(&directory);
	}
	fPreview->SetBaseDirectory(directory.InitCheck() == B_OK
		? directory.Path() : "");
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


// Opens the Find window of this document, or brings it to the front. In
// plain text mode, selected text (one line) becomes the text to find.
void
MainWindow::_ShowFind(bool focusReplace)
{
	int32 start, end;
	fTextView->GetSelection(&start, &end);
	BString selection;
	if (fSearchMode == kSearchPlainText && end > start && end - start < 1000)
		selection.SetTo(fTextView->Text() + start, end - start);
	if (selection.FindFirst('\n') >= 0)
		selection = "";
	if (!selection.IsEmpty())
		fFindText = selection;

	if (fFindWindow.IsValid()) {
		BMessage message(kMsgFindActivate);
		message.AddBool("focus replace", focusReplace);
		if (!selection.IsEmpty())
			message.AddString("find", selection);
		fFindWindow.SendMessage(&message);
		return;
	}

	BMessage search;
	search.AddString("find", fFindText);
	search.AddString("replace", fReplaceText);
	search.AddInt32("mode", fSearchMode);
	search.AddBool("match case", fMatchCase);
	search.AddBool("wrap", fWrapAround);
	search.AddBool("backwards", fSearchBackwards);

	FindWindow* window = new FindWindow(this, search, focusReplace);
	fFindWindow = BMessenger(window);
	window->Show();
}


// Searches for the selected text, without opening the Find window.
void
MainWindow::_FindSelection()
{
	int32 start, end;
	fTextView->GetSelection(&start, &end);
	if (end <= start) {
		beep();
		return;
	}

	BString selection(fTextView->Text() + start, end - start);
	if (fSearchMode == kSearchRegex)
		fFindText = TextSearch::EscapeRegex(selection.String()).c_str();
	else
		fFindText = selection;

	if (fFindWindow.IsValid()) {
		BMessage message(kMsgFindActivate);
		message.AddString("find", fFindText);
		message.AddBool("activate", false);
		fFindWindow.SendMessage(&message);
	}
	_Search(kFindActionFind, false);
}


// Finds the next match (or the previous one, backwards) and selects it.
// Replace first replaces the selection, if it is a match. Replace all
// changes the whole document in one step, so one Undo brings it back.
void
MainWindow::_Search(int32 action, bool backwards)
{
	TextSearch search;
	if (search.SetTo(fFindText.String(), fSearchMode, fMatchCase)
			== TextSearch::kInvalidPattern) {
		_SearchStatus(B_TRANSLATE("The regular expression is not valid."));
		return;
	}

	const char* text = fTextView->Text();
	int32 length = fTextView->TextLength();
	int32 selectionStart, selectionEnd;
	fTextView->GetSelection(&selectionStart, &selectionEnd);

	if (action == kFindActionReplaceAll) {
		std::string result;
		int32 first, last, count;
		TextSearch::Status status = search.ReplaceAll(text, length,
			fReplaceText.String(), result, first, last, count);
		if (status == TextSearch::kTooComplex) {
			_SearchStatus(B_TRANSLATE("The search is too complex."));
			return;
		}
		if (status != TextSearch::kOK) {
			_SearchStatus(B_TRANSLATE("Not found."));
			return;
		}

		fTextView->ReplaceRange(first, last,
			BString(result.data(), result.length()));
		BString done;
		if (count == 1)
			done = B_TRANSLATE("Replaced 1 occurrence.");
		else {
			done = B_TRANSLATE("Replaced %count% occurrences.");
			BString number;
			number << count;
			done.ReplaceFirst("%count%", number);
		}
		_SearchStatus(done.String());
		return;
	}

	int32 from = backwards ? selectionStart : selectionEnd;
	if (action == kFindActionReplace) {
		std::string replaced;
		if (search.MatchesAt(text, length, selectionStart, selectionEnd,
				fReplaceText.String(), replaced)) {
			fTextView->ReplaceRange(selectionStart, selectionEnd,
				BString(replaced.data(), replaced.length()));
			text = fTextView->Text();
			length = fTextView->TextLength();
			from = backwards
				? selectionStart : selectionStart + (int32)replaced.length();
		}
	}

	int32 start, end;
	TextSearch::Status status = search.Find(text, length, from, backwards,
		fWrapAround, start, end);
	if (status == TextSearch::kOK) {
		fTextView->Select(start, end);
		fTextView->ScrollToSelection();
		_SearchStatus("");
	} else if (status == TextSearch::kTooComplex)
		_SearchStatus(B_TRANSLATE("The search is too complex."));
	else
		_SearchStatus(B_TRANSLATE("Not found."));
}


// Shows the result in the Find window, or beeps when it is closed.
void
MainWindow::_SearchStatus(const char* text)
{
	if (fFindWindow.IsValid()) {
		BMessage message(kMsgFindStatus);
		message.AddString("text", text);
		fFindWindow.SendMessage(&message);
	} else if (text[0] != '\0')
		beep();
}
