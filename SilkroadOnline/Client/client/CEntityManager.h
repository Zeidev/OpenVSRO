#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LMap
#include "CObjChild.h"

class CIEntity;
struct SGWndRuntimeClass;

// CEntityManager (RTTI .?AVCEntityManager@@, vftable 0xE090FC, 12 slots; sizeof 0x48 -- the factory
// CreateObject 0xBA3B80 allocates 72 bytes; original source .\entitymanager.cpp). Base CObjChild at +0.
// The owner of every game entity (CIEntity and its descendants): it hands out the entity ids, creates
// entities from their runtime-class records, runs them once per frame (Update / Render through the
// CClassLink<CIEntity> object list) and destroys them. Removal is deferred: DeferEntityRemoval moves
// an entity from the active map into the deferred map, and the next ClearDeferredEntities (end of
// UpdateEntities) deletes it. The constructor publishes the object in g_pEntityManager (0x0110F7D8); the
// game's instance is the derived CEntityManagerClient (slot 11 override).
//
// vftable (declaration order is slot order; slots 3..6 are CObjChild's):
//   0 GetClassMetadataAddress 0xBA3A10   7 ResetEntityMaps 0xBA2820   10 RenderEntities 0xBA2570
//   1 GetClassMetadataValue   0xBA3A20   8 ClearAll 0xBA3B70           11 CollectActiveEntityIds 0xBA24C0
//   2 ~CEntityManager 0xBA3940 (scalar deleting 0xBA3B50)  9 UpdateEntities 0xBA34E0
class CEntityManager : public CObjChild
{
public:
    // slot 0 (0xBA3A10): the CEntityManager runtime-class record (0x0110F978).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0xBA3A20): the record's base-class link (0x0110F984).
    virtual INT_PTR GetClassMetadataValue();
    // 0xBA3940; scalar deleting thunk 0xBA3B50 (slot 2, frees through MemCacheFree). Frees the id buffer,
    // clears g_pEntityManager, then the maps (deferred, active) and ~CObjChild. The entities still in
    // the maps are not deleted.
    virtual ~CEntityManager();

    // slot 7 (0xBA2820): reset the pending creator / entity ids of the next constructed entity, empty
    // both maps without deleting their entities and unlock the manager. The argument is not read
    // (CGame::LoadGameData passes 30000). 1.
    virtual char ResetEntityMaps(DWORD dwUnused);
    // slot 8 (0xBA3B70, a jump to Clear 0xBA3A30): release every entity. 1.
    virtual char ClearAll();
    // slot 9 (0xBA34E0): per-frame update. Collects the ids (slot 11) first, hands every listed entity
    // its queued events (CIEntity slot 11), then updates (CIEntity slot 9) each collected entity still
    // active -- bumping its update count and elapsed time -- and finally deletes the deferred ones.
    virtual void UpdateEntities();
    // slot 10 (0xBA2570): render (CIEntity slot 10) every listed entity that has an id and a non-zero
    // state. Returns 0 (the end of the list walk).
    virtual int RenderEntities();
    // slot 11 (0xBA24C0): write the id of every listed entity with an id into m_pIdBuffer (doubled when
    // full) and return the count. Overridden by CEntityManagerClient (riders after their rides).
    virtual int CollectActiveEntityIds();

public:
    // 0xBA3A70: empty maps, next id 0, locked, an id buffer for 10000 ids; publishes g_pEntityManager.
    CEntityManager();

    // 0xBA3B80: factory create entry: MemCacheAlloc(0x48) + ctor; NULL when the allocation fails.
    static CEntityManager* CreateObject();
    // 0xBA23C0: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CEntityManager* pObject);

    // 0xBA36D0: create an entity of pClass (NULL while the manager is locked). Picks the next free id
    // (wrapping past 0xFFFFFFFF to 1), presets it for the entity constructor, creates the object through
    // the record's factory, files it in the active map and calls its OnCreate (slot 7) with pCreateParam.
    CIEntity* CreateEntity(const SGWndRuntimeClass* pClass, void* pCreateParam);
    // 0xBA3770: mark pEntity removed and move it from the active to the deferred map (OnDestroy and the
    // object-list unlink happen now, the delete at the next ClearDeferredEntities). An entity without an
    // id is destroyed at once. Asserts (lines 209 / 221) for an id that is not active or already deferred.
    void DeferEntityRemoval(CIEntity* pEntity);
    // 0xBA3200: mark pEntity removed, take it out of the active map and destroy it now (OnDestroy, then
    // the deleting destructor). Asserts (lines 235 / 246) for an id that is not active or already
    // deferred.
    void DestroyEntity(CIEntity* pEntity);
    // 0xBA3150: delete every deferred entity and empty the deferred map.
    void ClearDeferredEntities();
    // 0xBA3A30: lock, defer the removal of every active entity, delete them, unlock. 1.
    char Clear();
    // 0x517250 (index FindMappedValueById): the active entity with id dwEntityId, NULL when none.
    CIEntity* FindEntity(DWORD dwEntityId);

    // Inlined by the callers (CGame::RenderOverlay, CGame::ClearWorldObjects): ids in use.
    int GetUsedIdCount() const { return (int)m_mapActive.size(); }
    // Inlined (CICharactor::SpawnPendingHitEffects): no entity can be created right now.
    bool IsLocked() const { return m_bLocked != 0; }

public:
    DWORD                            m_dwNextId;       // +0x20 last id handed out (ctor 0)
    LMap<DWORD, CIEntity*>::Type     m_mapActive;      // +0x24 the active entities by id
    LMap<DWORD, CIEntity*>::Type     m_mapDeferred;    // +0x30 entities whose removal is deferred
    BYTE                             m_bLocked;        // +0x3C no entity is created (ctor 1; Clear)
    BYTE                             m_byUnknown3D;    // +0x3D ctor 0; no reader found
    BYTE                             m_abPad3E[2];
    int                              m_nIdCapacity;    // +0x40 ids m_pIdBuffer holds (ctor 10000)
    DWORD*                           m_pIdBuffer;      // +0x44 ids collected by slot 11 (operator new)

private:
    CEntityManager(const CEntityManager&);              // not defined
    CEntityManager& operator=(const CEntityManager&);   // not defined
};

C_ASSERT(offsetof(CEntityManager, m_dwNextId)    == 0x20);
C_ASSERT(offsetof(CEntityManager, m_mapActive)   == 0x24);
C_ASSERT(offsetof(CEntityManager, m_mapDeferred) == 0x30);
C_ASSERT(offsetof(CEntityManager, m_bLocked)     == 0x3C);
C_ASSERT(offsetof(CEntityManager, m_byUnknown3D) == 0x3D);
C_ASSERT(offsetof(CEntityManager, m_nIdCapacity) == 0x40);
C_ASSERT(offsetof(CEntityManager, m_pIdBuffer)   == 0x44);
C_ASSERT(sizeof(CEntityManager) == 0x48);

// 0x0110F978: the CEntityManager runtime-class record (defined in CEntityManager.cpp).
extern SGWndRuntimeClass g_CEntityManagerRuntimeClass;
// 0x0110F7D8: the entity manager (set by the constructor, cleared by the destructor).
extern CEntityManager* g_pEntityManager;
