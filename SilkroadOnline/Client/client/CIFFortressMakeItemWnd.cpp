#include "CIFFortressMakeItemWnd.h"
#include "CIFFortressMakeItemWndSlot.h"
#include "CIFSelectableArea.h"
#include "CIFScrollManager.h"
#include "CIFGauge.h"
#include "CIFButton.h"
#include "CIFMessageBox.h"
#include "CIFSlotWithHelp.h"
#include "CSOItem.h"
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CCharacterDependentData.h"            // g_charDependentData (guild roles)
#include "CGInterface.h"                        // g_pCGInterface
#include "CIFMainPopup.h"                       // GetInventory
#include "CIFInventory.h"                       // RefreshSlot
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CInterfaceNetSender.h"            // g_InterfaceNetSender
#include "SSiegeItemForgeRecord.h"
#include "Data/CItemData.h"                     // SItemRecord
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new
#include <stdarg.h>
#include <stdio.h>                              // swprintf_s
#include <stdlib.h>                             // free

// --- runtime-class record ---
// 0x00EEBB88 (registered at 0xD70730): "CIFFortressMakeItemWnd", sizeof 0x930, base CIFMainFrame.
SGWndRuntimeClass g_CIFFortressMakeItemWndRuntimeClass("CIFFortressMakeItemWnd",
                                                       CIFFortressMakeItemWnd::CreateObject,
                                                       CIFFortressMakeItemWnd::DestroyObject,
                                                       &g_CIFMainFrameRuntimeClass,
                                                       sizeof(CIFFortressMakeItemWnd), 0);

// 0xDB6438: the CIFFortressMakeItemWnd message map (entries 0xEBD628, filled by a dynamic initializer).
BEGIN_MSGMAP(CIFFortressMakeItemWnd, CIFMainFrame)
    MSGMAP_ENTRY(0x1, 0x0, 300, 300, MSGSIG_V, CIFFortressMakeItemWnd::OnTabClicked)                          // 0x7558C0
    MSGMAP_ENTRY(0x1, 0x0, 301, 301, MSGSIG_V, CIFFortressMakeItemWnd::OnTabClicked)                          // 0x7558C0
    MSGMAP_ENTRY(0x1, 0x0, 302, 302, MSGSIG_V, CIFFortressMakeItemWnd::OnTabClicked)                          // 0x7558C0
    MSGMAP_ENTRY(0x1, 0x0, 215, 215, MSGSIG_V, CIFFortressMakeItemWnd::OnCancelClicked)                       // 0x756340
    MSGMAP_ENTRY(0x1, 0x0, 214, 214, MSGSIG_V, CIFFortressMakeItemWnd::SendCraftRequest)                      // 0x7559D0
    MSGMAP_ENTRY(0x8075, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CIFFortressMakeItemWnd::OnQuantityDialogResult)   // 0x755A20
END_MSGMAP()

// 0x00EEBBA8
CSOItem CIFFortressMakeItemWnd::s_jobItem;

namespace
{
    const char* const s_szLayout        = "resinfo\\iffortressmakeitemwnd.txt";
    const char* const s_szRowPicture    = "interface\\guild\\gil_bar02_deselect.ddj";
    const char* const s_szTabOff        = "interface\\ifcommon\\com_tab_off.ddj";
    const char* const s_szTabOn         = "interface\\ifcommon\\com_tab_on.ddj";
    const DWORD       SLOT_KIND_ITEM    = 0x130;   // the job slot's window kind
    const int         ROW_WIDTH         = 340;
    const int         RECIPE_ROW_HEIGHT = 32;
    const int         EMPTY_ROW_HEIGHT  = 33;
    const RECT        kQuantityBoxRect  = { 0, 0, 286, 160 };
    const BYTE        REQUEST_SMITH     = 16;      // SUIEventInfo::byType of the make request
    const BYTE        REQUEST_TRAINING  = 20;
    // The guild authorities that may use the window (SGuildMember::byAuthority).
    const BYTE        AUTHORITY_MASTER  = 1;
    // A smith in the guild (mode 1) cuts the job's time to 85 %.
    const double      SMITH_TIME_FACTOR = 0.8500000238418579;   // (float)0.85 widened
}

// 0x75A9D0
CIFFortressMakeItemWnd::CIFFortressMakeItemWnd()   // : CIFMainFrame() (0x816F20), m_info (0x565EC0)
    : m_ppTabs(NULL)
    , m_byTabCount(0)
    , m_bySelectedTab(0)
    , m_by7DE(0)
    , m_byMode(0)
    , m_pRecipeList(NULL)
    , m_pGauge(NULL)
    , m_pMakeButton(NULL)
    , m_pCancelButton(NULL)
    , m_pQuantityBox(NULL)
    , m_pItemSlot(NULL)
    , m_qwTotalSeconds(0)
    , m_qwElapsedSeconds(0)
{
    // m_strUnused, the maps and the list start empty. m_pCountText / m_pNameText / m_pTimeText and
    // m_dw804 are left to OnCreate (the original does not clear them).
}

// 0x75A630 (scalar deleting 0x75AB60)
CIFFortressMakeItemWnd::~CIFFortressMakeItemWnd()
{
    ReleaseTabButtons();
    // m_mapRecipes, m_spareSlots, m_mapSlotsByItem, m_mapSlotsById, m_info (0x565C70), m_strUnused and
    // ~CIFMainFrame (0x816F60) - implicit.
}

// 0x75AC70
CIFFortressMakeItemWnd* CIFFortressMakeItemWnd::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFFortressMakeItemWnd));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFFortressMakeItemWnd();
}

// 0x755840
void CIFFortressMakeItemWnd::DestroyObject(CIFFortressMakeItemWnd* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFFortressMakeItemWnd();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x75A7A0)
void* CIFFortressMakeItemWnd::GetClassMetadataAddress()
{
    return &g_CIFFortressMakeItemWndRuntimeClass;
}

// slot 1 (0x75A7C0): the dword at record+0x0C (0xEEBB94).
INT_PTR CIFFortressMakeItemWnd::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFFortressMakeItemWndRuntimeClass.pParent;
}

// slot 3 (0x755860)
void* CIFFortressMakeItemWnd::GetSharedDispatchMetadata()
{
    return &g_CIFFortressMakeItemWndMessageMap;
}

// slot 43 (0x755870)
char CIFFortressMakeItemWnd::CloseWindow()
{
    CIFWnd::CloseWindow();
    g_pCGInterface->ToggleFortressMakeItemWnd(0, 0);
    return 1;
}

// 0x755890
void CIFFortressMakeItemWnd::ReleaseTabButtons()
{
    if ( m_ppTabs )
    {
        free(m_ppTabs);   // allocated with operator new (malloc in this CRT)
        m_ppTabs = NULL;
    }
}

// 0x7558C0
void CIFFortressMakeItemWnd::OnTabClicked()
{
    const int nSenderId = CGWnd::GetMessageSenderId();
    if ( !m_ppTabs )
        return;
    for ( int i = 0; i < m_byTabCount; ++i )
    {
        if ( nSenderId == (int)m_ppTabs[i]->GetWindowId() )
        {
            if ( m_bySelectedTab != i )
                SelectTab((BYTE)i);
            return;
        }
    }
}

// slot 51 (0x755920)
void CIFFortressMakeItemWnd::SelectTab(BYTE byTab)
{
    for ( int i = 0; i < m_byTabCount; ++i )
    {
        if ( i == byTab )
        {
            SetRecipeCategory(byTab);
            m_ppTabs[i]->SetSelected(1);
            m_bySelectedTab = byTab;
        }
        else
        {
            m_ppTabs[i]->SetSelected(0);
        }
    }
}

// 0x755990
bool CIFFortressMakeItemWnd::CloseQuantityDialog()
{
    if ( !m_pQuantityBox )
        return true;
    if ( m_pQuantityBox->GetControlId() == CONTROL_SMITH_BOX )
    {
        CGWnd::ScheduleWindowDelete(m_pQuantityBox);
        m_pQuantityBox = NULL;
        return true;
    }
    return false;
}

// 0x7559D0
void CIFFortressMakeItemWnd::SendCraftRequest()
{
    if ( m_byMode == MODE_SMITH )
    {
        m_info.byType = REQUEST_SMITH;
        g_InterfaceNetSender.SendUIEvent(&m_info);
    }
    else if ( m_byMode == MODE_TRAINING )
    {
        m_info.byType = REQUEST_TRAINING;
        g_InterfaceNetSender.SendUIEvent(&m_info);
    }
}

// 0x755A20
int CIFFortressMakeItemWnd::OnQuantityDialogResult(CIFMessageBox* pBox, int nResult)
{
    if ( (pBox->m_byInputBoxType == CIFMessageBox::INPUTBOX_MAKE_ITEM                // inline 0x63BE20
          || pBox->m_byInputBoxType == CIFMessageBox::INPUTBOX_MAKE_ITEM_CANCEL)
         && nResult == 1 )
    {
        pBox->m_request.dwField00 = m_info.dwField00;                              // inline 0x63C000
        g_InterfaceNetSender.SendUIEvent(&pBox->m_request);
    }
    return 0;
}

// 0x755A70
void CIFFortressMakeItemWnd::ShowJobItemInInventory(WORD wCount)
{
    CIFInventory* pInventory = g_pCGInterface->GetMainPopup()->GetInventory();
    const DWORD dwKeptCount = s_jobItem.GetOverlapCount();
    s_jobItem.m_bValid = 1;
    s_jobItem.SetRefItemId(s_jobItem.GetRefObjData()->dwID);
    s_jobItem.SetQuantity(wCount);
    pInventory->RefreshSlot(-1, &s_jobItem);
    s_jobItem.SetQuantity(dwKeptCount);
}

// 0x756220
char CIFFortressMakeItemWnd::ShowQuantityDialog(int nBoxType)
{
    if ( m_pQuantityBox && !CloseQuantityDialog() )
        return 0;

    // (Both kinds of box get the control id 400.)
    m_pQuantityBox = static_cast<CIFMessageBox*>(
        CGWnd::CreateWnd(this, &g_CIFMessageBoxRuntimeClass, &kQuantityBoxRect, CONTROL_SMITH_BOX, 0));
    if ( nBoxType == CONTROL_SMITH_BOX )
    {
        m_pQuantityBox->SetParam("type", CONTROL_SMITH_BOX);
        m_pQuantityBox->SetParam("count", m_info.wFieldA8);
    }
    else if ( nBoxType == CONTROL_TRAINING_BOX )
    {
        m_pQuantityBox->SetParam("type", CONTROL_TRAINING_BOX);
        m_pQuantityBox->SetParam("count", m_info.wFieldA8);
    }
    m_pQuantityBox->SwitchBoxType(CIFMessageBox::LAYOUT_MAKE_ITEM_CANCEL);
    m_pQuantityBox->m_dwItemRefId = s_jobItem.GetRefObjData()->dwID;
    m_pQuantityBox->SetInputBoxLayout(CIFMessageBox::INPUTBOX_MAKE_ITEM_CANCEL);
    m_pQuantityBox->SetVisible(1);
    m_pQuantityBox->SetNotifyTarget(this);
    g_pCGInterface->CenterWndOnScreen(m_pQuantityBox, 0);
    return 0;
}

// 0x756340
void CIFFortressMakeItemWnd::OnCancelClicked()
{
    if ( m_byMode == MODE_SMITH )
        ShowQuantityDialog(CONTROL_SMITH_BOX);
    else if ( m_byMode == MODE_TRAINING )
        ShowQuantityDialog(CONTROL_TRAINING_BOX);
}

// 0x758F70
void CIFFortressMakeItemWnd::TrimRecipeSlots()
{
    if ( m_pRecipeList->m_nItemCount <= VISIBLE_RECIPE_ROWS )   // inline 0x812520
        return;
    if ( (int)m_mapSlotsByItem.size() > VISIBLE_RECIPE_ROWS )
        return;

    const int nDrop = (int)m_spareSlots.size() + (int)m_mapSlotsByItem.size() - VISIBLE_RECIPE_ROWS;
    for ( int i = 0; i < nDrop; ++i )
    {
        CIFFortressMakeItemWndSlot* pSlot = m_spareSlots.front();
        LMap<int, CIFFortressMakeItemWndSlot*>::Type::iterator it =
            m_mapSlotsById.find(pSlot->GetControlId() - RECIPE_SLOT_ID_BASE);
        m_pRecipeList->RemoveItem(pSlot);
        CGWnd::ScheduleWindowDelete(pSlot);
        m_mapSlotsById.erase(it);
        m_spareSlots.pop_front();
    }
}

// 0x759060
int CIFFortressMakeItemWnd::FindUnusedSlotId()
{
    int nPrevious = 0;
    bool bAny = false;
    for ( LMap<int, CIFFortressMakeItemWndSlot*>::Type::iterator it = m_mapSlotsById.begin();
          it != m_mapSlotsById.end(); ++it )
    {
        if ( (unsigned int)(it->first - nPrevious) > 1 )
            return nPrevious + 1;
        nPrevious = it->first;
        bAny = true;
    }
    return bAny ? nPrevious + 1 : 0;
}

// 0x7590E0
void CIFFortressMakeItemWnd::SetRecipeButtonsEnabled(bool bEnabled)
{
    for ( LMap<DWORD, CIFFortressMakeItemWndSlot*>::Type::iterator it = m_mapSlotsByItem.begin();
          it != m_mapSlotsByItem.end(); ++it )
        it->second->SetMakeButtonEnabled(bEnabled);
}

// 0x759150
char CIFFortressMakeItemWnd::UpdateActionAvailability(bool bMakeEnabled, bool bCancelEnabled,
                                                      bool bRecipesEnabled)
{
    const LWString strName = g_pLocalPlayer->GetCharName();
    bool bAllowed = false;
    if ( m_byMode == MODE_SMITH )
        bAllowed = g_charDependentData.IsGuildMemberWithRole1(strName)
                   || g_charDependentData.IsGuildMemberWithRole8(strName);
    else if ( m_byMode == MODE_TRAINING )
        bAllowed = g_charDependentData.IsGuildMemberWithRole1(strName)
                   || g_charDependentData.IsGuildMemberWithRole16(strName);

    if ( bAllowed )
    {
        SetRecipeButtonsEnabled(bRecipesEnabled);
        m_pMakeButton->SetEnabled(bMakeEnabled);
        m_pCancelButton->SetEnabled(bCancelEnabled);
        return 1;
    }
    SetRecipeButtonsEnabled(false);
    m_pMakeButton->SetEnabled(false);
    m_pCancelButton->SetEnabled(false);
    return 0;
}

// slot 52 (0x7593D0)
void CIFFortressMakeItemWnd::AddRecipeSlot(DWORD dwRefItemId)
{
    const int nSlotId = FindUnusedSlotId();
    const RECT rc = { 0, 0, ROW_WIDTH, RECIPE_ROW_HEIGHT };
    CIFFortressMakeItemWndSlot* pSlot = static_cast<CIFFortressMakeItemWndSlot*>(
        CGWnd::CreateWnd(m_pRecipeList, &g_CIFFortressMakeItemWndSlotRuntimeClass, &rc,
                         dwRefItemId + RECIPE_SLOT_ID_BASE, 0));
    pSlot->SetPrimaryTextureName(LString(s_szRowPicture), 0, 0);
    if ( (int)m_mapSlotsByItem.size() >= VISIBLE_RECIPE_ROWS )
        m_pRecipeList->InsertItem(pSlot, 1, 0);
    else
        m_pRecipeList->InsertItem(pSlot, 4, (int)m_mapSlotsByItem.size());
    pSlot->SetItem(dwRefItemId);
    m_mapSlotsById.insert(std::make_pair(nSlotId, pSlot));
    m_mapSlotsByItem.insert(std::make_pair(dwRefItemId, pSlot));
    TrimRecipeSlots();
}

// 0x7594D0
void CIFFortressMakeItemWnd::FillEmptyRecipeSlots()
{
    const int nRows = m_pRecipeList->m_nItemCount;   // inline 0x812520
    if ( nRows >= VISIBLE_RECIPE_ROWS )
        return;
    for ( int i = VISIBLE_RECIPE_ROWS - nRows; i != 0; --i )
    {
        // The empty rows are filed in m_mapSlotsById, so each gets an id of its own (the original does
        // not file them, and they all share one control id).
        const int nSlotId = FindUnusedSlotId();
        const RECT rc = { 0, 0, ROW_WIDTH, EMPTY_ROW_HEIGHT };
        CIFFortressMakeItemWndSlot* pSlot = static_cast<CIFFortressMakeItemWndSlot*>(
            CGWnd::CreateWnd(m_pRecipeList, &g_CIFFortressMakeItemWndSlotRuntimeClass, &rc,
                             nSlotId + RECIPE_SLOT_ID_BASE, 0));
        pSlot->SetPrimaryTextureName(LString(s_szRowPicture), 0, 0);
        m_pRecipeList->InsertItem(pSlot, 1, 0);
        m_mapSlotsById.insert(std::make_pair(nSlotId, pSlot));
    }
}

// 0x759590
char CIFFortressMakeItemWnd::ClearCraftingInfo()
{
    m_pMakeButton->SetVisible(0);
    m_pCancelButton->SetVisible(0);
    m_pItemSlot->SetPrimaryTextureName(LString(""), 0, 0);
    m_pItemSlot->SetSlotObject(NULL);
    m_pCountText->SetText(L"");
    m_pNameText->SetText(L"");
    m_pTimeText->SetText(L"");
    m_pGauge->m_fTarget  = 0.0f;
    m_pGauge->m_fCurrent = 0.0f;
    m_qwTotalSeconds   = 0;
    m_qwElapsedSeconds = 0;
    KillTimer(TIMER_PROGRESS);
    return UpdateActionAvailability(false, false, true);
}

// 0x759680
char CIFFortressMakeItemWnd::RefreshCraftingInfo(char nState)
{
    if ( !nState )
        return ClearCraftingInfo();

    // The job's item in the slot.
    SItemRecord* pRecord = g_GlobalDataManager.GetItemData(m_info.dwFieldA4);
    s_jobItem.SetRefItemId(m_info.dwFieldA4);
    s_jobItem.AddObjectFlags(CSObject::OBJECT_FLAG_ITEM);
    s_jobItem.ApplyAllStatRolls(pRecord->wTypeBits);
    s_jobItem.SetDurability(s_jobItem.GetStats()->nDurability);
    m_pItemSlot->SetSlotObject(&s_jobItem);
    m_pItemSlot->SetPrimaryTextureName(pRecord->strAssocFileIcon, 0, 0);
    m_pItemSlot->SetSlotKind(SLOT_KIND_ITEM);
    m_pItemSlot->SetFlag64(0);
    m_pCountText->SetText(FormatToStaticWString(L"%d", m_info.wFieldA8));
    m_pNameText->SetText(g_TextStringManager.GetText(pRecord->strNameStrID)->c_str());

    // The job's time: the forge minutes of the item times the count.
    SSiegeItemForgeRecord* pForge = g_GlobalDataManager.FindSiegeItemForge((BYTE)m_info.dwSenderId);
    m_qwTotalSeconds = (DWORD)(60 * pForge->FindEntry(m_info.dwFieldA4)->dwMakeMinutes * m_info.wFieldA8);
    if ( m_byMode == MODE_SMITH )
    {
        if ( g_charDependentData.FindGuildMemberWithRole8() )
            m_qwTotalSeconds = (DWORD)(__int64)((double)(__int64)m_qwTotalSeconds * SMITH_TIME_FACTOR);
    }
    else if ( m_byMode == MODE_TRAINING )
    {
        if ( g_charDependentData.FindGuildMemberWithRole16() )
            m_qwTotalSeconds = (DWORD)(__int64)((double)(__int64)m_qwTotalSeconds * SMITH_TIME_FACTOR);
    }
    m_qwElapsedSeconds = m_qwTotalSeconds - m_info.nValueB0;

    if ( nState == 1 )
    {
        // Ready: a full gauge, the make button.
        m_pGauge->m_fTarget  = 1.0f;
        m_pGauge->m_fCurrent = 1.0f;
        m_pMakeButton->SetVisible(1);
        m_pCancelButton->SetVisible(0);
        return UpdateActionAvailability(true, false, false);
    }
    if ( nState == 2 )
    {
        // In progress: the gauge follows the elapsed time, the timer runs, the cancel button.
        const float fRatio = (float)((double)(__int64)m_qwElapsedSeconds / (double)(__int64)m_qwTotalSeconds);
        m_pGauge->m_fTarget  = fRatio;
        m_pGauge->m_fCurrent = fRatio;
        if ( (__int64)m_qwElapsedSeconds >= (__int64)m_qwTotalSeconds )
        {
            m_pGauge->m_fTarget  = 0.0f;
            m_pGauge->m_fCurrent = 0.0f;
        }
        AddTimer(TIMER_PROGRESS, 1000);
        m_pMakeButton->SetVisible(0);
        m_pCancelButton->SetVisible(1);
        return UpdateActionAvailability(false, true, false);
    }
    return nState;
}

// slot 5 (0x7599E0)
void CIFFortressMakeItemWnd::OnTimer(DWORD dwTimerId)
{
    if ( dwTimerId != TIMER_PROGRESS )
        return;

    ++m_qwElapsedSeconds;
    if ( m_qwTotalSeconds <= m_qwElapsedSeconds )
    {
        // Done: ready to collect, the timer stops.
        m_qwTotalSeconds   = 0;
        m_qwElapsedSeconds = 0;
        m_pGauge->m_fTarget  = 1.0f;
        m_pGauge->m_fCurrent = 1.0f;
        RefreshCraftingInfo(1);
        m_pTimeText->SetText(L"");
        KillTimer(TIMER_PROGRESS);
        return;
    }

    const float fRatio = (float)((double)m_qwElapsedSeconds / (double)m_qwTotalSeconds);
    m_pGauge->m_fTarget  = fRatio;
    m_pGauge->m_fCurrent = fRatio;

    // The time left, in the largest unit that is not zero (the low dword of the seconds).
    const unsigned __int64 qwLeft = m_qwTotalSeconds - m_qwElapsedSeconds;
    const unsigned int nMinutes = (unsigned int)qwLeft / 60;
    const unsigned int nHours   = nMinutes / 60;
    const unsigned int nDays    = nHours / 24;
    wchar_t szBuffer[256];
    if ( nDays )
    {
        swprintf_s(szBuffer, 256, L"%s : %d%s %d%s %d%s ",
                   g_TextStringManager.GetText(L"UIIT_STT_REMAIN_TIME")->c_str(), nDays,
                   g_TextStringManager.GetText(L"PARAM_DAY")->c_str(), nHours % 24,
                   g_TextStringManager.GetText(L"UIIT_STT_HOUR")->c_str(), nMinutes - 60 * nHours,
                   g_TextStringManager.GetText(L"UIIT_STT_MINUTE")->c_str());
    }
    else if ( nHours )
    {
        swprintf_s(szBuffer, 256, L"%s : %d%s %d%s ",
                   g_TextStringManager.GetText(L"UIIT_STT_REMAIN_TIME")->c_str(), nHours,
                   g_TextStringManager.GetText(L"UIIT_STT_HOUR")->c_str(), nMinutes - 60 * nHours,
                   g_TextStringManager.GetText(L"UIIT_STT_MINUTE")->c_str());
    }
    else if ( nMinutes )
    {
        swprintf_s(szBuffer, 256, L"%s : %d %s",
                   g_TextStringManager.GetText(L"UIIT_STT_REMAIN_TIME")->c_str(), nMinutes + 1,
                   g_TextStringManager.GetText(L"UIIT_STT_MINUTE")->c_str());
    }
    else
    {
        swprintf_s(szBuffer, 256, L"%s : %I64d %s",
                   g_TextStringManager.GetText(L"UIIT_STT_REMAIN_TIME")->c_str(), qwLeft,
                   g_TextStringManager.GetText(L"PARAM_SECOND")->c_str());
    }
    m_pTimeText->SetText(LWString(szBuffer).c_str());
}

// slot 10 (0x75A010)
char CIFFortressMakeItemWnd::OnCreate(int nParam)
{
    CIFMainFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);

    // The gauge's scale labels "0%" .. "100%".
    for ( int i = 0, nPercent = 0; nPercent < 125; ++i, nPercent += 25 )
    {
        wchar_t szLabel[128];
        swprintf_s(szLabel, 128, L"%d%%", nPercent);
        m_resource.FindValueByKey(CONTROL_GAUGE_LABEL_0 + i, true)->SetText(szLabel);
    }

    m_pGauge = static_cast<CIFGauge*>(m_resource.FindValueByKey(CONTROL_GAUGE, true));
    if ( m_pGauge )
    {
        m_pGauge->m_fCurrent   = 0.0f;
        m_pGauge->m_fBase      = 0.0f;
        m_pGauge->m_fEaseSpeed = 0.0099999998f;
        m_pGauge->m_fTarget    = 0.0f;
        m_pGauge->m_fCurrent   = 0.0f;
    }
    m_pCountText    = m_resource.FindValueByKey(CONTROL_ITEM_COUNT, true);
    m_pNameText     = m_resource.FindValueByKey(CONTROL_ITEM_NAME, true);
    m_pTimeText     = m_resource.FindValueByKey(CONTROL_TIME_LEFT, true);
    m_pMakeButton   = static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_MAKE, true));
    m_pCancelButton = static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_CANCEL, true));
    m_pRecipeList   = static_cast<CIFScrollManager*>(m_resource.FindValueByKey(CONTROL_RECIPE_LIST, true));
    if ( m_pRecipeList )
    {
        m_pRecipeList->SetKeepItemVisibility(1);
        m_pRecipeList->SetRowHeight(RECIPE_ROW_HEIGHT);
        m_pRecipeList->SetVisibleItemCount(VISIBLE_RECIPE_ROWS);
        m_pRecipeList->SetTopOffset(0);
        m_pRecipeList->ConfigureMargins(0, 0);
    }
    m_pItemSlot = static_cast<CIFSlotWithHelp*>(m_resource.FindValueByKey(CONTROL_ITEM_SLOT, true));
    FillEmptyRecipeSlots();
    ClearCraftingInfo();
    return 1;
}

// slot 53 (0x75A220)
void CIFFortressMakeItemWnd::SetRecipeCategory(BYTE byCategory)
{
    LMap<BYTE, LVector<DWORD>::Type>::Type::iterator it = m_mapRecipes.find(byCategory);
    if ( it == m_mapRecipes.end() )
        return;

    m_pRecipeList->ClearItemList();
    m_mapSlotsById.clear();
    m_mapSlotsByItem.clear();
    m_spareSlots.clear();
    const LVector<DWORD>::Type ids = it->second;
    for ( unsigned int i = 0; i < ids.size(); ++i )
        AddRecipeSlot(ids[i]);
    FillEmptyRecipeSlots();
}

// 0x75AB80
void CIFFortressMakeItemWnd::OnCraftingResponse(const SUIEventInfo* pInfo)
{
    m_info = *pInfo;   // operator= 0x644790
    if ( m_info.byFieldA0 )
        SetRecipeButtonsEnabled(false);
}

// slot 50 (0x75AFC0)
char CIFFortressMakeItemWnd::AddRecipeToCategory(BYTE byCategory, DWORD dwRefItemId)
{
    if ( !dwRefItemId )
        return 0;
    LMap<BYTE, LVector<DWORD>::Type>::Type::iterator it = m_mapRecipes.find(byCategory);
    if ( it == m_mapRecipes.end() )
        return 0;
    // (The original copies the list, appends and assigns it back through operator[].)
    it->second.push_back(dwRefItemId);
    return 1;
}

// 0x759E10
void CIFFortressMakeItemWnd::SubtractCount(WORD wCount)
{
    m_info.wFieldA8 -= wCount;
    RefreshCraftingInfo(1);
}

// 0x75B330 (cdecl: this and the captions on the stack)
void CIFFortressMakeItemWnd::CreateTabButtons(BYTE byCount, ...)
{
    ReleaseTabButtons();
    m_byTabCount = byCount;
    m_ppTabs = static_cast<CIFSelectableArea**>(::operator new(sizeof(CIFSelectableArea*) * byCount));

    va_list args;
    va_start(args, byCount);
    for ( int i = 0; i < byCount; ++i )
    {
        const RECT rc      = { 75 * i + 25, 55, 72, 24 };
        const RECT margins = { 6, 5, 6, 0 };
        CIFSelectableArea* pTab = static_cast<CIFSelectableArea*>(
            CGWnd::CreateWnd(this, &g_CIFSelectableAreaRuntimeClass, &rc, CONTROL_TAB_FIRST + i, 0));
        m_ppTabs[i] = pTab;
        pTab->SetClientMargins(&margins);
        pTab->SetFontOption(0);
        pTab->SetStateTextures(LString(s_szTabOn), LString(s_szTabOff), LString(""));
        pTab->SetLayoutValue1(1);
        pTab->SetLayoutValue2(1);
        pTab->SetShadow(1);
        pTab->SetVisible(0);
        const wchar_t* pszCaption = va_arg(args, const wchar_t*);
        if ( pszCaption )
            pTab->SetText(pszCaption);
        pTab->SetSelected(0);
        m_mapRecipes[(BYTE)i] = LVector<DWORD>::Type();
    }
    va_end(args);
    SelectTab(0);
}

// 0x75B5B0
void CIFFortressMakeItemWnd::SetModeAndFillTabs(BYTE byMode)
{
    m_byMode = byMode;
    SSiegeItemForgeRecord* pForge = g_GlobalDataManager.FindSiegeItemForge(g_pLocalPlayer->QuerySiegeFortress());
    pForge->SortItemIdsByLevel();
    const LWString strName = g_pLocalPlayer->GetCharName();   // (unused)

    const LVector<DWORD>::Type* pItemIds;
    if ( m_byMode == MODE_SMITH )
    {
        SetText(g_TextStringManager.GetText(L"SN_FORTRESS_SMITH_PRODUCT")->c_str());
        const wchar_t* pszEtc    = g_TextStringManager.GetText(L"UIIT_STT_CAS_CUSTOMER_CENTER_ETC")->c_str();
        const wchar_t* pszTrap   = g_TextStringManager.GetText(L"UIIT_STT_FORT_ETC_TRAP")->c_str();
        const wchar_t* pszWeapon = g_TextStringManager.GetText(L"UIIT_STT_FORT_ETC_SIEGEWEAPON")->c_str();
        CreateTabButtons(1, pszWeapon, pszTrap, pszEtc);
        pItemIds = &pForge->vecItemIds;                 // inline 0x750880
    }
    else if ( m_byMode == MODE_TRAINING )
    {
        SetText(g_TextStringManager.GetText(L"UIIT_STT_FORT_ETC_TRAINING")->c_str());
        const wchar_t* pszWar     = g_TextStringManager.GetText(L"UIIT_STT_FORT_ETC_FORTRESSWAR")->c_str();
        const wchar_t* pszCart    = g_TextStringManager.GetText(L"SN_TAB_CART")->c_str();
        const wchar_t* pszVehicle = g_TextStringManager.GetText(L"SN_TAB_VEHICLE")->c_str();
        CreateTabButtons(1, pszVehicle, pszCart, pszWar);
        pItemIds = &pForge->vecTypeId3332Ids;           // inline 0x750890
    }
    else
    {
        return;
    }

    for ( unsigned int i = 0; i < pItemIds->size(); ++i )
        AddRecipeToCategory(0, (*pItemIds)[i]);
    SelectTab(0);
    // (The original reads both states from the cancel button.)
    UpdateActionAvailability(m_pMakeButton->IsEnabled(), m_pCancelButton->IsEnabled(), true);
}
