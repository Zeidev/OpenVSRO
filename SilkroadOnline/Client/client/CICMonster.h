#pragma once

#include <stddef.h>               // offsetof
#include "BSNet/CClassLink.h"     // CClassLink<T>
#include "CICNonuser.h"

// CICMonster (RTTI .?AVCICMonster@@; original D:\vss-od\Silkroad\Client\client\ICMonster.cpp): a
// monster. Base CICNonuser @0 (ctor 0x9D3DB0 calls CICNonuser's 0x9D4280); base of CICMonsterNPC
// (ctor 0x534B20 / dtor 0x534B80). sizeof 0x7B8: the factory CreateObject (0x9D4070) allocates 1976
// bytes.
//
// Own members: the entry in the CICMonster object list (statics: auto-link flag 0xEC4D48, count
// 0xEC4D4C, head 0xEC4D50, tail 0xEC4D54, cursor 0xEC4D58, cursor flags 0xEC4D5C; CClassLink<CICMonster>
// ctor 0x9D3210, unlink 0x9D30F0, dtor 0x9D3270, scalar deleting dtor 0x9D32C0, vftable 0xDE26AC), the
// rarity / marker nibbles of the spawn packet and two dwords.
//
// Primary vftable 0xDE26C4 (56 slots: CICharactor's 0-54 plus slot 55), CAnimationCallback table
// 0xDE26B4 (CICharactor's entries). Overridden slots: 0-2, 15 OnTransformChanged (0x9D3E70),
// 19 Despawn (0x9D3C90), 22 LoadReferenceData (0x9D2F90, thunk to CICharactor's), 25 ReadSpawnData
// (0x9D3850), 41 IsFriendly (0x9D3010), 42 CanAttack (0x9D3020), 51 HandleEvent (0x534B50). Slots 35,
// 53 and 54 stay the CICharactor nullsubs. Runtime-class record 0xEF1A84, class id 0xEF1A90.
class CICMonster : public CICNonuser
{
public:
    // Values of m_byRarity (low nibble of the spawn packet's rarity byte).
    enum
    {
        RARITY_CHAMPION    = 1,   // 1.5x scale; model variant at least 2
        RARITY_UNIQUE      = 3,   // always drawn at full detail (CIObject::Render)
        RARITY_GIANT       = 4,   // 3.0x scale
        RARITY_ELITE       = 6,   // 1.7x scale
        RARITY_RANK_PREFIX = 7,   // the name gets the rank prefix text (CICharactor::SetName)
        RARITY_UNIQUE_EVENT = 8,  // always drawn at full detail (CIObject::Render)
    };
    // Values of m_byMarker (high nibble of the rarity byte).
    enum
    {
        MARKER_ICON = 1,          // a 16x16 icon left of the name (OnTransformChanged)
    };

    // 0x9D3320 (slot 0): the runtime-class record 0x00EF1A84. No object access.
    virtual void* GetClassMetadataAddress();
    // 0x9D3330 (slot 1): the class id dword 0x00EF1A90. No object access.
    virtual INT_PTR GetClassMetadataValue();
    // 0x9D32F0; scalar deleting dtor 0x9D3450 (slot 2, frees via MemCacheFree 0xB96130).
    virtual ~CICMonster();

    // 0x9D3E70 (slot 15): with kind TRANSFORM_STATUS, draw the marker icon left of the name label;
    // then CICharactor's handler.
    virtual void OnTransformChanged(int nKind, INT_PTR nParam);
    // 0x9D3C90 (slot 19): remove the monster: OnTransformChanged(REMOVED), UnregisterGid, then a
    // CIDecoDisappear fade-out of the model and of its ride (1.5 s; 0 s for a substituted monster),
    // or, with bImmediate or no model, the entity manager's deferred removal.
    virtual void Despawn(int bImmediate);
    // 0x9D2F90 (slot 22): CICharactor::LoadReferenceData (the table entry is a jump thunk to it).
    virtual void LoadReferenceData(CMsgStreamBuffer* pMsg);
    // 0x9D3850 (slot 25): the spawn reader of a monster (substitution, rarity, model, scale, quest
    // mark, spawn position and the ride the model record names).
    virtual void ReadSpawnData(CMsgStreamBuffer* pMsg);
    // 0x9D3010 (slot 41): false.
    virtual bool IsFriendly();
    // 0x9D3020 (slot 42, `retn 4`): false.
    virtual bool CanAttack(int nUnused);
    // 0x534B50 (slot 51): m_dwEventData.
    virtual INT_PTR HandleEvent();

    // --- new slot ---
    // 0x9D3160 (slot 55): false when the local character's job (GetObjectKind 1 / 2 / 3) is the side
    // this job monster belongs to (record type 1/2/1/3, 1/2/1/2 and 1/2/1/3 respectively).
    virtual bool IsSelectableForLocalJob();

public:
    // 0x9D3DB0: CICNonuser base, the list entry, custom flags = { 5 }, rarity / marker / event data 0.
    CICMonster();

    // 0x9D4070: factory create entry: MemCacheAlloc(0x7B8) + ctor; NULL when the allocation fails.
    static CICMonster* CreateObject();
    // 0x9D2F70: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CICMonster* pObject);

    // 0x9D3340 (free in the index): the GID of the nearest live monster (state bit 0) within 70 units
    // of the local character, or 0.
    static DWORD FindNearestMonsterGID();

    // 0x9D3470: dress a trader-job monster (thief / hunter record type) as a random Chinese or European
    // avatar: avatar model, gear by level, the job's trade outfit and the idle effect of its skill.
    // byAvatarIndex picks the avatar (index modulo the avatar count).
    void BuildJobDisguise(BYTE byAvatarIndex);
    // 0x9D2FA0: load pModelFile through the resource manager (asserts it loads) and attach it to the
    // model (ICompoundObj slot 15).
    void LoadEquipmentModel(LString* pModelFile);

private:
    // The monster that owns a CICMonster list entry (the original's unused accessor 0x9D3070).
    static CICMonster* FromLink(CClassLink<CICMonster>* pLink);

public:
    CClassLink<CICMonster>  m_monsterLink;     // +0x79C entry in the CICMonster object list
    BYTE                    m_byRarity;        // +0x7AC RARITY_* (low nibble of the spawn rarity byte)
    BYTE                    m_byMarker;        // +0x7AD MARKER_* (high nibble of the spawn rarity byte)
    WORD                    m_wPad7AE;         // +0x7AE
    DWORD                   m_dwSubstituted;   // +0x7B0 1: the record was the substitute record; despawn without fade
                                               //        (not initialised by the ctor)
    DWORD                   m_dwEventData;     // +0x7B4 slot 51's value; 0 after construction

private:
    CICMonster(const CICMonster&);              // not defined
    CICMonster& operator=(const CICMonster&);   // not defined
};

C_ASSERT(sizeof(CClassLink<CICMonster>) == 0x10);
C_ASSERT(offsetof(CICMonster, m_monsterLink)   == 0x79C);
C_ASSERT(offsetof(CICMonster, m_byRarity)      == 0x7AC);
C_ASSERT(offsetof(CICMonster, m_byMarker)      == 0x7AD);
C_ASSERT(offsetof(CICMonster, m_dwSubstituted) == 0x7B0);
C_ASSERT(offsetof(CICMonster, m_dwEventData)   == 0x7B4);
C_ASSERT(sizeof(CICMonster) == 0x7B8);

// 0x00EF1A84: the CICMonster runtime-class record (defined in CICMonster.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CICMonsterRuntimeClass;
