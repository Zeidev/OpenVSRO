#pragma once

#include <windows.h>
#include <stddef.h>       // offsetof
#include "CIDeco.h"

// CIDecoDisappear (RTTI .?AVCIDecoDisappear@@, vftable 0xDE56AC, 17 slots): the despawn fade-out of an entity
// (a monster, COS or script object leaves a fading copy behind). Each frame its alpha drops by
// m_fAlphaPerSecond * the frame time and is set as the packed opacity of the target's model (and of the model
// of a character's unregistered rider); below 0 the decoration removes itself, the target and such a rider.
// Created through the entity manager (CreateEntity of the runtime class 0x0110A790), then SetFadeFromFull.
// sizeof 0x60.
//
// vftable (declaration order is slot order; slots 0-13 are CIEntity's, 14-16 CIDeco's):
//   0 GetClassMetadataAddress (0xA49950)   2 ~CIDecoDisappear / scalar dtor (0xA49A10)   9 Update (0xA49A30)
//   1 GetClassMetadataValue   (0xA49990)
class CIDecoDisappear : public CIDeco
{
public:
    // 0xA49950 (slot 0): the CIDecoDisappear runtime-class record 0x0110A790.
    virtual void* GetClassMetadataAddress();
    // 0xA49990 (slot 1): the record's +0x0C dword (0x0110A79C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // 0xA49960 (vptr, then ~CIDeco); scalar deleting thunk 0xA49A10 (slot 2, frees via MemCacheFree 0xB96130).
    virtual ~CIDecoDisappear();
    // 0xA49A30 (slot 9): lower the alpha of the target's model; once it is transparent remove the decoration
    // and the target (and an unregistered rider); without a target only the decoration.
    virtual void Update();

public:
    // 0xA49930: the CIDeco base, then the CIDecoDisappear vptr (the fields are set by SetFadeFromFull).
    CIDecoDisappear();

    // 0xA499A0: factory create entry of the runtime-class record: MemCacheAlloc(0x60) + ctor; NULL when the
    // allocation fails.
    static CIDecoDisappear* CreateObject();
    // 0xA49910: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIDecoDisappear* pObject);

    // 0xA49970: fade the entity dwTargetEntityId out from alpha 255 to 0 over fSeconds.
    void SetFadeFromFull(DWORD dwTargetEntityId, float fSeconds);

public:
    float m_fAlpha;              // +0x54 current alpha (255 down to below 0)
    float m_fAlphaPerSecond;     // +0x58 255 / the fade time
    DWORD m_dwTargetEntityId;    // +0x5C entity id of the faded object (a CIObject)

private:
    CIDecoDisappear(const CIDecoDisappear&);              // not defined; no copy reached in the original
    CIDecoDisappear& operator=(const CIDecoDisappear&);   // not defined
};

C_ASSERT(sizeof(CIDecoDisappear) == 0x60);
C_ASSERT(offsetof(CIDecoDisappear, m_fAlpha)           == 0x54);
C_ASSERT(offsetof(CIDecoDisappear, m_fAlphaPerSecond)  == 0x58);
C_ASSERT(offsetof(CIDecoDisappear, m_dwTargetEntityId) == 0x5C);

// 0x0110A790: the CIDecoDisappear runtime-class record (defined in CIDecoDisappear.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIDecoDisappearRuntimeClass;
