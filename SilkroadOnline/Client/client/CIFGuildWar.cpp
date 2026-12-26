#include "CIFGuildWar.h"
#include "CIFGuildWarSlot.h"
#include "CIFContributionSlot.h"
#include "CIFScrollManager.h"
#include "CIFStatic.h"                          // SetTextFormatted
#include "CCharacterDependentData.h"            // g_charDependentData: the guild, its wars
#include "SGuildInfo.h"
#include "SGuildMember.h"
#include "SHostileGuildWar.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <stdlib.h>                             // _countof
#include <new>                                  // placement new, operator new

// --- runtime-class record ---
// 0x00EEB4F0 (registered at 0xD6F170): "CIFGuildWar", sizeof 0x3A4, base CIFWnd.
SGWndRuntimeClass g_CIFGuildWarRuntimeClass("CIFGuildWar", CIFGuildWar::CreateObject, CIFGuildWar::DestroyObject,
                                            &g_CIFWndRuntimeClass, sizeof(CIFGuildWar), 0);

// 0xDB1584: the CIFGuildWar message map, walked by the dispatcher.
BEGIN_MSGMAP(CIFGuildWar, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 30, 30, MSGSIG_V, CIFGuildWar::EnableHostileGuildNameSort)   // 0x71A010
    MSGMAP_ENTRY(0x1, 0x0, 60, 60, MSGSIG_V, CIFGuildWar::OnContributionSortSelected)   // 0x71A030
    MSGMAP_ENTRY(0x1, 0x0, 200, 200, MSGSIG_V, CIFGuildWar::OnHostileGuildSelected)     // 0x718880
END_MSGMAP()

// --- unported callees ---
// 0x8C1D50 (free): nValue in decimal with a separator every nGroupDigits digits into *pOut.
extern LWString* FormatInt64Grouped(LWString* pOut, __int64 nValue, int nGroupDigits, DWORD* pdwColor);

namespace
{
    const char* const s_szLayout         = "resinfo\\ifguildwar.txt";
    const char* const s_szSectionCreate  = "Create";
    const char* const s_szSectionHostile = "HostileGuildList";
    const char* const s_szSectionContrib = "Contribution";
    const char* const s_szSectionState   = "WarStateInfo";

    const int   CONTROL_SORT_BUTTON     = 61;   // all three entries of m_ppSortButtons (see OnCreate)
    const int   CONTROL_RANGE_SORT_LAST = 62;
    const int   CONTROL_RANGE_SLOT_LAST = 249;
    const RECT  kHostileRowRect         = { 0, 0, 144, 24 };
    const RECT  kContributionRowRect    = { 0, 0, 403, 24 };
    const int   LIST_ROW_HEIGHT         = 23;
    const int   HOSTILE_VISIBLE_ROWS    = 6;
    const int   CONTRIBUTION_VISIBLE_ROWS = 3;
    const int   SCROLL_INSERT_APPEND    = 1;
    const int   SCROLL_INSERT_FRONT     = 2;
    const DWORD TIMER_INTERVAL_MS       = 1000;

    // The victory points of the prize levels (0xDB158C).
    const int s_anPrizeByLevel[8] = { 0, 5000, 10000, 50000, 100000, 150000, 250000, 300000 };

    // The details controls of a war (all but "no selection").
    const int s_anDetailControls[] = { 12, 91, 92, 93, CIFGuildWar::CONTROL_HOSTILE_NAME,
                                       CIFGuildWar::CONTROL_SCORE_MINE, CIFGuildWar::CONTROL_SCORE_OTHER,
                                       100, 101, 102, CIFGuildWar::CONTROL_PRIZE_LEVEL,
                                       CIFGuildWar::CONTROL_PRIZE_GOLD, CIFGuildWar::CONTROL_TIME_LEFT };

    const wchar_t* Text(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }

    SHostileGuildWar* FindWar(DWORD dwWarId)
    {
        return static_cast<SHostileGuildWar*>(g_charDependentData.FindHostileGuild(dwWarId));
    }

    // "hh : mm : ss" of dwSeconds.
    void FormatTimeLeft(wchar_t* pszBuffer, size_t nCount, DWORD dwSeconds)
    {
        swprintf_s(pszBuffer, nCount, L"%0.2d : %0.2d : %0.2d", dwSeconds / 3600, dwSeconds % 3600 / 60,
                   dwSeconds % 3600 % 60);
    }

    // The window shows when bShow, hides otherwise (only when it changes).
    void ShowControl(CIFWnd* pWnd, bool bShow)
    {
        if ( (pWnd->IsVisible() != 0) != bShow )
            pWnd->SetVisible(bShow);
    }

    // The first free id from nFirst in the ordered keys of mapSlots (a gap, or past the last).
    template <typename TMap>
    int FindFreeSlotId(const TMap& mapSlots, int nFirst)
    {
        int nLast = nFirst;
        bool bAny = false;
        for ( typename TMap::const_iterator it = mapSlots.begin(); it != mapSlots.end(); ++it )
        {
            if ( (unsigned int)(it->first - nLast) > 1 )
                return nLast + 1;
            nLast = it->first;
            bAny = true;
        }
        return bAny ? nLast + 1 : nFirst;
    }
}

// 0x719550
CIFGuildWar::CIFGuildWar()   // : CIFWnd() (0x654520)
    : m_dwSelectedSlotId(0)
    , m_bSortHostileByName(0)
    , m_dwMemberCount(0)
    , m_bySortMode(SORT_UNSORTED)
    , m_ppSortButtons(NULL)
{
    // The control pointers and m_ppSortButtons are set by OnCreate.
}

// 0x719300 (scalar deleting 0x719620, CTextBoard thunk 0x7193E0): the sort button array, the two row
// maps; then ~CIFWnd (0x653720). The rows are child windows.
CIFGuildWar::~CIFGuildWar()
{
    ::operator delete(m_ppSortButtons);
    m_ppSortButtons = NULL;
}

// 0x719790
CIFGuildWar* CIFGuildWar::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFGuildWar));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFGuildWar();
}

// 0x712890
void CIFGuildWar::DestroyObject(CIFGuildWar* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFGuildWar();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7193D0)
void* CIFGuildWar::GetClassMetadataAddress()
{
    return &g_CIFGuildWarRuntimeClass;
}

// slot 1 (0x7193F0): the dword at record+0x0C (0xEEB4FC).
INT_PTR CIFGuildWar::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFGuildWarRuntimeClass.pParent;
}

// slot 3 (0x7128C0)
void* CIFGuildWar::GetSharedDispatchMetadata()
{
    return &g_CIFGuildWarMessageMap;
}

// slot 4 (0x7128D0)
int CIFGuildWar::ReturnMinusOneForArgument(void* pId)
{
    const int nId = (int)(INT_PTR)pId;
    if ( (unsigned int)(nId - CONTROL_SORT_BY_NAME) <= (unsigned int)(CONTROL_RANGE_SORT_LAST - CONTROL_SORT_BY_NAME) )
        return CONTROL_SORT_BY_NAME;
    if ( (unsigned int)(nId - CONTROL_HOSTILE_SLOT) <= (unsigned int)(CONTROL_RANGE_SLOT_LAST - CONTROL_HOSTILE_SLOT) )
        return CONTROL_HOSTILE_SLOT;
    return -1;
}

// slot 5 (0x718170)
void CIFGuildWar::OnTimer(DWORD dwTimerId)
{
    if ( dwTimerId == TIMER_TIME_LEFT )
        UpdateWarCountdowns();
}

// slot 10 (0x718C80)
char CIFGuildWar::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString(s_szSectionCreate), this);
    m_resource.CreateControlsFromLayout(LString(s_szSectionHostile), this);
    m_resource.CreateControlsFromLayout(LString(s_szSectionContrib), this);
    m_resource.CreateControlsFromLayout(LString(s_szSectionState), this);

    m_pSortHostileButton = m_resource.FindValueByKey(CONTROL_SORT_HOSTILE_BY_NAME, true);
    m_pHostileList = static_cast<CIFScrollManager*>(m_resource.FindValueByKey(CONTROL_HOSTILE_LIST, true));
    m_pHostileList->SetKeepItemVisibility(1);
    m_pHostileList->SetRowHeight(LIST_ROW_HEIGHT);
    m_pHostileList->SetVisibleItemCount(HOSTILE_VISIBLE_ROWS);
    m_pHostileList->SetTopOffset(0);
    m_pHostileList->ConfigureMargins(0, 0);

    // (Every entry is control 61; the original reads the same control three times.)
    m_ppSortButtons = static_cast<CIFWnd**>(::operator new(sizeof(CIFWnd*) * SORT_BUTTON_COUNT));
    for ( int i = 0; i < SORT_BUTTON_COUNT; ++i )
        m_ppSortButtons[i] = m_resource.FindValueByKey(CONTROL_SORT_BUTTON, true);

    m_pContributionList = static_cast<CIFScrollManager*>(m_resource.FindValueByKey(CONTROL_CONTRIBUTION_LIST, true));
    m_pContributionList->SetKeepItemVisibility(1);
    m_pContributionList->SetRowHeight(LIST_ROW_HEIGHT);
    m_pContributionList->SetVisibleItemCount(CONTRIBUTION_VISIBLE_ROWS);
    m_pContributionList->SetTopOffset(0);
    m_pContributionList->ConfigureMargins(0, 0);

    m_dwSelectedSlotId = 0;
    m_bSortHostileByName = 0;
    RefreshWarDetails(0);
    m_dwMemberCount = 0;
    m_bySortMode = SORT_UNSORTED;
    return 1;
}

// --- the hostile guilds ---

// 0x716910
void CIFGuildWar::ClearHostileGuildSlots()
{
    m_pHostileList->ClearItemList();
    if ( !m_mapHostileSlots.size() )
        return;
    for ( LMap<int, CIFGuildWarSlot*>::Type::iterator it = m_mapHostileSlots.begin();
          it != m_mapHostileSlots.end(); ++it )
        CGWnd::DestroyWnd(it->second);
    m_mapHostileSlots.clear();
}

// 0x716C10
int CIFGuildWar::FindFreeHostileSlotId()
{
    return FindFreeSlotId(m_mapHostileSlots, CONTROL_HOSTILE_SLOT);
}

// 0x71A0B0
void CIFGuildWar::AddHostileGuildSlot(DWORD dwWarId)
{
    // An unknown war gets no row; a row that cannot be made is left out.
    SHostileGuildWar* pWar = FindWar(dwWarId);
    if ( !pWar )
        return;
    const int nId = FindFreeHostileSlotId();
    CIFGuildWarSlot* pSlot = static_cast<CIFGuildWarSlot*>(
        CGWnd::CreateWnd(this, &g_CIFGuildWarSlotRuntimeClass, &kHostileRowRect, nId, 0));
    if ( !pSlot )
        return;
    pSlot->SetGuild(pWar->dwGuildWarID, pWar->strHostileGuildName);
    m_mapHostileSlots.insert(std::make_pair(nId, pSlot));
    if ( m_bSortHostileByName )
        SortHostileGuildsByName();
    else
        m_pHostileList->InsertItem(pSlot, SCROLL_INSERT_APPEND, 0);
    if ( !HasTimer(TIMER_TIME_LEFT) && pWar->dwField3C != TIME_UNLIMITED )
        AddTimer(TIMER_TIME_LEFT, TIMER_INTERVAL_MS);
}

// 0x719DF0
void CIFGuildWar::SortHostileGuildsByName()
{
    LMultiMap<LWString, CIFGuildWarSlot*>::Type mapByName;
    m_pHostileList->ClearItemList();
    for ( LMap<int, CIFGuildWarSlot*>::Type::iterator it = m_mapHostileSlots.begin();
          it != m_mapHostileSlots.end(); ++it )
    {
        CIFGuildWarSlot* pSlot = it->second;
        if ( SHostileGuildWar* pWar = FindWar(pSlot->m_dwGuildId) )
            mapByName.insert(LMultiMap<LWString, CIFGuildWarSlot*>::Type::value_type(pWar->strHostileGuildName, pSlot));
    }
    // From the last name back, each to the front of the list.
    for ( LMultiMap<LWString, CIFGuildWarSlot*>::Type::reverse_iterator it = mapByName.rbegin();
          it != mapByName.rend(); ++it )
        m_pHostileList->InsertItem(it->second, SCROLL_INSERT_FRONT, 0);
}

// 0x71A010
void CIFGuildWar::EnableHostileGuildNameSort()
{
    if ( m_bSortHostileByName )
        return;
    SortHostileGuildsByName();
    m_bSortHostileByName = 1;
}

// 0x718880
void CIFGuildWar::OnHostileGuildSelected()
{
    const DWORD dwId = CGWnd::GetMessageSenderControlId();
    LMap<int, CIFGuildWarSlot*>::Type::iterator it = m_mapHostileSlots.find((int)dwId);
    if ( it == m_mapHostileSlots.end() )
        return;
    CIFGuildWarSlot* pSlot = it->second;
    pSlot->SetSelected(true);
    if ( (DWORD)pSlot->GetControlId() != m_dwSelectedSlotId )
    {
        if ( m_dwSelectedSlotId )
        {
            LMap<int, CIFGuildWarSlot*>::Type::iterator itOld = m_mapHostileSlots.find((int)m_dwSelectedSlotId);
            if ( itOld != m_mapHostileSlots.end() )
                itOld->second->SetSelected(false);
        }
        RefreshWarDetails(pSlot->m_dwGuildId);
    }
    m_dwSelectedSlotId = dwId;
}

// 0x716AC0
void CIFGuildWar::UpdateWarCountdowns()
{
    for ( LMap<int, CIFGuildWarSlot*>::Type::iterator it = m_mapHostileSlots.begin();
          it != m_mapHostileSlots.end(); ++it )
    {
        CIFGuildWarSlot* pSlot = it->second;
        SHostileGuildWar* pWar = FindWar(pSlot->m_dwGuildId);
        if ( !pWar || pWar->dwField3C == TIME_UNLIMITED )
            continue;
        if ( (int)pWar->dwField3C <= 0 )
        {
            pWar->dwField3C = 0;
            continue;
        }
        --pWar->dwField3C;
        if ( (DWORD)pSlot->GetControlId() == m_dwSelectedSlotId )
        {
            wchar_t szTime[128];
            FormatTimeLeft(szTime, _countof(szTime), pWar->dwField3C);
            m_resource.FindValueByKey(CONTROL_TIME_LEFT, true)->SetText(szTime);
        }
    }
}

// 0x718210
void CIFGuildWar::RefreshWarDetails(DWORD dwWarId)
{
    CIFWnd* apDetails[_countof(s_anDetailControls)];
    for ( int i = 0; i < _countof(s_anDetailControls); ++i )
        apDetails[i] = m_resource.FindValueByKey(s_anDetailControls[i], true);
    CIFWnd* pNoSelection = m_resource.FindValueByKey(CONTROL_NO_SELECTION, true);

    if ( !dwWarId && m_mapHostileSlots.size() )
    {
        LMap<int, CIFGuildWarSlot*>::Type::iterator it = m_mapHostileSlots.find((int)m_dwSelectedSlotId);
        if ( it != m_mapHostileSlots.end() )
            dwWarId = it->second->m_dwGuildId;
    }
    SHostileGuildWar* pWar = dwWarId ? FindWar(dwWarId) : NULL;
    for ( int i = 0; i < _countof(apDetails); ++i )
        ShowControl(apDetails[i], pWar != NULL);
    ShowControl(pNoSelection, pWar == NULL);
    if ( !pWar )
        return;

    m_resource.FindValueByKey(CONTROL_HOSTILE_NAME, true)->SetText(pWar->strHostileGuildName.c_str());
    static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_SCORE_MINE, true))
        ->SetTextFormatted(L"%d", pWar->dwScoreMine);
    static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_SCORE_OTHER, true))
        ->SetTextFormatted(L"%d", pWar->dwScoreOther);
    CIFStatic* pPrizeLevel = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_PRIZE_LEVEL, true));
    if ( pWar->byWarFlag )
        pPrizeLevel->SetTextFormatted(L"%d", s_anPrizeByLevel[pWar->byWarFlag]);
    else
        pPrizeLevel->SetText(Text(L"UIIT_CTL_GUILDWAR_UNLIMITED"));

    LWString strGold;
    FormatInt64Grouped(&strGold, (__int64)pWar->dwField38, 3, NULL);
    static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_PRIZE_GOLD, true))
        ->SetTextFormatted(L"%s %s", strGold.c_str(), Text(L"UIIT_STT_GOLD"));

    CIFWnd* pTimeLeft = m_resource.FindValueByKey(CONTROL_TIME_LEFT, true);
    if ( pWar->dwField3C == TIME_UNLIMITED )
    {
        pTimeLeft->SetText(Text(L"UIIT_CTL_GUILDWAR_UNLIMITED"));
    }
    else
    {
        wchar_t szTime[128];
        FormatTimeLeft(szTime, _countof(szTime), pWar->dwField3C);
        pTimeLeft->SetText(szTime);
    }
}

// --- the contributions ---

// 0x7169E0
void CIFGuildWar::ClearContributionSlots()
{
    if ( !m_mapContributionSlots.size() )
        return;
    if ( m_pContributionList->m_nItemCount )
        m_pContributionList->ClearItemList();
    for ( LMap<int, CIFContributionSlot*>::Type::iterator it = m_mapContributionSlots.begin();
          it != m_mapContributionSlots.end(); ++it )
        CGWnd::ScheduleWindowDelete(it->second);
    m_mapContributionSlots.clear();
}

// 0x716CA0
int CIFGuildWar::FindFreeContributionSlotId()
{
    return FindFreeSlotId(m_mapContributionSlots, CONTROL_CONTRIBUTION_SLOT);
}

// 0x718180
CIFContributionSlot* CIFGuildWar::AddContributionSlot(DWORD dwMemberId)
{
    const int nId = FindFreeContributionSlotId();
    CIFContributionSlot* pSlot = static_cast<CIFContributionSlot*>(
        CGWnd::CreateWnd(this, &g_CIFContributionSlotRuntimeClass, &kContributionRowRect, nId, 0));
    if ( !pSlot )
        return NULL;
    pSlot->SetMember(dwMemberId);
    m_mapContributionSlots.insert(std::make_pair(nId, pSlot));
    return pSlot;
}

// 0x719800
void CIFGuildWar::SortContributors(BYTE bySortMode, int bForce)
{
    LMap<DWORD, SGuildMember*>::Type mapMembers;
    g_charDependentData.CopyGuildMembers(mapMembers);
    const DWORD dwCount = (DWORD)mapMembers.size();
    if ( !bForce && m_bySortMode != SORT_UNSORTED && m_bySortMode == bySortMode && m_dwMemberCount == dwCount )
        return;
    ClearContributionSlots();
    m_dwMemberCount = dwCount;
    if ( !dwCount )
        return;

    typedef LMap<DWORD, SGuildMember*>::Type::iterator MemberIt;
    switch ( bySortMode )
    {
    case SORT_BY_NAME:
    {
        LMultiMap<LWString, CIFContributionSlot*>::Type mapByName;
        for ( MemberIt it = mapMembers.begin(); it != mapMembers.end(); ++it )
        {
            CIFContributionSlot* pSlot = AddContributionSlot(it->first);
            mapByName.insert(LMultiMap<LWString, CIFContributionSlot*>::Type::value_type(it->second->strName, pSlot));
        }
        // From the last back, each to the front of the list.
        for ( LMultiMap<LWString, CIFContributionSlot*>::Type::reverse_iterator it = mapByName.rbegin();
              it != mapByName.rend(); ++it )
            m_pContributionList->InsertItem(it->second, SCROLL_INSERT_FRONT, 0);
        break;
    }
    case SORT_BY_RANK:
    case SORT_BY_POINTS:
    {
        LMultiMap<DWORD, CIFContributionSlot*>::Type mapByKey;
        for ( MemberIt it = mapMembers.begin(); it != mapMembers.end(); ++it )
        {
            CIFContributionSlot* pSlot = AddContributionSlot(it->first);
            const DWORD dwKey = (bySortMode == SORT_BY_RANK) ? it->second->dwRank : it->second->dwDonatedPoints;
            mapByKey.insert(LMultiMap<DWORD, CIFContributionSlot*>::Type::value_type(dwKey, pSlot));
        }
        for ( LMultiMap<DWORD, CIFContributionSlot*>::Type::reverse_iterator it = mapByKey.rbegin();
              it != mapByKey.rend(); ++it )
            m_pContributionList->InsertItem(it->second, SCROLL_INSERT_FRONT, 0);
        break;
    }
    case SORT_UNSORTED:
        for ( MemberIt it = mapMembers.begin(); it != mapMembers.end(); ++it )
            m_pContributionList->InsertItem(AddContributionSlot(it->first), SCROLL_INSERT_APPEND, 0);
        break;
    default:
        return;
    }
    m_bySortMode = bySortMode;
}

// 0x71A030
void CIFGuildWar::OnContributionSortSelected()
{
    switch ( CGWnd::GetMessageSenderControlId() )
    {
    case CONTROL_SORT_BY_NAME:      SortContributors(SORT_BY_NAME, 0);   break;
    case CONTROL_SORT_BY_NAME + 1:  SortContributors(SORT_BY_RANK, 0);   break;
    case CONTROL_SORT_BY_NAME + 2:  SortContributors(SORT_BY_POINTS, 0); break;
    default:                        SortContributors(SORT_UNSORTED, 0);  break;
    }
}
