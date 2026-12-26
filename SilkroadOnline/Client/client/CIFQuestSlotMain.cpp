#include "CIFQuestSlotMain.h"
#include "CIFQuestReward.h"
#include "CIFQuestSlotSub.h"
#include "CIFDropDownButton.h"                  // the expand button (control 11)
#include "CIFScrollManager.h"
#include "CIFVerticalScroll.h"                  // CIFScrollManager::GetScrollBar
#include "CGInterface.h"                        // g_pCGInterface (EnsureQuestRewardWnd, ShowNotificationIfNonEmpty42)
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "SQuest.h"
#include "__SQuestContents.h"
#include "CQuestData.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <wchar.h>                              // wcslen
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEAF18 (registered at 0xD6D7D0): "CIFQuestSlotMain", sizeof 0x3A0, base CIFQuestSlot.
SGWndRuntimeClass g_CIFQuestSlotMainRuntimeClass("CIFQuestSlotMain", CIFQuestSlotMain::CreateObject,
                                                 CIFQuestSlotMain::DestroyObject, &g_CIFQuestSlotRuntimeClass,
                                                 sizeof(CIFQuestSlotMain), 0);

// 0xDAA55C: the CIFQuestSlotMain message map, walked by the dispatcher.
BEGIN_MSGMAP(CIFQuestSlotMain, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 11, 11, MSGSIG_V, CIFQuestSlotMain::OnToggleExpand)   // 0x6E7D40
    MSGMAP_ENTRY(0x1, 0x0, 13, 13, MSGSIG_V, CIFQuestSlotMain::OnContentView)    // 0x6E6100
END_MSGMAP()

namespace
{
    // The packed remaining time (SQuestInfo::m_param0C).
    const DWORD kTimeUnlimited   = 0xFFFFFFFF;
    const int   kDaysShift       = 10;
    const int   kHoursShift      = 15;
    const int   kMinutesShift    = 20;
    const int   kSecondsShift    = 26;
    const DWORD kDaysMask        = 0x1F << kDaysShift;      // 0x7C00
    const DWORD kHoursMask       = 0x1F << kHoursShift;     // 0xF8000
    const DWORD kMinutesMask     = 0x3F << kMinutesShift;   // 0x3F00000
    const DWORD kSecondsMask     = 0x3Fu << kSecondsShift;  // 0xFC000000
    const DWORD kDaysHoursMask   = kDaysMask | kHoursMask;  // 0xFFC00

    DWORD Days(DWORD dwTime)    { return (dwTime >> kDaysShift) & 0x1F; }
    DWORD Hours(DWORD dwTime)   { return (dwTime >> kHoursShift) & 0x1F; }
    DWORD Minutes(DWORD dwTime) { return (dwTime >> kMinutesShift) & 0x3F; }
    DWORD Seconds(DWORD dwTime) { return dwTime >> kSecondsShift; }
    DWORD WithField(DWORD dwTime, DWORD dwMask, int nShift, DWORD dwValue)
    {
        return (dwTime & ~dwMask) | ((dwValue << nShift) & dwMask);
    }

    // The area whose timed quests keep counting in minutes (no last-minute countdown).
    const DWORD kAreaMinuteCountdownOnly = 65537;
    const DWORD kMinuteMs     = 60000;
    const DWORD kTenSecondsMs = 10000;
    const DWORD kSecondMs     = 1000;
    const DWORD kWarningSeconds = 60;

    const int kRowWidth  = 340;
    const int kRowHeight = 27;
    const int kLevelBlueMargin = 10;

    const char s_szExpandedPicture[] = "interface\\ifcommon\\com_qst_downarrow_button.ddj";

    const LWString& Text(const wchar_t* pszKey)
    {
        return *g_TextStringManager.GetText(pszKey);
    }
}

// 0x6E78F0
CIFQuestSlotMain::CIFQuestSlotMain()   // : CIFQuestSlot() (0x6E52D0)
    : m_dwQuestId(0),
      m_b374(0),
      m_bLayoutDirty(0),
      m_bSelected(0)
{
    m_ab38C[1] = 0;
}

// 0x6E69B0: the objective vector frees itself; ~CIFQuestSlot (0x6E5300).
CIFQuestSlotMain::~CIFQuestSlotMain()
{
}

// 0x6E7E30
CIFQuestSlotMain* CIFQuestSlotMain::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFQuestSlotMain));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFQuestSlotMain();
}

// 0x6E6030
void CIFQuestSlotMain::DestroyObject(CIFQuestSlotMain* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFQuestSlotMain();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x6E6A10)
void* CIFQuestSlotMain::GetClassMetadataAddress()
{
    return &g_CIFQuestSlotMainRuntimeClass;
}

// slot 1 (0x6E6A30): the dword at record+0x0C (0xEEAF24).
INT_PTR CIFQuestSlotMain::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFQuestSlotMainRuntimeClass.pParent;
}

// slot 3 (0x6E6060)
void* CIFQuestSlotMain::GetSharedDispatchMetadata()
{
    return &g_CIFQuestSlotMainMessageMap;
}

// slot 10 (0x6E6D80)
char CIFQuestSlotMain::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash("resinfo\\ifquestslotmain.txt");
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pExpandButton = static_cast<CIFDropDownButton*>(m_resource.FindValueByKey(CONTROL_EXPAND, true));
    m_pContentViewButton = m_resource.FindValueByKey(CONTROL_CONTENT_VIEW, true);
    m_pTitle = m_resource.FindValueByKey(CONTROL_TITLE, true);
    m_pSelectionMark = m_resource.FindValueByKey(CONTROL_SELECTION, true);
    m_pTimeLabel = m_resource.FindValueByKey(CONTROL_TIME, true);
    m_pExpandButton->SetExpandedPicture(LString(s_szExpandedPicture));
    SetSelected(0);
    m_pQuest = NULL;
    return 1;
}

// slot 17 (0x6E6070)
char CIFQuestSlotMain::DispatchInputTree(MSG* pMsg)
{
    if ( pMsg->message == WM_LBUTTONUP && m_dwQuestId )
        BubbleMessage(GetControlId(), 0, NULL, NULL);
    return 1;
}

// 0x6E60D0
BYTE CIFQuestSlotMain::IsExpanded() const
{
    return m_pExpandButton->IsExpanded();
}

// 0x6E60E0
void CIFQuestSlotMain::SetSelected(BYTE bSelected)
{
    m_bSelected = bSelected;
    m_pSelectionMark->SetVisible(bSelected);
}

CIFScrollManager* CIFQuestSlotMain::GetScrollManager() const
{
    return static_cast<CIFScrollManager*>(GetParent());
}

// 0x6E6450 / 0x6E6E60 (part)
void CIFQuestSlotMain::ShowRemainingTime(DWORD dwPackedTime)
{
    wchar_t szText[260];
    if ( dwPackedTime & kDaysHoursMask )
        swprintf_s(szText, 260, L"%d%s%d%s", Hours(dwPackedTime) + 24 * Days(dwPackedTime),
                   Text(L"UIIT_STT_HOUR").c_str(), Minutes(dwPackedTime), Text(L"UIIT_STT_MINUTE").c_str());
    else
        swprintf_s(szText, 260, L"%d%s", Minutes(dwPackedTime), Text(L"UIIT_STT_MINUTE").c_str());
    m_pTimeLabel->SetText(szText);
}

// 0x6E6450
void CIFQuestSlotMain::UpdateRemainingTime(SQuest* pQuest)
{
    if ( pQuest->m_param0C == kTimeUnlimited )
    {
        m_pQuest->m_param0C = kTimeUnlimited;
        m_pTimeLabel->SetText(Text(L"UIIT_STT_QUEST_UNLIMITED").c_str());
        return;
    }
    if ( HasTimer(TIMER_MINUTE) )
        KillTimer(TIMER_MINUTE);
    if ( HasTimer(TIMER_TEN_SECONDS) )
        KillTimer(TIMER_TEN_SECONDS);
    if ( HasTimer(TIMER_SECOND) )
        KillTimer(TIMER_SECOND);
    if ( !pQuest->m_param0C )
    {
        m_pQuest->m_param0C = 0;
        m_pTimeLabel->SetText(Text(L"UIIT_STT_QUEST_DEFAULTTIME").c_str());
        return;
    }
    ShowRemainingTime(pQuest->m_param0C);
    if ( Minutes(pQuest->m_param0C) != 1 || g_pLocalPlayer->GetAreaId() == kAreaMinuteCountdownOnly )
    {
        AddTimer(TIMER_MINUTE, kMinuteMs);
        return;
    }
    // The last minute counts down in seconds.
    if ( !HasTimer(TIMER_TEN_SECONDS) )
        AddTimer(TIMER_TEN_SECONDS, kTenSecondsMs);
    m_pQuest->m_param0C = 0;
    m_pQuest->m_param0C = WithField(m_pQuest->m_param0C, kSecondsMask, kSecondsShift, kWarningSeconds);
}

// 0x6E6A90
void CIFQuestSlotMain::ShowQuestTimeoutWarning(DWORD nSeconds)
{
    if ( nSeconds > kWarningSeconds )
        return;
    wchar_t szText[128];
    swprintf_s(szText, 128, Text(L"UIIT_MSG_QUEST_INS_TIMEOUT").c_str(), nSeconds);
    const LWString strText(szText, wcslen(szText));
    g_pCGInterface->ShowNotificationIfNonEmpty42(&strText);
}

// slot 5 (0x6E6E60)
void CIFQuestSlotMain::OnTimer(DWORD dwTimerId)
{
    DWORD& dwTime = m_pQuest->m_param0C;
    if ( dwTime == kTimeUnlimited )
    {
        KillTimer(TIMER_MINUTE);
        KillTimer(TIMER_TEN_SECONDS);
        KillTimer(TIMER_SECOND);
        return;
    }
    if ( dwTimerId == TIMER_MINUTE )
    {
        if ( dwTime & kMinutesMask )
        {
            dwTime = WithField(dwTime, kMinutesMask, kMinutesShift, Minutes(dwTime) - 1);
            if ( Minutes(dwTime) == 1 && g_pLocalPlayer->GetAreaId() != kAreaMinuteCountdownOnly )
            {
                // The last minute: in seconds from now on.
                KillTimer(TIMER_MINUTE);
                KillTimer(TIMER_TEN_SECONDS);
                KillTimer(TIMER_SECOND);
                dwTime = WithField(dwTime, kSecondsMask, kSecondsShift, kWarningSeconds);
                AddTimer(TIMER_TEN_SECONDS, kTenSecondsMs);
                ShowQuestTimeoutWarning(Seconds(dwTime));
            }
        }
        else if ( dwTime & kHoursMask )
        {
            dwTime = WithField(dwTime, kHoursMask, kHoursShift, Hours(dwTime) - 1);
            dwTime = WithField(dwTime, kMinutesMask, kMinutesShift, 59);
        }
        else if ( dwTime & kDaysMask )
        {
            dwTime = WithField(dwTime, kDaysMask, kDaysShift, Days(dwTime) - 1);
            dwTime = WithField(dwTime, kHoursMask, kHoursShift, 23);
            dwTime = WithField(dwTime, kMinutesMask, kMinutesShift, 59);
        }
        else
        {
            dwTime &= ~(kDaysMask | kHoursMask | kMinutesMask);
        }
        ShowRemainingTime(dwTime);
        return;
    }
    if ( dwTimerId == TIMER_TEN_SECONDS )
    {
        dwTime = WithField(dwTime, kSecondsMask, kSecondsShift, Seconds(dwTime) - 10);
        if ( (dwTime & kSecondsMask) <= (10u << kSecondsShift) )
        {
            KillTimer(TIMER_MINUTE);
            KillTimer(TIMER_TEN_SECONDS);
            KillTimer(TIMER_SECOND);
            AddTimer(TIMER_SECOND, kSecondMs);
        }
    }
    else if ( dwTimerId == TIMER_SECOND )
    {
        dwTime = WithField(dwTime, kSecondsMask, kSecondsShift, Seconds(dwTime) - 1);
        if ( !(dwTime & kSecondsMask) )
        {
            dwTime = 0;
            KillTimer(TIMER_MINUTE);
            KillTimer(TIMER_TEN_SECONDS);
            KillTimer(TIMER_SECOND);
        }
    }
    else
    {
        return;
    }
    ShowQuestTimeoutWarning(Seconds(m_pQuest->m_param0C));
}

// 0x6E6100
void CIFQuestSlotMain::OnContentView()
{
    switch ( m_pQuest->m_byte10 )
    {
    case 1:
    case 2:
    case 7:
    case 8:
        static_cast<CIFQuestReward*>(g_pCGInterface->EnsureQuestRewardWnd())->SetQuest(m_dwQuestId, m_pQuest->m_byte10);
        break;
    default:
        break;
    }
}

// 0x6E7220
void CIFQuestSlotMain::UpdateDifficultyIcon()
{
    if ( !m_pQuest )
        return;
    const int nLevelGap = (int)g_pLocalPlayer->m_byLevel - (int)m_pQuest->m_questData->m_byType;   // m_byType: the level
    const char* pszPicture;
    if ( nLevelGap >= kLevelBlueMargin )
        pszPicture = "interface\\quest\\qst_contentviewblue_button.ddj";
    else if ( nLevelGap < 0 )
        pszPicture = "interface\\quest\\qst_contentviewred_button.ddj";
    else
        pszPicture = "interface\\quest\\qst_contentview_button.ddj";
    m_pContentViewButton->SetPrimaryTextureName(LString(pszPicture), 0, 0);
}

// 0x6E7970
void CIFQuestSlotMain::SetQuest(SQuest* pQuest, int nMode)
{
    m_dwQuestId = pQuest->m_questId;
    m_pQuest = pQuest;
    if ( nMode == SET_NEW )
    {
        // The colour bar of the quest's state.
        const char* pszBar = NULL;
        switch ( pQuest->m_byte09 )
        {
        case 1: pszBar = "interface\\quest\\qst_colorbar_green.ddj";      break;
        case 2: pszBar = "interface\\quest\\qst_colorbar_red.ddj";        break;
        case 3: pszBar = "interface\\quest\\qst_colorbar_lightgreen.ddj"; break;
        default: break;
        }
        if ( pszBar )
            m_resource.FindValueByKey(CONTROL_COLOR_BAR, true)->SetPrimaryTextureName(LString(pszBar), 0, 0);
        // The title: the name and the progress (low / high nibble of m_byte08).
        const BYTE byProgress = m_pQuest->m_byte08;
        wchar_t szTitle[512];
        swprintf_s(szTitle, 512, L"%s (%d/%d)", g_TextStringManager.GetText(pQuest->m_questData->m_str1)->c_str(),
                   byProgress & 0xF, byProgress >> 4);
        m_pTitle->SetText(szTitle);
        UpdateDifficultyIcon();
        UpdateRemainingTime(pQuest);
        return;
    }
    if ( nMode != SET_UPDATE )
        return;
    // The objective rows take the quest's objectives in order.
    SQuestInfo::ContentsMap::iterator itContents = pQuest->m_contents.begin();
    for ( LVector<CIFQuestSlotSub*>::Type::iterator it = m_vecObjectives.begin(); it != m_vecObjectives.end();
          ++it, ++itContents )
        (*it)->SetObjective(itContents->second, CIFQuestSlotSub::SET_UPDATE);
    if ( pQuest->m_flags & 0x04 )   // the quest sends its time
        UpdateRemainingTime(pQuest);
}

// 0x6E7BB0
void CIFQuestSlotMain::ExpandObjectives(BYTE bExpand)
{
    CIFScrollManager* pScroll = GetScrollManager();
    const int nScrollPos = pScroll->GetScrollBar()->m_nPos;
    if ( bExpand )
    {
        // Each objective row after the previous one (the first after this row).
        int nAfterId = GetControlId();
        for ( LVector<CIFQuestSlotSub*>::Type::iterator it = m_vecObjectives.begin(); it != m_vecObjectives.end(); ++it )
        {
            (*it)->SetVisible(1);
            pScroll->InsertItem(*it, CIFScrollManager::INSERT_AFTER_ID, nAfterId);
            nAfterId = (*it)->GetControlId();
        }
    }
    else
    {
        for ( LVector<CIFQuestSlotSub*>::Type::iterator it = m_vecObjectives.begin(); it != m_vecObjectives.end(); ++it )
        {
            pScroll->RemoveItem(*it);
            (*it)->SetVisible(0);
        }
    }
    pScroll->GetScrollBar()->SetPos(nScrollPos);
    m_pExpandButton->SetExpanded(bExpand);
}

// 0x6E7D40
void CIFQuestSlotMain::OnToggleExpand()
{
    ExpandObjectives(IsExpanded());
    SetLayoutDirty(1);
    CGWnd::s_pMessageSender = NULL;
    BubbleMessage(GetControlId(), 0, NULL, NULL);
}

// 0x6E7EA0
CIFQuestSlotSub* CIFQuestSlotMain::CreateObjectiveSlot(__SQuestContents* pContents, int nControlId)
{
    const RECT rcRow = { 0, 0, kRowWidth, kRowHeight };   // {x, y, cx, cy}
    CIFQuestSlotSub* pSlot = static_cast<CIFQuestSlotSub*>(
        CGWnd::CreateWnd(GetParent(), &g_CIFQuestSlotSubRuntimeClass, &rcRow, nControlId, 0));
    pSlot->SetObjective(pContents, CIFQuestSlotSub::SET_INITIAL);
    if ( IsExpanded() )
    {
        pSlot->SetVisible(1);
        CGWnd* pAfter = m_vecObjectives.empty() ? static_cast<CGWnd*>(this) : m_vecObjectives.back();
        GetScrollManager()->InsertItem(pSlot, CIFScrollManager::INSERT_AFTER_ID, pAfter->GetControlId());
    }
    else
    {
        pSlot->SetVisible(0);
    }
    m_vecObjectives.push_back(pSlot);
    return pSlot;
}

// 0x6E7FB0
void CIFQuestSlotMain::RemoveObjectiveSlots(LMap<int, CIFWnd*>::Type* pRows)
{
    const BYTE bExpanded = IsExpanded();
    for ( LVector<CIFQuestSlotSub*>::Type::iterator it = m_vecObjectives.begin(); it != m_vecObjectives.end(); ++it )
    {
        CIFQuestSlotSub* pSlot = *it;
        if ( bExpanded )
            GetScrollManager()->RemoveItem(pSlot);
        LMap<int, CIFWnd*>::Type::iterator itRow = pRows->find(pSlot->GetControlId());
        pRows->erase(itRow);
        CGWnd::ScheduleWindowDelete(pSlot);
    }
}

// 0x6E8090
int CIFQuestSlotMain::GetLastVisibleSlotId()
{
    if ( IsExpanded() )
        return m_vecObjectives.back()->GetControlId();
    return GetControlId();
}
