#pragma once

#include <stddef.h>           // offsetof
#include "CNIFTileWnd.h"

// CNIFNormalTile (RTTI .?AVCNIFNormalTile@@, sriflib): the NIF twin of CIFNormalTile. A CNIFTileWnd
// that tiles the window with its edge pieces (by LoadEdgeTextures slot): the "left" piece in every
// whole cell, the "top" piece cut to the remaining width down the right side, the "bottom" piece cut
// to the remaining height along the bottom and the "right" piece cut to both in the bottom-right
// corner cell. The corner pieces are drawn where they stand. Nothing is drawn while the "left" piece
// is not loaded. No own members: sizeof 0x78C = CNIFTileWnd (factory CreateObject 0x49BE80 allocates
// 1932 bytes). Runtime-class record 0x115E328 (registered by the static initialiser at 0xD64FA1;
// deleter DestroyObject 0x49BEF0).
//
// Primary vtable 0xE19914 (51 slots, CNIFTileWnd's layout); overrides:
//   0 0x49BE60 GetClassMetadataAddress   1 0x49BE70 GetClassMetadataValue   2 0x49BF30 ~CNIFNormalTile
//  13 0x49BF80 DispatchEnabledPhases
// Secondary (CNIFTextBoard): only slot 0 0x49C7F0 (dtor thunk).
class CNIFNormalTile : public CNIFTileWnd
{
public:
    // --- CNIFTileWnd slot overrides ---
    // slot 0 (0x49BE60): the CNIFNormalTile runtime-class record (0x115E328).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x49BE70): the record's +0x0C dword (0x115E334, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: scalar deleting destructor 0x49BF30 (~CNIFTileWnd 0x4748C0, then MemCacheFree).
    virtual ~CNIFNormalTile();
    // slot 13 (0x49BF80): draw the corner pieces where they stand, then the tiling (see the .cpp).
    // The CNIFWnd body (overlay quads, text board) is not drawn.
    virtual int DispatchEnabledPhases();

public:
    // Inlined into CreateObject: CNIFTileWnd() (0x474800), then the vftables.
    CNIFNormalTile();

    // 0x49BE80: factory create entry of the runtime-class record: MemCacheAlloc(0x78C) + ctor; NULL
    // when the allocation fails.
    static CNIFNormalTile* CreateObject();
    // 0x49BEF0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFNormalTile* pObject);

private:
    // Place edge quad nEdge over (fX0, fY0)-(fX1, fY1) and draw it (part of DispatchEnabledPhases).
    void DrawEdgeQuad(int nEdge, float fX0, float fY0, float fX1, float fY1);

    CNIFNormalTile(const CNIFNormalTile&);            // not defined
    CNIFNormalTile& operator=(const CNIFNormalTile&); // not defined
};

C_ASSERT(sizeof(CNIFNormalTile) == 0x78C);

// 0x0115E328: the CNIFNormalTile runtime-class record (defined in CNIFNormalTile.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CNIFNormalTileRuntimeClass;
