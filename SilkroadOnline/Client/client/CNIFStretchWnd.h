#pragma once

#include <windows.h>          // SIZE
#include <stddef.h>           // offsetof
#include <d3d9.h>             // IDirect3DTexture9
#include <d3dx9math.h>        // D3DXVECTOR3
#include "BSLib/PoolStl.h"    // LString
#include "CNIFWnd.h"
#include "SIFVertex.h"

// CNIFStretchWnd (RTTI .?AVCNIFStretchWnd@@, sriflib; the interface-file type 3 "CNIFStretch"): the
// NIF twin of CIFStretchWnd, a nine-patch frame around a stretchable area from four corner pieces and
// four edge pieces. Two layouts: as a child window (RebuildGeometry, the pieces line the inside of the
// window rectangle) and free-standing at a screen point (UpdateVerticesAtPosition, the stretch area of
// m_stretchSize at the point and the pieces around it). Bases as CNIFWnd (CGWnd at +0, CNIFTextBoard
// at +0x84); own members +0x348..+0x79F, sizeof 0x7A0. Base of CNIFHelperBubbleWindow. Runtime-class
// record 0x115E2A0 (registered at 0xD64E70). Unlike CIFStretchWnd it starts with edge orientation 0,
// has an edge orientation 2, and its child layout does not skip a window directly under the game
// interface.
//
// Primary vtable 0xE19594 (51 slots, CNIFWnd's layout); overrides:
//   0 0x498D70 GetClassMetadataAddress   1 0x498D80 GetClassMetadataValue   2 0x498FB0 ~CNIFStretchWnd
//  10 0x49AEA0 OnCreate   13 0x49AEB0 DispatchEnabledPhases   38 0x49B010 MoveTo   39 0x49AFE0 MoveToAlias
//  40 0x4990F0 VirtualHook40   41 0x49B220 RebuildGeometry   49 0x49B1E0 VirtualHook49
// Secondary (CNIFTextBoard, 0xE19664): only slot 0 0x49B560 (dtor thunk).
class CNIFStretchWnd : public CNIFWnd
{
public:
    // --- CNIFWnd slot overrides ---
    // slot 0 (0x498D70): the CNIFStretchWnd runtime-class record (0x115E2A0).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x498D80): the record's +0x0C dword (0x115E2AC, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x498FD0 (scalar deleting 0x498FB0 frees through MemCacheFree).
    virtual ~CNIFStretchWnd();
    // slot 10 (0x49AEA0): AL=1, nothing else.
    virtual char OnCreate(int nParam);
    // slot 13 (0x49AEB0): the pre overlay quad (when set), the text board (CNIFTextBoard slot 2),
    // then the frame at the window's current alpha. No STYLE_NO_DRAW test, no post overlay.
    virtual int DispatchEnabledPhases();
    // slot 38 (0x49B010): move to (x,y) (CGWndBase::SetPosition), then RebuildGeometry.
    virtual void MoveTo(int x, int y);
    // slot 39 (0x49AFE0): the same body as slot 38.
    virtual void MoveToAlias(int x, int y);
    // slot 40 (0x4990F0): re-place the pieces (virtual slot 41).
    virtual void VirtualHook40();
    // slot 41 (0x49B220): CNIFWnd::RebuildGeometry, then the pieces inside the window rectangle.
    virtual void RebuildGeometry();
    // slot 49 (0x49B1E0): nParam 0: four corner pieces as they are, the left / right pieces rotated
    // into the top / bottom (orientations 2 / 3); other values do nothing.
    virtual void VirtualHook49(int nParam);

public:
    // 0x498E20: CNIFWnd(), empty pieces, depth 1.0 / rhw 0.1 on all 32 vertices, corner and edge
    // orientation 0.
    CNIFStretchWnd();

    // 0x498D90: factory create entry of the runtime-class record: MemCacheAlloc(0x7A0) + ctor; NULL
    // when the allocation fails.
    static CNIFStretchWnd* CreateObject();
    // 0x498E00: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFStretchWnd* pObject);

    // 0x499E10: free-standing layout: the stretch area at (x, y), the pieces around it, depth z.
    void UpdateVerticesAtPosition(float x, float y, float z);
    // 0x499DB0: UpdateVerticesAtPosition with the stretch area centred on *pCenter.
    void SetCenteredPosition(const D3DXVECTOR3* pCenter);
    // 0x49AEF0: re-place the pieces when *pScreen moved since the last call, then draw the text board's
    // text there (CNGFontTexture::RenderAtPosition).
    void RenderAtPosition(const D3DXVECTOR3* pScreen);

    // 0x49A140: corner texture coordinates: 0 one piece mirrored into the four corners, 1 one piece
    // rotated into the four corners (the right-side sizes swapped), 2 four pieces as they are.
    void SetCornerOrientation(int nMode);
    // 0x49A410: edge texture coordinates: 0 the left / top pieces mirrored to the right / bottom,
    // 1 the left piece rotated into all four edges, 2 the left / top pieces mirrored the other way,
    // 3 the left / right pieces rotated into the top / bottom.
    void SetEdgeOrientation(int nMode);

    // 0x4996C0: replace the corner pieces (top-left, top-right, bottom-right, bottom-left); an empty
    // name leaves its corner without texture. Each loaded piece records its name and texel size.
    void LoadCornerTextures(LString strTopLeft, LString strTopRight, LString strBottomRight,
                            LString strBottomLeft);
    // 0x499980: replace the edge pieces (left, top, right, bottom), as LoadCornerTextures.
    void LoadEdgeTextures(LString strLeft, LString strTop, LString strRight, LString strBottom);
    // 0x499460: one texture for all four corners.
    void LoadSharedCornerTexture(LString strName);
    // 0x499590: one texture for all four edges.
    void LoadSharedEdgeTexture(LString strName);
    // 0x49B040: the default frame of a texture folder prefix: corners "<prefix>left_up.ddj",
    // "right_up", "right_down", "left_down"; edges "<prefix>left_side.ddj" (left, top) and
    // "right_side.ddj" (right, bottom).
    void LoadFrameTextures(LString strPath);

    // 0x49A7D0: draw the eight pieces, texture alpha modulated by byAlpha (texture factor), point
    // filtered.
    void RenderWithOpacity(BYTE byAlpha);

    enum
    {
        CORNER_TOP_LEFT = 0, CORNER_TOP_RIGHT = 1, CORNER_BOTTOM_RIGHT = 2, CORNER_BOTTOM_LEFT = 3,
        EDGE_LEFT = 0, EDGE_TOP = 1, EDGE_RIGHT = 2, EDGE_BOTTOM = 3,
        PIECE_COUNT = 4,
    };

public:
    D3DXVECTOR3        m_vLastScreenPos;        // +0x348 the point of the last RenderAtPosition (not
                                                //        initialised)
    DWORD              m_dw354;                 // +0x354 (no access)
    SIZE               m_stretchSize;           // +0x358 the stretch area of the free-standing layout
    IDirect3DTexture9* m_apCornerTex[4];        // +0x360 corner pieces (texture cache, by name)
    IDirect3DTexture9* m_apEdgeTex[4];          // +0x370 edge pieces
    LString            m_astrCornerName[4];     // +0x380 cache names of the loaded corner pieces
    LString            m_astrEdgeName[4];       // +0x3F0 cache names of the loaded edge pieces
    SIFVertex          m_aCornerQuad[4][4];     // +0x460 corner quads (TL, TR, BR, BL vertex order)
    SIFVertex          m_aEdgeQuad[4][4];       // +0x5E0 edge quads
    SIZE               m_aCornerSize[4];        // +0x760 size of each corner piece
    SIZE               m_aEdgeSize[4];          // +0x780 size of each edge piece

private:
    CNIFStretchWnd(const CNIFStretchWnd&);            // not defined
    CNIFStretchWnd& operator=(const CNIFStretchWnd&); // not defined
};

C_ASSERT(sizeof(CNIFStretchWnd) == 0x7A0);
C_ASSERT(offsetof(CNIFStretchWnd, m_vLastScreenPos) == 0x348);
C_ASSERT(offsetof(CNIFStretchWnd, m_stretchSize)    == 0x358);
C_ASSERT(offsetof(CNIFStretchWnd, m_apCornerTex)    == 0x360);
C_ASSERT(offsetof(CNIFStretchWnd, m_apEdgeTex)      == 0x370);
C_ASSERT(offsetof(CNIFStretchWnd, m_astrCornerName) == 0x380);
C_ASSERT(offsetof(CNIFStretchWnd, m_astrEdgeName)   == 0x3F0);
C_ASSERT(offsetof(CNIFStretchWnd, m_aCornerQuad)    == 0x460);
C_ASSERT(offsetof(CNIFStretchWnd, m_aEdgeQuad)      == 0x5E0);
C_ASSERT(offsetof(CNIFStretchWnd, m_aCornerSize)    == 0x760);
C_ASSERT(offsetof(CNIFStretchWnd, m_aEdgeSize)      == 0x780);

// 0x0115E2A0: the CNIFStretchWnd runtime-class record (defined in CNIFStretchWnd.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CNIFStretchWndRuntimeClass;
