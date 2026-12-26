#include "CNIFQuestSlot.h"
#include "CIFQuestReward.h"
#include "CNIFQuest.h"
#include "CNIFCheckBox.h"
#include "CNIFMiniQuestWnd.h"
#include "CNIFWorldMap.h"                       // ValidateMapDestination / ShowTargetLocations
#include "CNInterfaceResource.h"                // g_NInterfaceResource
#include "CGInterface.h"                        // g_pCGInterface
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CQuestData.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SQuest.h"
#include "SGWndRuntimeClass.h"
#include "gfx/gfxmainframe/FrameTime.h"         // g_dwElapsedTime (0x0110F7F8)
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new
#include <stdarg.h>                             // va_list (the objective parameters)
#include <stdio.h>                              // swprintf_s / vswprintf_s

// --- runtime-class record ---
// 0x00EEAED8 (registered at 0xD6D6D0): "CNIFQuestSlot", sizeof 0x360, base CNIFSlot.
SGWndRuntimeClass g_CNIFQuestSlotRuntimeClass("CNIFQuestSlot", CNIFQuestSlot::CreateObject,
                                              CNIFQuestSlot::DestroyObject, &g_CNIFSlotRuntimeClass,
                                              sizeof(CNIFQuestSlot), 0);

// 0xDAA15C: the CNIFQuestSlot message map (base CNIFWnd's 0xE15F38, entries 0xEB98D0), walked by
// CObjChild::DispatchMessageToHandlers (0xB92790).
BEGIN_MSGMAP(CNIFQuestSlot, CNIFWnd)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFQuestSlot::OnBindControls)   // 0x6E5A10
    MSGMAP_ENTRY(0x1, 0x0, 18, 18, MSGSIG_V, CNIFQuestSlot::OnSelect)                        // 0x6E51E0
    MSGMAP_ENTRY(0x1, 0x0, 19, 19, MSGSIG_V, CNIFQuestSlot::OnClickReward)                   // 0x6E5290
    MSGMAP_ENTRY(0x1, 0x0, 8, 8, MSGSIG_V, CNIFQuestSlot::OnToggleQuestTracking)             // 0x6E55D0
END_MSGMAP()

// 0x00EEAED4
BYTE CNIFQuestSlot::s_byTrackedQuestCount = 0;

namespace
{
    enum
    {
        NIF_MINI_QUEST_LIST = 173,      // the mini quest list (CNIFMiniQuestWnd)
        MAX_TRACKED_QUESTS  = 3,
        AREA_NO_TIME_LIMIT  = 0x10001,  // CICPlayer::GetAreaId: no objective counts as open here
        QUEST_KIND_NORMAL   = 1,        // SQuestInfo::m_byte09
        QUEST_KIND_FAILED   = 2,
        QUEST_KIND_DONE     = 3,
        DIFFICULTY_EASY     = 10,       // player level - quest level from here on: blue
        TIME_SHOW_DELAY_MS  = 1000,
    };

    const char* const kMiniQuestListFile        = "res_ui\\questminilist.2dt";
    const char* const kColorBarGreen            = "interface\\quest\\qst_colorbar_green.ddj";
    const char* const kColorBarRed              = "interface\\quest\\qst_colorbar_red.ddj";
    const char* const kColorBarLightGreen       = "interface\\quest\\qst_colorbar_lightgreen.ddj";
    const char* const kContentViewButton        = "interface\\quest\\qst_contentview_button.ddj";
    const char* const kContentViewRedButton     = "interface\\quest\\qst_contentviewred_button.ddj";
    const char* const kContentViewBlueButton    = "interface\\quest\\qst_contentviewblue_button.ddj";
    const char* const kSubWindowFrame           = "interface\\quest\\qst_sub_window.ddj";
    const char* const kNoFrame                  = "";   // 0xE16204

    // The objective colours: in progress / done; the title colour.
    const DWORD kColorInProgress = 0xFFEFDAA4;
    const DWORD kColorDone       = 0xFFFF9C68;
    const DWORD kColorTitle      = 0xFFFFFFFF;

    CNIFWnd* ChildWnd(CNIFWnd* pWnd, int nControlId)
    {
        return static_cast<CNIFWnd*>(pWnd->FindChildById(nControlId));
    }
}

// 0x6E5150
CNIFQuestSlot::CNIFQuestSlot()   // : CNIFSlot() (0x47F770)
    : m_pQuest(NULL),
      m_pContents(NULL),
      m_byte350(0),
      m_pTrackCheck(NULL),
      m_bObjectiveMode(0),
      m_nElapsedMs(0)
{
    // Every new row resets the tracked count; SetQuest takes it from the mini quest list again.
    s_byTrackedQuestCount = 0;
}

// 0x6E51B0: ~CNIFSlot (0x47F7C0).
CNIFQuestSlot::~CNIFQuestSlot()
{
}

// 0x6E5350
CNIFQuestSlot* CNIFQuestSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFQuestSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFQuestSlot();
}

// 0x6E5100
void CNIFQuestSlot::DestroyObject(CNIFQuestSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFQuestSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x6E51A0)
void* CNIFQuestSlot::GetClassMetadataAddress()
{
    return &g_CNIFQuestSlotRuntimeClass;
}

// slot 1 (0x6E5340): the dword at record+0x0C (0xEEAEE4).
INT_PTR CNIFQuestSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFQuestSlotRuntimeClass.pParent;
}

// slot 3 (0x6E5140)
void* CNIFQuestSlot::GetSharedDispatchMetadata()
{
    return &g_CNIFQuestSlotMessageMap;
}

// slot 10 (0x6E51D0)
char CNIFQuestSlot::OnCreate(int /*nParam*/)
{
    return 1;
}

// slot 12 (0x6E5A60)
void CNIFQuestSlot::UpdateChildrenAndOrder()
{
    if ( !m_pQuest || m_bObjectiveMode || m_pQuest->m_param0C == CNIFQuest::NO_TIME_LIMIT )
    {
        ChildWnd(this, CONTROL_REMAINING)->SetVisible(0);
        return;
    }

    // An objective still open outside the quest area stops the clock display.
    bool bOpenObjective = false;
    for ( SQuestInfo::ContentsMap::iterator it = m_pQuest->m_contents.begin(); it != m_pQuest->m_contents.end(); ++it )
    {
        if ( it->second->m_flag04 != 1 && g_pLocalPlayer->GetAreaId() != AREA_NO_TIME_LIMIT )
            bOpenObjective = true;
    }

    // The elapsed time stops at the show delay (the original adds every frame's time, so the counter
    // overflows after ~24 days and hides the label again).
    if ( !bOpenObjective && m_nElapsedMs < TIME_SHOW_DELAY_MS )
        m_nElapsedMs += g_dwElapsedTime;
    if ( bOpenObjective || m_nElapsedMs < TIME_SHOW_DELAY_MS )
    {
        ChildWnd(this, CONTROL_REMAINING)->SetVisible(0);
        return;
    }

    const DWORD dwTime = m_pQuest->m_param0C;
    wchar_t szTime[128];
    swprintf_s(szTime, 128, L"%d:%d:%d", CNIFQuest::TimeTotalHours(dwTime), CNIFQuest::TimeMinutes(dwTime),
               CNIFQuest::TimeSeconds(dwTime));
    ChildWnd(this, CONTROL_REMAINING)->SetVisible(1);
    ChildWnd(this, CONTROL_REMAINING)->SetText(szTime);
}

// 0x6E5480
void CNIFQuestSlot::SetObjectiveText(BYTE bInProgress, LWString strText)
{
    CNIFWnd* pStatus = ChildWnd(this, CONTROL_STATUS);
    if ( bInProgress == 1 )
    {
        pStatus->m_font.SetAllColorSlots(kColorInProgress);
        ChildWnd(this, CONTROL_STATUS)->SetText(g_TextStringManager.GetText(L"UIIT_STT_QUEST_ING")->c_str());
        ChildWnd(this, CONTROL_TITLE)->m_font.SetAllColorSlots(kColorInProgress);
    }
    else
    {
        pStatus->m_font.SetAllColorSlots(kColorDone);
        ChildWnd(this, CONTROL_STATUS)->SetText(g_TextStringManager.GetText(L"UIIT_STT_QUEST_END")->c_str());
        ChildWnd(this, CONTROL_TITLE)->m_font.SetAllColorSlots(kColorDone);
    }
    ChildWnd(this, CONTROL_TITLE)->SetText(strText.c_str());
    SetVisible(1);
}

// 0x6E5830
void CNIFQuestSlot::SetObjectiveMode(BYTE bObjective)
{
    m_bObjectiveMode = bObjective;
    const char* pszFrame;
    if ( bObjective )
    {
        m_pTrackCheck->SetVisible(0);
        ChildWnd(this, CONTROL_STATUS)->SetVisible(1);
        ChildWnd(this, CONTROL_SUB_TITLE)->SetVisible(0);
        ChildWnd(this, CONTROL_COLOR_BAR)->SetVisible(0);
        ChildWnd(this, CONTROL_BUTTON)->SetVisible(0);
        pszFrame = kNoFrame;
    }
    else
    {
        m_pTrackCheck->SetVisible(1);
        ChildWnd(this, CONTROL_STATUS)->SetVisible(0);
        ChildWnd(this, CONTROL_SUB_TITLE)->SetVisible(1);
        ChildWnd(this, CONTROL_COLOR_BAR)->SetVisible(1);
        ChildWnd(this, CONTROL_BUTTON)->SetVisible(1);
        pszFrame = kSubWindowFrame;
    }
    SetPrimaryTextureName(LString(pszFrame), 0, 0);
}

// 0x6E5760
void CNIFQuestSlot::UpdateDifficultyIcon()
{
    if ( !m_pQuest )
        return;
    // CQuestData::m_byType is the quest's level (CQuestData::GetData 0x97E460 + 0x20).
    const int nDifference = g_pLocalPlayer->m_byLevel - m_pQuest->m_questData->m_byType;
    const char* pszButton;
    if ( nDifference >= DIFFICULTY_EASY )
        pszButton = kContentViewBlueButton;
    else if ( nDifference < 0 )
        pszButton = kContentViewRedButton;
    else
        pszButton = kContentViewButton;
    ChildWnd(this, CONTROL_DIFFICULTY)->SetPrimaryTextureName(LString(pszButton), 0, 0);
}

// 0x6E5BF0
void CNIFQuestSlot::SetQuest(SQuest* pQuest)
{
    m_pQuest = pQuest;
    if ( !pQuest )
    {
        SetVisible(0);
        return;
    }

    // The kind bar (UpdateDifficultyIcon below sets the same control 19 again).
    switch ( pQuest->m_byte09 )
    {
    case QUEST_KIND_NORMAL:
        ChildWnd(this, CONTROL_COLOR_BAR)->SetPrimaryTextureName(LString(kColorBarGreen), 0, 0);
        break;
    case QUEST_KIND_FAILED:
        ChildWnd(this, CONTROL_COLOR_BAR)->SetPrimaryTextureName(LString(kColorBarRed), 0, 0);
        break;
    case QUEST_KIND_DONE:
        ChildWnd(this, CONTROL_COLOR_BAR)->SetPrimaryTextureName(LString(kColorBarLightGreen), 0, 0);
        break;
    }

    // "title (done/total)": m_byte08 keeps the done count in its low and the total in its high nibble.
    const BYTE byProgress = m_pQuest->m_byte08;
    wchar_t szTitle[512];
    swprintf_s(szTitle, 512, L"%s (%d/%d)", g_TextStringManager.GetText(pQuest->m_questData->m_str1)->c_str(),
               byProgress & 0xF, byProgress >> 4);
    ChildWnd(this, CONTROL_TITLE)->m_font.SetAllColorSlots(kColorTitle);
    ChildWnd(this, CONTROL_TITLE)->SetText(szTitle);
    UpdateDifficultyIcon();

    m_pTrackCheck->SetChecked(0);
    if ( g_NInterfaceResource.GetInterface(NIF_MINI_QUEST_LIST) )
    {
        CNIFMiniQuestWnd* pMiniList =
            static_cast<CNIFMiniQuestWnd*>(g_NInterfaceResource.GetInterface(NIF_MINI_QUEST_LIST));
        if ( pMiniList->ContainsQuest(pQuest) )
            m_pTrackCheck->SetChecked(1);
        s_byTrackedQuestCount =
            static_cast<CNIFMiniQuestWnd*>(g_NInterfaceResource.GetInterface(NIF_MINI_QUEST_LIST))->GetTrackedQuestCount();
    }

    // Each objective takes the window's next row while there is one.
    for ( SQuestInfo::ContentsMap::iterator it = pQuest->m_contents.begin(); it != pQuest->m_contents.end(); ++it )
    {
        __SQuestContents* pContents = it->second;
        m_pContents = pContents;
        CNIFQuest* pQuestWnd = static_cast<CNIFQuest*>(GetParent());
        if ( pContents->m_entryCount40 )
        {
            // As CNIFMiniQuestSlot::ShowQuestEntryDetail: the buffer's header is filled with {szText,
            // 4096, format} and copied onto the stack with the parameters for swprintf_s.
            wchar_t szText[4096];
            const LWString* pFormat = g_TextStringManager.GetText(pContents->m_text1);
            vswprintf_s(szText, 4096, pFormat->c_str(), reinterpret_cast<va_list>(pContents->m_buffer44->entries));
            LWString strText;
            strText.assign(szText, wcslen(szText));
            if ( pQuestWnd->HasNextSlot() )
                pQuestWnd->AppendObjectiveSlot(pContents->m_flag04, strText);
        }
        else if ( pQuestWnd->HasNextSlot() )
        {
            pQuestWnd->AppendObjectiveSlot(pContents->m_flag04, *g_TextStringManager.GetText(pContents->m_text1));
        }
    }
    SetVisible(1);
}

// 0x6E5A10
int CNIFQuestSlot::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    m_pTrackCheck = static_cast<CNIFCheckBox*>(FindChildById(CONTROL_TRACK_CHECK));
    m_pTrackCheck->SetChecked(0);
    static_cast<CNIFQuest*>(GetParent())->RegisterQuestSlot(this);
    SetObjectiveMode(0);
    SetVisible(0);
    return 0;
}

// 0x6E51E0
void CNIFQuestSlot::OnSelect()
{
    if ( !m_pQuest )   // Not in the original: CNIFQuest::ForgetQuest clears it
        return;
    const DWORD dwQuestId = m_pQuest->m_questId;
    if ( static_cast<CNIFWorldMap*>(g_pCGInterface->GetWorldMapWnd())->ValidateMapDestination(dwQuestId) )
    {
        if ( g_pCGInterface->GetWorldMapWnd() && g_pCGInterface->GetWorldMapWnd()->IsVisible() )
            g_pCGInterface->GetWorldMapWnd()->RequestTailReorder();   // slot 20: to the front
        else
            g_pCGInterface->ToggleWorldMapGuide();
        static_cast<CNIFWorldMap*>(g_pCGInterface->GetWorldMapWnd())->ShowTargetLocations(m_pQuest->m_questId);
    }
    CNIFQuest::s_dwSelectedQuestId = m_pQuest->m_questId;
}

// 0x6E5290
void CNIFQuestSlot::OnClickReward()
{
    if ( !m_pQuest )
        return;
    CGWnd* pRewardWnd = g_pCGInterface->EnsureQuestRewardWnd();
    // CQuestData::GetData (0x97E460): the record's id.
    static_cast<CIFQuestReward*>(pRewardWnd)->SetQuest(m_pQuest->m_questData->m_dwId, m_pQuest->m_byte10);
}

// 0x6E55D0
void CNIFQuestSlot::OnToggleQuestTracking()
{
    CNIFMiniQuestWnd* pMiniList =
        static_cast<CNIFMiniQuestWnd*>(g_NInterfaceResource.GetInterface(NIF_MINI_QUEST_LIST));
    if ( m_pTrackCheck->IsChecked() )
    {
        if ( s_byTrackedQuestCount >= MAX_TRACKED_QUESTS )
        {
            m_pTrackCheck->SetChecked(0);
            LWString strText;
            strText.assign(*g_TextStringManager.GetText(L"UIIT_CTL_QUEST_HELPER_FULL"), 0, LWString::npos);
            g_pCGInterface->ShowSystemMessageByType(0, strText.c_str());
            return;
        }
        if ( !pMiniList )
            pMiniList = static_cast<CNIFMiniQuestWnd*>(
                g_NInterfaceResource.LoadInterfaceFile(kMiniQuestListFile, g_pCGInterface, false));
        pMiniList->AddActiveQuest(m_pQuest);
        ++s_byTrackedQuestCount;
    }
    else
    {
        if ( --s_byTrackedQuestCount == 0 )
        {
            g_NInterfaceResource.RemoveInterface(NIF_MINI_QUEST_LIST);
            return;
        }
        pMiniList->RemoveTrackedQuest(m_pQuest);
    }
    if ( pMiniList )
        pMiniList->RefreshQuestEntries();
}
