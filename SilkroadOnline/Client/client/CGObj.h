#pragma once

#include <stddef.h>   // offsetof
#include "CObjChild.h"

// CGObj (RTTI .?AVCGObj@@, vftable 0xE09404, 7 slots). Direct base CObjChild at +0 (nonvirtual);
// base chain CGObj(+0) -> CObjChild(+0) -> CObj(+0), no further base. G35 proves the five CGObj
// seeds add no instance field of their own: the constructor only installs the vptr after the base
// ctor, and no body reads or writes past the inherited 0x20 prefix. Exact allocation size is not
// proven by any seed (no CGObj alloc/stride), so 0x20 is the supported working layout, matching the
// base; there may be an unproven tail.
//
// The vftable overrides CObjChild's slots 0..2 and inherits slots 3..6 unchanged:
//   slot 0 GetClassMetadataAddress (override, 0x629F60)   slot 4 ReturnMinusOneForArgument (inherited)
//   slot 1 GetClassMetadataValue   (override, 0x629F70)   slot 5 OnTimer                   (inherited)
//   slot 2 ~CGObj / scalar dtor     (override)            slot 6 ReturnZeroForArgument     (inherited)
//   slot 3 GetSharedDispatchMetadata (inherited)
// Slots 3..6 point at the exact CObjChild bodies (0xB924F0 / 0x46FDA0 / 0x46FD90 / 0x46FD80), so C++
// inheritance reproduces them without re-declaration.
class CGObj : public CObjChild
{
public:
    // 0x629F60 (slot 0): return the fixed metadata address 0x0110FA90. No object access. Differs from
    // CObjChild's getter (which returns 0x0110F818); this is a genuine CGObj override.
    virtual void* GetClassMetadataAddress();
    // 0x629F70 (slot 1): read and return the global metadata dword at 0x0110FA9C on every call. No
    // object access; not a constant and not a load at receiver+0x0C.
    virtual INT_PTR GetClassMetadataValue();
    // 0xBA9920 nondeleting dtor; 0xBA99C0 scalar deleting thunk (slot 2). The dtor installs the CGObj
    // vptr then tail-calls CObjChild::~CObjChild (base cleanup finally restores the CObj vptr); it
    // adds no CGObj cleanup. The thunk frees this via MemCacheFree (0xB96130) when its flags bit 0 is
    // set and returns the original this.
    virtual ~CGObj();

public:
    // 0xBA9900: call CObjChild::CObjChild at the unchanged receiver, install the CGObj vptr, return
    // this. Initializes no additional CGObj storage (exact).
    CGObj();

    // 0xBA9930: factory create entry: MemCacheAlloc(0x20) + ctor; NULL when the allocation fails.
    static CGObj* CreateObject();
    // 0xBA99A0: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CGObj* pObject);
};

/// CGObj declares no data member of its own, so its size equals the inherited 0x20 prefix (the factory
// CreateObject 0xBA9930 allocates 32 bytes).
C_ASSERT(sizeof(CGObj) == 0x20);

// 0x0110FA90: the CGObj runtime-class record (defined in CGObj.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CGObjRuntimeClass;
