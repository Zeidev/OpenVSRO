#pragma once

#include <stddef.h>           // offsetof
#include "CIFTileWnd.h"

// CIFNormalTile (RTTI .?AVCIFNormalTile@@): a CIFTileWnd that tiles the window with its edge pieces
// (by LoadEdgeTextures slot): the "left" piece in every whole cell, the "top" piece cut to the
// remaining width down the right side, the "bottom" piece cut to the remaining height along the
// bottom and the "right" piece cut to both in the bottom-right corner cell. The corner pieces are
// drawn where they stand. No own members: sizeof 0x7B0 = CIFTileWnd (factory CreateObject 0x8173B0
// allocates 1968 bytes). Runtime-class record 0xEECB74 (registered at 0xD74260 under CIFTileWnd's
// 0xEECBD4).
//
// Primary vtable 0xDD204C (50 slots, CIFTileWnd's layout); overrides:
//   0 0x817340 GetClassMetadataAddress   1 0x8173A0 GetClassMetadataValue   2 0x817420 ~CIFNormalTile
//  10 0x817380 OnCreate                 13 0x817440 DispatchEnabledPhases  27 0x817350 DefaultAccept
// Secondary (CTextBoard, 0xDD2004): only the dtor thunk.
class CIFNormalTile : public CIFTileWnd
{
public:
    // --- CIFTileWnd slot overrides ---
    // slot 0 (0x817340): the CIFNormalTile runtime-class record (0xEECB74).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x8173A0): the record's +0x0C dword (0xEECB80, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x817360 (scalar deleting 0x817420 frees through MemCacheFree).
    virtual ~CIFNormalTile();
    // slot 10 (0x817380): CIFTileWnd::OnCreate; AL=1 (the tile flag is kept, unlike CIFFrame).
    virtual char OnCreate(int nParam);
    // slot 13 (0x817440): draw the corner pieces where they stand, then the tiling (see the .cpp).
    // The CIFWnd body (colour quads, text board) is not drawn.
    virtual int DispatchEnabledPhases();
    // slot 27 (0x817350): never accepts (AL=0), so a tile background does not take the input.
    virtual char DefaultAccept();

public:
    // 0x817320
    CIFNormalTile();

    // 0x8173B0: factory create entry of the runtime-class record: MemCacheAlloc(0x7B0) + ctor; NULL
    // when the allocation fails.
    static CIFNormalTile* CreateObject();
    // 0x817300: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFNormalTile* pObject);

private:
    // Place edge quad nEdge over (fX0, fY0)-(fX1, fY1) and draw it (part of DispatchEnabledPhases).
    void DrawEdgeQuad(int nEdge, float fX0, float fY0, float fX1, float fY1);

    CIFNormalTile(const CIFNormalTile&);            // not defined
    CIFNormalTile& operator=(const CIFNormalTile&); // not defined
};

C_ASSERT(sizeof(CIFNormalTile) == 0x7B0);

// 0x00EECB74: the CIFNormalTile runtime-class record (defined in CIFNormalTile.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIFNormalTileRuntimeClass;
