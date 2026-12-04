/*
 * Copyright 2026, BeMarkDown authors.
 * Distributed under the terms of the GNU General Public License v3.
 */
#ifndef TABLE_DIALOG_H
#define TABLE_DIALOG_H


#include <Messenger.h>
#include <Window.h>


class BSpinner;


// Small window to choose the size of a new table. On "Insert" it sends
// kMsgInsertTable, with "columns" and "rows", to the document window.
class TableDialog : public BWindow {
public:
								TableDialog(BWindow* parent);

	virtual	void				MessageReceived(BMessage* message);

private:
			BMessenger			fTarget;
			BSpinner*			fColumns;
			BSpinner*			fRows;
};


#endif	// TABLE_DIALOG_H
