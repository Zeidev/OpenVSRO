#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LString
#include "CNIFTileWnd.h"

// CNIFLattice (RTTI .?AVCNIFLattice@@, sriflib): the NIF twin of CIFLattice. A CNIFTileWnd that fills
// the window with a lattice of its corner pieces: the top-left piece in every cell but the last column
// and row, the top-right piece down the last column, the bottom-left piece along the last row and the
// bottom-right piece in the last cell. Only the four corner pieces are loaded. No own members: sizeof
// 0x78C = CNIFTileWnd (factory CreateObject 0x49C820 allocates 1932 bytes). Runtime-class record
// 0x115E348 (registered by the static initialiser at 0xD64FD1; deleter DestroyObject 0x49C890).
//
// Primary vtable 0xE19A2C (51 slots, CNIFTileWnd's layout); overrides:
//   0 0x49C800 GetClassMetadataAddress   1 0x49C810 GetClassMetadataValue   2 0x49C8D0 ~CNIFLattice
//  13 0x49C920 DispatchEnabledPhases    50 0x49D030 LoadFrameTextures
// Secondary (CNIFTextBoard): only slot 0 0x49D140 (dtor thunk).
class CNIFLattice : public CNIFTileWnd
{
public:
    // --- CNIFTileWnd slot overrides ---
    // slot 0 (0x49C800): the CNIFLattice runtime-class record (0x115E348).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x49C810): the record's +0x0C dword (0x115E354, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: scalar deleting destructor 0x49C8D0 (~CNIFTileWnd 0x4748C0, then MemCacheFree).
    virtual ~CNIFLattice();
    // slot 13 (0x49C920): draw the lattice of corner pieces over the window (at least one column and
    // one row). The CNIFWnd body (overlay quads, text board) is not drawn.
    virtual int DispatchEnabledPhases();
    // slot 50 (0x49D030): load the four corner pieces "<strPath>left_up.ddj", "right_up",
    // "right_down", "left_down"; the edge pieces are left as they are.
    virtual void LoadFrameTextures(LString strPath);

public:
    // Inlined into CreateObject: CNIFTileWnd() (0x474800), then the vftables.
    CNIFLattice();

    // 0x49C820: factory create entry of the runtime-class record: MemCacheAlloc(0x78C) + ctor; NULL
    // when the allocation fails.
    static CNIFLattice* CreateObject();
    // 0x49C890: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFLattice* pObject);

private:
    // Place corner quad nCorner over lattice cell (nCol, nRow) of that corner's own texel size,
    // counted from (fLeft, fTop), and draw it (part of DispatchEnabledPhases).
    void DrawLatticeCell(int nCorner, int nCol, int nRow, float fLeft, float fTop);

    CNIFLattice(const CNIFLattice&);            // not defined
    CNIFLattice& operator=(const CNIFLattice&); // not defined
};

C_ASSERT(sizeof(CNIFLattice) == 0x78C);

// 0x0115E348: the CNIFLattice runtime-class record (defined in CNIFLattice.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CNIFLatticeRuntimeClass;
