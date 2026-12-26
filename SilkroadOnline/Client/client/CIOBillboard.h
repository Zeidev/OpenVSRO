#pragma once

#include <windows.h>
#include <stddef.h>               // offsetof
#include <d3dx9math.h>            // D3DXVECTOR3
#include "BSLib/PoolStl.h"        // LVector
#include "CIObject.h"
#include "SBillboardElement.h"
#include "SBillboardVertexXYZ.h"
#include "SBillboardVertexXYZRHW.h"

// CIOBillboard (RTTI .?AVCIOBillboard@@, primary vftable 0xDE6054, 19 slots; secondary vftable 0xDE6048 for
// the CAnimationCallback base): a set of textured quads (SBillboardElement) drawn around one origin, either
// as world-space billboards facing the camera (FVF 0x102) or as screen-space quads at the projected origin
// (FVF 0x104, the constructor's choice); the base of CIDamageText. Base CIObject (the shared vptr at +0 and
// the CAnimationCallback one at +0x54). sizeof 0x170: the factory CreateObject (0xA62F40) allocates 368
// bytes. Runtime-class record 0x0110AA98 (registered at 0xD77970 under CIObject's record).
//
// vftable (declaration order is slot order; slots 3-17 are CIObject's):
//   0 GetClassMetadataAddress (0xA62570)   1 GetClassMetadataValue (0xA62580)
//   2 ~CIOBillboard / scalar dtor (0xA62590, body 0xA62500)   18 RenderBillboard (0xA62860)
class CIOBillboard : public CIObject
{
public:
    // FVF values of m_dwFVF (SetVertexFormat accepts only these two).
    enum
    {
        FVF_XYZ_TEX1    = 0x102,   // D3DFVF_XYZ | D3DFVF_TEX1: world-space quad, SBillboardVertexXYZ
        FVF_XYZRHW_TEX1 = 0x104,   // D3DFVF_XYZRHW | D3DFVF_TEX1: screen-space quad, SBillboardVertexXYZRHW
    };

    // 0xA62570 (slot 0): the CIOBillboard runtime-class record 0x0110AA98.
    virtual void* GetClassMetadataAddress();
    // 0xA62580 (slot 1): the record's +0x0C dword (0x0110AAA4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // 0xA62500 (vptrs, the element vector's buffer freed, then ~CIObject); scalar deleting thunk 0xA62590
    // (slot 2, frees via MemCacheFree 0xB96130).
    virtual ~CIOBillboard();

    // 0xA62860 (slot 18): draw every element twice (first texture with the colour's alpha only, second with
    // the whole colour). FVF_XYZ_TEX1: the quad spans the camera's right / down axes at the element's
    // world position; FVF_XYZRHW_TEX1: the origin is projected to the screen first (0, nothing drawn, when
    // it is behind the camera or beyond the far plane) and the quad is axis aligned there. 1 otherwise.
    virtual char RenderBillboard();

public:
    // 0xA62E90: CIObject base, both vptrs, an empty element vector, scale 1, origin 0, colour white, then
    // SetVertexFormat(FVF_XYZRHW_TEX1).
    CIOBillboard();

    // 0xA62F40: factory create entry of the runtime-class record: MemCacheAlloc(0x170) + ctor; NULL when
    // the allocation fails.
    static CIOBillboard* CreateObject();
    // 0xA62320: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIOBillboard* pObject);

    // 0xA626F0: recompute the world position and the scaled size of every element from the origin and the
    // scale.
    void UpdateBillboardElements();
    // 0xA62790 (`retn 4`): store the vertex format, refresh the elements, and fill the fixed texture
    // coordinates (and rhw 0.1 for FVF_XYZRHW_TEX1) of the four corners; any other format only stores it.
    void SetVertexFormat(DWORD dwFormat);

public:
    union
    {
        SBillboardVertexXYZ     m_aXyz[4];       // +0x0DC the quad's corners for FVF_XYZ_TEX1
        SBillboardVertexXYZRHW  m_aXyzRhw[4];    // +0x0DC the quad's corners for FVF_XYZRHW_TEX1
    };
    DWORD                         m_dwFVF;        // +0x13C FVF_* (SetVertexFormat)
    LVector<SBillboardElement>::Type m_elements;  // +0x140 the quads
    DWORD                         m_dw150;        // +0x150 0 (no reader in CIOBillboard)
    DWORD                         m_dwColor;      // +0x154 ARGB texture factor of the draws (white)
    D3DXVECTOR3                   m_vOrigin;      // +0x158 the elements' origin (0)
    D3DXVECTOR3                   m_vScale;       // +0x164 x / y scale of the offsets and sizes (1); z unused

private:
    CIOBillboard(const CIOBillboard&);              // not defined; no copy reached in the original
    CIOBillboard& operator=(const CIOBillboard&);   // not defined
};

C_ASSERT(sizeof(CIOBillboard) == 0x170);
C_ASSERT(sizeof(LVector<SBillboardElement>::Type) == 0x10);
C_ASSERT(offsetof(CIOBillboard, m_aXyz)       == 0x0DC);
C_ASSERT(offsetof(CIOBillboard, m_aXyzRhw)    == 0x0DC);
C_ASSERT(offsetof(CIOBillboard, m_dwFVF)    == 0x13C);
C_ASSERT(offsetof(CIOBillboard, m_elements) == 0x140);
C_ASSERT(offsetof(CIOBillboard, m_dw150)    == 0x150);
C_ASSERT(offsetof(CIOBillboard, m_dwColor)  == 0x154);
C_ASSERT(offsetof(CIOBillboard, m_vOrigin)  == 0x158);
C_ASSERT(offsetof(CIOBillboard, m_vScale)   == 0x164);

// 0x0110AA98: the CIOBillboard runtime-class record (defined in CIOBillboard.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIOBillboardRuntimeClass;
