#pragma once

#include <windows.h>
#include <stddef.h>       // offsetof
#include "CIDeco.h"

// CIDecoAppear (RTTI .?AVCIDecoAppear@@, vftable 0xDE55CC, 17 slots): the spawn fade-in of an entity. Each
// frame its alpha grows by m_fAlphaPerSecond * the frame time and is set as the packed opacity of the target's
// model; at 255 (or when the target or its model is gone) the decoration removes itself. Created through the
// entity manager (CreateEntity of the runtime class 0x0110A770), then SetFadeFromZero. sizeof 0x60.
//
// vftable (declaration order is slot order; slots 0-13 are CIEntity's, 14-16 CIDeco's):
//   0 GetClassMetadataAddress (0xA48A00)   2 ~CIDecoAppear / scalar dtor (0xA48AC0)   9 Update (0xA48AE0)
//   1 GetClassMetadataValue   (0xA48A40)
class CIDecoAppear : public CIDeco
{
public:
    // 0xA48A00 (slot 0): the CIDecoAppear runtime-class record 0x0110A770.
    virtual void* GetClassMetadataAddress();
    // 0xA48A40 (slot 1): the record's +0x0C dword (0x0110A77C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // 0xA48A10 (vptr, then ~CIDeco); scalar deleting thunk 0xA48AC0 (slot 2, frees via MemCacheFree 0xB96130).
    virtual ~CIDecoAppear();
    // 0xA48AE0 (slot 9): raise the alpha of the target's model; remove the decoration once it is opaque or the
    // target (or its model) is gone.
    virtual void Update();

public:
    // 0xA489E0: the CIDeco base, then the CIDecoAppear vptr (the fields are set by SetFadeFromZero).
    CIDecoAppear();

    // 0xA48A50: factory create entry of the runtime-class record: MemCacheAlloc(0x60) + ctor; NULL when the
    // allocation fails.
    static CIDecoAppear* CreateObject();
    // 0xA489C0: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIDecoAppear* pObject);

    // 0xA48A20: fade the entity dwTargetEntityId in from alpha 0 to 255 over fSeconds.
    void SetFadeFromZero(DWORD dwTargetEntityId, float fSeconds);

public:
    float m_fAlpha;              // +0x54 current alpha (0..255)
    float m_fAlphaPerSecond;     // +0x58 255 / the fade time
    DWORD m_dwTargetEntityId;    // +0x5C entity id of the faded object (a CIObject)

private:
    CIDecoAppear(const CIDecoAppear&);              // not defined; no copy reached in the original
    CIDecoAppear& operator=(const CIDecoAppear&);   // not defined
};

C_ASSERT(sizeof(CIDecoAppear) == 0x60);
C_ASSERT(offsetof(CIDecoAppear, m_fAlpha)           == 0x54);
C_ASSERT(offsetof(CIDecoAppear, m_fAlphaPerSecond)  == 0x58);
C_ASSERT(offsetof(CIDecoAppear, m_dwTargetEntityId) == 0x5C);

// 0x0110A770: the CIDecoAppear runtime-class record (defined in CIDecoAppear.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIDecoAppearRuntimeClass;
