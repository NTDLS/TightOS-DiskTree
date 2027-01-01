////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _DISKTREE_DISKTREEFORM_H_
#define _DISKTREE_DISKTREEFORM_H_
////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    The form of DiskTree: the tree of directories, the extensions, the largest files and the treemap.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "GridList.h"
#include "TreeMap.h"
#include "Scanner.h"
#include "DiskTreeFormDesign.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////

#define LARGEST_MAX		1000
#define EXTENSION_SIZE	16

struct TREEROW {
	DISKNODE *pNode;
	int iDepth;
};

struct EXTENSION {
	char sName[EXTENSION_SIZE];		//In lowercase, with the dot. "" for files without one.
	ui64 uSize;
	uint uFiles;
	uint uColor;
};

class DiskTreeForm : public DiskTreeFormDesign, public GridListSource, public TreeMapSource {
public:
	DiskTreeForm(void);
	virtual ~DiskTreeForm(void);

	void Start(const char *sArguments);		//A directory to scan right away, or "".

	virtual int GridRows(GridList *pGrid);
	virtual void GridText(GridList *pGrid, int iRow, int iColumn, char *sOut, uint uSize);
	virtual uint GridShare(GridList *pGrid, int iRow);
	virtual int GridIndent(GridList *pGrid, int iRow);
	virtual int GridMark(GridList *pGrid, int iRow);
	virtual bool GridColor(GridList *pGrid, int iRow, uint *puColor);
	virtual uint MapColor(const DISKNODE *pNode);

protected:
	virtual bool OnClosing(void);
	virtual bool OnPreviewKey(const KEYPRESS *pKey);

	virtual void OnBrowse(Component *pSender);
	virtual void OnScan(Component *pSender);
	virtual void OnViewChanged(Component *pSender);
	virtual void OnSplitterMoved(Component *pSender);
	virtual void OnMenuOpening(Component *pSender);
	virtual void OnRowCommand(Component *pSender);

private:
	void FillDisks(void);
	void Scan(const char *sPath);
	void Finished(void);
	void ShowDisk(const char *sPath);
	void Layout(void);

	void Rebuild(void);				//The rows of the tree, and everything that is made from the nodes.
	void BuildRows(void);
	bool AddRow(DISKNODE *pNode, int iDepth);
	void Collect(DISKNODE *pNode);	//The extensions and the largest files.
	EXTENSION *ExtensionOf(const char *sName, bool bAdd);
	static void ExtensionName(const char *sName, char *sOut);
	void KeepLargest(DISKNODE *pNode);
	void Reveal(DISKNODE *pNode);	//Opens the directories above it and selects it.
	DISKNODE *Current(void);		//The selected node of the list that is displayed.
	void Toggle(void);

	void OnTimer(Component *pSender);
	void OnResized(Component *pSender);
	void OnTreeMark(Component *pSender);
	void OnRowActivated(Component *pSender);
	void OnRowSelected(Component *pSender);
	void OnMapSelected(Component *pSender);
	void OnMapHot(Component *pSender);
	void OnPathChosen(Component *pSender);

	Scanner Reader;
	Timer Ticker;
	bool bScanning;

	TREEROW *pRows;
	int iRows;
	int iRowRoom;

	EXTENSION *pExtensions;		//By size, after Collect().
	int iExtensions;
	int iExtensionRoom;

	DISKNODE *pLargest[LARGEST_MAX];
	int iLargest;

	int iTypesWidth;
	int iMapHeight;
};

////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
