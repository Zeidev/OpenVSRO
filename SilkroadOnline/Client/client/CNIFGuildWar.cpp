#include "CNIFGuildWar.h"
#include "CNIFGuildWarSlot.h"
#include "CNIFContributionSlot.h"
#include "CNIFHostileGuild.h"
#include "CNIFGuildWnd.h"
#include "CNIFStatic.h"
#include "CNIFScrollBar.h"
#include "CGInterface.h"                        // g_pCGInterface
#include "CCharacterDependentData.h"            // g_charDependentData
#include "SGuildInfo.h"
#include "SGuildMember.h"
#include "SGuildWarDef.h"
#include "SHostileGuildWar.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <new>                                  // placement new

// --- runtime-class record (built by the unported class-registration code) ---
// 0x00EE86F0: "CNIFGuildWar", sizeof 0x820, base CNIFFrame (registered at 0xD67AF0).
SGWndRuntimeClass g_CNIFGuildWarRuntimeClass("CNIFGuildWar", CNIFGuildWar::CreateObject,
                                             CNIFGuildWar::DestroyObject, &g_CNIFFrameRuntimeClass,
                                             sizeof(CNIFGuildWar), 0);

// 0xD91E0C: the CNIFGuildWar message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFGuildWar, CNIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 30, 30, MSGSIG_V, CNIFGuildWar::EnsureRowsInitialized)                        // 0x5B17F0
    MSGMAP_ENTRY(0x1, 0x0, 248, 248, MSGSIG_V, CNIFGuildWar::OnSortButtonClicked)                        // 0x5B3930
    MSGMAP_ENTRY(0x1, 0x0, 247, 247, MSGSIG_V, CNIFGuildWar::OnSortButtonClicked)                        // 0x5B3930
    MSGMAP_ENTRY(0x1, 0x0, 63, 63, MSGSIG_V, CNIFGuildWar::OnSortButtonClicked)                          // 0x5B3930
    MSGMAP_ENTRY(0x2, 0x1, 256, 256, MSGSIG_V_MESSAGE_HWND, CNIFGuildWar::RefreshVisibleContributions)   // 0x5B1520
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFGuildWar::OnBindControls)                // 0x5B39B0
END_MSGMAP()

// --- unported callees ---
class CIFMessageBox;
#include "TextUtil.h"   // FormatInt / FormatInt64Grouped / WStringLessNoCase

namespace
{
    // 0xD91E24: the prize of each prize level (SHostileGuildWar::byWarFlag), shown with "%d".
    const int kPrizeByLevel[8] = { 0, 5000, 10000, 50000, 100000, 150000, 250000, 300000 };

    const wchar_t kTimeFormat[] = L"%0.2d : %0.2d : %0.2d";

    // The guild window's hostile-guild page (CNIFGuildWnd::GetHostileGuildWnd, 0x5B3C50).
    CNIFHostileGuild* GetHostileGuildWnd(CGWnd* pGuildWnd)
    {
        return static_cast<CNIFGuildWnd*>(pGuildWnd)->GetHostileGuildWnd();
    }

    const wchar_t* Text(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }

    void FormatTimeLeft(wchar_t* pszBuffer, size_t nCount, DWORD dwSeconds)
    {
        swprintf_s(pszBuffer, nCount, kTimeFormat, dwSeconds / 3600, dwSeconds % 3600 / 60,
                   dwSeconds % 3600 % 60);
    }
}

// 0x5B23C0
CNIFGuildWar::CNIFGuildWar()   // : CNIFFrame() (0x473600)
    : m_dwSelectedWarId(0),
      m_bRowsInitialized(0),
      m_dw794(0),
      m_bySortMode(SORT_UNSORTED),
      m_pMemberScrollBar(NULL)
{
}

// 0x5AF9D0: the containers free themselves; then ~CNIFFrame (0x473650).
CNIFGuildWar::~CNIFGuildWar()
{
}

// 0x5B29B0
CNIFGuildWar* CNIFGuildWar::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFGuildWar));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFGuildWar();
}

// 0x5AD710
void CNIFGuildWar::DestroyObject(CNIFGuildWar* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFGuildWar();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x5AFB40)
void* CNIFGuildWar::GetClassMetadataAddress()
{
    return &g_CNIFGuildWarRuntimeClass;
}

// slot 1 (0x5AFB60): the dword at record+0x0C (0xEE86FC).
INT_PTR CNIFGuildWar::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFGuildWarRuntimeClass.pParent;
}

// slot 3 (0x5AD770)
void* CNIFGuildWar::GetSharedDispatchMetadata()
{
    return &g_CNIFGuildWarMessageMap;
}

// slot 5 (0x5AE220)
void CNIFGuildWar::OnTimer(DWORD dwTimerId)
{
    if ( dwTimerId == TIMER_TIME_LEFT )
        TickTimeLeft();
}

// slot 23 (0x5B3980): the base call is CNIFWnd::SetVisible (0x46D760).
int CNIFGuildWar::SetVisible(unsigned char bVisible)
{
    RefreshEntryRows();
    RefreshSelectedInfoPanel(m_dwSelectedWarId);
    SortContributions(SORT_BY_NAME);
    return CNIFFrame::SetVisible(bVisible);
}

// slot 36 (0x5B1610): only the low word of nDelta is tested; the rows are filled as
// RefreshVisibleContributions does.
int CNIFGuildWar::OnMouseWheel(int /*nKeys*/, int nDelta, int /*x*/, int /*y*/)
{
    const short nWheel = (short)nDelta;
    if ( nWheel > 0 )
        m_pMemberScrollBar->ScrollBackward(0);
    else if ( nWheel < 0 )
        m_pMemberScrollBar->ScrollForward(0);
    RefreshVisibleContributions(NULL, NULL);
    return 1;
}

// 0x5B39B0
int CNIFGuildWar::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    m_bConsumeMouse    = TRUE;
    m_pControl30       = static_cast<CNIFWnd*>(FindChildById(CONTROL_30));
    m_pSortByName      = static_cast<CNIFWnd*>(FindChildById(CONTROL_SORT_BY_NAME));
    m_pSortByRank      = static_cast<CNIFWnd*>(FindChildById(CONTROL_SORT_BY_RANK));
    m_pSortByPoints    = static_cast<CNIFWnd*>(FindChildById(CONTROL_SORT_BY_POINTS));
    m_pTimeLeft        = static_cast<CNIFWnd*>(FindChildById(CONTROL_TIME_LEFT));
    m_pMemberScrollBar = static_cast<CNIFScrollBar*>(FindChildById(CONTROL_MEMBER_SCROLL));
    m_pWarScrollBar    = static_cast<CNIFScrollBar*>(FindChildById(CONTROL_WAR_SCROLL));
    m_pMemberScrollBar->SetPos(0);
    m_pWarScrollBar->SetPos(0);
    RefreshEntryRows();
    SortContributions(SORT_UNSORTED);
    return 0;
}

// 0x5B17F0
void CNIFGuildWar::EnsureRowsInitialized()
{
    if ( !m_bRowsInitialized )
    {
        RefreshEntryRows();
        m_bRowsInitialized = 1;
    }
}

// 0x5B3930
void CNIFGuildWar::OnSortButtonClicked()
{
    switch ( CGWnd::GetMessageSenderControlId() )
    {
    case CONTROL_SORT_BY_POINTS: SortContributions(SORT_BY_POINTS); break;
    case CONTROL_SORT_BY_RANK:   SortContributions(SORT_BY_RANK);   break;
    case CONTROL_SORT_BY_NAME:   SortContributions(SORT_BY_NAME);   break;
    default:                     SortContributions(SORT_UNSORTED);  break;
    }
}

// 0x5B1520: past the end of the member list the remaining rows are cleared. The bound tested is
// m_vecMemberIds' size, the id read is m_vecSortedMemberIds' (the same length after a sort).
void CNIFGuildWar::RefreshVisibleContributions(const int* /*pInfo*/, const void* /*pArgument*/)
{
    if ( !m_pMemberScrollBar )
        return;
    size_t nMember = (size_t)m_pMemberScrollBar->m_nPos;
    for ( size_t nRow = 0; nRow < m_vecContributionSlots.size(); ++nRow, ++nMember )
    {
        if ( (int)nMember < (int)m_vecMemberIds.size() )
            m_vecContributionSlots.at(nRow)->SetMember(m_vecSortedMemberIds.at(nMember));
        else
            m_vecContributionSlots.at(nRow)->SetMember(0);
    }
}

// 0x5B1810
void CNIFGuildWar::SelectGuild(DWORD dwWarId)
{
    m_dwSelectedWarId = dwWarId;
    for ( size_t i = 0; i < m_vecGuildSlots.size(); ++i )
        m_vecGuildSlots.at(i)->UpdateSelection(m_dwSelectedWarId);
    RefreshSelectedInfoPanel(dwWarId);
}

// 0x5B2D80
void CNIFGuildWar::RegisterGuildSlot(CNIFGuildWarSlot* pSlot)
{
    m_listGuildSlots.push_front(pSlot);
    m_vecGuildSlots.clear();
    for ( LList<CNIFGuildWarSlot*>::Type::iterator it = m_listGuildSlots.begin();
          it != m_listGuildSlots.end(); ++it )
        m_vecGuildSlots.push_back(*it);
}

// 0x5B2E90
void CNIFGuildWar::RegisterContributionSlot(CNIFContributionSlot* pSlot)
{
    m_listContributionSlots.push_front(pSlot);
    m_vecContributionSlots.clear();
    for ( LList<CNIFContributionSlot*>::Type::iterator it = m_listContributionSlots.begin();
          it != m_listContributionSlots.end(); ++it )
        m_vecContributionSlots.push_back(*it);
}

// 0x5B24C0
void CNIFGuildWar::ClearPendingWars()
{
    m_vecWarIds.clear();
}

// 0x5B2A20: without a war record the timer is not started (the original reads through NULL).
void CNIFGuildWar::AddPendingWar(DWORD dwWarId)
{
    m_vecWarIds.push_back(dwWarId);
    SHostileGuildWar* pWar = static_cast<SHostileGuildWar*>(g_charDependentData.FindHostileGuild(dwWarId));
    RefreshEntryRows();
    if ( pWar && !HasTimer(TIMER_TIME_LEFT) && pWar->dwField3C != TIME_UNLIMITED )
        AddTimer(TIMER_TIME_LEFT, 1000);
}

// 0x5B2500: only the first match is removed.
void CNIFGuildWar::RemovePendingWar(DWORD dwWarId)
{
    for ( LVector<DWORD>::Type::iterator it = m_vecWarIds.begin(); it != m_vecWarIds.end(); ++it )
    {
        if ( *it == dwWarId )
        {
            m_vecWarIds.erase(it);
            break;
        }
    }
    RefreshEntryRows();
    if ( m_vecWarIds.empty() )
        KillTimer(TIMER_TIME_LEFT);
}

// 0x5B3A70 (its caller was not traced)
void CNIFGuildWar::ResetSelection()
{
    m_dwSelectedWarId = 0;
    RefreshSelectedInfoPanel(0);
    SortContributions(m_bySortMode);
    KillTimer(TIMER_TIME_LEFT);
}

// 0x5AD780: the selected war's text is refreshed.
// Not in the original (fix): every running war counts down; the original counts down only the selected one.
void CNIFGuildWar::TickTimeLeft()
{
    for ( LVector<DWORD>::Type::iterator it = m_vecWarIds.begin(); it != m_vecWarIds.end(); ++it )
    {
        SHostileGuildWar* pWar = static_cast<SHostileGuildWar*>(g_charDependentData.FindHostileGuild(*it));
        if ( !pWar || pWar->dwField3C == TIME_UNLIMITED )
            continue;
        if ( (int)pWar->dwField3C > 0 )
        {
            --pWar->dwField3C;
            if ( *it == m_dwSelectedWarId )
            {
                wchar_t szTime[128];
                FormatTimeLeft(szTime, 128, pWar->dwField3C);
                m_pTimeLeft->SetText(szTime);
            }
        }
        else
        {
            pWar->dwField3C = 0;
        }
    }
}

// 0x5AF160: with a war the twelve detail controls and the time are shown (each only when hidden)
// and "no selection" (62) is hidden; without one the reverse. SHostileGuildWar: dwScoreMine /
// dwScoreOther the scores, byWarFlag the prize level, dwField38 the prize in gold, dwField3C the
// seconds left (TIME_UNLIMITED: no limit).
void CNIFGuildWar::RefreshSelectedInfoPanel(DWORD dwWarId)
{
    CNIFWnd*    pPanel547   = static_cast<CNIFWnd*>(FindChildById(CONTROL_PANEL_547));
    CNIFWnd*    pPanel535   = static_cast<CNIFWnd*>(FindChildById(CONTROL_PANEL_535));
    CNIFWnd*    pPanel536   = static_cast<CNIFWnd*>(FindChildById(CONTROL_PANEL_536));
    CNIFWnd*    pPanel537   = static_cast<CNIFWnd*>(FindChildById(CONTROL_PANEL_537));
    CNIFWnd*    pName       = static_cast<CNIFWnd*>(FindChildById(CONTROL_HOSTILE_NAME));
    CNIFStatic* pScoreMine  = static_cast<CNIFStatic*>(FindChildById(CONTROL_SCORE_MINE));
    CNIFStatic* pScoreOther = static_cast<CNIFStatic*>(FindChildById(CONTROL_SCORE_OTHER));
    CNIFWnd*    pPanel538   = static_cast<CNIFWnd*>(FindChildById(CONTROL_PANEL_538));
    CNIFWnd*    pPanel539   = static_cast<CNIFWnd*>(FindChildById(CONTROL_PANEL_539));
    CNIFWnd*    pPanel540   = static_cast<CNIFWnd*>(FindChildById(CONTROL_PANEL_540));
    CNIFStatic* pPrizeLevel = static_cast<CNIFStatic*>(FindChildById(CONTROL_PRIZE_LEVEL));
    CNIFStatic* pPrizeGold  = static_cast<CNIFStatic*>(FindChildById(CONTROL_PRIZE_GOLD));
    CNIFWnd*    pNoSelection = static_cast<CNIFWnd*>(FindChildById(CONTROL_NO_SELECTION));

    if ( !dwWarId )
        dwWarId = m_dwSelectedWarId;
    SHostileGuildWar* pWar = static_cast<SHostileGuildWar*>(g_charDependentData.FindHostileGuild(dwWarId));

    CNIFWnd* const apDetails[] = { pPanel547, pPanel535, pPanel536, pPanel537, pName, pScoreMine,
                                   pScoreOther, pPanel538, pPanel539, pPanel540, pPrizeLevel, pPrizeGold,
                                   m_pTimeLeft };
    const bool bShow = pWar != NULL;
    for ( size_t i = 0; i < sizeof(apDetails) / sizeof(apDetails[0]); ++i )
    {
        if ( (apDetails[i]->IsVisible() != 0) != bShow )
            apDetails[i]->SetVisible(bShow);
    }
    if ( (pNoSelection->IsVisible() != 0) == bShow )
        pNoSelection->SetVisible(!bShow);
    if ( !pWar )
        return;

    pName->SetText(pWar->strHostileGuildName.c_str());
    pScoreMine->SetTextFormatted(L"%d", pWar->dwScoreMine);
    pScoreOther->SetTextFormatted(L"%d", pWar->dwScoreOther);
    if ( pWar->byWarFlag )
        pPrizeLevel->SetTextFormatted(L"%d", kPrizeByLevel[pWar->byWarFlag]);
    else
        pPrizeLevel->SetText(Text(L"UIIT_CTL_GUILDWAR_UNLIMITED"));

    LWString strGold;
    FormatInt64Grouped(&strGold, (__int64)pWar->dwField38, 3, NULL);
    pPrizeGold->SetTextFormatted(L"%s %s", strGold.c_str(), Text(L"UIIT_STT_GOLD"));

    if ( pWar->dwField3C == TIME_UNLIMITED )
    {
        m_pTimeLeft->SetText(Text(L"UIIT_CTL_GUILDWAR_UNLIMITED"));
    }
    else
    {
        wchar_t szTime[128];
        FormatTimeLeft(szTime, 128, pWar->dwField3C);
        m_pTimeLeft->SetText(szTime);
    }
}

// 0x5B1720: past the end of the war list the remaining rows are cleared.
void CNIFGuildWar::RefreshEntryRows()
{
    for ( size_t nRow = 0; nRow < m_vecGuildSlots.size(); ++nRow )
    {
        if ( nRow < m_vecWarIds.size() )
            m_vecGuildSlots.at(nRow)->SetGuild(m_vecWarIds[nRow]);
        else
            m_vecGuildSlots.at(nRow)->SetGuild(0);
    }
}

// 0x5B3100: the member ids are copied (and the shown order emptied) before the mode is checked; an
// unknown mode leaves the shown order empty and the mode and the scroll range as they are.
// SORT_BY_RANK: ascending dwRank, SORT_BY_POINTS: descending dwDonatedPoints (both multimaps, equal
// keys in insertion order), SORT_BY_NAME: by name, SORT_UNSORTED: the member-id order.
void CNIFGuildWar::SortContributions(BYTE bySortMode)
{
    LMap<DWORD, SGuildMember*>::Type mapMembers;
    g_charDependentData.CopyGuildMembers(mapMembers);
    m_vecMemberIds.clear();
    for ( LMap<DWORD, SGuildMember*>::Type::iterator it = mapMembers.begin(); it != mapMembers.end(); ++it )
        m_vecMemberIds.push_back(it->first);
    m_vecSortedMemberIds.clear();

    switch ( bySortMode )
    {
    case SORT_BY_NAME:
    {
        LMultiMap<LWString, DWORD>::Type mapByName;
        for ( size_t i = 0; i < m_vecMemberIds.size(); ++i )
        {
            SGuildMember* pMember = g_charDependentData.FindGuildMember(m_vecMemberIds[i]);
            mapByName.insert(LMultiMap<LWString, DWORD>::Type::value_type(pMember->strName, pMember->dwMemberId));
        }
        for ( LMultiMap<LWString, DWORD>::Type::iterator it = mapByName.begin(); it != mapByName.end(); ++it )
            m_vecSortedMemberIds.push_back(it->second);
        break;
    }
    case SORT_BY_RANK:
    {
        LMultiMap<DWORD, DWORD>::Type mapByRank;
        for ( size_t i = 0; i < m_vecMemberIds.size(); ++i )
        {
            SGuildMember* pMember = g_charDependentData.FindGuildMember(m_vecMemberIds[i]);
            mapByRank.insert(LMultiMap<DWORD, DWORD>::Type::value_type(pMember->dwRank, pMember->dwMemberId));
        }
        for ( LMultiMap<DWORD, DWORD>::Type::iterator it = mapByRank.begin(); it != mapByRank.end(); ++it )
            m_vecSortedMemberIds.push_back(it->second);
        break;
    }
    case SORT_BY_POINTS:
    {
        LMultiMap<DWORD, DWORD>::Type mapByPoints;
        for ( size_t i = 0; i < m_vecMemberIds.size(); ++i )
        {
            SGuildMember* pMember = g_charDependentData.FindGuildMember(m_vecMemberIds[i]);
            mapByPoints.insert(LMultiMap<DWORD, DWORD>::Type::value_type(pMember->dwDonatedPoints,
                                                                         pMember->dwMemberId));
        }
        for ( LMultiMap<DWORD, DWORD>::Type::reverse_iterator it = mapByPoints.rbegin();
              it != mapByPoints.rend(); ++it )
            m_vecSortedMemberIds.push_back(it->second);
        break;
    }
    case SORT_UNSORTED:
        m_vecSortedMemberIds = m_vecMemberIds;
        break;
    default:
        return;
    }

    const int nOverflow = (int)m_vecMemberIds.size() - (int)m_vecContributionSlots.size();
    m_pMemberScrollBar->SetRange(0, nOverflow > 0 ? nOverflow : 0, 1);
    m_bySortMode = bySortMode;
}

// 0x5B2A80: "<GOTOWAR with our guild name and the hostile guild name>" in notice window 35.
void CNIFGuildWar::OnGuildWarStarted(const SGuildWarDef* pDef, const LWString* pHostileGuildName)
{
    g_charDependentData.AddHostileGuild(*pDef, *pHostileGuildName);
    AddPendingWar(pDef->dwGuildWarID);

    wchar_t szText[256];
    swprintf_s(szText, 256, Text(L"UIIT_MSG_GUILDWAR_GOTOWAR"), g_charDependentData.GetGuild()->strName.c_str(),
               pHostileGuildName->c_str());
    const LWString strText(szText);
    g_pCGInterface->ShowNotificationIfNonEmpty(&strText);

    CNIFHostileGuild* pHostile = GetHostileGuildWnd(g_pCGInterface->GetCommunityWnd());
    pHostile->RebuildHostileGuildList();
    pHostile->RefreshHostileGuildPanel(0);
}

// 0x5AFC70: the killer goes first in the news, then the victim twice. An empty enemy name is
// "*" + *pEnemyNameAlt. Another kind does nothing.
void CNIFGuildWar::OnGuildWarKill(BYTE byKind, DWORD dwWarId, DWORD dwScore, DWORD dwMemberId,
                                  const LWString* pEnemyName, const LWString* pEnemyNameAlt)
{
    LWString strVictim;
    LWString strKiller;
    if ( byKind == 1 )
    {
        strVictim = *pEnemyName;
        if ( pEnemyName->empty() )
            strVictim = LWString(L"*") + *pEnemyNameAlt;
        static_cast<SHostileGuildWar*>(g_charDependentData.FindHostileGuild(dwWarId))->dwScoreMine += dwScore;
        SGuildMember* pMember = g_charDependentData.FindGuildMember(dwMemberId);
        ++pMember->dwWarKills;
        pMember->dwDonatedPoints += dwScore;
        strKiller = *g_charDependentData.GetGuildMemberName(dwMemberId);
    }
    else if ( byKind == 2 )
    {
        strKiller = *pEnemyName;
        if ( pEnemyName->empty() )
            strKiller = LWString(L"*") + *pEnemyNameAlt;
        static_cast<SHostileGuildWar*>(g_charDependentData.FindHostileGuild(dwWarId))->dwScoreOther += dwScore;
        ++g_charDependentData.FindGuildMember(dwMemberId)->dwWarDeaths;
        strVictim = *g_charDependentData.GetGuildMemberName(dwMemberId);
    }
    else
    {
        return;
    }

    wchar_t szText[256];
    swprintf_s(szText, 256, Text(L"UIIT_MSG_GUILDWAR_KILLNEWS"), strKiller.c_str(), strVictim.c_str(),
               strVictim.c_str());
    const LWString strText(szText);
    g_pCGInterface->ShowNotificationIfNonEmpty(&strText);

    g_charDependentData.RecomputeGuildMemberRanks();
    RefreshSelectedInfoPanel(0);
}

// 0x5B25A0: the result box (WINERGUILD / LOSEGUILD with the hostile guild name) has no owner; then
// CGInterface's timer 13 stops and "end war" is enabled again.
void CNIFGuildWar::OnGuildWarEnded(DWORD dwWarId, DWORD dwWinnerGuildId)
{
    const wchar_t* pszKey = dwWinnerGuildId == g_charDependentData.GetGuild()->dwGuildId
                                ? L"UIIT_MSG_GUILDWAR_WINERGUILD"
                                : L"UIIT_MSG_GUILDWAR_LOSEGUILD";
    wchar_t szText[512];
    swprintf_s(szText, 512, Text(pszKey), g_charDependentData.FindHostileGuild(dwWarId)->strHostileGuildName.c_str());
    g_pCGInterface->CreateSimpleMsgBox(g_pCGInterface, LWString(szText), LWString(L"UIIT_STT_EVENTGUIDE"), 0, NULL);

    g_charDependentData.RemoveHostileGuild(dwWarId);
    RemovePendingWar(dwWarId);
    g_pCGInterface->KillTimer(13);

    GetHostileGuildWnd(g_pCGInterface->GetCommunityWnd())->SetEndWarEnabled(1);
    CNIFHostileGuild* pHostile = GetHostileGuildWnd(g_pCGInterface->GetCommunityWnd());
    pHostile->RebuildHostileGuildList();
    pHostile->RefreshHostileGuildPanel(0);
}

// 0x5AF760
void CNIFGuildWar::OnGuildWarChanged()
{
    RefreshSelectedInfoPanel(0);
    CNIFHostileGuild* pHostile = GetHostileGuildWnd(g_pCGInterface->GetCommunityWnd());
    pHostile->RebuildHostileGuildList();
    pHostile->RefreshHostileGuildPanel(0);
    pHostile->UpdateActionButtons();
}
