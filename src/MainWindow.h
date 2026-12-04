/*
 * Copyright 2026, BeMarkDown authors.
 * Distributed under the terms of the GNU General Public License v3.
 */
#ifndef MAIN_WINDOW_H
#define MAIN_WINDOW_H


#include <Entry.h>
#include <Window.h>


class BFilePanel;
class BMenuBar;
class MarkdownTextView;


// One window per document, like StyledEdit and the other BeOS editors.
class MainWindow : public BWindow {
public:
								MainWindow(BRect frame, const entry_ref* ref);
	virtual						~MainWindow();

	virtual	void				MessageReceived(BMessage* message);
	virtual	bool				QuitRequested();

private:
			BMenuBar*			_BuildMenuBar();
			status_t			_Load(const entry_ref& ref);
			status_t			_Save();
			void				_SaveAs();
			void				_UpdateTitle();
			void				_ShowError(const char* text, status_t error);

			MarkdownTextView*	fTextView;
			BFilePanel*			fSavePanel;
			entry_ref			fRef;
			bool				fHasRef;
			bool				fQuitAfterSave;
};


#endif	// MAIN_WINDOW_H
