#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LVector, LList, LWString
#include "CNIFFrame.h"

class CNIFWnd;
class CNIFStatic;
class CNIFScrollBar;
class CNIFGuildWarSlot;
class CNIFContributionSlot;
struct SGuildWarDef;

// CNIFGuildWar (RTTI .?AVCNIFGuildWar@@, sriflib, NIFGuildWar.cpp): the guild-war tab of the community
// window (control 548): a list of the local guild's running wars (CNIFGuildWarSlot rows), the details
// of the selected war (scores, kills, prize, the time left, ticking on timer 1) and the guild members'
// war contributions (CNIFContributionSlot rows, scroll bar 256), sortable by name (button 248), rank
// (247) or donated points (63). The packet handlers of the war start / kill / end messages call its
// members. Own members +0x78C..+0x81F, sizeof 0x820 (factory CreateObject 0x5B29B0 allocates 2080
// bytes). Runtime-class record 0xEE86F0 (registered at 0xD67AF0), base CNIFFrame.
//
// Primary vtable 0xD9213C (CNIFFrame's 51-slot layout); overrides:
//   0 0x5AFB40 GetClassMetadataAddress   1 0x5AFB60 GetClassMetadataValue   2 0x5AFBE0 ~CNIFGuildWar
//   3 0x5AD770 GetSharedDispatchMetadata 5 0x5AE220 OnTimer
//  23 0x5B3980 SetVisible               36 0x5B1610 OnMouseWheel
// Secondary (CNIFTextBoard, 0xD920F4): only slot 0 0x5AFB50 (dtor thunk).
// Message map 0xD91E0C (base CNIFWnd's 0xE15F38, entries 0xEB23A0), stored by the dynamic
// initializer 0xD67B00: EnsureRowsInitialized (0x5B17F0), OnSortButtonClicked (0x5B3930, three
// entries), RefreshVisibleContributions (0x5B1520), OnBindControls (0x5B39B0).
class CNIFGuildWar : public CNIFFrame
{
public:
    // --- CNIFFrame slot overrides ---
    // slot 0 (0x5AFB40): the CNIFGuildWar runtime-class record (0xEE86F0).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x5AFB60): the record's +0x0C dword (0xEE86FC, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x5AF9D0 (scalar deleting 0x5AFBE0 frees through MemCacheFree).
    virtual ~CNIFGuildWar();
    // slot 3 (0x5AD770): the message map 0xD91E0C.
    virtual void* GetSharedDispatchMetadata();
    // slot 5 (0x5AE220): timer 1 ticks the selected war's time left.
    virtual void OnTimer(DWORD dwTimerId);
    // slot 23 (0x5B3980): refresh the war rows and the panel, sort the members by name, then show.
    virtual int SetVisible(unsigned char bVisible);
    // slot 36 (0x5B1610): the wheel scrolls the member list by one step and refreshes it; handled.
    virtual int OnMouseWheel(int nKeys, int nDelta, int x, int y);

public:
    // 0x5B23C0
    CNIFGuildWar();

    // 0x5B29B0: factory create entry of the runtime-class record: MemCacheAlloc(0x820) + ctor; NULL
    // when the allocation fails.
    static CNIFGuildWar* CreateObject();
    // 0x5AD710: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFGuildWar* pObject);

    // 0x5B1810: select war dwWarId (the rows update their highlight), refresh the panel.
    void SelectGuild(DWORD dwWarId);
    // 0x5B2D80: take pSlot as one of the war rows (the row vector is rebuilt from the row list).
    void RegisterGuildSlot(CNIFGuildWarSlot* pSlot);
    // 0x5B2E90: take pSlot as one of the member rows (the row vector is rebuilt from the row list).
    void RegisterContributionSlot(CNIFContributionSlot* pSlot);
    // 0x5B24C0: drop every war id.
    void ClearPendingWars();
    // 0x5B2A20: add war dwWarId, refresh the rows; start the 1 s timer for a war with a time limit.
    void AddPendingWar(DWORD dwWarId);
    // 0x5B2500: drop war dwWarId, refresh the rows; the timer stops when no war is left.
    void RemovePendingWar(DWORD dwWarId);
    // 0x5B3A70: no selection: refresh the panel, sort the members again, stop the timer.
    void ResetSelection();

    // --- the guild-war packet handlers' entry points ---
    // 0x5B2A80: a war began: record it (g_charDependentData), list it, show the "go to war" notice
    // and rebuild the hostile-guild tab.
    void OnGuildWarStarted(const SGuildWarDef* pDef, const LWString* pHostileGuildName);
    // 0x5AFC70: a kill in war dwWarId: byKind 1 our member dwMemberId killed pEnemyName (or "*" +
    // *pEnemyNameAlt), kind 2 the enemy killed him; dwScore goes to the war's score; the kill news.
    void OnGuildWarKill(BYTE byKind, DWORD dwWarId, DWORD dwScore, DWORD dwMemberId,
                        const LWString* pEnemyName, const LWString* pEnemyNameAlt);
    // 0x5B25A0: war dwWarId ended (dwWinnerGuildId won): the result box, drop the war, rebuild the
    // hostile-guild tab.
    void OnGuildWarEnded(DWORD dwWarId, DWORD dwWinnerGuildId);
    // 0x5AF760: refresh the panel and the hostile-guild tab.
    void OnGuildWarChanged();

    // --- message-map handlers ---
    // 0x5B39B0: bind the child controls, reset both scroll bars, fill the war rows, copy the members
    // unsorted; 0.
    int  OnBindControls(const int* pInfo, const void* pArgument);
    // 0x5B17F0: fill the war rows once.
    void EnsureRowsInitialized();
    // 0x5B3930: button 248 sorts by name, 247 by rank, 63 by donated points; another copies unsorted.
    void OnSortButtonClicked();
    // 0x5B1520: fill the member rows from the scroll position.
    void RefreshVisibleContributions(const int* pInfo, const void* pArgument);

private:
    enum
    {
        CONTROL_30              = 30,
        CONTROL_SORT_BY_NAME    = 248,
        CONTROL_SORT_BY_RANK    = 247,
        CONTROL_SORT_BY_POINTS  = 63,
        CONTROL_TIME_LEFT       = 546,
        CONTROL_MEMBER_SCROLL   = 256,
        CONTROL_WAR_SCROLL      = 246,
        // the details panel
        CONTROL_PANEL_547       = 547,
        CONTROL_PANEL_535       = 535,
        CONTROL_PANEL_536       = 536,
        CONTROL_PANEL_537       = 537,
        CONTROL_HOSTILE_NAME    = 541,
        CONTROL_SCORE_MINE      = 542,
        CONTROL_SCORE_OTHER     = 543,
        CONTROL_PANEL_538       = 538,
        CONTROL_PANEL_539       = 539,
        CONTROL_PANEL_540       = 540,
        CONTROL_PRIZE_LEVEL     = 544,
        CONTROL_PRIZE_GOLD      = 545,
        CONTROL_NO_SELECTION    = 62,
        // the hostile-guild tab inside the community window (GetHostileGuildWnd)
        CONTROL_COMMUNITY_GUILD = 164,
        CONTROL_HOSTILE_GUILD   = 2000
    };
    enum { SORT_BY_NAME = 0, SORT_BY_RANK = 1, SORT_BY_POINTS = 2, SORT_UNSORTED = 3 };
    enum { TIMER_TIME_LEFT = 1 };
    enum { TIME_UNLIMITED = 0x7FFFFFFF };

    // 0x5AD780: one second off the selected war's time left, shown as "hh : mm : ss".
    void TickTimeLeft();
public:   // CNIFGuildWnd refreshes the tab
    // 0x5AF160: show the details of war dwWarId (0: the selected one), or the "no selection" text.
    void RefreshSelectedInfoPanel(DWORD dwWarId);
    // 0x5B1720: fill the war rows from m_vecWarIds (the rest are cleared).
    void RefreshEntryRows();
    // 0x5B3100: copy the guild's member ids, order them by bySortMode into m_vecSortedMemberIds, set
    // the member scroll range.
    void SortContributions(BYTE bySortMode);
private:

public:
    DWORD                                   m_dwSelectedWarId;        // +0x78C
    BYTE                                    m_bRowsInitialized;       // +0x790 (ctor 0) EnsureRowsInitialized
    BYTE                                    abyReserved791[3];
    DWORD                                   m_dw794;                  // +0x794 (ctor 0; not read)
    BYTE                                    m_bySortMode;             // +0x798 (ctor SORT_UNSORTED)
    BYTE                                    abyReserved799[3];
    CNIFWnd*                                m_pControl30;             // +0x79C control 30
    CNIFWnd*                                m_pSortByName;            // +0x7A0 control 248
    CNIFWnd*                                m_pSortByRank;            // +0x7A4 control 247
    CNIFWnd*                                m_pSortByPoints;          // +0x7A8 control 63
    CNIFWnd*                                m_pTimeLeft;              // +0x7AC control 546
    CNIFScrollBar*                          m_pMemberScrollBar;       // +0x7B0 control 256
    CNIFScrollBar*                          m_pWarScrollBar;          // +0x7B4 control 246
    LList<CNIFGuildWarSlot*>::Type          m_listGuildSlots;         // +0x7B8 the registered war rows
    LList<CNIFContributionSlot*>::Type      m_listContributionSlots;  // +0x7C4 the registered member rows
    LVector<CNIFGuildWarSlot*>::Type        m_vecGuildSlots;          // +0x7D0 the war rows
    LVector<CNIFContributionSlot*>::Type    m_vecContributionSlots;   // +0x7E0 the member rows
    LVector<DWORD>::Type                    m_vecWarIds;              // +0x7F0 the running wars
    LVector<DWORD>::Type                    m_vecMemberIds;           // +0x800 the guild's member ids
    LVector<DWORD>::Type                    m_vecSortedMemberIds;     // +0x810 m_vecMemberIds in the shown order

private:
    CNIFGuildWar(const CNIFGuildWar&);            // not defined
    CNIFGuildWar& operator=(const CNIFGuildWar&); // not defined
};

C_ASSERT(sizeof(CNIFGuildWar) == 0x820);
C_ASSERT(offsetof(CNIFGuildWar, m_dwSelectedWarId)      == 0x78C);
C_ASSERT(offsetof(CNIFGuildWar, m_bRowsInitialized)     == 0x790);
C_ASSERT(offsetof(CNIFGuildWar, m_dw794)                == 0x794);
C_ASSERT(offsetof(CNIFGuildWar, m_bySortMode)           == 0x798);
C_ASSERT(offsetof(CNIFGuildWar, m_pControl30)           == 0x79C);
C_ASSERT(offsetof(CNIFGuildWar, m_pTimeLeft)            == 0x7AC);
C_ASSERT(offsetof(CNIFGuildWar, m_pMemberScrollBar)     == 0x7B0);
C_ASSERT(offsetof(CNIFGuildWar, m_pWarScrollBar)        == 0x7B4);
C_ASSERT(offsetof(CNIFGuildWar, m_listGuildSlots)       == 0x7B8);
C_ASSERT(offsetof(CNIFGuildWar, m_listContributionSlots) == 0x7C4);
C_ASSERT(offsetof(CNIFGuildWar, m_vecGuildSlots)        == 0x7D0);
C_ASSERT(offsetof(CNIFGuildWar, m_vecContributionSlots) == 0x7E0);
C_ASSERT(offsetof(CNIFGuildWar, m_vecWarIds)            == 0x7F0);
C_ASSERT(offsetof(CNIFGuildWar, m_vecMemberIds)         == 0x800);
C_ASSERT(offsetof(CNIFGuildWar, m_vecSortedMemberIds)   == 0x810);

// 0x00EE86F0: the CNIFGuildWar runtime-class record (defined in CNIFGuildWar.cpp).
extern SGWndRuntimeClass g_CNIFGuildWarRuntimeClass;
