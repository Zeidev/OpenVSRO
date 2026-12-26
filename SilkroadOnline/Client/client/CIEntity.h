#pragma once

#include <stddef.h>   // offsetof
#include "BSLib/PoolStl.h"     // LVector
#include "BSNet/CClassLink.h"  // CClassLink<T>
#include "CObjChild.h"
#include "SEntityEvent.h"

// CIEntity (RTTI .?AVCIEntity@@, vftable 0xE08E54, 14 slots; original gfx\gfxmainframe\IEntity.h).
// Base CObjChild at +0 (nonvirtual). sizeof 0x54: the factory CreateObject (0xB93C90) allocates 84
// bytes and CIObject's CAnimationCallback base sits at +0x54. The root of every game entity
// (CIObject -> CIGIDObject -> CICharactor -> ...). Entities are created by the entity manager
// (CEntityManager::CreateEntity 0xBA36D0, through the runtime-class record's create entry), which
// presets s_dwPendingEntityId / s_dwPendingCreatorId for the constructor to pick up, then calls
// OnCreate (slot 7); its destroy path calls OnDestroy (slot 8) and sets m_bRemoved.
//
// Every entity is also in the CClassLink<CIEntity> object list (statics 0xED7D10..0xED7D24:
// auto-link flag, count, head, tail, iteration cursor, cursor flags; ctor 0xB93930, Unlink
// 0xB938C0, scalar deleting dtor 0xB93AC0, vftable 0xE08E4C), which the entity manager walks to
// collect ids and run ProcessQueuedEvents (slot 11).
//
// vftable (declaration order is slot order; slots 0-6 are CObjChild's):
//   0 GetClassMetadataAddress (override)    7 OnCreate               11 ProcessQueuedEvents
//   1 GetClassMetadataValue   (override)    8 OnDestroy              12 HandleQueuedEvent
//   2 ~CIEntity / scalar dtor (override)    9 Update                 13 OnEntityMessage
//   3-6 inherited                          10 Render
class CIEntity : public CObjChild
{
public:
    // 0xB93B50 (slot 0): return the class metadata address 0x0110F86C. No object access.
    virtual void* GetClassMetadataAddress();
    // 0xB93B60 (slot 1): return the class metadata dword 0x0110F878. No object access.
    virtual INT_PTR GetClassMetadataValue();
    // 0xB94080; scalar deleting thunk 0xB940E0 (slot 2, frees via MemCacheFree 0xB96130). Frees the
    // event queue, then the CClassLink member unlinks and ~CObjChild runs.
    virtual ~CIEntity();

    // 0x52EA70 (slot 7, `ret 4`): creation hook, called by CEntityManager::CreateEntity with its
    // creation parameter after construction. Default: nothing.
    virtual void OnCreate(void* pCreateParam);
    // 0x535540 (slot 8, `ret`): destruction hook of the entity manager. Default: nothing.
    virtual void OnDestroy();
    // 0xB936A0 (slot 9, `ret`): per-frame update hook (CIObject: model animation). Default: nothing.
    virtual void Update();
    // 0xB936B0 (slot 10, `ret`): render hook (CIObject: Render). Default: nothing.
    virtual void Render();
    // 0xB946A0 (slot 11): hand every queued event to HandleQueuedEvent in order, then empty the
    // queue (count 0; the vector keeps its size for reuse).
    virtual void ProcessQueuedEvents();
    // 0x4DFDB0 (slot 12, `ret 4`): handle one event. Default: accept it (true).
    virtual bool HandleQueuedEvent(SEntityEvent* pEvent);
    // 0x4DFDC0 (slot 13, `ret 8`): two-argument notification hook. Default: 0.
    virtual INT_PTR OnEntityMessage(DWORD dwMessage, DWORD dwParam);

public:
    // 0xB93AF0: take the pending entity/creator ids preset by the creator and reset them to 0;
    // m_dwState 1, the other fields 0. +0x34 is left untouched (exact).
    CIEntity();

    // 0xB93C90: factory create entry: MemCacheAlloc(0x54) + ctor; NULL when the allocation fails.
    static CIEntity* CreateObject();
    // 0xB938A0: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIEntity* pObject);

    // 0xB949D0: append a copy of *pEvent to the event queue (allocated on first use, grown by 10
    // entries when full). Returns the queued copy.
    SEntityEvent* QueueEvent(const SEntityEvent* pEvent);

    // The removal the weather particles, the damage texts and CGWeatherManager request when they are finished
    // (the IEntity.h:114 body, inlined at each use): an entity the manager registered (nonzero m_dwEntityId)
    // must not be removed this way (assertion, then a debug break when the dialog is dismissed with abort); an
    // unregistered one is handed to CEntityManager::DeferEntityRemoval (g_pEntityManager).
    void RequestRemoval();

public:
    CClassLink<CIEntity>           m_link;            // +0x20  entry in the CIEntity object list
    DWORD                          m_dwEntityId;      // +0x30  manager-assigned unique id
    DWORD                          m_dwUnknown34;     // +0x34  not touched by the ctor
    DWORD                          m_dwFrameStamp;    // +0x38  frame stamp (CIObject::Render caches it)
    DWORD                          m_dwElapsedTime;   // +0x3C  (getter 0x9C5120 is dead)
    DWORD                          m_dwState;         // +0x40  1 after construction (CIGIDObject sets 0)
    BYTE                           m_bRemoved;        // +0x44  set by the manager's removal paths
    BYTE                           m_abPad45[3];      // +0x45
    LVector<SEntityEvent>::Type*   m_pEventQueue;     // +0x48  heap vector object (operator new 0x10)
    int                            m_nQueuedEvents;   // +0x4C  events in use at the front of the queue
    DWORD                          m_dwCreatorId;     // +0x50  entity id of the spawning entity (or 0)

    static DWORD s_dwPendingCreatorId;   // 0x0110F860  creator id for the next constructed entity
    static DWORD s_dwPendingEntityId;    // 0x0110F864  id for the next constructed entity

private:
    CIEntity(const CIEntity&);            // not defined; no copy reached in the original
    CIEntity& operator=(const CIEntity&); // not defined
};

C_ASSERT(sizeof(CClassLink<CIEntity>) == 0x10);
C_ASSERT(sizeof(LVector<SEntityEvent>::Type) == 0x10);
C_ASSERT(sizeof(CIEntity) == 0x54);

// 0x0110F86C: the CIEntity runtime-class record (defined in CIEntity.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIEntityRuntimeClass;
C_ASSERT(offsetof(CIEntity, m_link)          == 0x20);
C_ASSERT(offsetof(CIEntity, m_dwEntityId)    == 0x30);
C_ASSERT(offsetof(CIEntity, m_dwUnknown34)   == 0x34);
C_ASSERT(offsetof(CIEntity, m_dwFrameStamp)  == 0x38);
C_ASSERT(offsetof(CIEntity, m_dwElapsedTime) == 0x3C);
C_ASSERT(offsetof(CIEntity, m_dwState)       == 0x40);
C_ASSERT(offsetof(CIEntity, m_bRemoved)      == 0x44);
C_ASSERT(offsetof(CIEntity, m_pEventQueue)   == 0x48);
C_ASSERT(offsetof(CIEntity, m_nQueuedEvents) == 0x4C);
C_ASSERT(offsetof(CIEntity, m_dwCreatorId)   == 0x50);
