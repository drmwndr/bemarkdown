/*
 * Copyright 2026, BeMarkDown authors.
 * Distributed under the terms of the GNU General Public License v3.
 */
#ifndef TABLE_DIALOG_H
#define TABLE_DIALOG_H


#include <Messenger.h>
#include <Window.h>


class BSpinner;
class BStringView;
class TableGridView;


// Popup to choose the size of a new table: hover over the grid and click,
// or type the numbers (also for tables larger than the grid). Sends
// kMsgInsertTable, with "columns" and "rows", to the document window.
class TableDialog : public BWindow {
public:
								TableDialog(BWindow* parent, BPoint where);

	virtual	void				MessageReceived(BMessage* message);
	virtual	void				WindowActivated(bool active);

private:
			void				_Insert(int32 columns, int32 rows);

			BMessenger			fTarget;
			TableGridView*		fGrid;
			BStringView*		fSizeLabel;
			BSpinner*			fColumns;
			BSpinner*			fRows;
			bool				fDone;
};


#endif	// TABLE_DIALOG_H
