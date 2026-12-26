#pragma once

#include <windows.h>
#include <stddef.h>       // offsetof
#include <d3dx9math.h>    // D3DXVECTOR3
#include "CIEntity.h"

// CIDeco (RTTI .?AVCIDeco@@, vftable 0xDE5574, 17 slots): the base of the decorations a CICharactor keeps
// in its m_decoList (CIDecoSkill, CIDecoAppear, CIDecoDisappear, CIDecoDamageEffect, CIDecoStopObj, ...).
// A CIEntity (slots 0-13) with three new slots the character drives every frame: IsRunning (the
// decoration is deleted when it returns 0), Draw and OnRegionShift. sizeof 0x54 (= CIEntity: the factory
// CreateObject 0xA47E70 allocates 84 bytes); every derived class places its first member at +0x54.
// Runtime-class record 0x0110A750 (registered at 0xD7707D under CIEntity's record).
//
// vftable (declaration order is slot order; slots 0-13 are CIEntity's):
//   0 GetClassMetadataAddress (0xA47CA0, override)    14 IsRunning      0xA47CB0
//   1 GetClassMetadataValue   (0xA47E60, override)    15 Draw           0xA47CC0 (empty)
//   2 ~CIDeco / scalar dtor   (0xA48010, override)    16 OnRegionShift  0xA47CD0 (empty, retn 4)
//   3-13 inherited
class CIDeco : public CIEntity
{
public:
    // 0xA47CA0 (slot 0): the CIDeco runtime-class record 0x0110A750.
    virtual void* GetClassMetadataAddress();
    // 0xA47E60 (slot 1): the record's +0x0C dword (0x0110A75C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // 0xA47CE0 (vptr, then ~CIEntity); scalar deleting thunk 0xA48010 (slot 2, frees via MemCacheFree
    // 0xB96130).
    virtual ~CIDeco();

    // 0xA47CB0 (slot 14): nonzero while the decoration is still running; CICharactor deletes the ones
    // that return 0. Default: 0 (finished at once).
    virtual int IsRunning();
    // 0xA47CC0 (slot 15, shared nullsub): draw the decoration (CICharactor::Render). Default: nothing.
    virtual void Draw();
    // 0xA47CD0 (slot 16, `retn 4`, shared nullsub): shift by the region-change offset
    // (CICharactor::OnRegionShift). Default: nothing.
    virtual void OnRegionShift(const D3DXVECTOR3* pOffset);

public:
    // 0xA47C80: CIEntity base, then the CIDeco vptr.
    CIDeco();

    // 0xA47E70: factory create entry of the runtime-class record: MemCacheAlloc(0x54) + ctor; NULL when
    // the allocation fails.
    static CIDeco* CreateObject();
    // 0xA47C60: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIDeco* pObject);

private:
    CIDeco(const CIDeco&);              // not defined; no copy reached in the original
    CIDeco& operator=(const CIDeco&);   // not defined
};

C_ASSERT(sizeof(CIDeco) == 0x54);

// 0x0110A750: the CIDeco runtime-class record (defined in CIDeco.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIDecoRuntimeClass;
