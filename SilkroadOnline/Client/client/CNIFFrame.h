#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LString
#include "CNIFTileWnd.h"

// CNIFFrame (RTTI .?AVCNIFFrame@@, sriflib): the standard framed NIF window, the twin of CIFFrame. A
// CNIFTileWnd whose frame is loaded from one texture folder prefix (the eight "<prefix>left_up.ddj" ...
// pieces) and drawn with the corner pieces in the corners and the edge pieces repeated along the four
// sides (the last tile of a side cut to the remaining length). No own members: sizeof 0x78C =
// CNIFTileWnd (factory CreateObject 0x473570 allocates 1932 bytes; CNIFMainFrame's first field sits at
// +0x78C). Runtime-class record 0x115DF28 (deleter DestroyObject 0x4735E0).
// Also created by the interface-file loader (type 1 of CreateInterfaceWindow 0x489B80).
//
// Primary vtable 0xE17804 (51 slots, same layout as CNIFTileWnd's); overrides:
//   0 0x473550 GetClassMetadataAddress   1 0x473560 GetClassMetadataValue   2 0x473620 ~CNIFFrame
//  10 0x473670 OnCreate                 13 0x4736A0 DispatchEnabledPhases  50 0x4745A0 LoadFrameTextures
// Secondary (CNIFTextBoard, 0xE178D4): only slot 0 0x474740 (dtor thunk); slot 13 stays CNIFTileWnd's.
class CNIFFrame : public CNIFTileWnd
{
public:
    // --- CNIFTileWnd slot overrides ---
    // slot 0 (0x473550): the CNIFFrame runtime-class record (0x115DF28).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x473560): the record's +0x0C dword (0x115DF34, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x473650 (scalar deleting 0x473620 frees through MemCacheFree).
    virtual ~CNIFFrame();
    // slot 10 (0x473670): CNIFTileWnd::OnCreate twice over (InitializeTextures, clear the tile flag);
    // AL=1.
    virtual char OnCreate(int nParam);
    // slot 13 (0x4736A0): draw the frame: the four corner pieces, then the top, bottom, left and right
    // edge pieces tiled between them. The CNIFWnd body (overlay quads, text board) is not drawn.
    virtual int DispatchEnabledPhases();
    // slot 50 (0x4745A0): load the eight pieces "<strPath>left_up.ddj", "right_up", "right_down",
    // "left_down" (corners) and "left_side", "mid_up", "right_side", "mid_down" (edges).
    virtual void LoadFrameTextures(LString strPath);

public:
    // 0x473600
    CNIFFrame();

    // 0x473570: factory create entry of the runtime-class record: MemCacheAlloc(0x78C) + ctor; NULL
    // when the allocation fails.
    static CNIFFrame* CreateObject();
    // 0x4735E0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFFrame* pObject);

private:
    // Draw one edge piece repeated along a side (part of DispatchEnabledPhases).
    void DrawEdgeTiles(int nEdge, bool bVertical, float fAcrossFrom, float fAcrossTo, double dAlongStart,
                       int nSpan, int nTileLength);

    CNIFFrame(const CNIFFrame&);            // not defined
    CNIFFrame& operator=(const CNIFFrame&); // not defined
};

C_ASSERT(sizeof(CNIFFrame) == 0x78C);

// 0x0115DF28: the CNIFFrame runtime-class record (defined in CNIFFrame.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CNIFFrameRuntimeClass;
