////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _DISKTREE_DISKTREEFORM_CPP_
#define _DISKTREE_DISKTREEFORM_CPP_
////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    DiskTreeForm, see DiskTreeForm.h.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/STDLib.H"
#include "Common/String.H"
#include "Common/sprintf.H"
#include "Common/Application/API.h"
#include "Common/Associations/FileAssociations.h"
#include "Common/Trash/Trash.h"

#include "DiskTreeForm.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////

#define TOP_HEIGHT		38
#define VIEWS_HEIGHT	24
#define BAR_SIZE		4

#define TREE_COLUMNS	6

//For the largest extensions, the last one for all others.
static const uint gColors[] = { 0x4A86E8, 0xE0504A, 0x50B060, 0xE8B030, 0x9C5CD0, 0x30B8C0, 0xE87830, 0xD860A0, 0x90B830, 0x7070E0, 0x909498 };
#define COLOR_COUNT		((int)(sizeof(gColors) / sizeof(gColors[0])))

////////////////////////////////////////////////////////////////////////////////////////////////////////

//Of 1000.
static uint ShareOf(ui64 uPart, ui64 uAll)
{
	return uAll ? (uint)((uPart * 1000 + uAll / 2) / uAll) : 0;
}

static void ShareText(char *sOut, uint uSize, uint uShare)
{
	snprintf(sOut, uSize, "%u.%u%%", uShare / 10, uShare % 10);
}

static void SizeText(char *sOut, uint uSize, ui64 uBytes)
{
	FileSizeText(sOut, uSize, uBytes);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////

DiskTreeForm::DiskTreeForm(void)
{
	this->bScanning = false;
	this->pRows = NULL;
	this->iRows = 0;
	this->iRowRoom = 0;
	this->pExtensions = NULL;
	this->iExtensions = 0;
	this->iExtensionRoom = 0;
	this->iLargest = 0;
	this->iTypesWidth = 300;
	this->iMapHeight = 240;

	this->SetStatusBar(&this->Status);
	this->Tree.AddColumn("Name", 220);
	this->Tree.AddColumn("% of parent", 100, false, true);
	this->Tree.AddColumn("Size", 90, true);
	this->Tree.AddColumn("Files", 70, true);
	this->Tree.AddColumn("Folders", 70, true);
	this->Tree.AddColumn("Modified", 165);
	this->Largest.AddColumn("Name", 240);
	this->Largest.AddColumn("Size", 90, true);
	this->Largest.AddColumn("Modified", 165);
	this->Largest.AddColumn("Folder", 500);
	this->Types.AddColumn("Extension", 100);
	this->Types.AddColumn("%", 70, false, true);
	this->Types.AddColumn("Size", 80, true);
	this->Types.AddColumn("Files", 60, true);
	GridList *pGrids[] = { &this->Tree, &this->Largest, &this->Types };
	for(int iGrid = 0; iGrid < 3; iGrid++)
	{
		pGrids[iGrid]->SetSource(this);
	}
	this->Tree.SetContextMenu(&this->RowMenu);
	this->Largest.SetContextMenu(&this->RowMenu);
	this->Map.SetContextMenu(&this->RowMenu);
	this->Map.SetSource(this);

	this->Tree.MarkClicked.Add(this, &DiskTreeForm::OnTreeMark);
	this->Tree.RowActivated.Add(this, &DiskTreeForm::OnRowActivated);
	this->Largest.RowActivated.Add(this, &DiskTreeForm::OnRowActivated);
	this->Tree.SelectedRowChanged.Add(this, &DiskTreeForm::OnRowSelected);
	this->Largest.SelectedRowChanged.Add(this, &DiskTreeForm::OnRowSelected);
	this->Map.SelectedChanged.Add(this, &DiskTreeForm::OnMapSelected);
	this->Map.HotChanged.Add(this, &DiskTreeForm::OnMapHot);
	this->Map.NodeActivated.Add(this, &DiskTreeForm::OnRowActivated);
	this->PathBox.SelectedIndexChanged.Add(this, &DiskTreeForm::OnPathChosen);
	this->Resize.Add(this, &DiskTreeForm::OnResized);
	this->Ticker.Tick.Add(this, &DiskTreeForm::OnTimer);
	this->Ticker.SetInterval(200);
}

DiskTreeForm::~DiskTreeForm(void)
{
	free(this->pRows);
	free(this->pExtensions);
}

void DiskTreeForm::Start(const char *sArguments)
{
	this->FillDisks();
	this->Layout();
	char sPath[APPLICATION_MAX_PATH];
	char sFull[APPLICATION_MAX_PATH];
	snprintf(sPath, sizeof(sPath), "%s", sArguments);
	const int iLength = (int)strlen(sPath);
	if(iLength > 1 && sPath[0] == '"' && sPath[iLength - 1] == '"')
	{
		sPath[iLength - 1] = '\0';
		memmove(sPath, sPath + 1, iLength);
	}
	if(sPath[0] && FullPath(sPath, sFull))
	{
		this->PathBox.SetText(sFull);
		this->Scan(sFull);
	}
	this->ScanButton.Focus();
}

void DiskTreeForm::FillDisks(void)
{
	SYSDISKINFO Disks[26];
	const uint uCount = FileSystem::ListDisks(Disks, 26);
	for(uint uDisk = 0; uDisk < uCount && uDisk != FILE_ERROR; uDisk++)
	{
		const char sRoot[] = { Disks[uDisk].cLetter, ':', '\\', '\0' };
		this->PathBox.Add(sRoot);
	}
	if(this->PathBox.Count())
	{
		this->PathBox.SetText("C:\\");
		this->ShowDisk("C:\\");
	}
}

//How full the disk of the path is.
void DiskTreeForm::ShowDisk(const char *sPath)
{
	SYSDISKINFO Disks[26];
	const uint uCount = FileSystem::ListDisks(Disks, 26);
	for(uint uDisk = 0; uDisk < uCount && uDisk != FILE_ERROR; uDisk++)
	{
		if(ToUpper(Disks[uDisk].cLetter) == ToUpper(sPath[0]) && Disks[uDisk].uCapacity)
		{
			char sUsed[32];
			char sFree[32];
			char sAll[32];
			char sText[128];
			SizeText(sAll, sizeof(sAll), Disks[uDisk].uCapacity);
			SizeText(sUsed, sizeof(sUsed), Disks[uDisk].uCapacity - Disks[uDisk].uFree);
			SizeText(sFree, sizeof(sFree), Disks[uDisk].uFree);
			snprintf(sText, sizeof(sText), "%c:  %s, used %s, free %s", ToUpper(sPath[0]), sAll, sUsed, sFree);
			this->InfoLabel.SetText(sText);
			return;
		}
	}
	this->InfoLabel.SetText("");
}

void DiskTreeForm::OnPathChosen(Component *pSender)
{
	this->ShowDisk(this->PathBox.Text());
}

void DiskTreeForm::OnBrowse(Component *pSender)
{
	DirectoryDialog Dialog;
	if(Dialog.ShowDialog(this) == DIALOG_OK)
	{
		this->PathBox.SetText(Dialog.FileName());
		this->Scan(Dialog.FileName());
	}
}

void DiskTreeForm::OnScan(Component *pSender)
{
	if(this->bScanning)
	{
		this->Reader.Stop();
		this->Finished();
		return;
	}
	this->Scan(this->PathBox.Text());
}

void DiskTreeForm::Scan(const char *sPath)
{
	char sFull[APPLICATION_MAX_PATH];
	SYSFILEINFO Info;
	const bool bRoot = sPath[0] && sPath[1] == ':' && (!sPath[2] || (sPath[2] == '\\' && !sPath[3]));
	if(bRoot)
	{
		snprintf(sFull, sizeof(sFull), "%c:\\", ToUpper(sPath[0]));
	}
	else if(!FullPath(sPath, sFull) || !FileSystem::GetFileInfo(sFull, &Info) || !(Info.uAttributes & FILEATTRIB_DIRECTORY))
	{
		MessageBox::Show(this, "There is no such directory.", "DiskTree", MB_OK, ICON_ERROR);
		return;
	}
	this->Reader.Stop();
	this->iRows = 0;
	this->iExtensions = 0;
	this->iLargest = 0;
	this->Tree.Reload();
	this->Types.Reload();
	this->Largest.Reload();
	this->Map.SetRoot(NULL);
	this->ShowDisk(sFull);
	if(!this->Reader.Start(sFull))
	{
		this->Status.SetText("There is not enough memory.");
		return;
	}
	this->bScanning = true;
	this->ScanButton.SetText("Stop");
	this->Ticker.Start();
}

void DiskTreeForm::OnTimer(Component *pSender)
{
	if(!this->bScanning)
	{
		this->Ticker.Stop();
		return;
	}
	if(!this->Reader.Running())
	{
		this->Finished();
		return;
	}
	char sSize[32];
	char sText[64];
	SizeText(sSize, sizeof(sSize), this->Reader.Bytes());
	snprintf(sText, sizeof(sText), "%u files, %u folders, %s", this->Reader.Files(), this->Reader.Folders(), sSize);
	this->Status.SetPanelText(this->CountPanel, sText);
	this->Status.SetText(this->Reader.Current());
}

void DiskTreeForm::Finished(void)
{
	this->bScanning = false;
	this->Ticker.Stop();
	this->ScanButton.SetText("Scan");
	this->Rebuild();
	char sSize[32];
	char sText[96];
	SizeText(sSize, sizeof(sSize), this->Reader.Bytes());
	snprintf(sText, sizeof(sText), "%u files, %u folders, %s", this->Reader.Files(), this->Reader.Folders(), sSize);
	this->Status.SetPanelText(this->CountPanel, sText);
	snprintf(sText, sizeof(sText), "Scanned in %u.%u seconds.", this->Reader.Milliseconds() / 1000, this->Reader.Milliseconds() / 100 % 10);
	this->Status.SetText(sText);
	this->Tree.Focus();
}

bool DiskTreeForm::OnClosing(void)
{
	this->Reader.Stop();
	return true;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////
//What is made from the nodes:

bool DiskTreeForm::AddRow(DISKNODE *pNode, int iDepth)
{
	if(this->iRows == this->iRowRoom)
	{
		const int iRoom = this->iRowRoom ? this->iRowRoom * 2 : 256;
		TREEROW *pNew = (TREEROW *)realloc(this->pRows, iRoom * sizeof(TREEROW));
		if(!pNew)
		{
			return false;
		}
		this->pRows = pNew;
		this->iRowRoom = iRoom;
	}
	this->pRows[this->iRows].pNode = pNode;
	this->pRows[this->iRows++].iDepth = iDepth;
	if(pNode->bExpanded)
	{
		for(DISKNODE *pChild = pNode->pChild; pChild; pChild = pChild->pNext)
		{
			if(!this->AddRow(pChild, iDepth + 1))
			{
				return false;
			}
		}
	}
	return true;
}

void DiskTreeForm::BuildRows(void)
{
	this->iRows = 0;
	if(this->Reader.Root())
	{
		this->AddRow(this->Reader.Root(), 0);
	}
	this->Tree.Reload();
}

void DiskTreeForm::ExtensionName(const char *sName, char *sOut)
{
	const char *sDot = NULL;
	for(const char *sChar = sName + 1; sName[0] && *sChar; sChar++)
	{
		sDot = (*sChar == '.') ? sChar : sDot;
	}
	int iLength = 0;
	for(; sDot && sDot[iLength] && iLength < EXTENSION_SIZE - 1; iLength++)
	{
		sOut[iLength] = ToLower(sDot[iLength]);
	}
	sOut[iLength] = '\0';
}

EXTENSION *DiskTreeForm::ExtensionOf(const char *sName, bool bAdd)
{
	char sExtension[EXTENSION_SIZE];
	ExtensionName(sName, sExtension);
	for(int iIndex = 0; iIndex < this->iExtensions; iIndex++)
	{
		if(strcmp(this->pExtensions[iIndex].sName, sExtension) == 0)
		{
			return &this->pExtensions[iIndex];
		}
	}
	if(!bAdd)
	{
		return NULL;
	}
	if(this->iExtensions == this->iExtensionRoom)
	{
		const int iRoom = this->iExtensionRoom ? this->iExtensionRoom * 2 : 64;
		EXTENSION *pNew = (EXTENSION *)realloc(this->pExtensions, iRoom * sizeof(EXTENSION));
		if(!pNew)
		{
			return NULL;
		}
		this->pExtensions = pNew;
		this->iExtensionRoom = iRoom;
	}
	EXTENSION *pExtension = &this->pExtensions[this->iExtensions++];
	memset(pExtension, 0, sizeof(EXTENSION));
	strcpy(pExtension->sName, sExtension);
	pExtension->uColor = gColors[COLOR_COUNT - 1];
	return pExtension;
}

//pLargest is a heap with the smallest one first.
void DiskTreeForm::KeepLargest(DISKNODE *pNode)
{
	int iAt;
	if(this->iLargest < LARGEST_MAX)
	{
		iAt = this->iLargest++;
		while(iAt > 0 && this->pLargest[(iAt - 1) / 2]->uSize > pNode->uSize)
		{
			this->pLargest[iAt] = this->pLargest[(iAt - 1) / 2];
			iAt = (iAt - 1) / 2;
		}
	}
	else if(pNode->uSize > this->pLargest[0]->uSize)
	{
		iAt = 0;
		for(int iChild = 1; iChild < this->iLargest; iChild = iAt * 2 + 1)
		{
			iChild += (iChild + 1 < this->iLargest && this->pLargest[iChild + 1]->uSize < this->pLargest[iChild]->uSize) ? 1 : 0;
			if(this->pLargest[iChild]->uSize >= pNode->uSize)
			{
				break;
			}
			this->pLargest[iAt] = this->pLargest[iChild];
			iAt = iChild;
		}
	}
	else{
		return;
	}
	this->pLargest[iAt] = pNode;
}

void DiskTreeForm::Collect(DISKNODE *pNode)
{
	for(DISKNODE *pChild = pNode->pChild; pChild; pChild = pChild->pNext)
	{
		if(pChild->bDirectory)
		{
			this->Collect(pChild);
			continue;
		}
		EXTENSION *pExtension = this->ExtensionOf(pChild->sName, true);
		if(pExtension)
		{
			pExtension->uSize += pChild->uSize;
			pExtension->uFiles++;
		}
		this->KeepLargest(pChild);
	}
}

void DiskTreeForm::Rebuild(void)
{
	this->iExtensions = 0;
	this->iLargest = 0;
	if(this->Reader.Root())
	{
		this->Collect(this->Reader.Root());
	}
	//By size, the largest first. There are never many.
	for(int iIndex = 1; iIndex < this->iExtensions; iIndex++)
	{
		const EXTENSION Moved = this->pExtensions[iIndex];
		int iAt = iIndex;
		for(; iAt > 0 && this->pExtensions[iAt - 1].uSize < Moved.uSize; iAt--)
		{
			this->pExtensions[iAt] = this->pExtensions[iAt - 1];
		}
		this->pExtensions[iAt] = Moved;
	}
	for(int iIndex = 0; iIndex < this->iExtensions && iIndex < COLOR_COUNT - 1; iIndex++)
	{
		this->pExtensions[iIndex].uColor = gColors[iIndex];
	}
	//The heap into the order of the list: the largest first.
	for(int iIndex = 1; iIndex < this->iLargest; iIndex++)
	{
		DISKNODE *pMoved = this->pLargest[iIndex];
		int iAt = iIndex;
		for(; iAt > 0 && this->pLargest[iAt - 1]->uSize < pMoved->uSize; iAt--)
		{
			this->pLargest[iAt] = this->pLargest[iAt - 1];
		}
		this->pLargest[iAt] = pMoved;
	}
	this->BuildRows();
	this->Tree.SetSelectedRow(this->iRows ? 0 : -1);
	this->Types.Reload();
	this->Largest.Reload();
	this->Map.SetRoot(this->Reader.Root());
}

////////////////////////////////////////////////////////////////////////////////////////////////////////
//What the lists and the map ask:

int DiskTreeForm::GridRows(GridList *pGrid)
{
	return (pGrid == &this->Tree) ? this->iRows : (pGrid == &this->Types) ? this->iExtensions : this->iLargest;
}

void DiskTreeForm::GridText(GridList *pGrid, int iRow, int iColumn, char *sOut, uint uSize)
{
	if(pGrid == &this->Types)
	{
		const EXTENSION *pExtension = &this->pExtensions[iRow];
		switch(iColumn)
		{
			case 0:	snprintf(sOut, uSize, "%s", pExtension->sName[0] ? pExtension->sName : "(none)"); break;
			case 1:	ShareText(sOut, uSize, this->GridShare(pGrid, iRow)); break;
			case 2:	SizeText(sOut, uSize, pExtension->uSize); break;
			case 3:	snprintf(sOut, uSize, "%u", pExtension->uFiles); break;
		}
		return;
	}
	const DISKNODE *pNode = (pGrid == &this->Tree) ? this->pRows[iRow].pNode : this->pLargest[iRow];
	if(pGrid == &this->Largest)
	{
		//The same columns as the tree has them.
		if(iColumn == 3)
		{
			Scanner::PathOf(pNode->pParent, sOut);
			return;
		}
		iColumn = (iColumn == 1) ? 2 : (iColumn == 2) ? 5 : 0;
	}
	switch(iColumn)
	{
		case 0:	snprintf(sOut, uSize, "%s", pNode->sName); break;
		case 1:	ShareText(sOut, uSize, this->GridShare(pGrid, iRow)); break;
		case 2:	SizeText(sOut, uSize, pNode->uSize); break;
		case 3:
			if(pNode->bDirectory)
			{
				snprintf(sOut, uSize, "%u", pNode->uFiles);
			}
			break;
		case 4:
			if(pNode->bDirectory)
			{
				snprintf(sOut, uSize, "%u", pNode->uFolders);
			}
			break;
		case 5:
			if(pNode->pParent)
			{
				Application::Prefs()->FormatFileTime(&pNode->Modified, sOut, uSize);
			}
			break;
	}
}

uint DiskTreeForm::GridShare(GridList *pGrid, int iRow)
{
	if(pGrid == &this->Types)
	{
		return ShareOf(this->pExtensions[iRow].uSize, this->Reader.Root()->uSize);
	}
	const DISKNODE *pNode = this->pRows[iRow].pNode;
	return pNode->pParent ? ShareOf(pNode->uSize, pNode->pParent->uSize) : 1000;
}

int DiskTreeForm::GridIndent(GridList *pGrid, int iRow)
{
	return (pGrid == &this->Tree) ? this->pRows[iRow].iDepth : 0;
}

int DiskTreeForm::GridMark(GridList *pGrid, int iRow)
{
	if(pGrid != &this->Tree || !this->pRows[iRow].pNode->pChild)
	{
		return GRIDMARK_NONE;
	}
	return this->pRows[iRow].pNode->bExpanded ? GRIDMARK_OPEN : GRIDMARK_CLOSED;
}

bool DiskTreeForm::GridColor(GridList *pGrid, int iRow, uint *puColor)
{
	if(pGrid == &this->Types)
	{
		*puColor = this->pExtensions[iRow].uColor;
		return true;
	}
	const DISKNODE *pNode = (pGrid == &this->Tree) ? this->pRows[iRow].pNode : this->pLargest[iRow];
	*puColor = pNode->bDirectory ? 0xD8B060 : this->MapColor(pNode);
	return true;
}

uint DiskTreeForm::MapColor(const DISKNODE *pNode)
{
	const EXTENSION *pExtension = this->ExtensionOf(pNode->sName, false);
	return pExtension ? pExtension->uColor : gColors[COLOR_COUNT - 1];
}

////////////////////////////////////////////////////////////////////////////////////////////////////////
//Selecting:

void DiskTreeForm::Toggle(void)
{
	const int iRow = this->Tree.SelectedRow();
	if(iRow >= 0 && iRow < this->iRows && this->pRows[iRow].pNode->pChild)
	{
		this->pRows[iRow].pNode->bExpanded = !this->pRows[iRow].pNode->bExpanded;
		this->BuildRows();
	}
}

void DiskTreeForm::OnTreeMark(Component *pSender)
{
	this->Toggle();
}

void DiskTreeForm::Reveal(DISKNODE *pNode)
{
	for(DISKNODE *pAbove = pNode->pParent; pAbove; pAbove = pAbove->pParent)
	{
		pAbove->bExpanded = true;
	}
	this->BuildRows();
	for(int iRow = 0; iRow < this->iRows; iRow++)
	{
		if(this->pRows[iRow].pNode == pNode)
		{
			this->Tree.SetSelectedRow(iRow);
			break;
		}
	}
}

DISKNODE *DiskTreeForm::Current(void)
{
	if(this->bScanning)
	{
		return NULL;
	}
	if(this->Map.Focused())
	{
		return this->Map.Selected();
	}
	const bool bLargest = this->Views.SelectedIndex() == 1;
	const int iRow = bLargest ? this->Largest.SelectedRow() : this->Tree.SelectedRow();
	if(iRow < 0 || iRow >= (bLargest ? this->iLargest : this->iRows))
	{
		return NULL;
	}
	return bLargest ? this->pLargest[iRow] : this->pRows[iRow].pNode;
}

void DiskTreeForm::OnRowSelected(Component *pSender)
{
	DISKNODE *pNode = this->Current();
	if(pNode)
	{
		char sPath[APPLICATION_MAX_PATH];
		this->Map.SetSelected(pNode);
		Scanner::PathOf(pNode, sPath);
		this->Status.SetText(sPath);
	}
}

void DiskTreeForm::OnMapSelected(Component *pSender)
{
	this->Map.Focus();
	DISKNODE *pNode = this->Map.Selected();
	if(pNode && this->Views.SelectedIndex() == 0)
	{
		this->Reveal(pNode);
	}
}

//The file under the mouse, or else the selected one.
void DiskTreeForm::OnMapHot(Component *pSender)
{
	const DISKNODE *pNode = this->Map.Hot() ? this->Map.Hot() : this->Map.Selected();
	if(pNode)
	{
		char sPath[APPLICATION_MAX_PATH];
		char sSize[32];
		char sText[APPLICATION_MAX_PATH + 40];
		Scanner::PathOf(pNode, sPath);
		SizeText(sSize, sizeof(sSize), pNode->uSize);
		snprintf(sText, sizeof(sText), "%s  (%s)", sPath, sSize);
		this->Status.SetText(sText);
	}
}

void DiskTreeForm::OnRowActivated(Component *pSender)
{
	DISKNODE *pNode = this->Current();
	if(!pNode)
	{
		return;
	}
	if(pNode->bDirectory)
	{
		this->Toggle();
	}
	else{
		this->OnRowCommand(this->ShowItem);
	}
}

void DiskTreeForm::OnMenuOpening(Component *pSender)
{
	const DISKNODE *pNode = this->Current();
	const bool bNode = pNode != NULL;
	const bool bChild = bNode && pNode->pParent;
	this->OpenItem->SetEnabled(bNode);
	this->ShowItem->SetEnabled(bNode);
	this->CmdItem->SetEnabled(bNode);
	this->CopyPathItem->SetEnabled(bNode);
	this->ScanHereItem->SetEnabled(bNode && pNode->bDirectory);
	this->TrashItem->SetEnabled(bChild);
	this->DeleteItem->SetEnabled(bChild);
}

void DiskTreeForm::OnRowCommand(Component *pSender)
{
	DISKNODE *pNode = this->Current();
	char sPath[APPLICATION_MAX_PATH];
	if(!pNode || !Scanner::PathOf(pNode, sPath))
	{
		return;
	}
	char sDirectory[APPLICATION_MAX_PATH];
	Scanner::PathOf((pNode->bDirectory || !pNode->pParent) ? pNode : pNode->pParent, sDirectory);

	if(pSender == this->CopyPathItem)
	{
		Clipboard::SetText(sPath, strlen(sPath));
	}
	else if(pSender == this->ScanHereItem)
	{
		this->PathBox.SetText(sPath);
		this->Scan(sPath);
	}
	else if(pSender == this->OpenItem || pSender == this->ShowItem || pSender == this->CmdItem)
	{
		char sApplication[APPLICATION_MAX_PATH];
		char sArguments[PATH_ARGUMENT_SIZE];
		char sWhy[ASSOCIATIONS_WHY_SIZE];
		sArguments[0] = '\0';
		bool bFound;
		if(pSender == this->OpenItem && !pNode->bDirectory)
		{
			bFound = FileAssociations::Find(sPath, sApplication, sWhy);
			AddArgument(sArguments, sizeof(sArguments), sPath);
		}
		else{
			bFound = FindInstalledApplication((pSender == this->CmdItem) ? "Cmd" : "Explore", sApplication);
			if(pSender != this->CmdItem)
			{
				AddArgument(sArguments, sizeof(sArguments), sDirectory);
			}
		}
		uint uId;
		if(!bFound || !StartApplication(sApplication, sArguments, &uId, sDirectory))
		{
			this->Status.SetText("There is no application for that.");
		}
	}
	else if((pSender == this->TrashItem || pSender == this->DeleteItem) && pNode->pParent)
	{
		const bool bForever = pSender == this->DeleteItem;
		char sText[APPLICATION_MAX_PATH + 96];
		char sSize[32];
		SizeText(sSize, sizeof(sSize), pNode->uSize);
		snprintf(sText, sizeof(sText), "%s %s (%s)?%s", bForever ? "Delete" : "Move", sPath, sSize,
			bForever ? " It can not be restored." : " It goes to the recycle bin.");
		if(MessageBox::Show(this, sText, "DiskTree", MB_YESNO, bForever ? ICON_WARNING : ICON_QUESTION) != DIALOG_YES)
		{
			return;
		}
		this->SetBusy(true);
		const bool bDone = !bForever ? TrashBin::Put(sPath)
			: pNode->bDirectory ? FileSystem::DeleteTree(sPath) : FileSystem::DeleteFile(sPath);
		this->SetBusy(false);
		if(!bDone)
		{
			MessageBox::Show(this, FileSystem::LastErrorText(), "DiskTree", MB_OK, ICON_ERROR);
			return;
		}
		Scanner::Remove(pNode);
		const int iRow = this->Tree.SelectedRow();
		this->Rebuild();
		this->Tree.SetSelectedRow((iRow < this->iRows) ? iRow : this->iRows - 1);
		this->ShowDisk(sPath);
		const DISKNODE *pRoot = this->Reader.Root();
		char sCount[96];
		SizeText(sSize, sizeof(sSize), pRoot->uSize);
		snprintf(sCount, sizeof(sCount), "%u files, %u folders, %s", pRoot->uFiles, pRoot->uFolders, sSize);
		this->Status.SetPanelText(this->CountPanel, sCount);
		this->Status.SetText(bForever ? "Deleted." : "Moved to the recycle bin.");
	}
}

bool DiskTreeForm::OnPreviewKey(const KEYPRESS *pKey)
{
	if(pKey->uKey == KEY_F5)
	{
		this->Scan(this->PathBox.Text());
		return true;
	}
	//The shortcuts of the menu, while a list or the map has the keys.
	if(this->Tree.Focused() || this->Largest.Focused() || this->Map.Focused())
	{
		return this->RowMenu.HandleShortcut(pKey);
	}
	return false;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////
//Display:

void DiskTreeForm::Layout(void)
{
	const Rect rContent = this->ContentRect();
	const int iWidth = rContent.iWidth;
	const int iTop = TOP_HEIGHT + VIEWS_HEIGHT;
	const int iBottom = rContent.iY + rContent.iHeight;

	this->Views.SetBounds(0, TOP_HEIGHT, iWidth, VIEWS_HEIGHT);
	this->InfoLabel.SetBounds(450, 10, (iWidth > 460) ? iWidth - 458 : 0, 20);

	int iMap = this->iMapHeight;
	iMap = (iMap > iBottom - iTop - 100) ? iBottom - iTop - 100 : iMap;
	iMap = (iMap < 40) ? 40 : iMap;
	const int iList = iBottom - iTop - iMap - BAR_SIZE;
	int iTypes = this->iTypesWidth;
	iTypes = (iTypes > iWidth - 200) ? iWidth - 200 : iTypes;
	iTypes = (iTypes < 60) ? 60 : iTypes;
	const int iLeft = iWidth - iTypes - BAR_SIZE;

	this->Tree.SetBounds(0, iTop, iLeft, iList);
	this->Largest.SetBounds(0, iTop, iLeft, iList);
	this->TypesBar.SetBounds(iLeft, iTop, BAR_SIZE, iList);
	this->TypesBar.SetLimits(200, iWidth - 60);
	this->Types.SetBounds(iLeft + BAR_SIZE, iTop, iTypes, iList);
	this->MapBar.SetBounds(0, iTop + iList, iWidth, BAR_SIZE);
	this->MapBar.SetLimits(iTop + 100, iBottom - 40);
	this->Map.SetBounds(0, iTop + iList + BAR_SIZE, iWidth, iMap);
}

void DiskTreeForm::OnResized(Component *pSender)
{
	this->Layout();
}

void DiskTreeForm::OnSplitterMoved(Component *pSender)
{
	const Rect rContent = this->ContentRect();
	if(pSender == &this->TypesBar)
	{
		this->iTypesWidth = rContent.iWidth - this->TypesBar.Position() - BAR_SIZE;
	}
	else{
		this->iMapHeight = rContent.iY + rContent.iHeight - this->MapBar.Position() - BAR_SIZE;
	}
	this->Layout();
	this->Invalidate();
}

void DiskTreeForm::OnViewChanged(Component *pSender)
{
	const bool bLargest = this->Views.SelectedIndex() == 1;
	this->Tree.SetVisible(!bLargest);
	this->Largest.SetVisible(bLargest);
	(bLargest ? &this->Largest : &this->Tree)->Focus();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
