#pragma once

#include <windows.h>
#include "SGWndRuntimeClass.h"

struct SGWndRuntimeClass;

// CObj (RTTI .?AVCObj@@, vftable 0xD94894). Polymorphic root class with no base. The object is a
// bare 4-byte vptr; G19 proves only +0x00, and the exact full object size beyond that vptr prefix
// is unresolved, so the 4-byte layout is the working hypothesis. The vftable has three slots, in
// this declaration order: two class-metadata accessors, then the (scalar deleting) destructor.
class CObj
{
public:
    // 0x5CD460: return the address of the global class-metadata record (0x0110F8FC). No object access.
    virtual void* GetClassMetadataAddress();                    // vslot 0  (entry 0xD94894)
    // 0x5CD470: return the global class-metadata value dword (0x0110F908). No object access.
    virtual INT_PTR GetClassMetadataValue();                        // vslot 1  (entry 0xD94898)
    // 0x5CD450 (scalar deleting destructor 0x5CD480, entry 0xD9489C): reset the vftable only; no
    // field cleanup and no free. The compiler-emitted scalar deleting thunk additionally frees this
    // through the BSLib pool (operator delete -> MemCacheFree 0xB96130) when its flags bit 0 is set,
    // and returns the original this.
    virtual ~CObj();                                            // vslot 2

public:
    // 0xB92870: install the CObj vftable and return this. (The copy-constructor candidate 0x5CD4A0
    // only installs the vftable too, but is dead/unreferenced in G19 and is omitted.)
    CObj();

    // Runtime-class tests (thiscall on the object; the index lists them as free functions). Each
    // returns false for a NULL object: callers test pointers that may be NULL through them, so the
    // functions check `this` first, as the original does.
    // 0xB94B90: this object's class is pClass or derives from it.
    bool IsKindOf(const SGWndRuntimeClass* pClass);
    // 0xB94B70: this object's class is exactly pClass.
    bool IsExactKindOf(const SGWndRuntimeClass* pClass);
    // 0xB94BB0: this object's class strictly derives from pClass (the walk starts at its base record).
    bool IsDerivedKindOf(const SGWndRuntimeClass* pClass);
};

C_ASSERT(sizeof(CObj) == 4);

// 0x0110F8FC: the CObj runtime-class record (the root of every record's base chain).
extern SGWndRuntimeClass g_CObjRuntimeClass;
