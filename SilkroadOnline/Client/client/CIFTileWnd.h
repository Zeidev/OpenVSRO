#pragma once

#include <windows.h>          // SIZE
#include <stddef.h>           // offsetof
#include <d3d9.h>             // IDirect3DTexture9
#include "BSLib/PoolStl.h"    // LString
#include "CIFWnd.h"
#include "SIFVertex.h"

// CIFTileWnd (RTTI .?AVCIFTileWnd@@): a CIFWnd framed by eight textures - four corner pieces and four
// edge pieces, each with its own pre-transformed quad. Bases as CIFWnd (CGWnd at +0, CTextBoard at
// +0x84); own members +0x36C..+0x7AF, sizeof 0x7B0 (factory CreateObject 0x81ABE0 allocates 1968
// bytes; CIFFrame adds nothing and CIFMainFrame's first field sits at +0x7B0). Runtime-class record
// 0xEECBD4 (registered at 0xD742D0 under CIFWnd's 0xEE9808).
//
// CIFTileWnd itself places only the corner quads (RebuildGeometry); its own draw is CIFWnd's. CIFFrame
// draws the corners and tiles the edge textures along the sides.
//
// Primary vtable 0xDD23B4 (50 slots = CIFWnd's 49 + 1 new); overrides of CIFWnd:
//   0 0x81ABB0 GetClassMetadataAddress   1 0x81ABD0 GetClassMetadataValue   2 0x81B6F0 ~CIFTileWnd
//  10 0x81B530 OnCreate                 13 0x81A730 DispatchEnabledPhases  21 0x81A920 SetExtentAlias
//  40 0x81A720 VirtualHook40            41 0x81A740 RebuildGeometry
//  new: 49 0x81B540 LoadFrameTextures(LString)
// Secondary (CTextBoard, 0xDD236C): 0 0x81ABC0 dtor thunk, 13 0x81AC50 SetPrimaryTextureName.
class CIFTileWnd : public CIFWnd
{
public:
    // --- CIFWnd slot overrides ---
    // slot 0 (0x81ABB0): the CIFTileWnd runtime-class record (0xEECBD4).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x81ABD0): the record's +0x0C dword (0xEECBE0, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x81B490 (scalar deleting 0x81B6F0 frees through MemCacheFree).
    virtual ~CIFTileWnd();
    // slot 10 (0x81B530): reset the eight pieces (InitializeTextures); AL=1.
    virtual char OnCreate(int nParam);
    // slot 13 (0x81A730): CIFWnd's draw (tail jump).
    virtual int DispatchEnabledPhases();
    // slot 21 (0x81A920): CIFWnd's resize (tail jump).
    virtual int SetExtentAlias(int cx, int cy);
    // slot 40 (0x81A720): re-place the pieces (virtual slot 41).
    virtual void VirtualHook40();
    // slot 41 (0x81A740): CIFWnd::RebuildGeometry, then the corner quads in the window's corners.
    virtual void RebuildGeometry();

    // --- new virtual slot 49 ---
    // 0x81B540: frame from one texture name: no corner pieces, strName for all four edges. CIFFrame
    // overrides it to load the eight "<strName>left_up.ddj"... pieces.
    virtual void LoadFrameTextures(LString strName);

    // --- CTextBoard slot override (secondary vtable) ---
    // slot 13 (0x81AC50): a primary-texture name frames the window instead (virtual slot 49); the two
    // options are ignored.
    virtual void SetPrimaryTextureName(LString nameByValue, int option1, int option2);

public:
    // 0x81AB10
    CIFTileWnd();

    // 0x81ABE0: factory create entry of the runtime-class record: MemCacheAlloc(0x7B0) + ctor; NULL
    // when the allocation fails.
    static CIFTileWnd* CreateObject();
    // 0x81A700: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFTileWnd* pObject);

    // 0x81A910
    unsigned char SetTileFlag(unsigned char bFlag) { m_bTileFlag = bFlag; return bFlag; }

    // 0x81ACE0: clear the eight texture pointers, names and sizes; z 1.0 / rhw 0.1 and the full
    // texture coordinates on all 32 vertices (the textures are not released).
    void InitializeTextures();
    // 0x81AE00: drop the eight texture pointers and release every loaded piece by name.
    void ReleaseTextures();
    // 0x81AE80: replace the corner pieces (top-left, top-right, bottom-right, bottom-left); an empty
    // name leaves its corner without texture. Each loaded piece records its name and texel size.
    void LoadCornerTextures(LString strTopLeft, LString strTopRight, LString strBottomRight,
                            LString strBottomLeft);
    // 0x81B1B0: replace the edge pieces (left, top, right, bottom), as LoadCornerTextures, but every
    // name is looked up, empty or not.
    void LoadEdgeTextures(LString strLeft, LString strTop, LString strRight, LString strBottom);
    // 0x81AA20: full texture coordinates (0,0 1,0 1,1 0,1) on the four corner quads.
    void ResetCornerTextureCoordinates();
    // 0x81A930: full texture coordinates on the four edge quads.
    void ResetEdgeTextureCoordinates();

    enum
    {
        CORNER_TOP_LEFT = 0, CORNER_TOP_RIGHT = 1, CORNER_BOTTOM_RIGHT = 2, CORNER_BOTTOM_LEFT = 3,
        EDGE_LEFT = 0, EDGE_TOP = 1, EDGE_RIGHT = 2, EDGE_BOTTOM = 3,
        PIECE_COUNT = 4,
    };

public:
    unsigned char      m_bTileFlag;             // +0x36C (ctor / CIFFrame::OnCreate clear it)
    unsigned char      m_pad36D[3];             // +0x36D
    IDirect3DTexture9* m_apCornerTex[4];        // +0x370 corner pieces (texture cache, by name)
    IDirect3DTexture9* m_apEdgeTex[4];          // +0x380 edge pieces
    LString            m_astrCornerName[4];     // +0x390 cache names of the loaded corner pieces
    LString            m_astrEdgeName[4];       // +0x400 cache names of the loaded edge pieces
    SIFVertex          m_aCornerQuad[4][4];     // +0x470 corner quads (TL, TR, BR, BL vertex order)
    SIFVertex          m_aEdgeQuad[4][4];       // +0x5F0 edge quads (placed per tile by CIFFrame)
    SIZE               m_aCornerSize[4];        // +0x770 texel size of each corner piece
    SIZE               m_aEdgeSize[4];          // +0x790 texel size of each edge piece

private:
    CIFTileWnd(const CIFTileWnd&);            // not defined
    CIFTileWnd& operator=(const CIFTileWnd&); // not defined
};

C_ASSERT(sizeof(CIFTileWnd) == 0x7B0);

// 0x00EECBD4: the CIFTileWnd runtime-class record (defined in CIFTileWnd.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIFTileWndRuntimeClass;
C_ASSERT(offsetof(CIFTileWnd, m_bTileFlag)      == 0x36C);
C_ASSERT(offsetof(CIFTileWnd, m_apCornerTex)    == 0x370);
C_ASSERT(offsetof(CIFTileWnd, m_apEdgeTex)      == 0x380);
C_ASSERT(offsetof(CIFTileWnd, m_astrCornerName) == 0x390);
C_ASSERT(offsetof(CIFTileWnd, m_astrEdgeName)   == 0x400);
C_ASSERT(offsetof(CIFTileWnd, m_aCornerQuad)    == 0x470);
C_ASSERT(offsetof(CIFTileWnd, m_aEdgeQuad)      == 0x5F0);
C_ASSERT(offsetof(CIFTileWnd, m_aCornerSize)    == 0x770);
C_ASSERT(offsetof(CIFTileWnd, m_aEdgeSize)      == 0x790);
