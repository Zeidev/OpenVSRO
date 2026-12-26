#pragma once

#include <windows.h>
#include <stddef.h>
#include "BSLib/PoolStl.h"   // LString (GetName return type)

// CSubPrim (RTTI .?AVCSubPrim@@, vftable 0xE0AE40, 4 slots). Abstract polymorphic root, no base.
// Base of CPrimMtrl / CPrimNode (their own batches). Minimum proven extent 0x0C; exact sizeof is
// unproven (no allocation seen), so only the proven field offsets are asserted.
class CSubPrim
{
public:
    // 0xBC4960: install the vftable, zero +0x08, then store 0x0001FFFF at +0x04. Returns this.
    CSubPrim();

    // 0xBC4980 (slot 0 scalar deleting destructor 0xBC4F10): the ordinary destructor only reinstalls
    // the vftable; it leaves both scalar fields unchanged. The compiler-emitted scalar deleting thunk
    // frees this through j__free (0xB42C7C) when its flags bit 0 is set and returns the original this.
    virtual ~CSubPrim();

    // slots 1,2 (0xB436FD __purecall): two abstract virtuals. Signatures recovered from the first
    // concrete subclass (CPrimNode): slot 1 loads the sub-primitive from an archive with its owner, slot
    // 2 returns the sub-primitive's name. `pOwner` is kept as `void*` here so the base stays decoupled
    // from the concrete owner type; each subclass casts it.
    virtual int            Load(void* pArchive, void* pOwner) = 0;   // slot 1
    virtual const LString* GetName() = 0;                            // slot 2

    // slot 3 (0xBC4950): a bare `ret` no-op in the base; CPrimNode overrides it to release pooled
    // resources. Modelled as a concrete no-op virtual.
    virtual void Release();

public:
    int m_field04;  // +0x04  initialized to 0x0001FFFF; meaning/signedness unresolved
    INT_PTR m_field08;  // +0x08  initialized to 0; integer-vs-pointer unresolved
};

C_ASSERT(offsetof(CSubPrim, m_field04) == 0x04);
C_ASSERT(offsetof(CSubPrim, m_field08) == 0x08);
