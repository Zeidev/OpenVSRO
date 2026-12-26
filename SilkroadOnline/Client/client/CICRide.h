#pragma once

#include "CICNonuser.h"

// CICRide (RTTI .?AVCICRide@@): the mount a character rides that has no server object of its own
// (CICMonster creates one for a monster that spawns on a ride). Base CICNonuser @0 (ctor 0x9DAAD0
// calls CICNonuser's 0x9D4280, dtor 0x9DAB00 ends in CICNonuser's 0x9D4330). No own members:
// sizeof 0x79C, the factory CreateObject (0x9DAB40) allocates 1948 bytes.
//
// Primary vftable 0xDE2D44 (55 slots, no new slot), CAnimationCallback table 0xDE2D38 (CICharactor's
// entries). Overrides slots 0-2, 9 Update and 10 Render. Runtime-class record 0xEF1B98, class id
// 0xEF1BA4.
class CICRide : public CICNonuser
{
public:
    // 0x9DAAF0 (slot 0): the runtime-class record 0x00EF1B98. No object access.
    virtual void* GetClassMetadataAddress();
    // 0x9DAB30 (slot 1): the class id dword 0x00EF1BA4. No object access.
    virtual INT_PTR GetClassMetadataValue();
    // 0x9DAB00; scalar deleting dtor 0x9DABB0 (slot 2, frees via MemCacheFree 0xB96130).
    virtual ~CICRide();

    // 0x9DABD0 (slot 9): follow the rider - its world position, and in ride modes 0-2 a model
    // transform at the rider's position (mode 0 also turned to its yaw), then CICharactor's update.
    // Without a rider the ride removes itself once its entity is still registered.
    virtual void Update();
    // 0x9DAB20 (slot 10): CICharactor's render (the table entry is a jump thunk to it).
    virtual void Render();

public:
    // 0x9DAAD0: CICNonuser base only.
    CICRide();

    // 0x9DAB40: factory create entry: MemCacheAlloc(0x79C) + ctor; NULL when the allocation fails.
    static CICRide* CreateObject();
    // 0x9DAAB0: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CICRide* pObject);

private:
    CICRide(const CICRide&);              // not defined
    CICRide& operator=(const CICRide&);   // not defined
};

C_ASSERT(sizeof(CICRide) == 0x79C);

// 0x00EF1B98: the CICRide runtime-class record (defined in CICRide.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CICRideRuntimeClass;
