#pragma once

#include <stddef.h>               // offsetof
#include "CICNonuser.h"

// CICNPC (RTTI .?AVCICNPC@@; original ICNPC.cpp): a non-player character of the world (shop keepers,
// quest NPCs, ...). Base CICNonuser @0 (ctor 0x9D4420 calls CICNonuser's 0x9D4280); base of CICGuard
// (ctor 0x9C6F40). sizeof 0x7A0: the factory CreateObject (0x9D44A0) allocates 1952 bytes.
//
// Primary vftable 0xDE293C (55 slots), CAnimationCallback table 0xDE2930 (CICharactor's entries).
// Overrides slots 0-2, 19 Despawn (0x9D4480, a thunk to CIGIDObject::Despawn) and 25 ReadSpawnData
// (0x9D46C0). Runtime-class record 0xEF1AC4, class id 0xEF1AD0.
class CICNPC : public CICNonuser
{
public:
    // 0x9D4450 (slot 0): the runtime-class record 0x00EF1AC4. No object access.
    virtual void* GetClassMetadataAddress();
    // 0x9D4490 (slot 1): the class id dword 0x00EF1AD0. No object access.
    virtual INT_PTR GetClassMetadataValue();
    // 0x9D4460; scalar deleting dtor 0x9D45B0 (slot 2, frees via MemCacheFree 0xB96130).
    virtual ~CICNPC();

    // 0x9D4480 (slot 19): CIGIDObject::Despawn (the NPC table entry is a jump thunk to it).
    virtual void Despawn(int bImmediate);
    // 0x9D46C0 (slot 25): the spawn reader of an NPC: reference data, then the overrides of its
    // customization row (model, name, size), the spawn position / custom data, the model, and the
    // row's heading offset and scale.
    virtual void ReadSpawnData(CMsgStreamBuffer* pMsg);

public:
    // 0x9D4420: CICNonuser base, m_dwUnknown79C = 0.
    CICNPC();

    // 0x9D44A0: factory create entry: MemCacheAlloc(0x7A0) + ctor; NULL when the allocation fails.
    static CICNPC* CreateObject();
    // 0x9D43F0: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CICNPC* pObject);

public:
    DWORD   m_dwUnknown79C;     // +0x79C 0 after construction; no other access in CICNPC

private:
    CICNPC(const CICNPC&);              // not defined
    CICNPC& operator=(const CICNPC&);   // not defined
};

C_ASSERT(offsetof(CICNPC, m_dwUnknown79C) == 0x79C);
C_ASSERT(sizeof(CICNPC) == 0x7A0);

// 0x00EF1AC4: the CICNPC runtime-class record (defined in CICNPC.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CICNPCRuntimeClass;
