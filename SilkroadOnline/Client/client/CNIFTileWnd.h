#pragma once

#include <windows.h>          // SIZE
#include <stddef.h>           // offsetof
#include <d3d9.h>             // IDirect3DTexture9
#include "BSLib/PoolStl.h"    // LString
#include "CNIFWnd.h"
#include "SIFVertex.h"

// CNIFTileWnd (RTTI .?AVCNIFTileWnd@@, sriflib): a CNIFWnd framed by eight textures - four corner pieces
// and four edge pieces, each with its own pre-transformed quad; the NIF twin of CIFTileWnd. Bases as
// CNIFWnd (CGWnd at +0, CNIFTextBoard at +0x84); own members +0x348..+0x78B, sizeof 0x78C (factory
// CreateObject 0x474770 allocates 1932 bytes; CNIFFrame adds nothing and CNIFMainFrame's first field
// sits at +0x78C). Runtime-class record 0x115DF48 (registered under CNIFWnd's 0x115DEA0; the
// registration code pushes the factory at 0xD646A1).
//
// CNIFTileWnd itself places only the corner quads (RebuildGeometry); its own draw is CNIFWnd's. CNIFFrame
// draws the corners and tiles the edge textures along the sides.
//
// Primary vtable 0xE1792C (51 slots = CNIFWnd's 50 + the subtree's slot 50); overrides of CNIFWnd:
//   0 0x474750 GetClassMetadataAddress   1 0x474760 GetClassMetadataValue   2 0x4748A0 ~CNIFTileWnd
//  10 0x474960 OnCreate                 40 0x4757D0 VirtualHook40          41 0x474D00 RebuildGeometry
//  new: 50 0x474ED0 LoadFrameTextures(LString)
// Unlike CIFTileWnd it does not re-enter slots 13 / 21 (CNIFWnd's bodies stay in the table).
// Secondary (CNIFTextBoard, 0xE179FC): 0 0x4757E0 dtor thunk, 13 0x475710 SetPrimaryTextureName.
class CNIFTileWnd : public CNIFWnd
{
public:
    // --- CNIFWnd slot overrides ---
    // slot 0 (0x474750): the CNIFTileWnd runtime-class record (0x115DF48).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x474760): the record's +0x0C dword (0x115DF54, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x4748C0 (scalar deleting 0x4748A0 frees through MemCacheFree).
    virtual ~CNIFTileWnd();
    // slot 10 (0x474960): reset the eight pieces (InitializeTextures), clear the tile flag; AL=1.
    virtual char OnCreate(int nParam);
    // slot 40 (0x4757D0): re-place the pieces (virtual slot 41).
    virtual void VirtualHook40();
    // slot 41 (0x474D00): CNIFWnd::RebuildGeometry, then the corner quads in the window's corners.
    virtual void RebuildGeometry();

    // --- new virtual slot 50 ---
    // 0x474ED0: frame from one texture name: no corner pieces, strName for all four edges. CNIFFrame
    // overrides it to load the eight "<strName>left_up.ddj"... pieces.
    virtual void LoadFrameTextures(LString strName);

    // --- CNIFTextBoard slot override (secondary vtable) ---
    // slot 13 (0x475710): a primary-texture name frames the window instead (virtual slot 50); the two
    // options are ignored.
    virtual void SetPrimaryTextureName(LString nameByValue, int option1, int option2);

public:
    // 0x474800
    CNIFTileWnd();

    // 0x474770: factory create entry of the runtime-class record: MemCacheAlloc(0x78C) + ctor; NULL
    // when the allocation fails.
    static CNIFTileWnd* CreateObject();
    // 0x4747E0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFTileWnd* pObject);

    // 0x474980: clear the eight texture pointers, names and sizes; z 1.0 / rhw 0.1 and the full
    // texture coordinates on all 32 vertices (the textures are not released).
    void InitializeTextures();
    // 0x474AA0: drop the eight texture pointers and release every loaded piece by name.
    void ReleaseTextures();
    // 0x4750A0: replace the corner pieces (top-left, top-right, bottom-right, bottom-left); an empty
    // name leaves its corner without texture. Each loaded piece records its name and texel size.
    void LoadCornerTextures(LString strTopLeft, LString strTopRight, LString strBottomRight,
                            LString strBottomLeft);
    // 0x475400: replace the edge pieces (left, top, right, bottom), as LoadCornerTextures, but every
    // name is looked up, empty or not.
    void LoadEdgeTextures(LString strLeft, LString strTop, LString strRight, LString strBottom);
    // 0x474C10: full texture coordinates (0,0 1,0 1,1 0,1) on the four corner quads.
    void ResetCornerTextureCoordinates();
    // 0x474B20: full texture coordinates on the four edge quads.
    void ResetEdgeTextureCoordinates();

    enum
    {
        CORNER_TOP_LEFT = 0, CORNER_TOP_RIGHT = 1, CORNER_BOTTOM_RIGHT = 2, CORNER_BOTTOM_LEFT = 3,
        EDGE_LEFT = 0, EDGE_TOP = 1, EDGE_RIGHT = 2, EDGE_BOTTOM = 3,
        PIECE_COUNT = 4,
    };

public:
    unsigned char      m_bTileFlag;             // +0x348 (OnCreate clears it; the ctor leaves it)
    unsigned char      m_pad349[3];             // +0x349
    IDirect3DTexture9* m_apCornerTex[4];        // +0x34C corner pieces (texture cache, by name)
    IDirect3DTexture9* m_apEdgeTex[4];          // +0x35C edge pieces
    LString            m_astrCornerName[4];     // +0x36C cache names of the loaded corner pieces
    LString            m_astrEdgeName[4];       // +0x3DC cache names of the loaded edge pieces
    SIFVertex          m_aCornerQuad[4][4];     // +0x44C corner quads (TL, TR, BR, BL vertex order)
    SIFVertex          m_aEdgeQuad[4][4];       // +0x5CC edge quads (placed per tile by CNIFFrame)
    SIZE               m_aCornerSize[4];        // +0x74C texel size of each corner piece
    SIZE               m_aEdgeSize[4];          // +0x76C texel size of each edge piece

private:
    CNIFTileWnd(const CNIFTileWnd&);            // not defined
    CNIFTileWnd& operator=(const CNIFTileWnd&); // not defined
};

C_ASSERT(sizeof(CNIFTileWnd) == 0x78C);

// 0x0115DF48: the CNIFTileWnd runtime-class record (defined in CNIFTileWnd.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CNIFTileWndRuntimeClass;
C_ASSERT(offsetof(CNIFTileWnd, m_bTileFlag)      == 0x348);
C_ASSERT(offsetof(CNIFTileWnd, m_apCornerTex)    == 0x34C);
C_ASSERT(offsetof(CNIFTileWnd, m_apEdgeTex)      == 0x35C);
C_ASSERT(offsetof(CNIFTileWnd, m_astrCornerName) == 0x36C);
C_ASSERT(offsetof(CNIFTileWnd, m_astrEdgeName)   == 0x3DC);
C_ASSERT(offsetof(CNIFTileWnd, m_aCornerQuad)    == 0x44C);
C_ASSERT(offsetof(CNIFTileWnd, m_aEdgeQuad)      == 0x5CC);
C_ASSERT(offsetof(CNIFTileWnd, m_aCornerSize)    == 0x74C);
C_ASSERT(offsetof(CNIFTileWnd, m_aEdgeSize)      == 0x76C);
