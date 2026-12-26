#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LVector, LList
#include "CNIFWnd.h"

class CNIFMiniQuestSlot;
struct SQuest;

// CNIFMiniQuestWnd (RTTI .?AVCNIFMiniQuestWnd@@, sriflib): the mini quest list at the right screen
// edge: the quests the player tracks (at most 3), one CNIFMiniQuestSlot each, stacked from the first
// slot's position down. sizeof 0x374 (the factory CreateObject 0x5C8130 allocates 884 bytes).
// Runtime-class record 0xEE8890 (registered at 0xD68630), base CNIFWnd.
//
// Primary vtable 0xD9407C (CNIFWnd's layout); overrides:
//   0 0x5C6480 GetClassMetadataAddress   1 0x5C64A0 GetClassMetadataValue   2 0x5C64F0 ~CNIFMiniQuestWnd
//   3 0x5C4EE0 GetSharedDispatchMetadata
// Message map 0xD93F0C: OnCreate (0x5C4EF0).
class CNIFMiniQuestWnd : public CNIFWnd
{
public:
    // --- CNIFWnd slot overrides ---
    // slot 0 (0x5C6480): the CNIFMiniQuestWnd runtime-class record (0xEE8890).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x5C64A0): the record's +0x0C dword (0xEE889C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x5C63E0 (scalar deleting 0x5C64F0 frees through MemCacheFree).
    virtual ~CNIFMiniQuestWnd();
    // slot 3 (0x5C4EE0): the message map 0xD93F0C.
    virtual void* GetSharedDispatchMetadata();

public:
    // 0x5C7E70
    CNIFMiniQuestWnd();

    // 0x5C8130: factory create entry of the runtime-class record: MemCacheAlloc(0x374) + ctor; NULL
    // when the allocation fails.
    static CNIFMiniQuestWnd* CreateObject();
    // 0x5C4EB0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFMiniQuestWnd* pObject);

    // 0x5C5540 (inlined): the tracked quests (CNIFQuestSlot keeps its count in step with it).
    BYTE GetTrackedQuestCount() const        { return (BYTE)m_listTrackedQuests.size(); }

    // 0x5C88C0 (CNIFMiniQuestSlot::OnBindControls): take pSlot as one of the list's slots (the slot
    // vector is rebuilt from the slot list).
    void RegisterSlot(CNIFMiniQuestSlot* pSlot);
    // 0x5C89D0: the tracked quests into the slots in order, each slot under the previous one; the
    // slots left over are emptied and hidden.
    void RefreshQuestEntries();
    // 0x5C7B90: pQuest is tracked.
    bool ContainsQuest(SQuest* pQuest) const;
    // 0x5C8D60: track pQuest (unless 3 quests are tracked already) and lay the list out again.
    void AddActiveQuest(SQuest* pQuest);
    // 0x5C8F40 (the saved mini quest list): track every quest of the player's quest manager whose id is
    // in vecQuestIds.
    void AddTrackedQuests(LVector<DWORD>::Type& vecQuestIds);
    // 0x5C8E80: stop tracking pQuest; its slot's objective list is opened again.
    void RemoveTrackedQuest(SQuest* pQuest);
    // 0x5C8DB0: stop tracking the quest dwQuestId; its slot's objective list is opened again.
    void RemoveActiveQuest(DWORD dwQuestId);
    // Not in the original (CGInterface::RemoveQuest): no slot points to pQuest, which is deleted.
    void ForgetQuest(SQuest* pQuest);
    // 0x5C8FB0: the quest dwQuestId changed: its slot shows it again; the list is laid out again.
    void RefreshQuest(DWORD dwQuestId);
    // 0x5C8BA0 (the saved mini quest list): append the ids of the tracked quests to vecQuestIds.
    void GetTrackedQuestIds(LVector<DWORD>::Type& vecQuestIds);

    // --- message-map handler ---
    // 0x5C4EF0: move to the right screen edge (324 pixels in), keeping the height. 0.
    int  OnCreate(const int* pInfo, const void* pArgument);

private:
    enum
    {
        MAX_TRACKED_QUESTS = 3,
        RIGHT_MARGIN       = 324,
    };

    CNIFMiniQuestWnd(const CNIFMiniQuestWnd&);            // not defined
    CNIFMiniQuestWnd& operator=(const CNIFMiniQuestWnd&); // not defined

public:
    BYTE      m_byte348;                                   // +0x348 (ctor 0, not read by the class)
    BYTE      m_pad349[3];
    LVector<CNIFMiniQuestSlot*>::Type m_vecSlots;          // +0x34C the slots, last registered first
    LList<CNIFMiniQuestSlot*>::Type   m_listSlots;         // +0x35C the registered slots
    LList<SQuest*>::Type              m_listTrackedQuests; // +0x368 the tracked quests (at most 3)
};

C_ASSERT(sizeof(CNIFMiniQuestWnd) == 0x374);
C_ASSERT(offsetof(CNIFMiniQuestWnd, m_byte348)           == 0x348);
C_ASSERT(offsetof(CNIFMiniQuestWnd, m_vecSlots)          == 0x34C);
C_ASSERT(offsetof(CNIFMiniQuestWnd, m_listSlots)         == 0x35C);
C_ASSERT(offsetof(CNIFMiniQuestWnd, m_listTrackedQuests) == 0x368);

// 0x00EE8890: the CNIFMiniQuestWnd runtime-class record (defined in CNIFMiniQuestWnd.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CNIFMiniQuestWndRuntimeClass;
