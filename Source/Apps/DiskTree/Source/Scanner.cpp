////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _DISKTREE_SCANNER_CPP_
#define _DISKTREE_SCANNER_CPP_
////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    Scanner, see Scanner.h.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/STDLib.H"
#include "Common/String.H"
#include "Common/sprintf.H"

#include "Scanner.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////

#define NODE_BLOCK		(256 * 1024)
#define MOST_DEPTH		48
#define ENTRIES_AT_ONCE	16

Scanner::Scanner(void)
{
	this->pRoot = NULL;
	this->pBlocks = NULL;
	this->uBlocks = 0;
	this->uUsed = 0;
	this->uThread = 0;
	this->bStop = false;
	this->bDone = true;
	this->uFiles = 0;
	this->uFolders = 0;
	this->uBytes = 0;
	this->uStarted = 0;
	this->uMilliseconds = 0;
	this->sCurrent[0] = '\0';
}

Scanner::~Scanner(void)
{
	this->Stop();
	this->Release();
}

void Scanner::Release(void)
{
	for(uint uBlock = 0; uBlock < this->uBlocks; uBlock++)
	{
		free(this->pBlocks[uBlock]);
	}
	free(this->pBlocks);
	this->pBlocks = NULL;
	this->uBlocks = 0;
	this->uUsed = 0;
	this->pRoot = NULL;
}

//Many small ones, which are released together.
DISKNODE *Scanner::NewNode(const char *sName)
{
	const uint uLength = (uint)strlen(sName);
	const uint uSize = (uint)(sizeof(DISKNODE) + uLength + 7) & ~7u;
	if(!this->uBlocks || this->uUsed + uSize > NODE_BLOCK)
	{
		void **pNew = (void **)realloc(this->pBlocks, (this->uBlocks + 1) * sizeof(void *));
		if(!pNew)
		{
			return NULL;
		}
		this->pBlocks = pNew;
		this->pBlocks[this->uBlocks] = malloc(NODE_BLOCK);
		if(!this->pBlocks[this->uBlocks])
		{
			return NULL;
		}
		this->uBlocks++;
		this->uUsed = 0;
	}
	DISKNODE *pNode = (DISKNODE *)((byte *)this->pBlocks[this->uBlocks - 1] + this->uUsed);
	this->uUsed += uSize;
	memset(pNode, 0, sizeof(DISKNODE));
	memcpy(pNode->sName, sName, uLength + 1);
	return pNode;
}

bool Scanner::Start(const char *sPath)
{
	this->Stop();
	this->Release();
	this->pRoot = this->NewNode(sPath);
	if(!this->pRoot)
	{
		return false;
	}
	this->pRoot->bDirectory = true;
	this->pRoot->bExpanded = true;
	this->bStop = false;
	this->bDone = false;
	this->uFiles = 0;
	this->uFolders = 0;
	this->uBytes = 0;
	this->uStarted = GetTickCount();
	if(!CreateThread(ThreadProc, this, &this->uThread))
	{
		this->uThread = 0;
		this->bDone = true;
		return false;
	}
	return true;
}

void Scanner::Stop(void)
{
	if(this->uThread)
	{
		int iExitCode;
		this->bStop = true;
		WaitThread(this->uThread, WAIT_FOREVER, &iExitCode);
		this->uThread = 0;
	}
}

bool Scanner::Running(void)
{
	if(this->uThread && this->bDone)
	{
		this->Stop();
	}
	return this->uThread != 0;
}

int Scanner::ThreadProc(void *pArgument)
{
	Scanner *pScanner = (Scanner *)pArgument;
	char sPath[APPLICATION_MAX_PATH];
	snprintf(sPath, sizeof(sPath), "%s", pScanner->pRoot->sName);
	pScanner->Read(pScanner->pRoot, sPath, 0);
	pScanner->uMilliseconds = GetTickCount() - pScanner->uStarted;
	pScanner->bDone = true;
	return 0;
}

//Merge sort, the largest first.
DISKNODE *Scanner::Sort(DISKNODE *pList)
{
	if(!pList || !pList->pNext)
	{
		return pList;
	}
	DISKNODE *pMiddle = pList;
	for(DISKNODE *pEnd = pList->pNext; pEnd && pEnd->pNext; pEnd = pEnd->pNext->pNext)
	{
		pMiddle = pMiddle->pNext;
	}
	DISKNODE *pSecond = pMiddle->pNext;
	pMiddle->pNext = NULL;
	DISKNODE *pFirst = Sort(pList);
	pSecond = Sort(pSecond);
	DISKNODE *pResult = NULL;
	DISKNODE **ppEnd = &pResult;
	while(pFirst && pSecond)
	{
		DISKNODE **ppTake = (pSecond->uSize > pFirst->uSize) ? &pSecond : &pFirst;
		*ppEnd = *ppTake;
		ppEnd = &(*ppTake)->pNext;
		*ppTake = (*ppTake)->pNext;
	}
	*ppEnd = pFirst ? pFirst : pSecond;
	return pResult;
}

//sPath is that of the directory, with APPLICATION_MAX_PATH bytes. It is used for those below, and then as it was.
void Scanner::Read(DISKNODE *pDirectory, char *sPath, int iDepth)
{
	SYSFILEINFO *pEntries = (SYSFILEINFO *)malloc(ENTRIES_AT_ONCE * sizeof(SYSFILEINFO));
	if(!pEntries)
	{
		return;
	}
	snprintf(this->sCurrent, sizeof(this->sCurrent), "%s", sPath);
	uint uPosition = 0;
	uint uRead;
	while(!this->bStop && (uRead = FileSystem::ReadDirectory(sPath, &uPosition, pEntries, ENTRIES_AT_ONCE)) != 0 && uRead != FILE_ERROR)
	{
		for(uint uEntry = 0; uEntry < uRead; uEntry++)
		{
			const SYSFILEINFO *pEntry = &pEntries[uEntry];
			if(strcmp(pEntry->sName, ".") == 0 || strcmp(pEntry->sName, "..") == 0)
			{
				continue;
			}
			DISKNODE *pNode = this->NewNode(pEntry->sName);
			if(!pNode)
			{
				this->bStop = true;
				break;
			}
			pNode->pParent = pDirectory;
			pNode->pNext = pDirectory->pChild;
			pDirectory->pChild = pNode;
			pNode->Modified = pEntry->Modified;
			pNode->bDirectory = (pEntry->uAttributes & FILEATTRIB_DIRECTORY) != 0;
			if(pNode->bDirectory)
			{
				this->uFolders++;
			}
			else{
				pNode->uSize = pEntry->uSize;
				this->uFiles++;
				this->uBytes += pEntry->uSize;
			}
		}
	}
	free(pEntries);

	const int iLength = (int)strlen(sPath);
	for(DISKNODE *pNode = pDirectory->pChild; pNode; pNode = pNode->pNext)
	{
		if(pNode->bDirectory)
		{
			const char *sBetween = (iLength && sPath[iLength - 1] == '\\') ? "" : "\\";
			if(!this->bStop && iDepth < MOST_DEPTH && iLength + strlen(pNode->sName) + 2 < APPLICATION_MAX_PATH)
			{
				snprintf(sPath + iLength, APPLICATION_MAX_PATH - iLength, "%s%s", sBetween, pNode->sName);
				this->Read(pNode, sPath, iDepth + 1);
				sPath[iLength] = '\0';
			}
			pDirectory->uFolders += pNode->uFolders + 1;
			pDirectory->uFiles += pNode->uFiles;
		}
		else{
			pDirectory->uFiles++;
		}
		pDirectory->uSize += pNode->uSize;
	}
	pDirectory->pChild = Sort(pDirectory->pChild);
}

bool Scanner::PathOf(const DISKNODE *pNode, char *sOut)
{
	if(!pNode->pParent)
	{
		snprintf(sOut, APPLICATION_MAX_PATH, "%s", pNode->sName);
		return true;
	}
	if(!PathOf(pNode->pParent, sOut))
	{
		return false;
	}
	const int iLength = (int)strlen(sOut);
	if(iLength + strlen(pNode->sName) + 2 > APPLICATION_MAX_PATH)
	{
		return false;
	}
	snprintf(sOut + iLength, APPLICATION_MAX_PATH - iLength, "%s%s", (sOut[iLength - 1] == '\\') ? "" : "\\", pNode->sName);
	return true;
}

void Scanner::Remove(DISKNODE *pNode)
{
	DISKNODE *pParent = pNode->pParent;
	if(!pParent)
	{
		return;
	}
	DISKNODE **ppLink = &pParent->pChild;
	while(*ppLink && *ppLink != pNode)
	{
		ppLink = &(*ppLink)->pNext;
	}
	if(*ppLink)
	{
		*ppLink = pNode->pNext;
	}
	const uint uFiles = pNode->bDirectory ? pNode->uFiles : 1;
	const uint uFolders = pNode->bDirectory ? pNode->uFolders + 1 : 0;
	for(; pParent; pParent = pParent->pParent)
	{
		pParent->uSize -= pNode->uSize;
		pParent->uFiles -= uFiles;
		pParent->uFolders -= uFolders;
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
