#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "CIDecoStopObj.h"

class CIDecoSkill;

// CIDPMover (RTTI .?AVCIDPMover@@, primary vftable 0xDE5ADC, 18 slots; secondary vftable 0xDE5ACC for the
// CAnimationCallback base): a placed effect object that belongs to the skill decoration that sent it out
// (m_pLauncher). It adds nothing but that link and its own runtime-class record; CIDPHawk derives from it.
// Runtime-class record 0x0110A94C ("CIDPMover", registered at 0xD77290). sizeof 0x138 (the factory
// allocates 312 bytes).
//
// vftable (declaration order is slot order; every other slot is CIDecoStopObj's / CIObject's):
//   0 GetClassMetadataAddress (0xA579E0)   1 GetClassMetadataValue (0xA57A10)
//   2 ~CIDPMover / scalar dtor (0xA57A90)
class CIDPMover : public CIDecoStopObj
{
public:
    // 0xA579E0 (slot 0): the CIDPMover runtime-class record 0x0110A94C.
    virtual void* GetClassMetadataAddress();
    // 0xA57A10 (slot 1): the record's +0x0C dword (0x0110A958, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // 0xA579F0 (vptrs, then ~CIDecoStopObj); scalar deleting thunk 0xA57A90 (slot 2, frees via MemCacheFree
    // 0xB96130).
    virtual ~CIDPMover();

public:
    // 0xA579C0: the CIDecoStopObj base and the vptrs; m_pLauncher is left to the creator.
    CIDPMover();

    // 0xA57A20: factory create entry of the runtime-class record: MemCacheAlloc(0x138) + ctor; NULL when the
    // allocation fails.
    static CIDPMover* CreateObject();
    // 0xA579A0: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIDPMover* pObject);

public:
    CIDecoSkill* m_pLauncher;   // +0x134 the skill decoration that created the object (set by CIDecoSkill)

private:
    CIDPMover(const CIDPMover&);              // not defined; no copy reached in the original
    CIDPMover& operator=(const CIDPMover&);   // not defined
};

C_ASSERT(sizeof(CIDPMover) == 0x138);
C_ASSERT(offsetof(CIDPMover, m_pLauncher) == 0x134);

// 0x0110A94C: the CIDPMover runtime-class record (defined in CIDPMover.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIDPMoverRuntimeClass;
