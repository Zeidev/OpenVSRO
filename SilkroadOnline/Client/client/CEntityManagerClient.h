#pragma once

#include "CEntityManager.h"

// CEntityManagerClient (RTTI .?AVCEntityManagerClient@@, vftable 0xDE1EC8, 12 slots; sizeof 0x48 -- the
// factory CreateObject 0x9C4480 allocates 72 bytes; no member of its own). The game's entity manager:
// CEntityManager with a different id collection order (slot 11), so that a ride is updated before the
// character riding it. Slots 0..2 and 11 are its own, 3..10 CEntityManager's.
class CEntityManagerClient : public CEntityManager
{
public:
    // slot 0 (0x9C4110): the CEntityManagerClient runtime-class record (0x00EEF690).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x9C4470): the record's base-class link (0x00EEF69C).
    virtual INT_PTR GetClassMetadataValue();
    // 0x9C4120; scalar deleting thunk 0x9C44F0 (slot 2, frees through MemCacheFree). Only ~CEntityManager.
    virtual ~CEntityManagerClient();
    // slot 11 (0x9C4770): as CEntityManager::CollectActiveEntityIds, but a character that rides another
    // (GetRideObject) puts the ride's id in front of its own, and a ride that has a rider (GetRiderObject)
    // is left to its rider. The buffer grows when fewer than two slots are free.
    virtual int CollectActiveEntityIds();

public:
    // 0x9C40F0: CEntityManager construction, then the vptr.
    CEntityManagerClient();

    // 0x9C4480: factory create entry: MemCacheAlloc(0x48) + ctor; NULL when the allocation fails.
    static CEntityManagerClient* CreateObject();
    // 0x9C4020: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CEntityManagerClient* pObject);

private:
    CEntityManagerClient(const CEntityManagerClient&);              // not defined
    CEntityManagerClient& operator=(const CEntityManagerClient&);   // not defined
};

C_ASSERT(sizeof(CEntityManagerClient) == 0x48);

// 0x00EEF690: the CEntityManagerClient runtime-class record (defined in CEntityManagerClient.cpp).
extern SGWndRuntimeClass g_CEntityManagerClientRuntimeClass;
