#pragma once

#include <windows.h>          // SIZE
#include <stddef.h>           // offsetof
#include <d3d9.h>             // IDirect3DTexture9
#include <d3dx9math.h>        // D3DXVECTOR3
#include "BSLib/PoolStl.h"    // LString
#include "CIFWnd.h"
#include "SIFVertex.h"

// CIFStretchWnd (RTTI .?AVCIFStretchWnd@@): a nine-patch frame around a stretchable area, drawn from
// four corner pieces and four edge pieces (eight pre-transformed quads). Two layouts:
//  - as a child window (RebuildGeometry): the pieces line the inside of the window rectangle;
//  - free-standing at a screen point (UpdateVerticesAtPosition / SetCenteredPosition / RenderAtPosition,
//    used by the name / speech bubbles): the stretch area of m_stretchSize starts at the point and the
//    pieces sit outside it.
// One piece can be mirrored / rotated into the other corners (SetCornerOrientation / SetEdgeOrientation
// pick the texture coordinates; the default frame uses one corner and two side textures). Bases as
// CIFWnd (CGWnd at +0, CTextBoard at +0x84); own members +0x36C..+0x7C3, sizeof 0x7C4 (factory
// CreateObject 0x819950 allocates 1988 bytes). Base of CIFNPCName and the other bubble windows.
// Runtime-class record 0xEECB94 (registered at 0xD74290).
//
// Primary vtable 0xDD2174 (49 slots, CIFWnd's layout); overrides:
//   0 0x7775D0 GetClassMetadataAddress (folded with CIFNPCName's)   1 0x777610 GetClassMetadataValue
//   2 0x8199C0 ~CIFStretchWnd   10 0x818600 OnCreate   13 0x81A450 DispatchEnabledPhases
//  38 0x818690 MoveTo   39 0x8190D0 MoveToAlias   40 0x817C80 VirtualHook40   41 0x8186A0 RebuildGeometry
//  47 0x819110 VirtualHook47
// Secondary (CTextBoard): only slot 0 0x8192A0 (dtor thunk).
class CIFStretchWnd : public CIFWnd
{
public:
    // --- CIFWnd slot overrides ---
    // slot 0 (0x7775D0): the CIFStretchWnd runtime-class record (0xEECB94).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x777610): the record's +0x0C dword (0xEECBA0, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x8192B0 (scalar deleting 0x8199C0 frees through MemCacheFree).
    virtual ~CIFStretchWnd();
    // slot 10 (0x818600): AL=1, nothing else.
    virtual char OnCreate(int nParam);
    // slot 13 (0x81A450): the CIFWnd draw, then the frame at the window's current alpha.
    virtual int DispatchEnabledPhases();
    // slot 38 (0x818690): CIFWnd::MoveTo.
    virtual void MoveTo(int x, int y);
    // slot 39 (0x8190D0): direct call of CIFStretchWnd::MoveTo.
    virtual void MoveToAlias(int x, int y);
    // slot 40 (0x817C80): re-place the pieces (virtual slot 41).
    virtual void VirtualHook40();
    // slot 41 (0x8186A0): CIFWnd::RebuildGeometry, then (unless the parent is the game interface)
    // the pieces inside the window rectangle.
    virtual void RebuildGeometry();
    // slot 47 (0x819110): ApplyRotatedLayout.
    virtual void VirtualHook47(int nParam);

public:
    // 0x819120: CIFWnd(), empty pieces, depth 1.0 / rhw 0.1 on all 32 vertices, corner orientation 0
    // and edge orientation 1 (the default frame).
    CIFStretchWnd();

    // 0x819950: factory create entry of the runtime-class record: MemCacheAlloc(0x7C4) + ctor; NULL
    // when the allocation fails.
    static CIFStretchWnd* CreateObject();
    // 0x817C60: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFStretchWnd* pObject);

    // 0x817C90 / 0x817CF0 / 0x817D50 / 0x817DB0: texture coordinates of corner quad 0..3, given as
    // top-left, top-right, bottom-left, bottom-right.
    void SetCornerTexCoords0(float uTL, float vTL, float uTR, float vTR, float uBL, float vBL, float uBR, float vBR);
    void SetCornerTexCoords1(float uTL, float vTL, float uTR, float vTR, float uBL, float vBL, float uBR, float vBR);
    void SetCornerTexCoords2(float uTL, float vTL, float uTR, float vTR, float uBL, float vBL, float uBR, float vBR);
    void SetCornerTexCoords3(float uTL, float vTL, float uTR, float vTR, float uBL, float vBL, float uBR, float vBR);
    // 0x817ED0 / 0x817F30 / 0x817F90 / 0x817FF0: the edge twins, one per edge (the
    // original's all write edge quad 0).
    void SetEdgeTexCoords0(float uTL, float vTL, float uTR, float vTR, float uBL, float vBL, float uBR, float vBR);
    void SetEdgeTexCoords1(float uTL, float vTL, float uTR, float vTR, float uBL, float vBL, float uBR, float vBR);
    void SetEdgeTexCoords2(float uTL, float vTL, float uTR, float vTR, float uBL, float vBL, float uBR, float vBR);
    void SetEdgeTexCoords3(float uTL, float vTL, float uTR, float vTR, float uBL, float vBL, float uBR, float vBR);

    // 0x818120 / 0x818140 / 0x818160 / 0x818180 (inlined): the size of one corner piece.
    void SetTopLeftCornerSize(const SIZE* pSize)     { m_aCornerSize[CORNER_TOP_LEFT] = *pSize; }
    void SetTopRightCornerSize(const SIZE* pSize)    { m_aCornerSize[CORNER_TOP_RIGHT] = *pSize; }
    void SetBottomRightCornerSize(const SIZE* pSize) { m_aCornerSize[CORNER_BOTTOM_RIGHT] = *pSize; }
    void SetBottomLeftCornerSize(const SIZE* pSize)  { m_aCornerSize[CORNER_BOTTOM_LEFT] = *pSize; }
    // 0x8181A0: all four corner pieces of one size.
    void SetAllCornerSizes(const SIZE* pSize);
    // 0x818260 / 0x818200 / 0x818220 / 0x818240: the size of edge piece 0..3.
    void SetLeftEdgeSize(const SIZE* pSize);
    void SetTopEdgeSize(const SIZE* pSize);
    void SetRightEdgeSize(const SIZE* pSize);
    void SetBottomEdgeSize(const SIZE* pSize);
    // 0x818280: all four edge pieces of one size.
    void SetAllEdgeSizes(const SIZE* pSize);

    // 0x8185E0: the size of the stretch area of the free-standing layout.
    void SetStretchSize(int cx, int cy);
    // 0x8182E0: free-standing layout: the stretch area at (x, y), the pieces around it, depth z.
    void UpdateVerticesAtPosition(float x, float y, float z);
    // 0x8189F0: UpdateVerticesAtPosition with the stretch area centred on *pCenter.
    void SetCenteredPosition(const D3DXVECTOR3* pCenter);
    // 0x819040: re-place the pieces when *pScreen moved since the last call, then draw the text
    // board's background box there (CGFontTexture::RenderBackground) at byAlpha.
    void RenderAtPosition(const D3DXVECTOR3* pScreen, BYTE byAlpha);

    // 0x818A50: corner texture coordinates: 0 one piece mirrored into the four corners, 1 one piece
    // rotated into the four corners (the right-side sizes swapped), 2 four pieces as they are.
    void SetCornerOrientation(int nMode);
    // 0x818D30: edge texture coordinates: 0 the left / top pieces mirrored to the right / bottom,
    // 1 the left piece rotated into all four edges, 3 the left / right pieces rotated into the top /
    // bottom.
    void SetEdgeOrientation(int nMode);
    // 0x8190F0: nMode 0: four corner pieces as they are, the left / right pieces rotated into the top /
    // bottom (orientations 2 / 3); other modes do nothing.
    void ApplyRotatedLayout(int nMode);

    // 0x8193D0: replace the corner pieces (top-left, top-right, bottom-right, bottom-left); an empty
    // name leaves its corner without texture. Each loaded piece records its name and texel size.
    void LoadCornerTextures(LString strTopLeft, LString strTopRight, LString strBottomRight,
                            LString strBottomLeft);
    // 0x819690: replace the edge pieces (left, top, right, bottom), as LoadCornerTextures.
    void LoadEdgeTextures(LString strLeft, LString strTop, LString strRight, LString strBottom);
    // 0x8199E0: one texture for all four corners.
    void LoadSharedCornerTexture(LString strName);
    // 0x819AF0: one texture for all four edges.
    void LoadSharedEdgeTexture(LString strName);
    // 0x819C00: the default frame of a texture folder prefix: corners "<prefix>left_up.ddj",
    // "right_up", "right_down", "left_down"; edges "<prefix>left_side.ddj" (left, top) and
    // "right_side.ddj" (right, bottom).
    void LoadFrameTextures(LString strPath);

    // 0x819D80: draw the eight pieces, texture alpha modulated by byAlpha (texture factor), point
    // filtered.
    void RenderWithOpacity(BYTE byAlpha);

    enum
    {
        CORNER_TOP_LEFT = 0, CORNER_TOP_RIGHT = 1, CORNER_BOTTOM_RIGHT = 2, CORNER_BOTTOM_LEFT = 3,
        EDGE_LEFT = 0, EDGE_TOP = 1, EDGE_RIGHT = 2, EDGE_BOTTOM = 3,
        PIECE_COUNT = 4,
    };

public:
    D3DXVECTOR3        m_vLastScreenPos;        // +0x36C the point of the last RenderAtPosition (not
                                                //        initialised)
    DWORD              m_dw378;                 // +0x378 (no access)
    IDirect3DTexture9* m_apCornerTex[4];        // +0x37C corner pieces (texture cache, by name)
    IDirect3DTexture9* m_apEdgeTex[4];          // +0x38C edge pieces
    LString            m_astrCornerName[4];     // +0x39C cache names of the loaded corner pieces
    LString            m_astrEdgeName[4];       // +0x40C cache names of the loaded edge pieces
    SIFVertex          m_aCornerQuad[4][4];     // +0x47C corner quads (TL, TR, BR, BL vertex order)
    SIFVertex          m_aEdgeQuad[4][4];       // +0x5FC edge quads
    SIZE               m_aCornerSize[4];        // +0x77C size of each corner piece
    SIZE               m_aEdgeSize[4];          // +0x79C size of each edge piece
    SIZE               m_stretchSize;           // +0x7BC the stretch area of the free-standing layout

private:
    CIFStretchWnd(const CIFStretchWnd&);            // not defined
    CIFStretchWnd& operator=(const CIFStretchWnd&); // not defined
};

C_ASSERT(sizeof(CIFStretchWnd) == 0x7C4);
C_ASSERT(offsetof(CIFStretchWnd, m_vLastScreenPos) == 0x36C);
C_ASSERT(offsetof(CIFStretchWnd, m_apCornerTex)    == 0x37C);
C_ASSERT(offsetof(CIFStretchWnd, m_apEdgeTex)      == 0x38C);
C_ASSERT(offsetof(CIFStretchWnd, m_astrCornerName) == 0x39C);
C_ASSERT(offsetof(CIFStretchWnd, m_astrEdgeName)   == 0x40C);
C_ASSERT(offsetof(CIFStretchWnd, m_aCornerQuad)    == 0x47C);
C_ASSERT(offsetof(CIFStretchWnd, m_aEdgeQuad)      == 0x5FC);
C_ASSERT(offsetof(CIFStretchWnd, m_aCornerSize)    == 0x77C);
C_ASSERT(offsetof(CIFStretchWnd, m_aEdgeSize)      == 0x79C);
C_ASSERT(offsetof(CIFStretchWnd, m_stretchSize)    == 0x7BC);

// 0x00EECB94: the CIFStretchWnd runtime-class record (defined in CIFStretchWnd.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIFStretchWndRuntimeClass;
