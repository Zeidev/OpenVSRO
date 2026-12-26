#include "CIFSkill.h"
#include "CIFMainPopup.h"
#include "CIFInventory.h"
#include "CIFSelectableArea.h"
#include "CIFSkillBoard.h"
#include "CIFSkillMasteryWndManager.h"
#include "CIFStatic.h"
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CGInterface.h"                        // g_pCGInterface
#include "CTextStringManager.h"                 // g_TextStringManager
#include "Data/CItemData.h"                     // SItemRecord
#include "Data/MasteryData.h"
#include "Data/SObjectDefinition.h"
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <stdlib.h>                             // free
#include <new>                                  // placement new, operator new

// --- runtime-class record ---
// 0x00EEA73C (registered at 0xD6C4B0): "CIFSkill", sizeof 0x3B4, base CIFWnd.
SGWndRuntimeClass g_CIFSkillRuntimeClass("CIFSkill", CIFSkill::CreateObject, CIFSkill::DestroyObject,
                                         &g_CIFWndRuntimeClass, sizeof(CIFSkill), 0);

// 0xDA6BA4: the CIFSkill message map (tabs 200..202 -> OnCategoryTabClicked), walked by the dispatcher.
BEGIN_MSGMAP(CIFSkill, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 200, 200, MSGSIG_V, CIFSkill::OnCategoryTabClicked)   // 0x6A9DE0
    MSGMAP_ENTRY(0x1, 0x0, 201, 201, MSGSIG_V, CIFSkill::OnCategoryTabClicked)   // 0x6A9DE0
    MSGMAP_ENTRY(0x1, 0x0, 202, 202, MSGSIG_V, CIFSkill::OnCategoryTabClicked)   // 0x6A9DE0
END_MSGMAP()

namespace
{
    const char* const s_szLayout     = "resinfo\\ifskill.txt";
    const char* const s_szSourceFile = "D:\\vss-od\\Silkroad\\Client\\client\\IFSkill.cpp";
    const int         ASSERT_LINE_WITHDRAWAL_TYPE = 339;
    const char* const s_szTabOff     = "interface\\ifcommon\\com_tab_off.ddj";
    const char* const s_szTabOn      = "interface\\ifcommon\\com_tab_on.ddj";

    // Mastery level limits: European characters twice their level (at most 240), Chinese ones 330.
    const BYTE COUNTRY_CHINESE     = 0;
    const BYTE COUNTRY_EUROPEAN    = 1;
    const int  EUROPEAN_LIMIT_MAX  = 240;
    const int  CHINESE_LIMIT       = 330;

    // The manager rect {x, y, cx, cy} and the tab rect (62 pixels apart, above the window).
    const int  MANAGER_X = 12, MANAGER_Y = 4, MANAGER_CX = 330, MANAGER_CY = 28;
    const int  TAB_STEP = 62, TAB_X = 4, TAB_Y = -23, TAB_CX = 60, TAB_CY = 24;
    const int  WITHDRAWAL_FRAME_CX = 364, WITHDRAWAL_FRAME_CY = 305;

    // The mastery level limit of the local player.
    int MasteryLevelLimit()
    {
        if ( g_pLocalPlayer->GetEffectiveReferenceData()->byCountry == COUNTRY_EUROPEAN )
        {
            int nLimit = (int)((double)g_pLocalPlayer->m_byLevel + (double)g_pLocalPlayer->m_byLevel);
            return nLimit >= EUROPEAN_LIMIT_MAX ? EUROPEAN_LIMIT_MAX : nLimit;
        }
        if ( g_pLocalPlayer->GetEffectiveReferenceData()->byCountry == COUNTRY_CHINESE )
            return CHINESE_LIMIT;
        return 0;
    }

    // The skill window of the main popup (the masteries are read from it, not from the caller).
    CIFSkill* PopupSkillWnd()
    {
        return g_pCGInterface->GetMainPopup()->GetSkillWnd();
    }

    // The skill point text (control 22) and the "mastery levels / limit" text (control 24).
    void ShowSkillPoints(CIFSkill& wnd)
    {
        wchar_t szText[128];
        swprintf_s(szText, 128, L"%d", g_pLocalPlayer->m_dwSkillPoints);
        wnd.m_pSkillPointText->SetText(szText);
        int nLimit = MasteryLevelLimit();
        swprintf_s(szText, 128, L"%d/%d", PopupSkillWnd()->m_skillLists.GetTotalMasteryLevel(), nLimit);
        wnd.m_resource.FindValueByKey(CIFSkill::CONTROL_MASTERY_LEVELS, true)->SetText(szText);
    }

    // The withdrawal item (the record the interface keeps): icon, name, and the count in the inventory
    // ("count / max unit" for the withdrawal type, "count unit" else). Returns the count.
    int ShowWithdrawalItem(CIFSkill& wnd, BYTE byType)
    {
        const SItemRecord* pItem = g_pCGInterface->m_pPendingItemRecord;
        int nCount = g_pCGInterface->GetMainPopup()->GetInventory()->CountItemQuantity(pItem->dwID);
        wnd.m_resource.FindValueByKey(CIFSkill::CONTROL_ITEM_ICON, true)
            ->SetPrimaryTextureName(pItem->strAssocFileIcon, 0, 0);
        wnd.m_resource.FindValueByKey(CIFSkill::CONTROL_ITEM_NAME, true)
            ->SetText(g_TextStringManager.GetText(pItem->strNameStrID)->c_str());
        CIFStatic* pCount = static_cast<CIFStatic*>(wnd.m_resource.FindValueByKey(CIFSkill::CONTROL_ITEM_COUNT, true));
        const wchar_t* pszUnit = g_TextStringManager.GetText(L"UIIT_STT_UNIT")->c_str();
        if ( byType == CIFSkill::SKILLWND_TYPE_WITHDRAWAL )
            pCount->SetTextFormatted(L"%d / %d %s", nCount, pItem->dwMaxContain, pszUnit);
        else
            pCount->SetTextFormatted(L"%d %s", nCount, pszUnit);
        return nCount;
    }
}

// 0x6AABA0
CIFSkill::CIFSkill()   // : CIFWnd() (0x654520), m_skillLists (0x6AA880), the two maps
    : m_byWindowType(SKILLWND_TYPE_MAIN)
    , m_byCategoryCount(0)
    , m_bRefreshPending(0)
    , m_nSelectedCategory(0)
    , m_dwSelectedMastery(0)
    , m_ppCategoryTabs(NULL)
{
    // The control pointers are set by SetWindowType / RebuildMasteryCategories. The original also
    // empties both (new, empty) maps once more.
}

// 0x6AA920 (scalar deleting 0x6AACD0, CTextBoard thunk 0x6AAB10)
CIFSkill::~CIFSkill()
{
    m_selectedMasteries.clear();
    if ( m_ppCategoryTabs )
    {
        free(m_ppCategoryTabs);     // the reference pointer-array allocation uses the CRT heap
        m_ppCategoryTabs = NULL;
    }
    for ( MasteryManagerMap::iterator it = m_masteryManagers.begin(); it != m_masteryManagers.end(); ++it )
        CGWnd::ScheduleWindowDelete(it->second);
    m_masteryManagers.clear();
    // Then the maps, m_skillLists (0x6AA7D0: Clear) and ~CIFWnd (0x653720).
}

// 0x6AB410
CIFSkill* CIFSkill::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFSkill));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFSkill();
}

// 0x6A50D0
void CIFSkill::DestroyObject(CIFSkill* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFSkill();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x6AAB00)
void* CIFSkill::GetClassMetadataAddress()
{
    return &g_CIFSkillRuntimeClass;
}

// slot 1 (0x6AAB20): the dword at record+0x0C (0xEEA748).
INT_PTR CIFSkill::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFSkillRuntimeClass.pParent;
}

// slot 3 (0x6A5100)
void* CIFSkill::GetSharedDispatchMetadata()
{
    return &g_CIFSkillMessageMap;
}

// slot 10 (0x6A6E00)
char CIFSkill::OnCreate(int /*nParam*/)
{
    RECT rcUnused;      // the original reads the window rect and does not use it
    GetRect(&rcUnused);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    return 1;
}

// slot 12 (0x6A5250)
void CIFSkill::UpdateChildrenAndOrder()
{
}

// slot 23 (0x6AA6F0)
int CIFSkill::SetVisible(unsigned char bVisible)
{
    if ( bVisible )
    {
        if ( m_bRefreshPending )
            RefreshSkills();
        m_masteryManagers[m_nSelectedCategory]->SetVisible(1);
        m_bRefreshPending = 0;
    }
    else
    {
        for ( MasteryManagerMap::iterator it = m_masteryManagers.begin(); it != m_masteryManagers.end(); ++it )
            it->second->SetVisible(0);
    }
    return CIFWnd::SetVisible(bVisible);
}

// 0x6A5110
void CIFSkill::UpdateSkillPoints(int nBoardParam)
{
    ShowSkillPoints(*this);
    m_pSkillBoard->OnSkillPointsChanged(nBoardParam);
}

// 0x6A5260
void CIFSkill::UpdateMasterySkills(int nMastery)
{
    if ( m_byWindowType == SKILLWND_TYPE_MAIN )
        m_pSkillBoard->SetMastery(nMastery, CIFSkillBoard::MODE_LEARN);
    else if ( m_byWindowType == SKILLWND_TYPE_WITHDRAWAL || m_byWindowType == SKILLWND_TYPE_CIRCULAR_GROWUP )
        m_pSkillBoard->SetMastery(nMastery, CIFSkillBoard::MODE_WITHDRAW);
}

// 0x6A6BC0
int CIFSkill::UpdateWithdrawalInfo()
{
    if ( m_byWindowType != SKILLWND_TYPE_WITHDRAWAL && m_byWindowType != SKILLWND_TYPE_CIRCULAR_GROWUP
      && !BSAssertDialog(ASSERT_LINE_WITHDRAWAL_TYPE, s_szSourceFile,
                         "m_bySkillWndType == SKILLWND_TYPE_CIRCULAR_GROWUP || m_bySkillWndType == SKILLWND_TYPE_WITHDRAWAL") )
        __debugbreak();
    return ShowWithdrawalItem(*this, m_byWindowType);
}

// 0x6A6E60
void CIFSkill::SetWindowType(BYTE byType)
{
    m_byWindowType = byType;
    if ( byType == SKILLWND_TYPE_MAIN )
    {
        m_resource.CreateControlsFromLayout(LString("MainSkillWnd"), this);
        m_pSkillPointText = m_resource.FindValueByKey(CONTROL_SKILL_POINTS, true);
    }
    else if ( byType == SKILLWND_TYPE_WITHDRAWAL || byType == SKILLWND_TYPE_CIRCULAR_GROWUP )
    {
        m_resource.CreateControlsFromLayout(LString("Withdrawal"), this);
        m_resource.FindValueByKey(CONTROL_WITHDRAWAL_FRAME, true)->SetExtentAlias(WITHDRAWAL_FRAME_CX,
                                                                                  WITHDRAWAL_FRAME_CY);
        m_pSkillPointText = m_resource.FindValueByKey(CONTROL_SKILL_POINTS, true);
        ShowWithdrawalItem(*this, byType);
    }
}

// 0x6A9CE0
void CIFSkill::SelectMasteryCategory(int nCategory)
{
    m_nSelectedCategory = nCategory;
    m_masteryManagers[m_nSelectedCategory]->SetVisible(1);
    m_ppCategoryTabs[m_nSelectedCategory]->SetSelected(1);
    if ( m_selectedMasteries[m_nSelectedCategory] )
        m_masteryManagers[m_nSelectedCategory]->SelectMastery(m_selectedMasteries[m_nSelectedCategory]);
    else
        m_masteryManagers[m_nSelectedCategory]->SelectFirstMastery();
}

// 0x6A9DB0
void CIFSkill::SetSelectedMastery(DWORD dwMasteryId)
{
    m_dwSelectedMastery = dwMasteryId;
    m_selectedMasteries[m_nSelectedCategory] = dwMasteryId;
}

// 0x6A9DE0
void CIFSkill::OnCategoryTabClicked()
{
    const DWORD dwSenderId = (DWORD)CGWnd::GetMessageSenderId();
    int nClicked = 0;
    for ( ; nClicked < m_byCategoryCount; ++nClicked )
    {
        if ( m_ppCategoryTabs[nClicked]->GetWindowId() == dwSenderId )
            break;
    }
    if ( nClicked >= m_byCategoryCount )
        return;

    for ( int nCategory = 0; nCategory < m_byCategoryCount; ++nCategory )
    {
        m_masteryManagers[nCategory]->SetVisible(0);
        m_ppCategoryTabs[nCategory]->SetSelected(0);
    }
    SelectMasteryCategory(nClicked);
}

// 0x6AA3E0
void CIFSkill::RefreshSkills()
{
    if ( g_pLocalPlayer )
    {
        ShowSkillPoints(*this);
        if ( m_byWindowType == SKILLWND_TYPE_WITHDRAWAL || m_byWindowType == SKILLWND_TYPE_CIRCULAR_GROWUP )
            UpdateWithdrawalInfo();

        for ( MasteryManagerMap::iterator it = m_masteryManagers.begin(); it != m_masteryManagers.end(); ++it )
            it->second->ClearMasteryTabs();

        // Every learned mastery gets a tab in the manager of its category (a copy of the list).
        SPlayerSkillLists::EntryMap masteries = PopupSkillWnd()->m_skillLists.masteries;
        for ( SPlayerSkillLists::EntryMap::iterator it = masteries.begin(); it != masteries.end(); ++it )
        {
            SSkillListEntry* pEntry = it->second;
            SMasteryRecord* pMastery = static_cast<CMasteryData*>(pEntry->pRecord)->GetData();
            m_masteryManagers[pMastery->nTabID]->AddMasteryTab(pEntry->dwId);
        }
    }

    if ( m_selectedMasteries[m_nSelectedCategory] )
        m_masteryManagers[m_nSelectedCategory]->SelectMastery(m_selectedMasteries[m_nSelectedCategory]);
    else
        m_masteryManagers[m_nSelectedCategory]->SelectFirstMastery();
}

// 0x6AACF0
void CIFSkill::RebuildMasteryCategories()
{
    m_pSkillBoard = static_cast<CIFSkillBoard*>(m_resource.FindValueByKey(CONTROL_SKILL_BOARD, true));
    LMap<int, LWString>::Type categoryNames;    // category -> its tab name key
    const int nOldCategoryCount = m_byCategoryCount;   // the tabs of m_ppCategoryTabs
    m_byCategoryCount = 0;
    m_selectedMasteries.clear();
    for ( MasteryManagerMap::iterator it = m_masteryManagers.begin(); it != m_masteryManagers.end(); ++it )
    {
        if ( it->second )
            CGWnd::DestroyWnd(it->second);
    }
    m_masteryManagers.clear();

    // One manager per category of the learned masteries (a copy of the list); categories above 0
    // start hidden.
    SPlayerSkillLists::EntryMap masteries = PopupSkillWnd()->m_skillLists.masteries;
    for ( SPlayerSkillLists::EntryMap::iterator it = masteries.begin(); it != masteries.end(); ++it )
    {
        SMasteryRecord* pMastery = static_cast<CMasteryData*>(it->second->pRecord)->GetData();
        const int nCategory = pMastery->nTabID;
        if ( m_selectedMasteries.find(nCategory) != m_selectedMasteries.end() )
            continue;
        RECT rcManager = { MANAGER_X, MANAGER_Y, MANAGER_CX, MANAGER_CY };
        m_selectedMasteries.insert(SelectedMasteryMap::value_type(nCategory, 0));
        CIFSkillMasteryWndManager* pManager = static_cast<CIFSkillMasteryWndManager*>(
            CGWnd::CreateWnd(this, &g_CIFSkillMasteryWndManagerRuntimeClass, &rcManager,
                             nCategory + CONTROL_MASTERY_MANAGER_BASE, 0));
        if ( nCategory > 0 )
            pManager->SetVisible(0);
        m_masteryManagers.insert(MasteryManagerMap::value_type(nCategory, pManager));
        categoryNames.insert(LMap<int, LWString>::Type::value_type(nCategory, pMastery->strTabNameCode));
        ++m_byCategoryCount;
    }

    // The old tabs (by the old count) and their array go.
    if ( m_ppCategoryTabs )
    {
        for ( int i = 0; i < nOldCategoryCount; ++i )
        {
            if ( m_ppCategoryTabs[i] )
                CGWnd::DestroyWnd(m_ppCategoryTabs[i]);
        }
        free(m_ppCategoryTabs);     // the reference pointer-array allocation uses the CRT heap
        m_ppCategoryTabs = NULL;
    }
    // 0x6AB0EC: pointer arrays use the global CRT and retain the reference CRT free path.
    m_ppCategoryTabs = new CIFSelectableArea*[m_byCategoryCount];

    // The category tabs (the categories are 0 .. count-1), category 0 selected.
    for ( int i = 0; i < m_byCategoryCount; ++i )
    {
        RECT rcTab = { TAB_STEP * i + TAB_X, TAB_Y, TAB_CX, TAB_CY };
        RECT rcNoMargins = { 0, 0, 0, 0 };
        CIFSelectableArea* pTab = static_cast<CIFSelectableArea*>(
            CGWnd::CreateWnd(this, &g_CIFSelectableAreaRuntimeClass, &rcTab, i + CONTROL_CATEGORY_TAB_BASE, 0));
        m_ppCategoryTabs[i] = pTab;
        pTab->SetClientMargins(&rcNoMargins);
        pTab->SetFontHandle((int)m_fontContextHandle);
        pTab->SetStateTextures(LString(s_szTabOn), LString(s_szTabOff), LString(""));
        pTab->SetLayoutValue1(1);
        pTab->SetLayoutValue2(1);
        LWString strName = categoryNames.find(i)->second;
        pTab->SetText(g_TextStringManager.GetText(strName)->c_str());
        if ( i == 0 )
        {
            pTab->SetSelected(1);
            m_nSelectedCategory = 0;
        }
        else
        {
            pTab->SetSelected(0);
        }
    }
    RefreshSkills();
}
