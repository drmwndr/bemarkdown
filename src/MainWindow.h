/*
 * Copyright 2026, BeMarkDown authors.
 * Distributed under the terms of the GNU General Public License v3.
 */
#ifndef MAIN_WINDOW_H
#define MAIN_WINDOW_H


#include <Entry.h>
#include <Messenger.h>
#include <String.h>
#include <Window.h>

#include <vector>


class BButton;
class BFilePanel;
class BFont;
class BGroupLayout;
class BListView;
class BMenu;
class BMenuBar;
class BMenuItem;
class BMessageRunner;
class BScrollView;
class BStringView;
class MarkdownPreview;
class MarkdownTextView;


// One window per document, like StyledEdit and the other BeOS editors.
class MainWindow : public BWindow {
public:
								MainWindow(BRect frame, const entry_ref* ref);
	virtual						~MainWindow();

	virtual	void				MessageReceived(BMessage* message);
	virtual	bool				QuitRequested();

			// Whether the file given to the constructor could not be opened
			// (or the user chose not to open it).
			bool				LoadFailed() const { return fLoadFailed; }

private:
			BMenuBar*			_BuildMenuBar();
			BMenu*				_BuildFormatMenu();
			BMenu*				_BuildViewMenu();
			void				_ApplySettings();
			void				_SchedulePreviewUpdate();
			void				_ScheduleOutlineUpdate();
			void				_UpdateOutline();
			void				_ShowOutline(bool show);
			void				_UpdateStatus();
			BView*				_BuildToolBar();
			void				_AddToolButton(BGroupLayout* layout,
									const char* iconName, uint32 command,
									const char* toolTip,
									BHandler* target = NULL);
			void				_AddMenuArrow(BGroupLayout* layout,
									uint32 command, const char* toolTip);
			void				_ShowCodeLanguages(BView* source);
			status_t			_Load(const entry_ref& ref);
			bool				_ConfirmFileSize(const entry_ref& ref,
									off_t size);
			int32				_AskEncoding(const entry_ref& ref);
			status_t			_Save();
			void				_SaveAs();
			void				_UpdateTitle();
			void				_ShowError(const char* text, status_t error);

			// Find and replace
			void				_ShowFind(bool focusReplace);
			void				_FindSelection();
			void				_Search(int32 action, bool backwards);
			void				_SearchStatus(const char* text);

			MarkdownTextView*	fTextView;
			BMenu*				fFontMenu;
			BMenuItem*			fShowFormattingItem;
			BMenuItem*			fHideMarkersItem;
			BMenuItem*			fShowPreviewItem;
			BMenuItem*			fLineBreaksItem;
			MarkdownPreview*	fPreview;
			BStringView*		fStatusView;
			BStringView*		fCountView;
			BScrollView*		fPreviewScroll;
			BMessageRunner*		fPreviewRunner;
			BListView*			fOutlineList;
			BScrollView*		fOutlineScroll;
			BMenuItem*			fShowOutlineItem;
			BMessageRunner*		fOutlineRunner;
			std::vector<int32>	fOutlineOffsets;
			std::vector<BString>	fOutlineTitles;
			BFilePanel*			fSavePanel;
			entry_ref			fRef;
			bool				fHasRef;
			bool				fQuitAfterSave;
			bool				fLoadFailed;

			// The last search, kept while the Find window is closed.
			BMessenger			fFindWindow;
			BString				fFindText;
			BString				fReplaceText;
			int32				fSearchMode;
			bool				fMatchCase;
			bool				fWrapAround;
			bool				fSearchBackwards;
};


#endif	// MAIN_WINDOW_H
