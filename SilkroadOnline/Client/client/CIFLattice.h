#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LString
#include "CIFTileWnd.h"

// CIFLattice (RTTI .?AVCIFLattice@@): a CIFTileWnd that fills the window with a lattice of its corner
// pieces: the top-left piece in every cell but the last column and row, the top-right piece down the
// last column, the bottom-left piece along the last row and the bottom-right piece in the last cell.
// Only the four corner pieces are loaded ("<prefix>left_up.ddj" ...). No own members: sizeof 0x7B0 =
// CIFTileWnd (factory CreateObject 0x816420 allocates 1968 bytes). Runtime-class record 0xEECB34
// (registered at 0xD741B0 under CIFTileWnd's 0xEECBD4).
//
// Primary vtable 0xDD1DFC (50 slots, CIFTileWnd's layout); overrides:
//   0 0x8163D0 GetClassMetadataAddress   1 0x816410 GetClassMetadataValue   2 0x816490 ~CIFLattice
//  13 0x8165A0 DispatchEnabledPhases    49 0x8164B0 LoadFrameTextures
// Secondary (CTextBoard, 0xDD1DB4): only slot 0 0x816400 (dtor thunk).
class CIFLattice : public CIFTileWnd
{
public:
    // --- CIFTileWnd slot overrides ---
    // slot 0 (0x8163D0): the CIFLattice runtime-class record (0xEECB34).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x816410): the record's +0x0C dword (0xEECB40, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x8163E0 (scalar deleting 0x816490 frees through MemCacheFree).
    virtual ~CIFLattice();
    // slot 13 (0x8165A0): draw the corner quads where they stand, then the lattice of corner pieces
    // over the window. The CIFWnd body (colour quads, text board) is not drawn.
    virtual int DispatchEnabledPhases();
    // slot 49 (0x8164B0): load the four corner pieces "<strPath>left_up.ddj", "right_up",
    // "right_down", "left_down"; the edge pieces are left as they are.
    virtual void LoadFrameTextures(LString strPath);

public:
    // 0x8163B0
    CIFLattice();

    // 0x816420: factory create entry of the runtime-class record: MemCacheAlloc(0x7B0) + ctor; NULL
    // when the allocation fails.
    static CIFLattice* CreateObject();
    // 0x816390: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFLattice* pObject);

private:
    // Place corner quad nCorner over lattice cell (nCol, nRow) of that corner's own texel size,
    // counted from (fLeft, fTop), and draw it (part of DispatchEnabledPhases).
    void DrawLatticeCell(int nCorner, int nCol, int nRow, float fLeft, float fTop);

    CIFLattice(const CIFLattice&);            // not defined
    CIFLattice& operator=(const CIFLattice&); // not defined
};

C_ASSERT(sizeof(CIFLattice) == 0x7B0);

// 0x00EECB34: the CIFLattice runtime-class record (defined in CIFLattice.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIFLatticeRuntimeClass;
