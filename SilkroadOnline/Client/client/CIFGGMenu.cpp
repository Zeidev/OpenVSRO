#include "CIFGGMenu.h"
#include "CIFGameGuide.h"
#include "CIFGGMainSlot.h"
#include "CIFGGSubSlot.h"
#include "CIFScrollManager.h"
#include "CIFSelectableArea.h"
#include "CGInterface.h"                        // g_pCGInterface
#include "CGFXMainFrame.h"                      // g_pMainFrame (fonts)
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CQuestManager.h"
#include "CQuestData.h"
#include "Data/GameGuideData.h"                 // CGameGuideData / SGameGuideRecord
#include "Data/SObjectDefinition.h"             // byCountry
#include "BSLib/BSDebug.h"                      // BSDebugOutput
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new
#include <stdlib.h>                             // free

// --- runtime-class record ---
// 0x00EEBEE0 (registered at 0xD70D70): "CIFGGMenu", sizeof 0x7E4, base CIFFrame.
SGWndRuntimeClass g_CIFGGMenuRuntimeClass("CIFGGMenu",
                                          CIFGGMenu::CreateObject,
                                          CIFGGMenu::DestroyObject,
                                          &g_CIFFrameRuntimeClass,
                                          sizeof(CIFGGMenu), 0);

// 0xDB7D74: the CIFGGMenu message map (static data of the original).
BEGIN_MSGMAP(CIFGGMenu, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 100, 100, MSGSIG_V, CIFGGMenu::OnCategoryClicked)               // 0x7688B0
    MSGMAP_ENTRY(0x2, 0x806C, 1, 1, MSGSIG_V_MESSAGE_HWND, CIFGGMenu::OnMainSlotClicked)   // 0x766FB0
    MSGMAP_ENTRY(0x2, 0x806D, 1, 1, MSGSIG_V_MESSAGE_HWND, CIFGGMenu::OnSubSlotClicked)    // 0x767340
    MSGMAP_ENTRY(0x2, 0x1, 13, 13, MSGSIG_V_MESSAGE_HWND, CIFGGMenu::OnScrollCommand)      // 0x766130
END_MSGMAP()

// --- unported callees ---

namespace
{
    const char* const s_szLayout       = "resinfo\\ifggmenu.txt";
    const char* const s_szTabOn        = "interface\\ifcommon\\com_tab_on.ddj";
    const char* const s_szTabOff       = "interface\\ifcommon\\com_tab_off.ddj";
    const wchar_t* const s_apszTabTitles[CIFGGMenu::TAB_COUNT] =
    {
        L"UIIT_STT_GAMEGUIDE", L"UIIT_STT_GAMEEVENTGUIDE", L"UIIT_STT_QUESTGUIDE1",
    };
    const int   TAB_X            = 14;     // tab i at (14 + 62 * i, 12), 60 x 24
    const int   TAB_PITCH        = 62;
    const int   TAB_Y            = 12;
    const int   TAB_WIDTH        = 60;
    const int   TAB_HEIGHT       = 24;
    const int   ROW_WIDTH        = 164;    // every heading / entry row
    const int   ROW_HEIGHT       = 28;
    const int   SCROLL_ROW       = 30;     // the scroll manager's grid
    const int   SCROLL_VISIBLE   = 11;
    const int   SCROLL_TOP       = 3;
    const int   SCROLL_MARGIN_X  = 7;
    const int   SCROLL_MARGIN_Y  = 8;
    const int   SCROLL_ID        = 13;     // ReturnMinusOneForArgument
    const int   INSERT_AT_END    = 1;      // CIFScrollManager::InsertItem modes
    const int   INSERT_AFTER_ID  = 6;
    const int   QUEST_LEVEL_RANGE = 10;    // quests up to the player's level + 10
    const DWORD COLOR_NORMAL     = 0xFFFFFFFF;
    const DWORD COLOR_QUEST_LEVEL = 0xFFFFD953;   // a quest of the player's level
    const DWORD COLOR_QUEST_HIGH  = 0xFFFD3B3B;   // ... above it
    const DWORD COLOR_QUEST_DONE  = 0xFF999999;   // ... completed
    const DWORD EVENT_LOG_COUNT  = 21;     // SelectEventGuide's log of the existing event entries 1..20
    // A quest whose code name is this one stays in the quest guide while one of the quests naming it
    // is completed.
    const wchar_t* const s_pszKeptQuest = L"QSP_KT_EXINVENTORY_3";
    const LWString::size_type KEPT_QUEST_PREFIX = 20;

    // ApplyCountryGuideText: the event rows' text keys by country.
    struct SCountryGuideText
    {
        const wchar_t* pszMenuKey;   // the row's title key
        const wchar_t* pszEurope;    // its text key for a European character
        const wchar_t* pszChina;     // ... for a Chinese one
    };
    const SCountryGuideText s_aCountryTexts[] =
    {
        { L"SRO_GGW_MENU_EVE_WELCOME",   L"SRO_GGW_EVE_WELCOME_EUROPE",   L"SRO_GGW_EVE_WELCOME" },
        { L"SRO_GGW_MENU_EVE_JOBCHOICE", L"SRO_GGW_EVE_JOBCHOICE_EUROPE", L"SRO_GGW_EVE_JOBCHOICE" },
        { L"SRO_GGW_MENU_EVE_BANDIT",    L"SRO_GGW_EVE_BANDIT_EUROPE",    L"SRO_GGW_EVE_BANDIT" },
        { L"SRO_GGW_MENU_EVE_ACTION",    L"SRO_GGW_EVE_ACTION_EUROPE",    L"SRO_GGW_EVE_ACTION_CHINA" },
    };
    const BYTE COUNTRY_CHINA  = 0;
    const BYTE COUNTRY_EUROPE = 1;

    // "GameGuideData.txt 스트링 빠졌거나 서비스체크 오류 -kcs ( 0x%x )" (CP949)
    const char* const s_szLogGuideMissing = "GameGuideData.txt " "\xBD\xBA\xC6\xAE\xB8\xB5" " "
        "\xBA\xFC\xC1\xB3\xB0\xC5\xB3\xAA" " " "\xBC\xAD\xBA\xF1\xBD\xBA\xC3\xBC\xC5\xA9" " " "\xBF\xC0\xB7\xF9"
        " -kcs ( 0x%x )";
    // "GameGuideData 스트링(event : %d, EGState: %08x)" (CP949)
    const char* const s_szLogEventMissing = "GameGuideData " "\xBD\xBA\xC6\xAE\xB8\xB5" "(event : %d, EGState: %08x)";

    // The event mask bit of event entry n (bit n - 1; none beyond the 64 bits).
    unsigned __int64 EventMaskBit(DWORD nEvent)
    {
        unsigned __int64 qwBit = 1;
        for ( DWORD i = 1; i < nEvent; ++i )
            qwBit <<= 1;
        return qwBit;
    }

    bool ListContains(const LList<DWORD>::Type& lst, DWORD dwValue)
    {
        for ( LList<DWORD>::Type::const_iterator it = lst.begin(); it != lst.end(); ++it )
        {
            if ( *it == dwValue )
                return true;
        }
        return false;
    }
}

// --- lifecycle ---------------------------------------------------------------------------------------

// 0x768B30
CIFGGMenu::CIFGGMenu()   // : CIFFrame() (0x8151E0)
{
    m_dw7B4 = 0;
    m_ppTabs = NULL;
    m_nCategory = CATEGORY_GAME;
    // m_pScroll is set by OnCreate.
}

// 0x768A10 (scalar deleting 0x768C00)
CIFGGMenu::~CIFGGMenu()
{
    if ( m_ppTabs )
    {
        free(m_ppTabs);   // operator new block (operator new is malloc in this CRT)
        m_ppTabs = NULL;
    }
    // The two lists, the map and ~CIFFrame (0x815210) - implicit.
}

// 0x768C20
CIFGGMenu* CIFGGMenu::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFGGMenu));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFGGMenu();
}

// 0x7660D0
void CIFGGMenu::DestroyObject(CIFGGMenu* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFGGMenu();
        MemCacheFree(pObject);
    }
}

// --- slots -------------------------------------------------------------------------------------------

// slot 0 (0x768B00)
void* CIFGGMenu::GetClassMetadataAddress()
{
    return &g_CIFGGMenuRuntimeClass;
}

// slot 1 (0x768B20): the dword at record+0x0C (0xEEBEEC).
INT_PTR CIFGGMenu::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFGGMenuRuntimeClass.pParent;
}

// slot 3 (0x7660F0)
void* CIFGGMenu::GetSharedDispatchMetadata()
{
    return &g_CIFGGMenuMessageMap;
}

// slot 4 (0x766100)
int CIFGGMenu::ReturnMinusOneForArgument(void* pId)
{
    const int nId = (int)(INT_PTR)pId;
    if ( nId == SCROLL_ID )
        return -1;
    return (unsigned int)(nId - CONTROL_TAB_FIRST) > TAB_COUNT - 1 ? CONTROL_ROW : CONTROL_TAB_FIRST;
}

// slot 10 (0x7685A0)
char CIFGGMenu::OnCreate(int nParam)
{
    CIFFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pScroll = static_cast<CIFScrollManager*>(m_resource.FindValueByKey(CONTROL_SCROLL, true));
    m_pScroll->SetKeepItemVisibility(0);
    m_pScroll->SetRowHeight(SCROLL_ROW);
    m_pScroll->SetVisibleItemCount(SCROLL_VISIBLE);
    m_pScroll->SetTopOffset(SCROLL_TOP);
    m_pScroll->ConfigureMargins(SCROLL_MARGIN_X, SCROLL_MARGIN_Y);

    m_ppTabs = static_cast<CIFSelectableArea**>(::operator new(TAB_COUNT * sizeof(CIFSelectableArea*)));
    for ( int i = 0; i < TAB_COUNT; ++i )
    {
        RECT rcMargins = { 0, 10, 0, 5 };
        RECT rcTab = { TAB_X + TAB_PITCH * i, TAB_Y, TAB_WIDTH, TAB_HEIGHT };
        m_ppTabs[i] = static_cast<CIFSelectableArea*>(
            CGWnd::CreateWnd(this, &g_CIFSelectableAreaRuntimeClass, &rcTab, CONTROL_TAB_FIRST + i, 0));
        m_ppTabs[i]->SetClientMargins(&rcMargins);
        m_ppTabs[i]->SetFontHandle(g_pMainFrame->GetFontHandle(0));
        m_ppTabs[i]->SetFontOption(0);
        m_ppTabs[i] = static_cast<CIFSelectableArea*>(GetChildById(CONTROL_TAB_FIRST + i));
        m_ppTabs[i]->SetStateTextures(LString(s_szTabOn), LString(s_szTabOff), LString(""));
        m_ppTabs[i]->SetSelected(i == 0 ? 1 : 0);
        m_ppTabs[i]->SetText(g_TextStringManager.GetText(s_apszTabTitles[i])->c_str());
    }
    PopulateCategory(m_nCategory);
    return 1;
}

// --- message-map handlers ----------------------------------------------------------------------------

// 0x7688B0
void CIFGGMenu::OnCategoryClicked()
{
    const DWORD dwSender = (DWORD)CGWnd::GetMessageSenderId();
    for ( int i = 0; i < TAB_COUNT; ++i )
    {
        if ( dwSender != m_ppTabs[i]->GetWindowId() )
            continue;
        if ( m_nCategory != i )
        {
            m_ppTabs[m_nCategory]->SetSelected(0);
            m_ppTabs[i]->SetSelected(1);
            m_nCategory = i;
            PopulateCategory(i);
            GetGuideWnd()->ShowStartPage(1);
        }
        break;
    }

    switch ( GetSelectedCategory() )
    {
    case CATEGORY_GAME:
        GetGuideWnd()->SetText(g_TextStringManager.GetText(L"UIIT_STT_GAMEGUIDE")->c_str());
        GetGuideWnd()->SetQuestLayout(0);
        break;
    case CATEGORY_EVENT:
        GetGuideWnd()->SetText(g_TextStringManager.GetText(L"UIIT_STT_GAMEEVENTGUIDE")->c_str());
        GetGuideWnd()->SetQuestLayout(0);
        break;
    case CATEGORY_QUEST:
        GetGuideWnd()->SetText(g_TextStringManager.GetText(L"UIIT_STT_QUESTGUIDE2")->c_str());
        GetGuideWnd()->SetQuestLayout(1);
        break;
    }
}

// 0x766FB0
void CIFGGMenu::OnMainSlotClicked(const int* /*pInfo*/, const void* /*pArgument*/)
{
    GetGuideWnd()->SetGuideDescription(LWString(L""));
    const DWORD dwHeadingId = (DWORD)CGWnd::GetMessageSenderControlId();
    const LString strUnused(" ");   // (built and never read)
    GetGuideWnd()->ShowStartPage(1);
    CIFGGMainSlot* pHeading = static_cast<CIFGGMainSlot*>(m_mapSlots.find(dwHeadingId)->second);

    // The entries listed so far are taken out.
    for ( SlotList::iterator it = m_lstShownEntries.begin(); it != m_lstShownEntries.end(); ++it )
    {
        m_pScroll->RemoveItem(*it);
        (*it)->SetVisible(0);
    }
    m_lstShownEntries.clear();

    if ( pHeading->IsExpanded() )
    {
        if ( pHeading->IsExactKindOf(&g_CIFGGMainSlotRuntimeClass) )
            pHeading->SetExpanded(0);
        return;
    }

    // Opened: its entries listed under it, every other heading closed.
    if ( pHeading->IsExactKindOf(&g_CIFGGMainSlotRuntimeClass) )
        pHeading->SetExpanded(1);
    CIFWnd* pPrevious = pHeading;
    for ( SlotList::iterator it = m_lstSlots.begin(); it != m_lstSlots.end(); ++it )
    {
        CIFWnd* pSlot = *it;
        if ( pSlot->IsExactKindOf(&g_CIFGGSubSlotRuntimeClass) )
        {
            CIFGGSubSlot* pEntry = static_cast<CIFGGSubSlot*>(pSlot);
            if ( pEntry->GetParentGuideId() == dwHeadingId )
            {
                pEntry->SetVisible(1);
                m_pScroll->InsertItem(pEntry, INSERT_AFTER_ID, pPrevious->GetControlId());
                pPrevious = pEntry;
                m_lstShownEntries.push_back(pEntry);
            }
        }
        else if ( pSlot->IsExactKindOf(&g_CIFGGMainSlotRuntimeClass) )
        {
            CIFGGMainSlot* pOther = static_cast<CIFGGMainSlot*>(pSlot);
            if ( (DWORD)pOther->GetControlId() != dwHeadingId )
            {
                pOther->SetButtonExpanded(0);
                pOther->SetExpanded(0);
            }
        }
    }
}

// 0x767340
void CIFGGMenu::OnSubSlotClicked(const int* /*pInfo*/, const void* /*pArgument*/)
{
    const DWORD dwEntryId = (DWORD)CGWnd::GetMessageSenderControlId();
    GetGuideWnd()->ShowStartPage(0);
    LWString strDescription;
    CIFWnd* pSender = m_mapSlots.find(dwEntryId)->second;
    if ( pSender->IsExactKindOf(&g_CIFGGMainSlotRuntimeClass) )
    {
        CIFGGMainSlot* pHeading = static_cast<CIFGGMainSlot*>(pSender);
        pHeading->SetExpanded(pHeading->IsExpanded() == 0);
    }
    for ( SlotList::iterator it = m_lstSlots.begin(); it != m_lstSlots.end(); ++it )
    {
        if ( !(*it)->IsExactKindOf(&g_CIFGGSubSlotRuntimeClass) )
            continue;
        CIFGGSubSlot* pEntry = static_cast<CIFGGSubSlot*>(*it);
        if ( pEntry->GetGuideId() == dwEntryId )
            strDescription = pEntry->GetDescription();
        else
            pEntry->SetSelected(0);
    }
    if ( GetSelectedCategory() == CATEGORY_QUEST )
        GetGuideWnd()->SetGuideDescription(strDescription);

    ApplyCountryGuideText(dwEntryId);
    const SGameGuideRecord* pRecord = g_GlobalDataManager.FindGameGuide(dwEntryId)->GetData();
    GetGuideWnd()->SetGuideContent(g_TextStringManager.GetText(pRecord->strColumn6)->c_str());
}

// 0x766130
void CIFGGMenu::OnScrollCommand(const int* /*pInfo*/, const void* /*pArgument*/)
{
}

// --- categories --------------------------------------------------------------------------------------

// 0x7682D0
void CIFGGMenu::SelectCategory(int nCategory)
{
    for ( int i = 0; i < TAB_COUNT; ++i )
        m_ppTabs[i]->SetSelected(0);
    m_ppTabs[nCategory]->SetSelected(1);
    PopulateCategory(nCategory);
    GetGuideWnd()->ShowStartPage(1);
}

// 0x768290
void CIFGGMenu::PopulateCategory(int nCategory)
{
    ClearGuideSlots();
    if ( nCategory == CATEGORY_GAME )
        BuildGameGuideSlots();
    else if ( nCategory == CATEGORY_EVENT )
        BuildEventGuideSlots();
    else if ( nCategory == CATEGORY_QUEST )
        BuildQuestGuideSlots();
}

// 0x766D90
void CIFGGMenu::ClearGuideSlots()
{
    m_lstShownEntries.clear();
    m_pScroll->ClearItemList();
    for ( SlotList::iterator it = m_lstSlots.begin(); it != m_lstSlots.end(); ++it )
        CGWnd::ScheduleWindowDelete(*it);
    m_lstSlots.clear();
    m_mapSlots.clear();
}

// 0x7675A0
void CIFGGMenu::BuildGameGuideSlots()
{
    // A row whose column 4 is neither 0 (heading) nor 1 (entry) creates and lists nothing (the original
    // lists the window of the previous row again).
    LList<CGameGuideData*>::Type& lstGuides = g_GlobalDataManager.m_listGameGuide;
    for ( LList<CGameGuideData*>::Type::iterator it = lstGuides.begin(); it != lstGuides.end(); ++it )
    {
        CIFWnd* pSlot = NULL;
        const SGameGuideRecord* pRecord = (*it)->GetData();
        RECT rc = { 0, 0, ROW_WIDTH, ROW_HEIGHT };
        if ( pRecord->dwID >= EVENT_ID_BASE )
            continue;
        if ( pRecord->byColumn4 == 0 )
        {
            CIFGGMainSlot* pHeading = static_cast<CIFGGMainSlot*>(
                CGWnd::CreateWnd(this, &g_CIFGGMainSlotRuntimeClass, &rc, pRecord->dwID, 0));
            pHeading->SetGuideId(pRecord->dwID);
            m_pScroll->InsertItem(pHeading, INSERT_AT_END, 0);
            pSlot = pHeading;
        }
        else if ( pRecord->byColumn4 == 1 )
        {
            CIFGGSubSlot* pEntry = static_cast<CIFGGSubSlot*>(
                CGWnd::CreateWnd(this, &g_CIFGGSubSlotRuntimeClass, &rc, pRecord->dwID, 0));
            pEntry->SetVisible(0);
            pEntry->SetGuideData(pRecord->dwID, COLOR_NORMAL);
            pSlot = pEntry;
        }
        if ( !pSlot )
            continue;
        m_lstSlots.push_back(pSlot);
        m_mapSlots.insert(SlotMap::value_type(pRecord->dwID, pSlot));
    }
}

// 0x767730
void CIFGGMenu::BuildEventGuideSlots()
{
    g_pCGInterface->ShowGameGuideOrIcon(0, 0);
    LList<CGameGuideData*>::Type& lstGuides = g_GlobalDataManager.m_listGameGuide;
    for ( LList<CGameGuideData*>::Type::iterator it = lstGuides.begin(); it != lstGuides.end(); ++it )
    {
        const SGameGuideRecord* pRecord = (*it)->GetData();
        RECT rc = { 0, 0, ROW_WIDTH, ROW_HEIGHT };
        if ( pRecord->dwID <= EVENT_ID_BASE )
            continue;
        const unsigned __int64 qwMask = g_GlobalDataManager.GetShownGuideMask();
        if ( !(qwMask & EventMaskBit(pRecord->dwID - EVENT_ID_BASE)) )
            continue;
        CIFGGSubSlot* pEntry = static_cast<CIFGGSubSlot*>(
            CGWnd::CreateWnd(this, &g_CIFGGSubSlotRuntimeClass, &rc, pRecord->dwID, 0));
        pEntry->SetGuideData(pRecord->dwID, COLOR_NORMAL);
        m_pScroll->InsertItem(pEntry, INSERT_AT_END, 0);
        m_lstSlots.push_back(pEntry);
        m_mapSlots.insert(SlotMap::value_type(pRecord->dwID, pEntry));
        BSDebugOutput("In EG:%d", pRecord->dwID);
    }
}

// 0x7678D0
void CIFGGMenu::BuildQuestGuideSlots()
{
    LList<CGameGuideData*>::Type& lstGuides = g_GlobalDataManager.m_listGameGuide;
    LList<CQuestData*>::Type lstQuests;
    CQuestManager::QuestMap& mapRunning = g_pLocalPlayer->GetQuestManager()->GetQuests();
    // (0x8BA1D0: a copy of the quest manager's completed quest ids.)
    LList<DWORD>::Type lstCompleted(g_pLocalPlayer->GetQuestManager()->m_listObjectiveIds);
    g_GlobalDataManager.CollectQuestsUpToLevel((BYTE)(g_pLocalPlayer->m_byLevel + QUEST_LEVEL_RANGE),
                                              &lstQuests);

    // The running quests not listed yet.
    for ( CQuestManager::QuestMap::iterator itRun = mapRunning.begin(); itRun != mapRunning.end(); ++itRun )
    {
        bool bListed = false;
        for ( LList<CQuestData*>::Type::iterator it = lstQuests.begin(); it != lstQuests.end(); ++it )
        {
            if ( *(*it)->GetData() == itRun->first )
            {
                bListed = true;
                break;
            }
        }
        if ( !bListed )
            lstQuests.push_back(g_GlobalDataManager.FindQuest(itRun->first));
    }

    // The quests named by a quest that is not completed ...
    LList<DWORD>::Type lstPending;
    for ( LList<CQuestData*>::Type::iterator it = lstQuests.begin(); it != lstQuests.end(); ++it )
    {
        const CQuestData* pQuest = *it;
        for ( LList<DWORD>::Type::const_iterator itRef = pQuest->m_listReferrerIds.begin();
              itRef != pQuest->m_listReferrerIds.end(); ++itRef )
        {
            if ( !ListContains(lstCompleted, *itRef) )
            {
                lstPending.push_back(pQuest->m_dwId);
                break;
            }
        }
    }
    // ... are dropped, except the kept quest while one of its referrers is completed.
    for ( LList<DWORD>::Type::iterator it = lstPending.begin(); it != lstPending.end(); ++it )
    {
        CQuestData* pQuest = g_GlobalDataManager.FindQuest(*it);
        bool bDrop = true;
        if ( pQuest->m_strCodeName.compare(0, KEPT_QUEST_PREFIX, s_pszKeptQuest) == 0 )
        {
            for ( LList<DWORD>::Type::const_iterator itRef = pQuest->m_listReferrerIds.begin();
                  itRef != pQuest->m_listReferrerIds.end(); ++itRef )
            {
                if ( ListContains(lstCompleted, *itRef) )
                    bDrop = false;
            }
        }
        if ( bDrop )
            lstQuests.remove(g_GlobalDataManager.FindQuest(*it));
    }

    // The quest guide rows: headings, and the entries of the listed quests (by code name).
    for ( LList<CGameGuideData*>::Type::iterator it = lstGuides.begin(); it != lstGuides.end(); ++it )
    {
        const SGameGuideRecord* pRecord = (*it)->GetData();
        RECT rc = { 0, 0, ROW_WIDTH, ROW_HEIGHT };
        if ( pRecord->dwID < QUEST_GUIDE_BASE )
            continue;
        if ( pRecord->byColumn4 == 0 )
        {
            CIFGGMainSlot* pHeading = static_cast<CIFGGMainSlot*>(
                CGWnd::CreateWnd(this, &g_CIFGGMainSlotRuntimeClass, &rc, pRecord->dwID, 0));
            pHeading->SetGuideId(pRecord->dwID);
            m_pScroll->InsertItem(pHeading, INSERT_AT_END, 0);
            m_lstSlots.push_back(pHeading);
            m_mapSlots.insert(SlotMap::value_type(pRecord->dwID, pHeading));
            continue;
        }
        if ( pRecord->byColumn4 != 1 )
            continue;

        CQuestData* pQuest = NULL;
        for ( LList<CQuestData*>::Type::iterator itQuest = lstQuests.begin(); itQuest != lstQuests.end(); ++itQuest )
        {
            if ( pRecord->strColumn6 == (*itQuest)->m_str3 )
            {
                pQuest = *itQuest;
                break;
            }
        }
        if ( !pQuest )
            continue;

        CIFGGSubSlot* pEntry = static_cast<CIFGGSubSlot*>(
            CGWnd::CreateWnd(this, &g_CIFGGSubSlotRuntimeClass, &rc, pRecord->dwID, 0));
        pEntry->SetVisible(0);
        const BYTE byQuestLevel = pQuest->m_byType;
        const BYTE byLevel = g_pLocalPlayer->m_byLevel;
        if ( byQuestLevel == byLevel || (byQuestLevel == 0 && byLevel == 1) )
            pEntry->SetGuideData(pRecord->dwID, COLOR_QUEST_LEVEL);
        else if ( byQuestLevel <= byLevel )
            pEntry->SetGuideData(pRecord->dwID, COLOR_NORMAL);
        else
            pEntry->SetGuideData(pRecord->dwID, COLOR_QUEST_HIGH);
        for ( LList<DWORD>::Type::iterator itDone = lstCompleted.begin(); itDone != lstCompleted.end(); ++itDone )
        {
            if ( *itDone == pQuest->m_dwId )
                pEntry->SetGuideData(pRecord->dwID, COLOR_QUEST_DONE);
        }
        m_lstSlots.push_back(pEntry);
        m_mapSlots.insert(SlotMap::value_type(pRecord->dwID, pEntry));
    }
}

// --- events ------------------------------------------------------------------------------------------

// 0x768330
void CIFGGMenu::SelectEventGuide(DWORD nEvent)
{
    if ( m_nCategory != CATEGORY_EVENT )
        SelectCategory(CATEGORY_EVENT);
    m_nCategory = CATEGORY_EVENT;
    GetGuideWnd()->ShowStartPage(0);

    const DWORD dwEntryId = nEvent + EVENT_ID_BASE;
    SlotMap::iterator itEntry = m_mapSlots.find(dwEntryId);
    if ( itEntry == m_mapSlots.end() )
    {
        for ( DWORD i = 1; i < EVENT_LOG_COUNT; ++i )
        {
            if ( m_mapSlots.find(i + EVENT_ID_BASE) != m_mapSlots.end() )
                BSDebugOutput("eg%d ", i);
        }
        const unsigned __int64 qwMask = g_GlobalDataManager.GetShownGuideMask();
        BSDebugOutput(s_szLogEventMissing, nEvent, (DWORD)qwMask, (DWORD)(qwMask >> 32));
        return;
    }
    // (The original also holds a never-reached branch for a missing entry that adds it with
    // AddEventGuideSlot 0x768100 and logs "EventGuide ... Event(%d)" before and after.)

    CIFWnd* pSlot = itEntry->second;
    if ( pSlot->IsExactKindOf(&g_CIFGGMainSlotRuntimeClass) )
    {
        CIFGGMainSlot* pHeading = static_cast<CIFGGMainSlot*>(pSlot);
        pHeading->SetExpanded(pHeading->IsExpanded() == 0);
    }
    for ( SlotList::iterator it = m_lstSlots.begin(); it != m_lstSlots.end(); ++it )
    {
        if ( !(*it)->IsExactKindOf(&g_CIFGGSubSlotRuntimeClass) )
            continue;
        CIFGGSubSlot* pEntry = static_cast<CIFGGSubSlot*>(*it);
        if ( dwEntryId == pEntry->GetGuideId() )
            pEntry->ShowIndicator();
        else
            pEntry->SetSelected(0);
    }
    ApplyCountryGuideText(dwEntryId);
    const SGameGuideRecord* pRecord = g_GlobalDataManager.FindGameGuide(dwEntryId)->GetData();
    GetGuideWnd()->SetGuideContent(g_TextStringManager.GetText(pRecord->strColumn6)->c_str());
}

// 0x768100
void CIFGGMenu::AddEventGuideSlot(DWORD nEvent)
{
    const DWORD dwEntryId = nEvent + EVENT_ID_BASE;
    if ( m_mapSlots.find(dwEntryId) != m_mapSlots.end() )
        return;
    LMap<DWORD, CGameGuideData*>::Type::iterator itGuide = g_GlobalDataManager.m_mapGameGuide.find(dwEntryId);
    if ( itGuide == g_GlobalDataManager.m_mapGameGuide.end() )
    {
        BSDebugOutput(s_szLogGuideMissing, nEvent);
        return;
    }
    const SGameGuideRecord* pRecord = itGuide->second->GetData();
    RECT rc = { 0, 0, ROW_WIDTH, ROW_HEIGHT };
    CIFGGSubSlot* pEntry = static_cast<CIFGGSubSlot*>(
        CGWnd::CreateWnd(this, &g_CIFGGSubSlotRuntimeClass, &rc, dwEntryId, 0));
    pEntry->SetGuideData(pRecord->dwID, COLOR_NORMAL);
    m_pScroll->InsertItem(pEntry, INSERT_AT_END, 0);
    m_lstSlots.push_back(pEntry);
    m_mapSlots.insert(SlotMap::value_type(pRecord->dwID, pEntry));
    g_pCGInterface->ShowGameGuideOrIcon(0, 0);
}

// 0x766340
void CIFGGMenu::ApplyCountryGuideText(DWORD dwGuideId)
{
    const BYTE byCountry = g_pLocalPlayer->GetEffectiveReferenceData()->byCountry;
    if ( byCountry != COUNTRY_EUROPE && byCountry != COUNTRY_CHINA )
        return;
    for ( int i = 0; i < sizeof(s_aCountryTexts) / sizeof(s_aCountryTexts[0]); ++i )
    {
        // (CGlobalDataManager::GetGameGuideRecord 0x9376D0 = FindGameGuide + GetData, inlined here.)
        SGameGuideRecord* pRecord = g_GlobalDataManager.FindGameGuide(dwGuideId)->GetData();
        if ( pRecord->strTitleStrID == s_aCountryTexts[i].pszMenuKey )
            pRecord->strColumn6 = byCountry == COUNTRY_EUROPE ? s_aCountryTexts[i].pszEurope : s_aCountryTexts[i].pszChina;
    }
}

// The menu is the game guide window's control 13.
CIFGameGuide* CIFGGMenu::GetGuideWnd() const
{
    return static_cast<CIFGameGuide*>(GetParent());
}
