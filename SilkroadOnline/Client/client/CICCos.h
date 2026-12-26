#pragma once

#include <stddef.h>               // offsetof
#include "BSLib/PoolStl.h"        // LString
#include "BSNet/CClassLink.h"     // CClassLink<T>
#include "CICNonuser.h"

// CICCos (RTTI .?AVCICCos@@; original ICCos.cpp): a COS - the companion objects a player owns (ride
// horses, transport / trade animals, attack and pick pets, the fellow of a guild). Base CICNonuser @0
// (ctor 0x9C6910 calls CICNonuser's 0x9D4280, dtor 0x9C5D90 ends in CICNonuser's 0x9D4330). sizeof
// 0x838: the factory CreateObject (0x9C6E10) allocates 2104 bytes. The local character's COS records
// are kept by its CCOSDataMgr (g_pLocalPlayer->GetCosDataMgr(), keyed by the COS GID).
//
// The kind of a COS is the TypeID4 of its record (bionic, TypeID 1/2/3/x): 1 ride horse, 2 transport,
// 3 / 4 attack / pick pet, 5 guild fellow, 6 (a COS with a fixed attached effect and no state byte).
//
// Primary vftable 0xDE211C (55 slots, no new slot), CAnimationCallback table (CICharactor's entries).
// Overrides slots 0-2, 5 OnTimer, 9 Update, 10 Render, 15 OnTransformChanged (draws the owner name),
// 19 Despawn, 20 IsVisible (CanSelect), 22 LoadReferenceData (a jump thunk to CICharactor's),
// 25 ReadSpawnData, 26 ReadSpawnType, 34 ReadCustomData, 41 IsFriendly and 42 CanAttack.
// Runtime-class record 0xEEF6F0, class id 0xEEF6FC.
class CICCos : public CICNonuser
{
public:
    // TypeID4 of a COS record (CosKind).
    enum
    {
        COS_NONE      = 0,    // not a bionic 1/2/3 record
        COS_RIDE      = 1,
        COS_TRANSPORT = 2,
        COS_ATTACK    = 3,
        COS_PICK      = 4,
        COS_FELLOW    = 5,    // the guild's COS: owner name in brackets, coloured like the guild
        COS_KIND6     = 6,
    };
    // Timers (CObjChild::AddTimer ids).
    enum
    {
        TIMER_OWNER_STALL = 1000,   // every 3 s: follow the owner into / out of the stall state
        TIMER_COOLDOWNS   = 1001,   // every 1 s: count the local COS's cooldowns down
    };

    // 0x9C5E60 (slot 0): the runtime-class record 0x00EEF6F0. No object access.
    virtual void* GetClassMetadataAddress();
    // 0x9C5E70 (slot 1): the class id dword 0x00EEF6FC. No object access.
    virtual INT_PTR GetClassMetadataValue();
    // 0x9C5D90; scalar deleting dtor 0x9C5E80 (slot 2, frees via MemCacheFree 0xB96130).
    virtual ~CICCos();

    // 0x9C6540 (slot 5): TIMER_OWNER_STALL / TIMER_COOLDOWNS, then CICharactor's handler.
    virtual void OnTimer(DWORD dwTimerId);
    // 0x9C59C0 (slot 9): pets set their walk speed and animation speed from the run speed; then
    // CICharactor's update, the local COS's target GID check and the owner-name colour.
    virtual void Update();
    // 0x9C57D0 (slot 10): CICharactor's render, only while ShouldDisplay.
    virtual void Render();
    // 0x9C6820 (slot 15, OnMessage): the status-bar pass also draws the owner name 20 px above the
    // labels; then CICharactor's handler.
    virtual void OnTransformChanged(int nKind, INT_PTR nParam);
    // 0x9C66E0 (slot 19): keep the last position in the local COS record, then CIGIDObject's despawn
    // with a fade of the model (and of the ride, when the record shows one).
    virtual void Despawn(int bImmediate);
    // 0x9C57F0 (slot 20, CanSelect): CICharactor's test, only while ShouldDisplay.
    virtual bool IsVisible();
    // 0x9C55D0 (slot 22): CICharactor's (the table entry is a jump thunk to it).
    virtual void LoadReferenceData(CMsgStreamBuffer* pMsg);
    // 0x9C60B0 (slot 25): the spawn reader of a COS (model, gear of a fellow, scale, names, owner GID,
    // timers).
    virtual void ReadSpawnData(CMsgStreamBuffer* pMsg);
    // 0x9C5D20 (slot 26): the spawn type; a newly summoned COS shows the summon effect and sound.
    virtual void ReadSpawnType(CMsgStreamBuffer* pMsg);
    // 0x9C6A40 (slot 34): custom name / flags, pet name, owner name, object kind and PK state.
    virtual void ReadCustomData(CMsgStreamBuffer* pMsg);
    // 0x9C5810 (slot 41): a ride asks its rider, a transport answers like a character; else false.
    virtual bool IsFriendly();
    // 0x9C58B0 (slot 42): a ride asks its rider, pets and fellows ask their user owner.
    virtual bool CanAttack(int nUnused);

public:
    // 0x9C6910: CICNonuser base, the list entry, no owner, custom flag 5, and a CCObjCharacter model
    // in place of CICNonuser's plain one.
    CICCos();

    // 0x9C6E10: factory create entry: MemCacheAlloc(0x838) + ctor; NULL when the allocation fails.
    static CICCos* CreateObject();
    // 0x9C5560: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CICCos* pObject);

    // 0x9C5580 (index name HasValidOwnerCharacter): the owner is a user and in the local party.
    bool IsOwnerPartyMember();
    // 0x9C56C0: false while the game options hide this COS (an owner of a hidden siege relation
    // in a fortress, or another player's pick pet).
    bool ShouldDisplay();
    // 0x9C5EA0: store the owner name; with bRebuildLabel also rebuild the owner label ("*name" for
    // other players' COS, "[name]" for a fellow).
    void SetOwnerName(const LString* pName, int bRebuildLabel);

    // The TypeID4 of the record when it is a COS record (bionic, TypeID 1/2/3), else COS_NONE
    // (the inlined type tests of every method).
    int GetCosKind() const;

public:
    CClassLink<CICCos>  m_cosLink;            // +0x79C entry in the CICCos object list (statics 0xEC4C3C..)
    BYTE                m_byUnknown7AC;       // +0x7AC 0 after ReadSpawnData; no reader in CICCos
    BYTE                m_abyPad7AD[3];       // +0x7AD
    DWORD               m_dwOwnerGID;         // +0x7B0 GID of the owning character
    LString             m_strOwnerName;       // +0x7B4 its name (spawn packet)
    CGFontTexture       m_ownerFont;        // +0x7D0 the owner label

private:
    CICCos(const CICCos&);              // not defined
    CICCos& operator=(const CICCos&);   // not defined
};

C_ASSERT(sizeof(CClassLink<CICCos>) == 0x10);
C_ASSERT(sizeof(LString) == 0x1C);
C_ASSERT(offsetof(CICCos, m_cosLink)      == 0x79C);
C_ASSERT(offsetof(CICCos, m_byUnknown7AC) == 0x7AC);
C_ASSERT(offsetof(CICCos, m_dwOwnerGID)   == 0x7B0);
C_ASSERT(offsetof(CICCos, m_strOwnerName) == 0x7B4);
C_ASSERT(offsetof(CICCos, m_ownerFont)  == 0x7D0);
C_ASSERT(sizeof(CICCos) == 0x838);

// 0x00EEF6F0: the CICCos runtime-class record (defined in CICCos.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CICCosRuntimeClass;
