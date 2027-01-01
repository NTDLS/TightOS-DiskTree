////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _DISKTREE_GRIDLIST_CPP_
#define _DISKTREE_GRIDLIST_CPP_
////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    GridList, see GridList.h.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/STDLib.H"
#include "Common/String.H"
#include "Common/sprintf.H"

#include "GridList.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////

#define HEAD_HEIGHT		22
#define INDENT_STEP		16
#define MARK_WIDTH		16
#define SCROLL_WIDTH	16

GridList::GridList(void)
{
	this->iColumns = 0;
	this->pSource = NULL;
	this->iSelected = -1;
	this->iTop = 0;
	this->iClickedX = 0;
	this->iClickedRow = -1;
	this->SetTabStop(true);
	this->SetBackColor(COLOR_CONTENT);
	this->Bar.SetVisible(false);
	this->Bar.SetTabStop(false);
	this->Bar.Scroll.Add(this, &GridList::OnScroll);
	this->Add(&this->Bar);
}

void GridList::AddColumn(const char *sTitle, int iWidth, bool bRight, bool bBar)
{
	if(this->iColumns < GRIDLIST_COLUMNS)
	{
		COLUMN *pColumn = &this->Columns[this->iColumns++];
		pColumn->sTitle = sTitle;
		pColumn->iWidth = iWidth;
		pColumn->bRight = bRight;
		pColumn->bBar = bBar;
	}
}

int GridList::VisibleRows(void)
{
	const int iRows = (this->iHeight - HEAD_HEIGHT - 2) / this->RowHeight();
	return (iRows > 0) ? iRows : 1;
}

void GridList::Layout(void)
{
	const int iRows = this->Rows();
	const int iVisible = this->VisibleRows();
	this->iTop = (this->iTop > iRows - iVisible) ? iRows - iVisible : this->iTop;
	this->iTop = (this->iTop < 0) ? 0 : this->iTop;
	this->Bar.SetVisible(iRows > iVisible);
	this->Bar.SetBounds(this->iWidth - SCROLL_WIDTH - 1, HEAD_HEIGHT, SCROLL_WIDTH, this->iHeight - HEAD_HEIGHT - 1);
	this->Bar.SetRange(iRows, iVisible);
	this->Bar.SetValue(this->iTop);
}

void GridList::Reload(void)
{
	this->iSelected = (this->iSelected >= this->Rows()) ? this->Rows() - 1 : this->iSelected;
	this->Layout();
	this->Invalidate();
}

void GridList::SetSelectedRow(int iRow)
{
	this->iSelected = (iRow >= 0 && iRow < this->Rows()) ? iRow : -1;
	if(this->iSelected >= 0)
	{
		if(this->iSelected < this->iTop)
		{
			this->iTop = this->iSelected;
		}
		if(this->iSelected >= this->iTop + this->VisibleRows())
		{
			this->iTop = this->iSelected - this->VisibleRows() + 1;
		}
	}
	this->Layout();
	this->Invalidate();
}

void GridList::Select(int iRow)
{
	const int iRows = this->Rows();
	if(!iRows)
	{
		return;
	}
	iRow = (iRow < 0) ? 0 : (iRow >= iRows) ? iRows - 1 : iRow;
	const bool bChanged = iRow != this->iSelected;
	this->SetSelectedRow(iRow);
	if(bChanged)
	{
		this->SelectedRowChanged.Raise(this);
	}
}

void GridList::OnScroll(Component *pSender)
{
	this->iTop = this->Bar.Value();
	this->Invalidate();
}

void GridList::OnResize(void)
{
	Control::OnResize();
	this->Layout();
}

void GridList::OnGotFocus(void)
{
	Control::OnGotFocus();
	this->Invalidate();
}

void GridList::OnLostFocus(void)
{
	Control::OnLostFocus();
	this->Invalidate();
}

void GridList::OnPaint(Painter *pPainter)
{
	Control::OnPaint(pPainter);
	const int iRowHeight = this->RowHeight();
	const int iTextTop = (iRowHeight - Painter::LineHeight()) / 2;
	const int iRows = this->Rows();
	const int iRight = this->iWidth - (this->Bar.Visible() ? SCROLL_WIDTH : 0) - 1;
	char sText[GRIDLIST_TEXT];

	pPainter->FillRect(1, 1, this->iWidth - 2, HEAD_HEIGHT - 1, COLOR_HEADER);
	int iX = 1;
	for(int iColumn = 0; iColumn < this->iColumns && iX < iRight; iColumn++)
	{
		const COLUMN *pColumn = &this->Columns[iColumn];
		const int iWidth = (iX + pColumn->iWidth > iRight) ? iRight - iX : pColumn->iWidth;
		pPainter->DrawTextAligned(Rect(iX + 6, 1, iWidth - 12, HEAD_HEIGHT - 1), pColumn->sTitle, COLOR_TEXT,
			pColumn->bRight ? TEXTALIGN_RIGHT : TEXTALIGN_LEFT);
		pPainter->FillRect(iX + iWidth - 1, 3, 1, HEAD_HEIGHT - 6, COLOR_BORDER);
		iX += pColumn->iWidth;
	}

	for(int iRow = this->iTop; iRow < iRows && (iRow - this->iTop) * iRowHeight < this->iHeight - HEAD_HEIGHT - 1; iRow++)
	{
		const int iY = HEAD_HEIGHT + (iRow - this->iTop) * iRowHeight;
		const bool bSelected = iRow == this->iSelected;
		const uint uText = (bSelected && this->ShowsFocus()) ? COLOR_SELECT_TEXT : COLOR_TEXT;
		if(bSelected)
		{
			pPainter->FillRect(1, iY, iRight - 1, iRowHeight, this->ShowsFocus() ? COLOR_SELECT : COLOR_SELECT_DIM);
		}
		iX = 1;
		for(int iColumn = 0; iColumn < this->iColumns && iX < iRight; iColumn++)
		{
			const COLUMN *pColumn = &this->Columns[iColumn];
			const int iWidth = (iX + pColumn->iWidth > iRight) ? iRight - iX : pColumn->iWidth;
			int iAt = iX + 6;
			if(iColumn == 0)
			{
				iAt += this->pSource->GridIndent(this, iRow) * INDENT_STEP;
				const int iMark = this->pSource->GridMark(this, iRow);
				if(iMark != GRIDMARK_NONE)
				{
					const int iBoxTop = iY + (iRowHeight - 9) / 2;
					pPainter->FillRect(iAt, iBoxTop, 9, 9, COLOR_CONTENT);
					pPainter->DrawRect(iAt, iBoxTop, 9, 9, COLOR_GLYPH);
					pPainter->FillRect(iAt + 2, iBoxTop + 4, 5, 1, COLOR_GLYPH);
					if(iMark == GRIDMARK_CLOSED)
					{
						pPainter->FillRect(iAt + 4, iBoxTop + 2, 1, 5, COLOR_GLYPH);
					}
				}
				uint uColor;
				const bool bColor = this->pSource->GridColor(this, iRow, &uColor);
				iAt += MARK_WIDTH;
				if(bColor)
				{
					pPainter->FillRect(iAt, iY + (iRowHeight - 10) / 2, 10, 10, uColor);
					iAt += 16;
				}
			}
			sText[0] = '\0';
			this->pSource->GridText(this, iRow, iColumn, sText, sizeof(sText));
			const int iRoom = iX + iWidth - 6 - iAt;
			if(pColumn->bBar)
			{
				const uint uShare = this->pSource->GridShare(this, iRow);
				pPainter->DrawRect(iAt, iY + 3, iRoom, iRowHeight - 6, COLOR_BORDER);
				pPainter->FillRect(iAt + 1, iY + 4, (int)((iRoom - 2) * (uShare > 1000 ? 1000 : uShare) / 1000), iRowHeight - 8,
					COLOR_PROGRESS);
				pPainter->DrawTextAligned(Rect(iAt, iY, iRoom, iRowHeight), sText, uText, TEXTALIGN_CENTER);
			}
			else if(iRoom > 0)
			{
				if(pColumn->bRight && Painter::TextWidth(sText) < iRoom)
				{
					pPainter->DrawText(iAt + iRoom - Painter::TextWidth(sText), iY + iTextTop, sText, uText);
				}
				else{
					pPainter->DrawTextFit(iAt, iY + iTextTop, sText, uText, iRoom);
				}
			}
			iX += pColumn->iWidth;
		}
	}
	pPainter->DrawRect(0, 0, this->iWidth, this->iHeight, this->ShowsFocus() ? COLOR_SELECT : COLOR_BORDER);
}

void GridList::OnMouseDown(const MOUSEEVENT *pMouse)
{
	this->Focus();
	const int iRow = (pMouse->iY >= HEAD_HEIGHT) ? this->iTop + (pMouse->iY - HEAD_HEIGHT) / this->RowHeight() : -1;
	this->iClickedRow = (iRow >= 0 && iRow < this->Rows()) ? iRow : -1;
	this->iClickedX = pMouse->iX;
	if(this->iClickedRow >= 0)
	{
		this->Select(iRow);
		const int iMarkAt = 1 + 6 + this->pSource->GridIndent(this, iRow) * INDENT_STEP;
		if((pMouse->uChanged & MOUSEBUTTON_LEFT) && this->pSource->GridMark(this, iRow) != GRIDMARK_NONE
			&& pMouse->iX >= iMarkAt - 3 && pMouse->iX < iMarkAt + 13)
		{
			this->iClickedRow = -1; //A double click there is not one on the row.
			this->MarkClicked.Raise(this);
		}
	}
	Control::OnMouseDown(pMouse);
}

bool GridList::OnMouseWheel(const MOUSEEVENT *pMouse)
{
	this->iTop += pMouse->iWheel * 3;
	this->Layout();
	this->Invalidate();
	return true;
}

void GridList::OnDoubleClick(void)
{
	Control::OnDoubleClick();
	if(this->iClickedRow >= 0 && this->iClickedRow == this->iSelected)
	{
		this->RowActivated.Raise(this);
	}
}

bool GridList::OnKeyDown(const KEYPRESS *pKey)
{
	switch(pKey->uKey)
	{
		case KEY_ARROWUP:		this->Select(this->iSelected - 1); return true;
		case KEY_ARROWDOWN:		this->Select(this->iSelected + 1); return true;
		case KEY_PAGEUP:		this->Select(this->iSelected - this->VisibleRows()); return true;
		case KEY_PAGEDOWN:		this->Select(this->iSelected + this->VisibleRows()); return true;
		case KEY_HOME:			this->Select(0); return true;
		case KEY_END:			this->Select(this->Rows() - 1); return true;
		case KEY_RETURN:
			if(this->iSelected >= 0)
			{
				this->RowActivated.Raise(this);
			}
			return true;
		case KEY_ARROWLEFT:
		case KEY_ARROWRIGHT:
			if(this->iSelected >= 0 && this->pSource->GridMark(this, this->iSelected)
				== ((pKey->uKey == KEY_ARROWLEFT) ? GRIDMARK_OPEN : GRIDMARK_CLOSED))
			{
				this->MarkClicked.Raise(this);
			}
			return true;
	}
	return Control::OnKeyDown(pKey);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
