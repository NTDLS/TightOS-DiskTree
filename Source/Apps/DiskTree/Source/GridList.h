////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _DISKTREE_GRIDLIST_H_
#define _DISKTREE_GRIDLIST_H_
////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    GridList: a list with columns that asks for what it displays, so it can have millions of rows. A row can be indented with a + or -
    like in a tree, have a square of a color, and a column can be a bar that shows a share.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/Forms/Forms.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////

#define GRIDLIST_COLUMNS	8
#define GRIDLIST_TEXT		APPLICATION_MAX_PATH

#define GRIDMARK_NONE		0
#define GRIDMARK_CLOSED		1
#define GRIDMARK_OPEN		2

class GridList;

class GridListSource {
public:
	virtual int GridRows(GridList *pGrid) = 0;
	virtual void GridText(GridList *pGrid, int iRow, int iColumn, char *sOut, uint uSize) = 0;
	virtual uint GridShare(GridList *, int) { return 0; }		//Of 1000, for the column that is a bar.
	virtual int GridIndent(GridList *, int) { return 0; }		//Steps, in the first column.
	virtual int GridMark(GridList *, int) { return GRIDMARK_NONE; }
	virtual bool GridColor(GridList *, int, uint *) { return false; }	//The square before the text.
};

class GridList : public Control {
public:
	virtual const char *TypeName(void) { return "GridList"; }
	GridList(void);

	void AddColumn(const char *sTitle, int iWidth, bool bRight = false, bool bBar = false);
	void SetSource(GridListSource *pSource) { this->pSource = pSource; }
	void Reload(void);						//The rows are others.
	int SelectedRow(void) { return this->iSelected; }
	void SetSelectedRow(int iRow);			//-1 for none. Scrolls to it. Raises no event.

	EventHandler SelectedRowChanged;
	EventHandler RowActivated;				//A double click, or Enter.
	EventHandler MarkClicked;				//The + or - of SelectedRow(), or the keys Left and Right.

protected:
	virtual void OnPaint(Painter *pPainter);
	virtual void OnMouseDown(const MOUSEEVENT *pMouse);
	virtual bool OnMouseWheel(const MOUSEEVENT *pMouse);
	virtual bool OnKeyDown(const KEYPRESS *pKey);
	virtual void OnDoubleClick(void);
	virtual void OnResize(void);
	virtual void OnGotFocus(void);
	virtual void OnLostFocus(void);

private:
	int Rows(void) { return this->pSource ? this->pSource->GridRows(this) : 0; }
	int RowHeight(void) { return Painter::RowHeight(); }
	int VisibleRows(void);
	void Select(int iRow);
	void Layout(void);
	void OnScroll(Component *pSender);

	struct COLUMN {
		const char *sTitle;
		int iWidth;
		bool bRight;
		bool bBar;
	} Columns[GRIDLIST_COLUMNS];
	int iColumns;
	GridListSource *pSource;
	int iSelected;
	int iTop;
	int iClickedX;		//Of the last press, for a double click on the mark.
	int iClickedRow;
	ScrollBar Bar;
};

////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
