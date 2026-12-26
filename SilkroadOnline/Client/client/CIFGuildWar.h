#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LMap
#include "CIFWnd.h"

struct SGWndRuntimeClass;
class CIFScrollManager;
class CIFGuildWarSlot;
class CIFContributionSlot;

// CIFGuildWar (RTTI .?AVCIFGuildWar@@, IFGuildWar.cpp): the guild-war page of the guild window
// (resinfo\ifguildwar.txt, sections Create / HostileGuildList / Contribution / WarStateInfo): the
// hostile guilds (CIFGuildWarSlot rows 200.. in the scroll list 50; button 30 sorts them by name),
// the details of the selected war (scores, prize, the time left, ticking on timer 1) and the
// members' contributions (CIFContributionSlot rows 300.. in the scroll list 80, sorted by the
// buttons 60 name / 61 rank / 62 points). sizeof 0x3A4 (the factory CreateObject 0x719790 allocates
// 932 bytes). Runtime-class record 0xEEB4F0 (registered at 0xD6F170, deleter 0x712890), base CIFWnd.
// The filling of the hostile list (0x71A1A0) and the war removal (0x718E50) are dead in the original.
//
// Primary vtable 0xDB1644 (CIFWnd's 49 slots); overrides:
//   0 0x7193D0 GetClassMetadataAddress   1 0x7193F0 GetClassMetadataValue   2 0x719620 ~CIFGuildWar
//   3 0x7128C0 GetSharedDispatchMetadata 4 0x7128D0 ReturnMinusOneForArgument (control id ranges)
//   5 0x718170 OnTimer                  10 0x718C80 OnCreate
// Secondary (CTextBoard, 0xDB15FC): only slot 0 0x7193E0 (dtor thunk).
// Message map 0xDB1584 (entries 0xEBBAA0.., filled by the dynamic initializer 0xD6F1A0): click on 30
// EnableHostileGuildNameSort (0x71A010), click on 60 (60..62) OnContributionSortSelected (0x71A030),
// click on 200 (200..249) OnHostileGuildSelected (0x718880).
class CIFGuildWar : public CIFWnd
{
public:
    enum
    {
        CONTROL_SORT_HOSTILE_BY_NAME = 30,
        CONTROL_HOSTILE_LIST    = 50,
        CONTROL_SORT_BY_NAME    = 60,   // 60 name, 61 rank, 62 points
        CONTROL_CONTRIBUTION_LIST = 80,
        CONTROL_HOSTILE_NAME    = 95,
        CONTROL_SCORE_MINE      = 96,
        CONTROL_SCORE_OTHER     = 97,
        CONTROL_PRIZE_LEVEL     = 105,
        CONTROL_PRIZE_GOLD      = 106,
        CONTROL_TIME_LEFT       = 107,
        CONTROL_NO_SELECTION    = 108,
        CONTROL_HOSTILE_SLOT    = 200,  // 200 .. 249
        CONTROL_CONTRIBUTION_SLOT = 300,
    };
    // m_bySortMode.
    enum { SORT_BY_NAME = 0, SORT_BY_RANK = 1, SORT_BY_POINTS = 2, SORT_UNSORTED = 3 };
    enum { TIMER_TIME_LEFT = 1 };
    enum { TIME_UNLIMITED = 0x7FFFFFFF };
    enum { SORT_BUTTON_COUNT = 3 };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x7193D0): the CIFGuildWar runtime-class record (0xEEB4F0).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7193F0): the record's +0x0C dword (0xEEB4FC, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x719300 (scalar deleting 0x719620 frees through MemCacheFree).
    virtual ~CIFGuildWar();
    // slot 3 (0x7128C0): the message map 0xDB1584.
    virtual void* GetSharedDispatchMetadata();
    // slot 4 (0x7128D0): the message-map id of a control id: 60..62 -> 60, 200..249 -> 200, else -1.
    virtual int ReturnMinusOneForArgument(void* pId);
    // slot 5 (0x718170): timer 1 ticks the wars' time left.
    virtual void OnTimer(DWORD dwTimerId);
    // slot 10 (0x718C80): the layout sections, the lists, no war selected. AL=1.
    virtual char OnCreate(int nParam);

public:
    // 0x719550
    CIFGuildWar();

    // 0x719790: factory create entry of the runtime-class record: MemCacheAlloc(0x3A4) + ctor; NULL
    // when the allocation fails.
    static CIFGuildWar* CreateObject();
    // 0x712890: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFGuildWar* pObject);

    // 0x718210: the details of the war dwWarId (0: the selected row's), or "no selection" (108).
    void RefreshWarDetails(DWORD dwWarId);
    // 0x719800: the contribution rows of the guild's members in the order bySortMode; unless
    // bForce, nothing happens while the order and the member count are unchanged.
    void SortContributors(BYTE bySortMode, int bForce);
    // 0x71A0B0 (only from the dead 0x71A1A0): a hostile row for the war dwWarId; the 1 s timer runs
    // for a war with a time limit.
    void AddHostileGuildSlot(DWORD dwWarId);
    // 0x716910 (only from the dead 0x71A1A0 / 0x71A070): every hostile row deleted.
    void ClearHostileGuildSlots();

    // --- message-map handlers ---
    // 0x71A010 (click on 30): the hostile rows sorted by name (once; later rows keep the order).
    void EnableHostileGuildNameSort();
    // 0x71A030 (click on 60..62): the contributions in the order of the button.
    void OnContributionSortSelected();
    // 0x718880 (click on 200..249): select the clicked hostile row and show its war.
    void OnHostileGuildSelected();

private:
    // 0x716AC0 (OnTimer): every limited war loses a second; the selected one's time is shown.
    void UpdateWarCountdowns();
    // 0x7169E0: every contribution row deleted.
    void ClearContributionSlots();
    // 0x716C10 / 0x716CA0: the first unused row id from 200 / 300 (the ids are kept in order).
    int  FindFreeHostileSlotId();
    int  FindFreeContributionSlotId();
    // 0x718180: a contribution row for dwMemberId (NULL when it cannot be made).
    CIFContributionSlot* AddContributionSlot(DWORD dwMemberId);
    // 0x719DF0: the hostile rows re-listed by guild name.
    void SortHostileGuildsByName();

public:
    LMap<int, CIFGuildWarSlot*>::Type     m_mapHostileSlots;      // +0x36C row id -> hostile row
    DWORD                   m_dwSelectedSlotId;     // +0x378 the selected hostile row id (0: none)
    BYTE                    m_bSortHostileByName;   // +0x37C
    BYTE                    m_abyPad37D[3];
    CIFWnd*                 m_pSortHostileButton;   // +0x380 control 30
    CIFScrollManager*       m_pHostileList;         // +0x384 control 50
    LMap<int, CIFContributionSlot*>::Type m_mapContributionSlots; // +0x388 row id -> contribution row
    DWORD                   m_dwMemberCount;        // +0x394 the guild members when last sorted
    BYTE                    m_bySortMode;           // +0x398 SORT_* (ctor SORT_UNSORTED)
    BYTE                    m_abyPad399[3];
    CIFWnd**                m_ppSortButtons;        // +0x39C operator new array of SORT_BUTTON_COUNT
    CIFScrollManager*       m_pContributionList;    // +0x3A0 control 80

private:
    CIFGuildWar(const CIFGuildWar&);            // not defined
    CIFGuildWar& operator=(const CIFGuildWar&); // not defined
};

C_ASSERT(sizeof(CIFGuildWar) == 0x3A4);
C_ASSERT(offsetof(CIFGuildWar, m_mapHostileSlots)      == 0x36C);
C_ASSERT(offsetof(CIFGuildWar, m_dwSelectedSlotId)     == 0x378);
C_ASSERT(offsetof(CIFGuildWar, m_bSortHostileByName)   == 0x37C);
C_ASSERT(offsetof(CIFGuildWar, m_pHostileList)         == 0x384);
C_ASSERT(offsetof(CIFGuildWar, m_mapContributionSlots) == 0x388);
C_ASSERT(offsetof(CIFGuildWar, m_bySortMode)           == 0x398);
C_ASSERT(offsetof(CIFGuildWar, m_ppSortButtons)        == 0x39C);
C_ASSERT(offsetof(CIFGuildWar, m_pContributionList)    == 0x3A0);

// 0x00EEB4F0: the CIFGuildWar runtime-class record (defined in CIFGuildWar.cpp).
extern SGWndRuntimeClass g_CIFGuildWarRuntimeClass;
