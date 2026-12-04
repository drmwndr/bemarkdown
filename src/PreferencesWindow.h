/*
 * Copyright 2026, BeMarkDown authors.
 * Distributed under the terms of the GNU General Public License v3.
 */
#ifndef PREFERENCES_WINDOW_H
#define PREFERENCES_WINDOW_H


#include <Window.h>


class BCheckBox;
class BMenu;


// File > Preferences…: the language and how the editor opens, gathered in
// one window. The language is chosen only here. The other options are the
// same settings as the View menu: every control sends the same message to
// the application as its menu item, so changing one place updates the
// other.
class PreferencesWindow : public BWindow {
public:
								PreferencesWindow(BRect parentFrame);

	virtual	void				MessageReceived(BMessage* message);

private:
			void				_Update();

			BMenu*				fLanguageMenu;
			BMenu*				fFontMenu;
			BCheckBox*			fShowFormatting;
			BCheckBox*			fHideMarkers;
			BCheckBox*			fShowPreview;
			BCheckBox*			fLineBreaks;
			BCheckBox*			fShowOutline;
};


#endif	// PREFERENCES_WINDOW_H
