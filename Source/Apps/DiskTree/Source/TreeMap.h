////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _DISKTREE_TREEMAP_H_
#define _DISKTREE_TREEMAP_H_
////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    TreeMap: every file as a rectangle, as large as the file is. Those of a directory are next to each other.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/Forms/Forms.h"
#include "Scanner.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////

class TreeMapSource {
public:
	virtual uint MapColor(const DISKNODE *pNode) = 0;	//0x00RRGGBB of a file.
};

class TreeMap : public Control {
public:
	virtual const char *TypeName(void) { return "TreeMap"; }
	TreeMap(void);
	virtual ~TreeMap(void);

	void SetSource(TreeMapSource *pSource) { this->pSource = pSource; }
	void SetRoot(DISKNODE *pNode);			//What it displays, NULL for nothing. Also to draw it again.
	void SetSelected(const DISKNODE *pNode);	//A frame around it.
	DISKNODE *Selected(void) { return this->pSelected; }
	DISKNODE *Hot(void) { return this->pHot; }	//Under the mouse.

	EventHandler SelectedChanged;			//By a click.
	EventHandler NodeActivated;				//A double click.
	EventHandler HotChanged;

protected:
	virtual void OnPaint(Painter *pPainter);
	virtual void OnMouseDown(const MOUSEEVENT *pMouse);
	virtual void OnMouseMove(const MOUSEEVENT *pMouse);
	virtual void OnMouseLeave(void);
	virtual void OnDoubleClick(void);

private:
	struct PLACE {
		DISKNODE *pNode;
		short iX;
		short iY;
		short iWidth;
		short iHeight;
	};

	void Render(void);
	void Arrange(DISKNODE *pDirectory, float fX, float fY, float fWidth, float fHeight, int iDepth);
	void Put(DISKNODE *pNode, float fX, float fY, float fWidth, float fHeight, int iDepth);
	void Shade(int iX, int iY, int iWidth, int iHeight, uint uColor);
	const PLACE *PlaceOf(const DISKNODE *pNode);
	DISKNODE *NodeAt(int iX, int iY);

	TreeMapSource *pSource;
	DISKNODE *pRoot;
	DISKNODE *pSelected;
	DISKNODE *pHot;
	uint *pPixels;
	int iPixelsWidth;
	int iPixelsHeight;
	bool bDrawn;			//pPixels show pRoot.
	PLACE *pPlaces;
	int iPlaces;
	int iPlaceRoom;
};

////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
