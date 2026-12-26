#pragma once

#include <stddef.h>               // offsetof
#include "BSLib/PoolStl.h"        // LWString
#include "CICNPC.h"

struct SGuildRecord;

// CICGuard (RTTI .?AVCICGuard@@; original ICGuard.cpp): a guard NPC that serves a guild (the fortress
// guards of a siege). Base CICNPC @0 (ctor 0x9C6F40 calls CICNPC's 0x9D4420, dtor 0x9C6FA0 ends in
// CICNPC's 0x9D4460). sizeof 0x7C4: the factory CreateObject (0x9C7050) allocates 1988 bytes.
// The spawn record type is bionic, TypeID 1/2/4 (STypeID::IsTidItemEquip4).
//
// Primary vftable 0xDE225C (55 slots, no new slot), CAnimationCallback table 0xDE2250 (CICharactor's
// entries). Overrides slots 0-2, 10 Render, 15 OnTransformChanged (DrawGuildLabel), 20 IsVisible
// (CanSelect) and 25 ReadSpawnData; slot 19 stays CICNPC::Despawn. Runtime-class record 0xEEF710,
// class id 0xEEF71C.
class CICGuard : public CICNPC
{
public:
    // 0x9C6F80 (slot 0): the runtime-class record 0x00EEF710. No object access.
    virtual void* GetClassMetadataAddress();
    // 0x9C6F90 (slot 1): the class id dword 0x00EEF71C. No object access.
    virtual INT_PTR GetClassMetadataValue();
    // 0x9C6FA0; scalar deleting dtor 0x9C70C0 (slot 2, frees via MemCacheFree 0xB96130).
    virtual ~CICGuard();

    // 0x9C6F00 (slot 10): CICharactor's render, only while the siege display options show the guard.
    virtual void Render();
    // 0x9C7260 (slot 15, DrawGuildLabel): the status-bar pass (TRANSFORM_STATUS) moves the label line
    // up 20 px and draws "[guild]" over a guard of a guild. The other kinds do nothing (no
    // CICharactor handler is chained).
    virtual void OnTransformChanged(int nKind, INT_PTR nParam);
    // 0x9C6F20 (slot 20, CanSelect): CICharactor's test, only while the guard is shown.
    virtual bool IsVisible();
    // 0x9C70E0 (slot 25): reference data, spawn position and custom data, then the guild id and name,
    // the guild record, the model at the record's scale, the spawn position and the name colour.
    virtual void ReadSpawnData(CMsgStreamBuffer* pMsg);

public:
    // 0x9C6F40: CICNPC base; no guild.
    CICGuard();

    // 0x9C7050: factory create entry: MemCacheAlloc(0x7C4) + ctor; NULL when the allocation fails.
    static CICGuard* CreateObject();
    // 0x9C6E80: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CICGuard* pObject);

    // 0x9C6EB0: false while the game options hide the guard's guild relation (siege allies 201 / 203
    // or enemies 202 / 204); true for a guard without a guild.
    bool ShouldDisplay();
    // 0x9C6EA0 (inline): m_dwGuildId.
    DWORD GetGuildId() { return m_dwGuildId; }

public:
    DWORD           m_dwGuildId;      // +0x7A0 the guild the guard serves (spawn packet; 0 = none)
    LWString        m_strGuildName;   // +0x7A4 its name (spawn packet)
    SGuildRecord*     m_pGuild;         // +0x7C0 the shared guild record (CGuildManager::AcquireGuild)

private:
    CICGuard(const CICGuard&);              // not defined
    CICGuard& operator=(const CICGuard&);   // not defined
};

C_ASSERT(sizeof(LWString) == 0x1C);
C_ASSERT(offsetof(CICGuard, m_dwGuildId)    == 0x7A0);
C_ASSERT(offsetof(CICGuard, m_strGuildName) == 0x7A4);
C_ASSERT(offsetof(CICGuard, m_pGuild)       == 0x7C0);
C_ASSERT(sizeof(CICGuard) == 0x7C4);

// 0x00EEF710: the CICGuard runtime-class record (defined in CICGuard.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CICGuardRuntimeClass;
