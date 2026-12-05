/*
 * Copyright 2026, BeMarkDown authors.
 * Distributed under the terms of the GNU General Public License v3.
 */


#include "App.h"

#include <AboutWindow.h>
#include <Alert.h>
#include <Catalog.h>
#include <Entry.h>
#include <FilePanel.h>
#include <FindDirectory.h>
#include <InterfaceDefs.h>
#include <LocaleRoster.h>
#include <MimeType.h>
#include <Path.h>
#include <Roster.h>
#include <Screen.h>
#include <String.h>
#include <TextView.h>

#include <math.h>
#include <time.h>

#include <string.h>
#include <strings.h>

#include "CodeLanguages.h"
#include "Constants.h"
#include "MainWindow.h"
#include "PreferencesWindow.h"


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "App"


App::App()
	:
	BApplication(kAppSignature),
	fOpenPanel(NULL),
	fNextWindowFrame(100, 100, 900, 640),
	fWindowCount(0)
{
	fSettings.Load();
	_ApplyLanguage();
	_LoadCodeLanguages();
}


App::~App()
{
	delete fOpenPanel;
}


void
App::ReadyToRun()
{
	_RegisterMarkdownType();

	// Started without any file to open: show an empty document.
	if (fWindowCount == 0)
		_NewWindow(NULL);
}


void
App::ArgvReceived(int32 argc, char** argv)
{
	// Files passed on the command line, e.g. "BeMarkDown notes.md".
	BMessage refs(B_REFS_RECEIVED);
	for (int32 i = 1; i < argc; i++) {
		entry_ref ref;
		if (get_ref_for_path(argv[i], &ref) == B_OK)
			refs.AddRef("refs", &ref);
	}
	if (!refs.IsEmpty())
		RefsReceived(&refs);
}


void
App::RefsReceived(BMessage* message)
{
	entry_ref ref;
	for (int32 i = 0; message->FindRef("refs", i, &ref) == B_OK; i++)
		_NewWindow(&ref);
}


void
App::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgNewDocument:
			_NewWindow(NULL);
			break;

		case kMsgOpenDocument:
			_ShowOpenPanel();
			break;

		case kMsgShowPreferences:
			_ShowPreferences();
			break;

		case kMsgWindowClosed:
			if (--fWindowCount <= 0)
				PostMessage(B_QUIT_REQUESTED);
			break;

		case kMsgSetEditorFont:
			_SetEditorFont(message->GetInt32("font", kEditorFontMonospaced));
			break;

		case kMsgToggleFormatting:
			_ToggleFormatting();
			break;

		case kMsgToggleHideMarkers:
			_ToggleHideMarkers();
			break;

		case kMsgToggleLineBreaks:
			fSettings.SetKeepLineBreaks(!fSettings.KeepLineBreaks());
			fSettings.Save();
			_BroadcastSettings();
			break;

		case kMsgToggleOutline:
			fSettings.SetShowOutline(!fSettings.ShowOutline());
			fSettings.Save();
			_BroadcastSettings();
			break;

		case kMsgTogglePreview:
			fSettings.SetShowPreview(!fSettings.ShowPreview());
			fSettings.Save();
			_BroadcastSettings();
			break;

		case kMsgSetLanguage:
		{
			const char* language = message->GetString("language", "");
			_SetLanguage(language);
			break;
		}

		default:
			BApplication::MessageReceived(message);
			break;
	}
}


void
App::AboutRequested()
{
	// Only one About window at a time: if it is already open, bring it
	// to the front instead of opening another one.
	if (fAboutWindow.IsValid()) {
		BMessage activate(B_SET_PROPERTY);
		activate.AddSpecifier("Active");
		activate.AddBool("data", true);
		if (fAboutWindow.SendMessage(&activate) == B_OK)
			return;
	}

	BAboutWindow* about = new BAboutWindow(kAppName, kAppSignature);
	about->AddDescription(B_TRANSLATE(
		"A Markdown editor for Haiku, inspired by the design of BeOS."));

	BString author(B_TRANSLATE("Authored by: %author%"));
	author.ReplaceFirst("%author%", kAppAuthor);
	about->AddExtraInfo(author.String());

	// BAboutWindow::AddCopyright() always ends with "All Rights Reserved.",
	// which does not fit a GPL program, so the copyright is written here.
	BString copyright;
	copyright << B_UTF8_COPYRIGHT " " << kFirstCopyrightYear;
	time_t now = time(NULL);
	struct tm* local = localtime(&now);
	if (local != NULL && local->tm_year + 1900 > kFirstCopyrightYear)
		copyright << "-" << local->tm_year + 1900;
	copyright << " BeMarkDown authors\n"
		<< B_TRANSLATE("Made with help from Claude");
	about->AddExtraInfo(copyright.String());

	// The license name lives in Constants.h (kAppLicense).
	BString license(B_TRANSLATE("Free software, distributed under the "
		"terms of the %license%."));
	license.ReplaceFirst("%license%", kAppLicense);
	about->AddExtraInfo(license.String());

	const char* website[] = {
		kAppWebsite,
		NULL
	};
	about->AddText(B_TRANSLATE("Source code and bug reports:"), website);

	// BeMarkDown's license and those of the software it includes. The MIT
	// license of md4c (the Markdown parser of the preview) asks for its
	// copyright notice to be kept.
	BString ownLicense;
	ownLicense << kAppName << ": " << kAppLicense;
	BString md4cLicense;
	md4cLicense << "md4c " B_UTF8_COPYRIGHT " 2016-2026 Martin Mitáš: "
		"MIT License";
	const char* licenses[] = {
		ownLicense.String(),
		md4cLicense.String(),
		NULL
	};
	about->AddText(B_TRANSLATE("Licenses:"), licenses);

	_FitAboutWindow(about);

	fAboutWindow = BMessenger(about);
	about->Show();
}


// BAboutWindow opens with a fixed height, so a long text (and the longer
// translations) only fits with a scroll bar. Make the window tall enough
// for the whole text, but never taller than the screen.
void
App::_FitAboutWindow(BAboutWindow* about)
{
	if (!about->Lock())
		return;

	// Lay the window out now, so the text is wrapped at its real width.
	about->Layout(true);

	BTextView* info = dynamic_cast<BTextView*>(about->FindView("info"));
	if (info != NULL) {
		float top, bottom, unused;
		info->GetInsets(&unused, &top, &unused, &bottom);
		float needed = info->TextHeight(0, info->CountLines() - 1)
			+ top + bottom + 2;
		float extra = ceilf(needed - info->Bounds().Height());

		BRect screen = BScreen(about).Frame();
		float maxExtra = screen.Height() * 0.8f - about->Frame().Height();
		if (extra > maxExtra)
			extra = maxExtra;

		if (extra > 0) {
			about->ResizeBy(0, extra);
			BRect frame = about->Frame();
			about->MoveTo(about->AboutPosition(frame.Width(),
				frame.Height()));
		}
	}

	about->Unlock();
}


// Makes sure Haiku knows Markdown files (type text/markdown, extensions
// .md and .markdown) and, only when no other application is set to open
// them, makes BeMarkDown their preferred application. A choice already
// made by the user or another application is never replaced.
void
App::_RegisterMarkdownType()
{
	BMimeType mime(kMarkdownMimeType);
	if (mime.InitCheck() != B_OK)
		return;

	if (!mime.IsInstalled()) {
		if (mime.Install() != B_OK)
			return;
		mime.SetShortDescription("Markdown");
		mime.SetLongDescription(B_TRANSLATE("Markdown document"));
	}

	// Add the extensions, keeping any already registered.
	BMessage extensions;
	mime.GetFileExtensions(&extensions);
	bool changed = false;
	const char* kExtensions[] = { "md", "markdown" };
	for (size_t i = 0; i < sizeof(kExtensions) / sizeof(kExtensions[0]);
			i++) {
		bool found = false;
		const char* extension;
		for (int32 j = 0; extensions.FindString("extensions", j, &extension)
				== B_OK; j++) {
			if (strcasecmp(extension, kExtensions[i]) == 0)
				found = true;
		}
		if (!found) {
			extensions.AddString("extensions", kExtensions[i]);
			changed = true;
		}
	}
	if (changed)
		mime.SetFileExtensions(&extensions);

	// Preferred application: only when there is none, or when the one set
	// is no longer installed.
	char preferred[B_MIME_TYPE_LENGTH];
	entry_ref appRef;
	if (mime.GetPreferredApp(preferred) == B_OK && preferred[0] != '\0'
		&& be_roster->FindApp(preferred, &appRef) == B_OK)
		return;

	mime.SetPreferredApp(kAppSignature);
}


// Loads the translation chosen by the user. When no language was chosen,
// the Locale Kit already follows the language set in the system's Locale
// preferences, so there is nothing to do.
void
App::_ApplyLanguage()
{
	if (fSettings.Language().IsEmpty())
		return;

	app_info info;
	if (GetAppInfo(&info) != B_OK)
		return;

	BLocaleRoster::Default()->GetCatalog()->SetTo(info.ref,
		fSettings.Language().String());
}


// Code highlighting rules (*.lang). The ones next to the application come
// first; files in the user's folders are read last, so they can add
// languages or replace built-in ones:
//   ~/config/non-packaged/data/BeMarkDown/languages
//   ~/config/settings/BeMarkDown/languages
void
App::_LoadCodeLanguages()
{
	app_info info;
	if (GetAppInfo(&info) == B_OK) {
		BPath path(&info.ref);
		if (path.GetParent(&path) == B_OK) {
			// Installed next to the binary, or run from the build folder
			// (objects.*/BeMarkDown) of the source tree.
			BPath languages(path.Path(), "languages");
			if (load_code_languages(languages.Path()) == 0
				&& path.GetParent(&path) == B_OK) {
				languages.SetTo(path.Path(), "languages");
				load_code_languages(languages.Path());
			}
		}
	}

	static const directory_which kDirectories[] = {
		B_SYSTEM_DATA_DIRECTORY,
		B_SYSTEM_NONPACKAGED_DATA_DIRECTORY,
		B_USER_DATA_DIRECTORY,
		B_USER_NONPACKAGED_DATA_DIRECTORY,
		B_USER_SETTINGS_DIRECTORY
	};
	for (size_t i = 0; i < sizeof(kDirectories) / sizeof(kDirectories[0]);
			i++) {
		BPath path;
		if (find_directory(kDirectories[i], &path) == B_OK
			&& path.Append("BeMarkDown/languages") == B_OK)
			load_code_languages(path.Path());
	}
}


void
App::_SetLanguage(const char* language)
{
	if (fSettings.Language() == language)
		return;

	fSettings.SetLanguage(language);
	fSettings.Save();
	_BroadcastSettings();

	// Menus and windows are built with the current language, so the change
	// is only visible after a restart.
	BAlert* alert = new BAlert(kAppName,
		B_TRANSLATE("The new language will be used the next time "
			"BeMarkDown is started."),
		B_TRANSLATE("OK"));
	alert->SetShortcut(0, B_ESCAPE);
	alert->Go(NULL);
}


// View settings are shared by all windows: save them and tell every open
// document window to update.
void
App::_SetEditorFont(int32 font)
{
	fSettings.SetEditorFont(font);
	fSettings.Save();
	_BroadcastSettings();
}


void
App::_ToggleFormatting()
{
	fSettings.SetShowFormatting(!fSettings.ShowFormatting());
	fSettings.Save();
	_BroadcastSettings();
}


void
App::_ToggleHideMarkers()
{
	fSettings.SetHideMarkers(!fSettings.HideMarkers());
	fSettings.Save();
	_BroadcastSettings();
}


void
App::_BroadcastSettings()
{
	for (int32 i = 0; BWindow* window = WindowAt(i); i++) {
		if (dynamic_cast<MainWindow*>(window) != NULL
			|| dynamic_cast<PreferencesWindow*>(window) != NULL)
			window->PostMessage(kMsgSettingsChanged);
	}
}


void
App::_NewWindow(const entry_ref* ref)
{
	MainWindow* window = new MainWindow(fNextWindowFrame, ref);

	// A file that could not be opened (not text, too large, or canceled)
	// gets no window: the user stays in the window they were using.
	if (ref != NULL && window->LoadFailed()) {
		window->Lock();
		window->Quit();
		return;
	}

	fWindowCount++;
	window->Show();

	// Cascade new windows so they don't cover each other completely.
	fNextWindowFrame.OffsetBy(20, 20);
	if (fNextWindowFrame.top > 300)
		fNextWindowFrame.OffsetTo(100, 100);
}


void
App::_ShowOpenPanel()
{
	if (fOpenPanel == NULL)
		fOpenPanel = new BFilePanel(B_OPEN_PANEL);

	// Open the panel over the active document window, or in the middle of
	// the screen, and always fully on screen.
	BWindow* panel = fOpenPanel->Window();
	if (panel->Lock()) {
		BRect frame;
		bool found = false;
		for (int32 i = 0; BWindow* window = WindowAt(i); i++) {
			if (dynamic_cast<MainWindow*>(window) != NULL
				&& window->IsActive()) {
				frame = window->Frame();
				found = true;
				break;
			}
		}
		if (found)
			panel->CenterIn(frame);
		else
			panel->CenterOnScreen();
		panel->MoveOnScreen(B_MOVE_IF_PARTIALLY_OFFSCREEN);
		panel->Unlock();
	}
	fOpenPanel->Show();
}


// Only one Preferences window: if it is already open, bring it to the
// front instead of opening another one.
void
App::_ShowPreferences()
{
	if (fPreferencesWindow.IsValid()) {
		BMessage activate(B_SET_PROPERTY);
		activate.AddSpecifier("Active");
		activate.AddBool("data", true);
		if (fPreferencesWindow.SendMessage(&activate) == B_OK)
			return;
	}

	// Open it over the active document window.
	BRect frame = BScreen().Frame();
	for (int32 i = 0; BWindow* window = WindowAt(i); i++) {
		if (dynamic_cast<MainWindow*>(window) != NULL && window->IsActive()) {
			frame = window->Frame();
			break;
		}
	}

	PreferencesWindow* window = new PreferencesWindow(frame);
	fPreferencesWindow = BMessenger(window);
	window->Show();
}


int
main()
{
	App app;
	app.Run();
	return 0;
}
