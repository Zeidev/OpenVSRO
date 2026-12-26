#pragma once

#include <stddef.h>      // offsetof
#include <d3d9.h>        // IDirect3DVertexBuffer9 / IDirect3DIndexBuffer9
#include <d3dx9math.h>   // D3DXMATRIX, D3DXVECTOR3
#include "CIObject.h"
#include "SConsoleDebugVertex.h"

struct SGWndRuntimeClass;

// CIFConsoleObj (RTTI .?AVCIFConsoleObj@@, primary vftable 0xD877E4, 18 slots; the CAnimationCallback
// vftable at +0x54 is 0xD877D8): the console's "Reg_Draw" region marker. An entity that draws the
// four walls of a box over the local player's region (1920 x 1920 around the region centre, from 75
// below to 15 above the player's height + 10) as coloured, unlit, two-sided triangles from its own
// vertex / index buffers, and keeps its world transform at the player's height + 42 every frame.
//
// Runtime-class record 0x00EE7888 (registered at 0xD65900): "CIFConsoleObj", sizeof 0x1A8, base
// CIObject; factory create 0x53B720, destroy 0x537990.
//
// vftable (slots 0-17 as CIObject):
//   0 GetClassMetadataAddress (override, 0x537B40)    7 OnCreate  (override, 0x53CF00)
//   1 GetClassMetadataValue   (override, 0x539680)    8 OnDestroy (override, 0x537B50)
//   2 ~CIFConsoleObj / scalar dtor (override, 0x539720) 9 Update  (override, 0x537B90)
//  10 Render (override, 0x5523E0)                       others inherited
class CIFConsoleObj : public CIObject
{
public:
    enum
    {
        VERTEX_COUNT   = 8,
        INDEX_COUNT    = 24,   // 8 triangles
        INDEX_CAPACITY = 36,   // the index buffer is created (and filled) for 36 indices
    };

    // 0x537B40 (slot 0): the CIFConsoleObj runtime-class record.
    virtual void* GetClassMetadataAddress();
    // 0x539680 (slot 1): the record's parent link.
    virtual INT_PTR GetClassMetadataValue();
    // 0x537B20; scalar deleting thunk 0x539720 (slot 2, frees via MemCacheFree 0xB96130). Nothing of
    // its own (the buffers are released by OnDestroy), then ~CIObject.
    virtual ~CIFConsoleObj();

    // 0x53CF00 (slot 7, `ret 4`): take the local player's region and build the box over it (centre
    // (960, player height + 10, 960), half size 960).
    virtual void OnCreate(void* pCreateParam);
    // 0x537B50 (slot 8): the index and vertex buffers released (the pointers are kept).
    virtual void OnDestroy();
    // 0x537B90 (slot 9): the world transform's height follows the local player (+ 42).
    virtual void Update();
    // 0x5523E0 (slot 10): the box drawn with the diffuse vertex colours, no texture, no lighting, no
    // culling; the touched device states and the world transform restored.
    virtual void Render();

public:
    // 0x539690: CIObject base, no buffers, identity world transform.
    CIFConsoleObj();

    // 0x53B720: factory create entry: MemCacheAlloc(0x1A8) + ctor; NULL when the allocation fails.
    static CIFConsoleObj* CreateObject();
    // 0x537990: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFConsoleObj* pObject);

    // 0x539740: the eight corners of the box around *pCenter (fHalfSize to each side, 15 above and
    // 75 below) written into the vertex buffer and the 8 wall triangles into the index buffer (both
    // created on first use).
    void BuildBox(const D3DXVECTOR3* pCenter, float fHalfSize);

public:
    IDirect3DVertexBuffer9* m_pVertexBuffer;              // +0x0DC 8 SConsoleDebugVertex (FVF XYZ|DIFFUSE)
    IDirect3DIndexBuffer9*  m_pIndexBuffer;               // +0x0E0 36 WORD indices (24 used)
    SConsoleDebugVertex     m_aVertices[VERTEX_COUNT];    // +0x0E4 the box corners (top 4, then bottom 4)
    WORD                    m_wRegionId;                  // +0x164 the region the box was built over
    WORD                    m_pad166;                     // +0x166
    D3DXMATRIX              m_matWorld;                   // +0x168 the world transform of Render

private:
    CIFConsoleObj(const CIFConsoleObj&);            // not defined
    CIFConsoleObj& operator=(const CIFConsoleObj&); // not defined
};

C_ASSERT(sizeof(SConsoleDebugVertex) == 0x10);
C_ASSERT(offsetof(CIFConsoleObj, m_pVertexBuffer) == 0x0DC);
C_ASSERT(offsetof(CIFConsoleObj, m_pIndexBuffer)  == 0x0E0);
C_ASSERT(offsetof(CIFConsoleObj, m_aVertices)     == 0x0E4);
C_ASSERT(offsetof(CIFConsoleObj, m_wRegionId)     == 0x164);
C_ASSERT(offsetof(CIFConsoleObj, m_matWorld)      == 0x168);
C_ASSERT(sizeof(CIFConsoleObj) == 0x1A8);

// 0x00EE7888: the CIFConsoleObj runtime-class record (defined in CIFConsoleObj.cpp).
extern SGWndRuntimeClass g_CIFConsoleObjRuntimeClass;
