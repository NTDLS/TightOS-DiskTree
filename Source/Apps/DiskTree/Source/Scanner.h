////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _DISKTREE_SCANNER_H_
#define _DISKTREE_SCANNER_H_
////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    Scanner: reads a directory and everything in it into a tree of nodes, on a thread of its own.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/Application/API.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////

struct DISKNODE {
	DISKNODE *pParent;
	DISKNODE *pChild;		//The largest one first.
	DISKNODE *pNext;
	ui64 uSize;				//Of a directory: of everything in it.
	uint uFiles;			//In it, also further down.
	uint uFolders;
	SYSFILETIME Modified;
	bool bDirectory;
	bool bExpanded;			//For the tree.
	char sName[1];			//As long as the name. Of the first one: the whole path.
};

class Scanner {
public:
	Scanner(void);
	~Scanner(void);

	//Releases the tree of before and reads this one. False if the thread did not start.
	bool Start(const char *sPath);
	void Stop(void);						//Returns when the thread has ended. The tree has what was read.
	bool Running(void);						//Root() may only be used when this is false.

	DISKNODE *Root(void) { return this->pRoot; }
	uint Files(void) { return this->uFiles; }		//Also while it runs.
	uint Folders(void) { return this->uFolders; }
	ui64 Bytes(void) { return this->uBytes; }
	uint Milliseconds(void) { return this->uMilliseconds; }
	const char *Current(void) { return this->sCurrent; }	//The directory that is being read. For display only.

	//The complete path of a node. sOut has APPLICATION_MAX_PATH bytes. False if it is longer.
	static bool PathOf(const DISKNODE *pNode, char *sOut);
	//Takes a node out of the tree, after it was deleted, and updates the sizes above it. Its memory stays until the next Start().
	static void Remove(DISKNODE *pNode);

private:
	static int ThreadProc(void *pArgument);
	DISKNODE *NewNode(const char *sName);
	void Read(DISKNODE *pDirectory, char *sPath, int iDepth);
	static DISKNODE *Sort(DISKNODE *pList);
	void Release(void);

	DISKNODE *pRoot;
	void **pBlocks;			//The memory of the nodes.
	uint uBlocks;
	uint uUsed;				//Bytes of the last block.
	uint uThread;
	volatile bool bStop;
	volatile bool bDone;
	volatile uint uFiles;
	volatile uint uFolders;
	volatile ui64 uBytes;
	uint uStarted;
	uint uMilliseconds;
	char sCurrent[APPLICATION_MAX_PATH];
};

////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
