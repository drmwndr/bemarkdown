/*
 * Copyright 2026, BeMarkDown authors.
 * Distributed under the terms of the GNU General Public License v3.
 */


#include "TableDialog.h"

#include <Button.h>
#include <Catalog.h>
#include <LayoutBuilder.h>
#include <Spinner.h>

#include "Constants.h"


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "TableDialog"


static const uint32 kMsgInsert = 'insT';


TableDialog::TableDialog(BWindow* parent)
	:
	BWindow(BRect(0, 0, 200, 100), B_TRANSLATE("Insert table"),
		B_TITLED_WINDOW_LOOK, B_MODAL_SUBSET_WINDOW_FEEL,
		B_NOT_RESIZABLE | B_NOT_ZOOMABLE | B_ASYNCHRONOUS_CONTROLS
			| B_AUTO_UPDATE_SIZE_LIMITS | B_CLOSE_ON_ESCAPE),
	fTarget(parent)
{
	AddToSubset(parent);

	fColumns = new BSpinner("columns", B_TRANSLATE("Columns:"), NULL);
	fColumns->SetRange(1, 20);
	fColumns->SetValue(3);

	fRows = new BSpinner("rows", B_TRANSLATE("Rows:"), NULL);
	fRows->SetRange(1, 100);
	fRows->SetValue(2);

	BButton* cancel = new BButton(B_TRANSLATE("Cancel"),
		new BMessage(B_QUIT_REQUESTED));
	BButton* insert = new BButton(B_TRANSLATE("Insert"),
		new BMessage(kMsgInsert));

	BLayoutBuilder::Group<>(this, B_VERTICAL)
		.SetInsets(B_USE_WINDOW_INSETS)
		.Add(fColumns)
		.Add(fRows)
		.AddGroup(B_HORIZONTAL)
			.AddGlue()
			.Add(cancel)
			.Add(insert)
		.End();

	insert->MakeDefault(true);
	fColumns->MakeFocus(true);

	CenterIn(parent->Frame());
}


void
TableDialog::MessageReceived(BMessage* message)
{
	if (message->what == kMsgInsert) {
		BMessage insert(kMsgInsertTable);
		insert.AddInt32("columns", fColumns->Value());
		insert.AddInt32("rows", fRows->Value());
		fTarget.SendMessage(&insert);
		Quit();
		return;
	}
	BWindow::MessageReceived(message);
}
