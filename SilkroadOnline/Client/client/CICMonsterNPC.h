#pragma once

#include <stddef.h>               // offsetof
#include "BSNet/CClassLink.h"     // CClassLink<T>
#include "CICMonster.h"

// CICMonsterNPC (RTTI .?AVCICMonsterNPC@@): a monster that behaves like an NPC - the event boxes
// (the spawn reader switches to the record MOB_EVENT_PANDORA). Base CICMonster @0 (ctor 0x534B20
// calls CICMonster's 0x9D3DB0, dtor 0x534B80 ends in CICMonster's 0x9D32F0). sizeof 0x7CC: the
// factory CreateObject (0x534BE0) allocates 1996 bytes.
//
// Own members: the entry in the CICMonsterNPC object list (statics: auto-link flag 0xEAF3F8, count
// 0xEAF3FC, head 0xEAF400, tail 0xEAF404, cursor 0xEAF408, cursor flags 0xEAF40C; CClassLink<
// CICMonsterNPC> ctor 0x5349D0, unlink 0x534920, vftable 0xD8709C) and the NPC flag byte.
//
// Primary vftable 0xD870B4 (56 slots, CICMonster's layout), CAnimationCallback table 0xD870A4
// (CICharactor's entries). Overrides slots 0-2, 25 ReadSpawnData (0x535390), 38 DrawStatusBars
// (0x534F80) and 55 IsSelectableForLocalJob (0x534740). Runtime-class record 0xEE77AC, class id
// 0xEE77B8.
class CICMonsterNPC : public CICMonster
{
public:
    // Bits of m_byNpcFlags (all three are set by the Pandora spawn).
    enum
    {
        NPC_NOT_TARGETABLE = 0x01,   // IsTargetable is false
        NPC_NOT_SELECTABLE = 0x02,   // IsSelectableForLocalJob (slot 55) is false
        NPC_SHOW_HEALTH    = 0x04,   // DrawStatusBars draws the HP bar
        NPC_PANDORA        = NPC_NOT_TARGETABLE | NPC_NOT_SELECTABLE | NPC_SHOW_HEALTH,
    };

    // 0x534B60 (slot 0): the runtime-class record 0x00EE77AC. No object access.
    virtual void* GetClassMetadataAddress();
    // 0x534B70 (slot 1): the class id dword 0x00EE77B8. No object access.
    virtual INT_PTR GetClassMetadataValue();
    // 0x534B80; scalar deleting dtor 0x534C50 (slot 2, frees via MemCacheFree 0xB96130).
    virtual ~CICMonsterNPC();

    // 0x535390 (slot 25): CICMonster's reader, then the Pandora record: its id, the NPC flags, its
    // maximum HP and no custom flag 5.
    virtual void ReadSpawnData(CMsgStreamBuffer* pMsg);
    // 0x534F80 (slot 38): with NPC_SHOW_HEALTH the monster HP bar over the label (no CICharactor
    // rule; the alpha blend is switched off, not on).
    virtual void DrawStatusBars();
    // 0x534740 (slot 55): NPC_NOT_SELECTABLE is clear.
    virtual bool IsSelectableForLocalJob();

public:
    // 0x534B20: CICMonster base, the list entry, no NPC flag.
    CICMonsterNPC();

    // 0x534BE0: factory create entry: MemCacheAlloc(0x7CC) + ctor; NULL when the allocation fails.
    static CICMonsterNPC* CreateObject();
    // 0x534710: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CICMonsterNPC* pObject);

    // 0x534750: NPC_NOT_TARGETABLE is clear.
    bool IsTargetable();

public:
    CClassLink<CICMonsterNPC>  m_monsterNpcLink;   // +0x7B8 entry in the CICMonsterNPC object list
    BYTE                       m_byNpcFlags;       // +0x7C8 NPC_* bits
    BYTE                       m_abyPad7C9[3];     // +0x7C9

private:
    CICMonsterNPC(const CICMonsterNPC&);              // not defined
    CICMonsterNPC& operator=(const CICMonsterNPC&);   // not defined
};

C_ASSERT(sizeof(CClassLink<CICMonsterNPC>) == 0x10);
C_ASSERT(offsetof(CICMonsterNPC, m_monsterNpcLink) == 0x7B8);
C_ASSERT(offsetof(CICMonsterNPC, m_byNpcFlags)     == 0x7C8);
C_ASSERT(sizeof(CICMonsterNPC) == 0x7CC);

// 0x00EE77AC: the CICMonsterNPC runtime-class record (defined in CICMonsterNPC.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CICMonsterNPCRuntimeClass;
