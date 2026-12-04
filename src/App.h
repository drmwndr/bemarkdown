/*
 * Copyright 2026, BeMarkDown authors.
 * Distributed under the terms of the GNU General Public License v3.
 */
#ifndef APP_H
#define APP_H


#include <Application.h>
#include <Messenger.h>
#include <Rect.h>

#include "Settings.h"


class BAboutWindow;
class BFilePanel;


class App : public BApplication {
public:
								App();
	virtual						~App();

	virtual	void				ReadyToRun();
	virtual	void				ArgvReceived(int32 argc, char** argv);
	virtual	void				RefsReceived(BMessage* message);
	virtual	void				MessageReceived(BMessage* message);
	virtual	void				AboutRequested();

			Settings&			AppSettings() { return fSettings; }

private:
			void				_ApplyLanguage();
			void				_LoadCodeLanguages();
			void				_FitAboutWindow(BAboutWindow* about);
			void				_RegisterMarkdownType();
			void				_SetLanguage(const char* language);
			void				_SetEditorFont(int32 font);
			void				_ToggleFormatting();
			void				_ToggleHideMarkers();
			void				_BroadcastSettings();
			void				_NewWindow(const entry_ref* ref);
			void				_ShowOpenPanel();
			void				_ShowPreferences();

			Settings			fSettings;
			BFilePanel*			fOpenPanel;
			BRect				fNextWindowFrame;
			int32				fWindowCount;
			BMessenger			fAboutWindow;
			BMessenger			fPreferencesWindow;
};


#endif	// APP_H
