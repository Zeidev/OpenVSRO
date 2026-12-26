#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LList, LWString
#include "CNIFMainFrame.h"

// CNIFBattleArenaGuildWnd (RTTI .?AVCNIFBattleArenaGuildWnd@@, sriflib, NIFBattleArenaGuildWnd.cpp):
// the guild arena line-up (NIF 160): the guild's members (rows 100..107, scroll bar 6, list area 3) and
// the members sent into the arena (rows 200..207, scroll bar 7, list area 31, 16 at most), moved between
// the two lists with the add / remove buttons; "next" opens the rule selection (CNIFBattleArenaRuleWnd)
// with the arena's rule mask. sizeof 0x83C (the factory CreateObject 0x581710 allocates 2108 bytes).
// Runtime-class record 0xEE80B0 (registered at 0xD662D0), base CNIFMainFrame.
//
// Primary vtable 0xD8CB9C (CNIFMainFrame's 51-slot layout); overrides:
//   0 0x5816E0 GetClassMetadataAddress   1 0x581700 GetClassMetadataValue   2 0x5825E0 ~CNIFBattleArenaGuildWnd
//   3 0x580780 GetSharedDispatchMetadata 4 0x580790 ReturnMinusOneForArgument 10 0x5807C0 OnCreate
//  36 0x580C30 OnMouseWheel             43 0x580C70 CloseWindow
// Secondary (CNIFTextBoard): only the destructor thunk (0x5816F0).
// Message map 0xD8C918 (base CNIFMainFrame's 0xE15F20, entries 0xEB0530), stored by the dynamic
// initializer 0xD662E0: LoadGuildMembers (0x582B40), AddSelectedArenaMember (0x582600),
// RemoveSelectedArenaMember (0x582790), OpenRuleSelection (0x580C80), CloseArenaGuildWindow (0x5808F0),
// OnSelectGuildMember (0x5822B0), OnSelectArenaMember (0x582310), OnGuildMembersScrolled (0x582920),
// OnArenaMembersScrolled (0x582980).
class CNIFBattleArenaGuildWnd : public CNIFMainFrame
{
public:
    // One guild member of the line-up (0x24, operator new / free).
    struct SMember
    {
        BYTE     byLevel;      // +0x00 (new: 1)
        BYTE     m_pad01[3];
        DWORD    dwMemberId;   // +0x04 (new: -1) the arena join request sends it
        LWString strName;      // +0x08
    };

    // A row: the member it should show and the one it shows.
    struct SSlotView
    {
        SMember* pMember;
        SMember* pShown;
    };

    // --- CNIFMainFrame slot overrides ---
    // slot 0 (0x5816E0): the CNIFBattleArenaGuildWnd runtime-class record (0xEE80B0).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x581700): the record's +0x0C dword (0xEE80BC, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x582190 (scalar deleting 0x5825E0 frees through MemCacheFree).
    virtual ~CNIFBattleArenaGuildWnd();
    // slot 3 (0x580780): the message map 0xD8C918.
    virtual void* GetSharedDispatchMetadata();
    // slot 4 (0x580790): the guild rows 100..107 share the id 100, the arena rows 200..207 the id 200;
    // others -1.
    virtual int ReturnMinusOneForArgument(void* pId);
    // slot 10 (0x5807C0): CNIFMainFrame's. AL=1.
    virtual char OnCreate(int nParam);
    // slot 36 (0x580C30): the wheel scrolls the list under the cursor (the guild list first). 1.
    virtual int OnMouseWheel(int nKeys, int nDelta, int x, int y);
    // slot 43 (0x580C70): CloseArenaGuildWindow. 1.
    virtual char CloseWindow();

public:
    // 0x581580
    CNIFBattleArenaGuildWnd();

    // 0x581710: factory create entry of the runtime-class record: MemCacheAlloc(0x83C) + ctor; NULL
    // when the allocation fails.
    static CNIFBattleArenaGuildWnd* CreateObject();
    // 0x580760: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFBattleArenaGuildWnd* pObject);

    // 0x5807D0: the arena's rule mask (CNIFBattleArenaRuleWnd::PopulateAvailableRules).
    WORD SetArenaRuleMask(WORD wMask)        { m_wRuleMask = wMask; return wMask; }
    // 0x5807E0: bGuildList 1: the guild list (area 3, scroll bar 6), else the arena list (31, 7): when
    // pt is inside the list's area, the wheel scrolls it; 1, else 0.
    int  ScrollMemberListAtPoint(int bGuildList, short nDelta, POINT pt);
    // 0x582370: the first eight guild members into the guild rows, the scroll ranges, the counts.
    void InitializeMemberLists();
    // 0x580DD0: the member counts: guild (20) and arena entry (21, of 16).
    void SetStaticGuildNum();
    // 0x5810E0: every row of aSlots whose member changed shows it (bGuildList: rows 100.., else 200..).
    void RefreshVisibleSlots(SSlotView* aSlots, bool bGuildList);
    // 0x580F40: the row nControlId shows pMember's level (11) and name (12); NULL: empty.
    void SetSlotData(int nControlId, SMember* pMember);
    // 0x581B00: the bar of the row nControlId shows selected / plain.
    void SelectBarWnd(int nControlId, bool bSelected);
    // 0x581D20: nCount rows from nFirstId on show plain.
    void ClearSlotSelection(int nFirstId, int nCount);
    // 0x582410 (free in the original): the eight rows aSlots from member nFirst of listMembers on.
    static void GetVisiblePage(SSlotView* aSlots, LList<SMember*>::Type& listMembers, int nFirst);

    // --- message-map handlers ---
    // 0x582B40: a line-up entry per guild member of the character data; the lists. 0.
    int  LoadGuildMembers(const int* pInfo, const void* pArgument);
    // 0x582600: the selected guild member moves into the arena list (16 at most); both lists scroll.
    void AddSelectedArenaMember();
    // 0x582790: the selected arena member moves back into the guild list; both lists scroll.
    void RemoveSelectedArenaMember();
    // 0x580C80: hide, open the rule selection (NIF 162) for the rule mask, guild arena; without it the
    // window closes.
    void OpenRuleSelection();
    // 0x5808F0 (also CloseWindow and CNIFBattleArenaRuleWnd): remove the window (NIF 160).
    void CloseArenaGuildWindow();
    // 0x5822B0 / 0x582310: a guild / arena row was clicked: it is selected.
    void OnSelectGuildMember();
    void OnSelectArenaMember();
    // 0x582920 / 0x582980: the guild / arena rows follow their scroll bar.
    void OnGuildMembersScrolled(int nUnused1, int nUnused2);
    void OnArenaMembersScrolled(int nUnused1, int nUnused2);

private:
    enum
    {
        SLOT_COUNT            = 8,
        CONTROL_GUILD_FIRST   = 100,
        CONTROL_ARENA_FIRST   = 200,
        CONTROL_GUILD_SCROLL  = 6,
        CONTROL_ARENA_SCROLL  = 7,
        CONTROL_GUILD_AREA    = 3,
        CONTROL_ARENA_AREA    = 31,
        CONTROL_GUILD_COUNT   = 20,
        CONTROL_ARENA_COUNT   = 21,
        CONTROL_SLOT_BAR      = 10,
        CONTROL_SLOT_LEVEL    = 11,
        CONTROL_SLOT_NAME     = 12,
        MAX_ARENA_MEMBERS     = 16,
        NIF_GUILD_LINEUP      = 160,
        NIF_RULE_SELECT       = 162,
        ARENA_TYPE_GUILD      = 2,
    };

    CNIFBattleArenaGuildWnd(const CNIFBattleArenaGuildWnd&);            // not defined
    CNIFBattleArenaGuildWnd& operator=(const CNIFBattleArenaGuildWnd&); // not defined

public:
    WORD                   m_wRuleMask;                   // +0x798 (ctor 0)
    BYTE                   m_pad79A[2];
    LList<SMember*>::Type  m_listGuildMembers;            // +0x79C the members not in the arena (owned)
    LList<SMember*>::Type  m_listArenaMembers;            // +0x7A8 the members sent into the arena
    SSlotView              m_aGuildSlots[SLOT_COUNT];     // +0x7B4 the rows 100..107
    SSlotView              m_aArenaSlots[SLOT_COUNT];     // +0x7F4 the rows 200..207
    int                    m_nSelectedGuildRow;           // +0x834 (ctor -1)
    int                    m_nSelectedArenaRow;           // +0x838 (ctor -1)
};

C_ASSERT(sizeof(CNIFBattleArenaGuildWnd::SMember) == 0x24);
C_ASSERT(offsetof(CNIFBattleArenaGuildWnd::SMember, dwMemberId) == 0x04);
C_ASSERT(offsetof(CNIFBattleArenaGuildWnd::SMember, strName)    == 0x08);
C_ASSERT(sizeof(CNIFBattleArenaGuildWnd) == 0x83C);
C_ASSERT(offsetof(CNIFBattleArenaGuildWnd, m_wRuleMask)         == 0x798);
C_ASSERT(offsetof(CNIFBattleArenaGuildWnd, m_listGuildMembers)  == 0x79C);
C_ASSERT(offsetof(CNIFBattleArenaGuildWnd, m_listArenaMembers)  == 0x7A8);
C_ASSERT(offsetof(CNIFBattleArenaGuildWnd, m_aGuildSlots)       == 0x7B4);
C_ASSERT(offsetof(CNIFBattleArenaGuildWnd, m_aArenaSlots)       == 0x7F4);
C_ASSERT(offsetof(CNIFBattleArenaGuildWnd, m_nSelectedGuildRow) == 0x834);
C_ASSERT(offsetof(CNIFBattleArenaGuildWnd, m_nSelectedArenaRow) == 0x838);

// 0x00EE80B0: the CNIFBattleArenaGuildWnd runtime-class record (defined in CNIFBattleArenaGuildWnd.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CNIFBattleArenaGuildWndRuntimeClass;
