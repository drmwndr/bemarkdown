/*
 * Copyright 2026, BeMarkDown authors.
 * Distributed under the terms of the GNU General Public License v3.
 */


#include "PreferencesWindow.h"

#include <Application.h>
#include <Box.h>
#include <Catalog.h>
#include <CheckBox.h>
#include <ControlLook.h>
#include <LayoutBuilder.h>
#include <MenuField.h>
#include <MenuItem.h>
#include <PopUpMenu.h>
#include <StringView.h>

#include "App.h"
#include "Constants.h"


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "PreferencesWindow"


// A check box that sends its message to the application, like the
// matching item of the View menu.
static BCheckBox*
app_check_box(const char* name, const char* label, uint32 command)
{
	BCheckBox* checkBox = new BCheckBox(name, label, new BMessage(command));
	checkBox->SetTarget(be_app);
	return checkBox;
}


PreferencesWindow::PreferencesWindow(BRect parentFrame)
	:
	BWindow(BRect(0, 0, 100, 100), B_TRANSLATE("Preferences"),
		B_TITLED_WINDOW, B_NOT_RESIZABLE | B_NOT_ZOOMABLE
			| B_ASYNCHRONOUS_CONTROLS | B_AUTO_UPDATE_SIZE_LIMITS
			| B_CLOSE_ON_ESCAPE)
{
	// Language: the system one, or one with a translation (kLanguages).
	fLanguageMenu = new BPopUpMenu("language");
	BMessage* message = new BMessage(kMsgSetLanguage);
	message->AddString("language", "");
	fLanguageMenu->AddItem(new BMenuItem(B_TRANSLATE("System language"),
		message));
	fLanguageMenu->AddSeparatorItem();
	for (size_t i = 0; i < sizeof(kLanguages) / sizeof(kLanguages[0]); i++) {
		message = new BMessage(kMsgSetLanguage);
		message->AddString("language", kLanguages[i].code);
		fLanguageMenu->AddItem(new BMenuItem(kLanguages[i].name, message));
	}
	fLanguageMenu->SetTargetForItems(be_app);
	BMenuField* languageField = new BMenuField("language",
		B_TRANSLATE("Language:"), fLanguageMenu);

	// How the editor opens: the same options as the View menu.
	fShowFormatting = app_check_box("formatting",
		B_TRANSLATE("Show formatting"), kMsgToggleFormatting);
	fHideMarkers = app_check_box("markers",
		B_TRANSLATE("Hide Markdown symbols"), kMsgToggleHideMarkers);
	fShowPreview = app_check_box("preview",
		B_TRANSLATE("Show preview"), kMsgTogglePreview);
	fLineBreaks = app_check_box("line breaks",
		B_TRANSLATE("Keep line breaks in preview"), kMsgToggleLineBreaks);
	fShowOutline = app_check_box("outline",
		B_TRANSLATE("Show outline"), kMsgToggleOutline);

	fFontMenu = new BPopUpMenu("font");
	const char* fontLabels[] = {
		B_TRANSLATE("Monospaced"),
		B_TRANSLATE("Serif"),
		B_TRANSLATE("Sans serif")
	};
	for (int32 font = kEditorFontMonospaced; font <= kEditorFontSansSerif;
			font++) {
		message = new BMessage(kMsgSetEditorFont);
		message->AddInt32("font", font);
		fFontMenu->AddItem(new BMenuItem(fontLabels[font], message));
	}
	fFontMenu->SetTargetForItems(be_app);
	BMenuField* fontField = new BMenuField("font", B_TRANSLATE("Font:"),
		fFontMenu);

	BStringView* note = new BStringView("note",
		B_TRANSLATE("These are also in the View menu."));
	note->SetHighUIColor(B_PANEL_TEXT_COLOR, B_LIGHTEN_1_TINT);

	// Indent the options that only work together with the one above them.
	float indent = be_control_look->DefaultLabelSpacing() * 3;
	float spacing = be_control_look->DefaultItemSpacing() / 2;

	BBox* editorBox = new BBox("editor box");
	editorBox->SetLabel(B_TRANSLATE("When the editor opens"));
	BLayoutBuilder::Group<>(editorBox, B_VERTICAL, 0)
		.SetInsets(B_USE_ITEM_INSETS, B_USE_BIG_INSETS, B_USE_ITEM_INSETS,
			B_USE_ITEM_INSETS)
		.Add(fShowFormatting)
		.AddGroup(B_HORIZONTAL, 0)
			.AddStrut(indent)
			.Add(fHideMarkers)
		.End()
		.Add(fShowPreview)
		.AddGroup(B_HORIZONTAL, 0)
			.AddStrut(indent)
			.Add(fLineBreaks)
		.End()
		.Add(fShowOutline)
		.AddStrut(spacing)
		.Add(fontField)
		.AddStrut(spacing)
		.Add(note);

	BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_DEFAULT_SPACING)
		.SetInsets(B_USE_WINDOW_INSETS)
		.Add(languageField)
		.Add(editorBox);

	_Update();

	// Open over the document window it was asked from.
	ResizeToPreferred();
	CenterIn(parentFrame);
	MoveOnScreen(B_MOVE_IF_PARTIALLY_OFFSCREEN);
}


void
PreferencesWindow::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgSettingsChanged:
			// Changed here, in a menu, or in another window.
			_Update();
			break;

		default:
			BWindow::MessageReceived(message);
			break;
	}
}


// Shows the current settings.
void
PreferencesWindow::_Update()
{
	const Settings& settings = static_cast<App*>(be_app)->AppSettings();

	for (int32 i = 0; BMenuItem* item = fLanguageMenu->ItemAt(i); i++) {
		BMessage* message = item->Message();
		if (message != NULL)
			item->SetMarked(settings.Language() == message->GetString(
				"language", ""));
	}

	BMenuItem* fontItem = fFontMenu->ItemAt(settings.EditorFont());
	if (fontItem != NULL)
		fontItem->SetMarked(true);

	fShowFormatting->SetValue(settings.ShowFormatting());
	fHideMarkers->SetValue(settings.HideMarkers());
	fHideMarkers->SetEnabled(settings.ShowFormatting());
	fShowPreview->SetValue(settings.ShowPreview());
	fLineBreaks->SetValue(settings.KeepLineBreaks());
	fLineBreaks->SetEnabled(settings.ShowPreview());
	fShowOutline->SetValue(settings.ShowOutline());
}
