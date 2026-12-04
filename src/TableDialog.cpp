/*
 * Copyright 2026, BeMarkDown authors.
 * Distributed under the terms of the GNU General Public License v3.
 */


#include "TableDialog.h"

#include <algorithm>

#include <math.h>

#include <Button.h>
#include <Catalog.h>
#include <ControlLook.h>
#include <LayoutBuilder.h>
#include <SeparatorView.h>
#include <Spinner.h>
#include <StringView.h>

#include "Constants.h"


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "TableDialog"


static const uint32 kMsgInsert = 'insT';
static const uint32 kMsgGridHover = 'grHv';
static const uint32 kMsgGridClick = 'grCk';

static const int32 kGridColumns = 10;
static const int32 kGridRows = 8;


// A grid of cells, like in word processors: the cells from the top left
// corner to the mouse are highlighted, and a click chooses that size.
class TableGridView : public BView {
public:
	TableGridView()
		:
		BView("grid", B_WILL_DRAW),
		fColumns(0),
		fRows(0)
	{
		fCellSize = ceilf(be_control_look->DefaultItemSpacing() * 1.6f);
		fGap = 3;
		float width = kGridColumns * (fCellSize + fGap) - fGap;
		float height = kGridRows * (fCellSize + fGap) - fGap;
		SetExplicitSize(BSize(width, height));
		SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	}

	virtual void Draw(BRect)
	{
		rgb_color background = ui_color(B_DOCUMENT_BACKGROUND_COLOR);
		rgb_color highlight = ui_color(B_CONTROL_HIGHLIGHT_COLOR);
		rgb_color border = tint_color(ui_color(B_PANEL_BACKGROUND_COLOR),
			B_DARKEN_2_TINT);

		for (int32 row = 0; row < kGridRows; row++) {
			for (int32 column = 0; column < kGridColumns; column++) {
				BRect cell = _CellFrame(column, row);
				bool selected = column < fColumns && row < fRows;
				SetHighColor(selected ? highlight : background);
				FillRect(cell);
				SetHighColor(selected ? tint_color(highlight,
					B_DARKEN_2_TINT) : border);
				StrokeRect(cell);
			}
		}
	}

	virtual void MouseMoved(BPoint where, uint32 transit, const BMessage*)
	{
		if (transit == B_EXITED_VIEW)
			return;
		int32 column = std::min(kGridColumns,
			std::max((int32)1, (int32)(where.x / (fCellSize + fGap)) + 1));
		int32 row = std::min(kGridRows,
			std::max((int32)1, (int32)(where.y / (fCellSize + fGap)) + 1));
		if (column == fColumns && row == fRows)
			return;

		fColumns = column;
		fRows = row;
		Invalidate();

		BMessage message(kMsgGridHover);
		message.AddInt32("columns", fColumns);
		message.AddInt32("rows", fRows);
		Window()->PostMessage(&message);
	}

	virtual void MouseDown(BPoint where)
	{
		MouseMoved(where, B_INSIDE_VIEW, NULL);
		BMessage message(kMsgGridClick);
		message.AddInt32("columns", fColumns);
		message.AddInt32("rows", fRows);
		Window()->PostMessage(&message);
	}

private:
	BRect _CellFrame(int32 column, int32 row) const
	{
		float left = column * (fCellSize + fGap);
		float top = row * (fCellSize + fGap);
		return BRect(left, top, left + fCellSize - 1, top + fCellSize - 1);
	}

	float	fCellSize;
	float	fGap;
	int32	fColumns;
	int32	fRows;
};


TableDialog::TableDialog(BWindow* parent, BPoint where)
	:
	BWindow(BRect(where, where + BPoint(100, 100)), B_TRANSLATE("Insert table"),
		B_BORDERED_WINDOW_LOOK, B_FLOATING_SUBSET_WINDOW_FEEL,
		B_NOT_RESIZABLE | B_NOT_ZOOMABLE | B_NOT_MOVABLE
			| B_ASYNCHRONOUS_CONTROLS | B_AUTO_UPDATE_SIZE_LIMITS
			| B_CLOSE_ON_ESCAPE),
	fTarget(parent),
	fDone(false)
{
	AddToSubset(parent);

	fGrid = new TableGridView();
	fSizeLabel = new BStringView("size", B_TRANSLATE("Choose the size"));
	fSizeLabel->SetAlignment(B_ALIGN_CENTER);
	fSizeLabel->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));

	// For typing the size, or for tables larger than the grid.
	fColumns = new BSpinner("columns", B_TRANSLATE("Columns:"), NULL);
	fColumns->SetRange(1, 20);
	fColumns->SetValue(3);

	fRows = new BSpinner("rows", B_TRANSLATE("Rows:"), NULL);
	fRows->SetRange(1, 100);
	fRows->SetValue(2);

	BButton* insert = new BButton(B_TRANSLATE("Insert"),
		new BMessage(kMsgInsert));

	BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_HALF_ITEM_SPACING)
		.SetInsets(B_USE_HALF_ITEM_INSETS)
		.Add(fGrid)
		.Add(fSizeLabel)
		.Add(new BSeparatorView(B_HORIZONTAL))
		.Add(fColumns)
		.Add(fRows)
		.AddGroup(B_HORIZONTAL)
			.AddGlue()
			.Add(insert)
		.End();

	insert->MakeDefault(true);
	ResizeToPreferred();
	MoveOnScreen(B_MOVE_IF_PARTIALLY_OFFSCREEN);
}


void
TableDialog::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgGridHover:
		{
			int32 columns = message->GetInt32("columns", 1);
			int32 rows = message->GetInt32("rows", 1);
			BString size;
			size.SetToFormat("%" B_PRId32 " \xC3\x97 %" B_PRId32, columns,
				rows);
			fSizeLabel->SetText(size);
			fColumns->SetValue(columns);
			fRows->SetValue(rows);
			break;
		}

		case kMsgGridClick:
			_Insert(message->GetInt32("columns", 1),
				message->GetInt32("rows", 1));
			break;

		case kMsgInsert:
			_Insert(fColumns->Value(), fRows->Value());
			break;

		default:
			BWindow::MessageReceived(message);
			break;
	}
}


// Like a menu, the popup closes when clicking elsewhere.
void
TableDialog::WindowActivated(bool active)
{
	BWindow::WindowActivated(active);
	if (!active && !fDone) {
		fDone = true;
		PostMessage(B_QUIT_REQUESTED);
	}
}


void
TableDialog::_Insert(int32 columns, int32 rows)
{
	if (fDone)
		return;
	fDone = true;

	BMessage insert(kMsgInsertTable);
	insert.AddInt32("columns", columns);
	insert.AddInt32("rows", rows);
	fTarget.SendMessage(&insert);
	PostMessage(B_QUIT_REQUESTED);
}
