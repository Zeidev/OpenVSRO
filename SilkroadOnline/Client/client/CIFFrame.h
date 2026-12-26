#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LString
#include "CIFTileWnd.h"

// CIFFrame (RTTI .?AVCIFFrame@@): the standard framed interface window. A CIFTileWnd whose frame is
// loaded from one texture folder prefix (the eight "<prefix>left_up.ddj" ... pieces) and drawn with
// the corner pieces in the corners and the edge pieces repeated along the four sides (the last tile
// of a side cut to the remaining length). No own members: sizeof 0x7B0 = CIFTileWnd (factory
// CreateObject 0x815270 allocates 1968 bytes; CIFMainFrame's first field sits at +0x7B0). Runtime-
// class record 0xEECB14 (registered at 0xD74160 under CIFTileWnd's 0xEECBD4).
//
// Primary vtable 0xDD1CDC (50 slots, same layout as CIFTileWnd's); overrides:
//   0 0x815200 GetClassMetadataAddress   1 0x815260 GetClassMetadataValue   2 0x8152E0 ~CIFFrame
//  10 0x815230 OnCreate                 13 0x815490 DispatchEnabledPhases  49 0x815300 LoadFrameTextures
// Secondary (CTextBoard, 0xDD1C94): only slot 0 0x815250 (dtor thunk); slot 13 stays CIFTileWnd's.
class CIFFrame : public CIFTileWnd
{
public:
    // --- CIFTileWnd slot overrides ---
    // slot 0 (0x815200): the CIFFrame runtime-class record (0xEECB14).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x815260): the record's +0x0C dword (0xEECB20, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x815210 (scalar deleting 0x8152E0 frees through MemCacheFree).
    virtual ~CIFFrame();
    // slot 10 (0x815230): CIFTileWnd::OnCreate, then clear the tile flag; AL=1.
    virtual char OnCreate(int nParam);
    // slot 13 (0x815490): draw the frame: the four corner pieces, then the top, bottom, left and right
    // edge pieces tiled between them. The CIFWnd body (colour quads, text board) is not drawn.
    virtual int DispatchEnabledPhases();
    // slot 49 (0x815300): load the eight pieces "<strPath>left_up.ddj", "right_up", "right_down",
    // "left_down" (corners) and "left_side", "mid_up", "right_side", "mid_down" (edges).
    virtual void LoadFrameTextures(LString strPath);

public:
    // 0x8151E0
    CIFFrame();

    // 0x815270: factory create entry of the runtime-class record: MemCacheAlloc(0x7B0) + ctor; NULL
    // when the allocation fails.
    static CIFFrame* CreateObject();
    // 0x8151C0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFFrame* pObject);

private:
    // Draw one edge piece repeated along a side (part of DispatchEnabledPhases).
    void DrawEdgeTiles(int nEdge, bool bVertical, float fAcrossFrom, float fAcrossTo, double dAlongStart,
                       int nSpan, int nTileLength);

    CIFFrame(const CIFFrame&);            // not defined
    CIFFrame& operator=(const CIFFrame&); // not defined
};

C_ASSERT(sizeof(CIFFrame) == 0x7B0);

// 0x00EECB14: the CIFFrame runtime-class record (defined in CIFFrame.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIFFrameRuntimeClass;
