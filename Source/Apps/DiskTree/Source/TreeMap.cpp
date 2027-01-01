////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _DISKTREE_TREEMAP_CPP_
#define _DISKTREE_TREEMAP_CPP_
////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    TreeMap, see TreeMap.h. The rectangles are "squarified": each row of them is as close to squares as it can be.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/STDLib.H"
#include "Common/String.H"

#include "TreeMap.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////

#define MAP_BACK		0x202428
#define MAP_DIRECTORY	0x606870		//Of one that is too small for what is in it.

TreeMap::TreeMap(void)
{
	this->pSource = NULL;
	this->pRoot = NULL;
	this->pSelected = NULL;
	this->pHot = NULL;
	this->pPixels = NULL;
	this->iPixelsWidth = 0;
	this->iPixelsHeight = 0;
	this->bDrawn = false;
	this->pPlaces = NULL;
	this->iPlaces = 0;
	this->iPlaceRoom = 0;
}

TreeMap::~TreeMap(void)
{
	free(this->pPixels);
	free(this->pPlaces);
}

void TreeMap::SetRoot(DISKNODE *pNode)
{
	this->pRoot = pNode;
	this->pSelected = NULL;
	this->pHot = NULL;
	this->bDrawn = false;
	this->iPlaces = 0;
	this->Invalidate();
}

void TreeMap::SetSelected(const DISKNODE *pNode)
{
	if(this->pSelected != pNode)
	{
		this->pSelected = (DISKNODE *)pNode;
		this->Invalidate();
	}
}

//Lighter at the top left, darker at the bottom right, like a cushion.
void TreeMap::Shade(int iX, int iY, int iWidth, int iHeight, uint uColor)
{
	const int iRed = (uColor >> 16) & 0xFF;
	const int iGreen = (uColor >> 8) & 0xFF;
	const int iBlue = uColor & 0xFF;
	for(int iRow = 0; iRow < iHeight; iRow++)
	{
		uint *pOut = this->pPixels + (size_t)(iY + iRow) * this->iPixelsWidth + iX;
		const int iDown = iHeight > 1 ? iRow * 80 / (iHeight - 1) : 40;
		for(int iColumn = 0; iColumn < iWidth; iColumn++)
		{
			const int iAcross = iWidth > 1 ? iColumn * 80 / (iWidth - 1) : 40;
			const int iLight = 140 - (iDown + iAcross) * 3 / 5; //Of 100: 140 to 44.
			int iR = iRed * iLight / 100;
			int iG = iGreen * iLight / 100;
			int iB = iBlue * iLight / 100;
			iR = (iR > 255) ? 255 : iR;
			iG = (iG > 255) ? 255 : iG;
			iB = (iB > 255) ? 255 : iB;
			pOut[iColumn] = (uint)((iR << 16) | (iG << 8) | iB);
		}
	}
}

void TreeMap::Put(DISKNODE *pNode, float fX, float fY, float fWidth, float fHeight, int iDepth)
{
	const int iX = (int)(fX + 0.5f);
	const int iY = (int)(fY + 0.5f);
	int iWidth = (int)(fX + fWidth + 0.5f) - iX;
	int iHeight = (int)(fY + fHeight + 0.5f) - iY;
	iWidth = (iX + iWidth > this->iPixelsWidth) ? this->iPixelsWidth - iX : iWidth;
	iHeight = (iY + iHeight > this->iPixelsHeight) ? this->iPixelsHeight - iY : iHeight;
	if(iWidth <= 0 || iHeight <= 0)
	{
		return;
	}
	if(this->iPlaces == this->iPlaceRoom)
	{
		const int iRoom = this->iPlaceRoom ? this->iPlaceRoom * 2 : 1024;
		PLACE *pNew = (PLACE *)realloc(this->pPlaces, iRoom * sizeof(PLACE));
		if(!pNew)
		{
			return;
		}
		this->pPlaces = pNew;
		this->iPlaceRoom = iRoom;
	}
	PLACE *pPlace = &this->pPlaces[this->iPlaces++];
	pPlace->pNode = pNode;
	pPlace->iX = (short)iX;
	pPlace->iY = (short)iY;
	pPlace->iWidth = (short)iWidth;
	pPlace->iHeight = (short)iHeight;

	if(!pNode->bDirectory)
	{
		this->Shade(iX, iY, iWidth, iHeight, this->pSource ? this->pSource->MapColor(pNode) : MAP_DIRECTORY);
	}
	else if(iWidth > 4 && iHeight > 4 && pNode->pChild && iDepth < 48)
	{
		const float fEdge = (iWidth > 16 && iHeight > 16) ? 1.0f : 0.0f;
		this->Arrange(pNode, fX + fEdge, fY + fEdge, fWidth - 2 * fEdge, fHeight - 2 * fEdge, iDepth + 1);
	}
	else{
		this->Shade(iX, iY, iWidth, iHeight, MAP_DIRECTORY);
	}
}

void TreeMap::Arrange(DISKNODE *pDirectory, float fX, float fY, float fWidth, float fHeight, int iDepth)
{
	if(!pDirectory->uSize || fWidth < 1.0f || fHeight < 1.0f)
	{
		return;
	}
	const float fScale = fWidth * fHeight / (float)pDirectory->uSize; //Pixels for each byte.
	DISKNODE *pFirst = pDirectory->pChild;
	while(pFirst && pFirst->uSize && fWidth >= 0.5f && fHeight >= 0.5f)
	{
		const float fSide = (fWidth < fHeight) ? fWidth : fHeight;
		const float fLargest = (float)pFirst->uSize * fScale;
		float fSum = 0.0f;
		float fWorst = 0.0f;
		DISKNODE *pEnd = pFirst;
		//The children are sorted: the next one is the smallest of the row.
		while(pEnd && pEnd->uSize)
		{
			const float fArea = (float)pEnd->uSize * fScale;
			const float fNew = fSum + fArea;
			const float fWide = fSide * fSide * fLargest / (fNew * fNew);
			const float fThin = fNew * fNew / (fSide * fSide * fArea);
			const float fRatio = (fWide > fThin) ? fWide : fThin;
			if(pEnd != pFirst && fRatio > fWorst)
			{
				break;
			}
			fWorst = fRatio;
			fSum = fNew;
			pEnd = pEnd->pNext;
		}
		const float fThick = fSum / fSide;
		float fAt = 0.0f;
		for(DISKNODE *pNode = pFirst; pNode != pEnd; pNode = pNode->pNext)
		{
			const float fLength = (float)pNode->uSize * fScale / fThick;
			if(fWidth >= fHeight)
			{
				this->Put(pNode, fX, fY + fAt, fThick, fLength, iDepth);
			}
			else{
				this->Put(pNode, fX + fAt, fY, fLength, fThick, iDepth);
			}
			fAt += fLength;
		}
		if(fWidth >= fHeight)
		{
			fX += fThick;
			fWidth -= fThick;
		}
		else{
			fY += fThick;
			fHeight -= fThick;
		}
		pFirst = pEnd;
	}
}

void TreeMap::Render(void)
{
	const int iWidth = this->iWidth;
	const int iHeight = this->iHeight;
	if(iWidth <= 0 || iHeight <= 0)
	{
		return;
	}
	if(iWidth != this->iPixelsWidth || iHeight != this->iPixelsHeight)
	{
		free(this->pPixels);
		this->pPixels = (uint *)malloc((size_t)iWidth * iHeight * sizeof(uint));
		this->iPixelsWidth = this->pPixels ? iWidth : 0;
		this->iPixelsHeight = this->pPixels ? iHeight : 0;
		this->bDrawn = false;
	}
	if(!this->pPixels || this->bDrawn)
	{
		return;
	}
	for(size_t uPixel = 0; uPixel < (size_t)iWidth * iHeight; uPixel++)
	{
		this->pPixels[uPixel] = MAP_BACK;
	}
	this->iPlaces = 0;
	if(this->pRoot)
	{
		this->Put(this->pRoot, 0.0f, 0.0f, (float)iWidth, (float)iHeight, 0);
	}
	this->bDrawn = true;
}

const TreeMap::PLACE *TreeMap::PlaceOf(const DISKNODE *pNode)
{
	for(int iPlace = 0; iPlace < this->iPlaces; iPlace++)
	{
		if(this->pPlaces[iPlace].pNode == pNode)
		{
			return &this->pPlaces[iPlace];
		}
	}
	return NULL;
}

//The deepest one there: what is in a directory was placed after it.
DISKNODE *TreeMap::NodeAt(int iX, int iY)
{
	for(int iPlace = this->iPlaces - 1; iPlace >= 0; iPlace--)
	{
		const PLACE *pPlace = &this->pPlaces[iPlace];
		if(iX >= pPlace->iX && iX < pPlace->iX + pPlace->iWidth && iY >= pPlace->iY && iY < pPlace->iY + pPlace->iHeight)
		{
			return pPlace->pNode;
		}
	}
	return NULL;
}

void TreeMap::OnPaint(Painter *pPainter)
{
	this->Render();
	if(!this->pPixels)
	{
		Control::OnPaint(pPainter);
		return;
	}
	pPainter->DrawPixels(Rect(0, 0, this->iPixelsWidth, this->iPixelsHeight), this->pPixels, this->iPixelsWidth, this->iPixelsHeight);
	const PLACE *pPlace = this->pSelected ? this->PlaceOf(this->pSelected) : NULL;
	if(pPlace)
	{
		pPainter->DrawRect(pPlace->iX, pPlace->iY, pPlace->iWidth, pPlace->iHeight, 0xFFFFFF);
		pPainter->DrawRect(pPlace->iX + 1, pPlace->iY + 1, pPlace->iWidth - 2, pPlace->iHeight - 2, 0x000000);
	}
}

void TreeMap::OnMouseDown(const MOUSEEVENT *pMouse)
{
	DISKNODE *pNode = this->NodeAt(pMouse->iX, pMouse->iY);
	if(pNode)
	{
		this->SetSelected(pNode);
		this->SelectedChanged.Raise(this);
	}
	Control::OnMouseDown(pMouse);
}

void TreeMap::OnMouseMove(const MOUSEEVENT *pMouse)
{
	DISKNODE *pNode = this->NodeAt(pMouse->iX, pMouse->iY);
	if(pNode != this->pHot)
	{
		this->pHot = pNode;
		this->HotChanged.Raise(this);
	}
}

void TreeMap::OnMouseLeave(void)
{
	Control::OnMouseLeave();
	if(this->pHot)
	{
		this->pHot = NULL;
		this->HotChanged.Raise(this);
	}
}

void TreeMap::OnDoubleClick(void)
{
	Control::OnDoubleClick();
	if(this->pSelected)
	{
		this->NodeActivated.Raise(this);
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
