#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LVector
#include "CNIFWnd.h"

class CNIFScrollBar;
struct SQuestRewardItemList;
struct SQuestRewardText;

// CNIFQuestReward_ItemWnd (RTTI .?AVCNIFQuestReward_ItemWnd@@, sriflib): the item part of the quest
// reward window (control 120 of CNIFQuestReward): the reward items the player may take (filtered by
// race / country when the list asks), 20 slot hosts (301..320) paged by the scroll bar (40); clicking a
// slot selects it (up to the list's choice count; one choice replaces the selection). sizeof 0x3D8 (the
// factory CreateObject 0x606F30 allocates 984 bytes). Runtime-class record 0xEE9258 (registered at
// 0xD69A50), base CNIFWnd.
//
// Primary vtable 0xD97DCC (CNIFWnd's layout); overrides:
//   0 0x6068E0 GetClassMetadataAddress   1 0x606900 GetClassMetadataValue   2 0x606FA0 ~CNIFQuestReward_ItemWnd
//   3 0x605A30 GetSharedDispatchMetadata 4 0x605A40 ReturnMinusOneForArgument 36 0x606FF0 OnMouseWheel
// Secondary (CNIFTextBoard): only the destructor thunk (0x6068F0).
// Message map 0xD97D04, stored by the dynamic initializer 0xD69A60: OnCreate (0x607110),
// OnScrollChanged (0x606FC0), OnSlotClicked (0x607510).
class CNIFQuestReward_ItemWnd : public CNIFWnd
{
public:
    // --- CNIFWnd slot overrides ---
    // slot 0 (0x6068E0): the CNIFQuestReward_ItemWnd runtime-class record (0xEE9258).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x606900): the record's +0x0C dword (0xEE9264, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x606910 (scalar deleting 0x606FA0 frees through MemCacheFree).
    virtual ~CNIFQuestReward_ItemWnd();
    // slot 3 (0x605A30): the message map 0xD97D04.
    virtual void* GetSharedDispatchMetadata();
    // slot 4 (0x605A40): the slot hosts 301..320 share the message-map id 301; others -1.
    virtual int ReturnMinusOneForArgument(void* pId);
    // slot 36 (0x606FF0): unless the confirmation is open or nothing scrolls, the wheel scrolls one step
    // and the page is shown again (handled 1); else 0.
    virtual int OnMouseWheel(int nKeys, int nDelta, int x, int y);

public:
    // 0x606810
    CNIFQuestReward_ItemWnd();

    // 0x606F30: factory create entry of the runtime-class record: MemCacheAlloc(0x3D8) + ctor; NULL
    // when the allocation fails.
    static CNIFQuestReward_ItemWnd* CreateObject();
    // 0x6059D0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFQuestReward_ItemWnd* pObject);

    // 0x6071D0 (CNIFQuestReward::SetQuestRewards): the reward list pList: its choice count and the
    // entries the player may take (race / country checks when the list asks); range and page.
    void SetRewardList(SQuestRewardItemList* pList);
    // 0x605D30 (CNIFQuestReward): the chosen item ids when the choice is complete; else the missing
    // choice is announced (none chosen: MSG01, too few: MSG04) and NULL.
    LVector<DWORD>::Type* ValidateSelection();
    // 0x605C00: the scroll range: the entries past the 20 slots.
    void UpdateScrollRange();
    // 0x606A50: the 20 slots emptied, then filled from entry 10 * position on; chosen items glow.
    void RefreshRewardPage();
    // 0x607050 / 0x606DC0: choose / un-choose the item of the slot host pHost (its glow and the id list).
    void SelectReward(CNIFWnd* pHost);
    void DeselectReward(CNIFWnd* pHost);
    // 0x607350: several choices: the host nControlId toggles (refused with MSG03 when full).
    void OnSlotClickedMulti(int nControlId);
    // 0x607450: one choice: every host is un-chosen, the host nControlId chosen.
    void OnSlotClickedSingle(int nControlId);

    // --- message-map handlers ---
    // 0x607110: the 20 slot hosts (301..320, their slots enabled), the scroll bar (40), the range. 0.
    int  OnCreate(const int* pInfo, const void* pArgument);
    // 0x606FC0: the page follows the scroll bar unless the confirmation is open or nothing scrolls.
    void OnScrollChanged(int nUnused1, int nUnused2);
    // 0x607510: a slot was clicked: with a choice to make and no confirmation open, the clicked host
    // is (un)chosen.
    void OnSlotClicked();

private:
    enum
    {
        SLOT_COUNT          = 20,
        CONTROL_SLOT_FIRST  = 301,
        CONTROL_SLOT_LAST   = 320,
        CONTROL_SCROLL_BAR  = 40,
        SLOT_KIND_REWARD    = 188,   // CIFSlotWithHelp::SetSlotKind
        PAGE_STEP           = 10,    // entries per scroll position
    };

    CNIFQuestReward_ItemWnd(const CNIFQuestReward_ItemWnd&);            // not defined
    CNIFQuestReward_ItemWnd& operator=(const CNIFQuestReward_ItemWnd&); // not defined

public:
    LVector<CNIFWnd*>::Type           m_vecSlotHosts;     // +0x348 the CIFSlotWithHelpEx hosts, in order
    LVector<SQuestRewardText*>::Type  m_vecRewards;       // +0x358 the entries the player may take
    LVector<DWORD>::Type              m_vecSelectedIds;   // +0x368 the chosen item ids
    SQuestRewardItemList*             m_pItemList;        // +0x378 the list shown (SetRewardList)
    BYTE                              m_byChoiceCount;    // +0x37C items to choose (the list's bFlag5)
    BYTE                              m_pad37D[3];
    CNIFScrollBar*                    m_pScrollBar;       // +0x380 control 40 (ctor NULL)
    CNIFWnd*                          m_apSlotHosts[SLOT_COUNT];   // +0x384 hosts 301..320
    BYTE                              m_byte3D4;          // +0x3D4 (ctor 0)
    BYTE                              m_pad3D5[3];
};

C_ASSERT(sizeof(CNIFQuestReward_ItemWnd) == 0x3D8);
C_ASSERT(offsetof(CNIFQuestReward_ItemWnd, m_vecSlotHosts)   == 0x348);
C_ASSERT(offsetof(CNIFQuestReward_ItemWnd, m_vecRewards)     == 0x358);
C_ASSERT(offsetof(CNIFQuestReward_ItemWnd, m_vecSelectedIds) == 0x368);
C_ASSERT(offsetof(CNIFQuestReward_ItemWnd, m_pItemList)      == 0x378);
C_ASSERT(offsetof(CNIFQuestReward_ItemWnd, m_byChoiceCount)  == 0x37C);
C_ASSERT(offsetof(CNIFQuestReward_ItemWnd, m_pScrollBar)     == 0x380);
C_ASSERT(offsetof(CNIFQuestReward_ItemWnd, m_apSlotHosts)    == 0x384);
C_ASSERT(offsetof(CNIFQuestReward_ItemWnd, m_byte3D4)        == 0x3D4);

// 0x00EE9258: the CNIFQuestReward_ItemWnd runtime-class record (defined in CNIFQuestReward_ItemWnd.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CNIFQuestReward_ItemWndRuntimeClass;
