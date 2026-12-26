#include "CIFAlchemyProcess.h"
#include "CIFSlotWithHelp.h"
#include "CIFDecoratedStatic.h"
#include "CIFEdit.h"
#include "CIFButton.h"
#include "CIFInventory.h"
#include "CIFMainPopup.h"
#include "CGInterface.h"                        // g_pCGInterface
#include "CGEffSoundBody.h"                     // g_pSoundBody
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CSOItem.h"
#include "TypeID.h"
#include "Data/CItemData.h"                     // SItemRecord
#include "CInterfaceNetSender.h"            // g_InterfaceNetSender
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <stdlib.h>                             // _wtol, free
#include <new>                                  // placement new, operator new

// --- runtime-class record ---
// 0x00EEB630 (registered at 0xD6F7F0): "CIFAlchemyProcess", sizeof 0x444, base CIFWnd.
SGWndRuntimeClass g_CIFAlchemyProcessRuntimeClass("CIFAlchemyProcess", CIFAlchemyProcess::CreateObject,
                                                  CIFAlchemyProcess::DestroyObject, &g_CIFWndRuntimeClass,
                                                  sizeof(CIFAlchemyProcess), 0);

// 0xDB2AE4: the CIFAlchemyProcess message map, walked by the dispatcher.
BEGIN_MSGMAP(CIFAlchemyProcess, CIFWnd)
    MSGMAP_ENTRY(0x101, 0x0, 0, 0, MSGSIG_I_WPARAM_LOWORD_LPARAM, CIFAlchemyProcess::OnKeyTabEnter)   // 0x723C70
    MSGMAP_ENTRY(0x1, 0x0, 31, 31, MSGSIG_V, CIFAlchemyProcess::OnProcessAllClicked)                  // 0x724750
    MSGMAP_ENTRY(0x1, 0x0, 30, 30, MSGSIG_V, CIFAlchemyProcess::OnStartClicked)                       // 0x7250B0
    MSGMAP_ENTRY(0x1, 0x0, 32, 32, MSGSIG_V, CIFAlchemyProcess::OnPrevPage)                           // 0x723EA0
    MSGMAP_ENTRY(0x1, 0x0, 33, 33, MSGSIG_V, CIFAlchemyProcess::OnNextPage)                           // 0x723ED0
    MSGMAP_ENTRY(0x1, 0x0, 35, 35, MSGSIG_V, CIFAlchemyProcess::OnStopClicked)                        // 0x726650
END_MSGMAP()

namespace
{
    const char* const s_szLayout        = "resinfo\\ifalchemyprocess.txt";
    const char* const s_szSlotClosed    = "interface\\alchemy\\alcm_slot_closed.ddj";
    const char* const s_szEffectPrepare = "interface\\alchemy\\alcm_effect_prepare.ddj";
    const char* const s_szEffectSuccess = "interface\\alchemy\\alcm_effect_success.ddj";
    const wchar_t     kRondo01[]        = L"ITEM_ETC_ARCHEMY_RONDO_01";
    const wchar_t     kRondo02[]        = L"ITEM_ETC_ARCHEMY_RONDO_02";

    const DWORD SLOT_KIND_ALCHEMY       = 110;  // CIFSlotWithHelp::SetSlotKind of the nine slots
    const DWORD SLOT_KIND_INVENTORY     = 70;   // a slot of the inventory window
    const DWORD SLOT_KIND_44            = 44;   // given back emptied
    const DWORD EDIT_STYLE_READONLY     = 0x80;
    const DWORD EDIT_STYLE_NUMBER       = 1;
    const UINT  QUANTITY_MAX_LENGTH     = 6;
    const int   SYSMSG_ALCHEMY          = 23;   // CGInterface::ShowSystemMessage type
    const DWORD kSystemMessageColor     = 0xFFDBC99B;
    const int   TEXT_NOT_A_MATERIAL     = 0x5811;   // the dropped item is no material of the recipe
    const int   TEXT_NOT_DISSOLVABLE    = 0x5813;   // the equipment piece cannot be dissolved
    const BYTE  REQUEST_START           = 2;    // the mode byte of the process requests
    const BYTE  REQUEST_CANCEL          = 1;
    const DWORD START_DELAY_MS          = 2000;
    const DWORD REFRESH_MS              = 200;
    const DWORD EDIT_POLL_MS            = 300;

    // The gold cost per equipment tier of the dissolve check (index 1 .. 12).
    const int kTierCost[13] = { 0, 18750, 34950, 53700, 72340, 91150, 114280, 137690, 164830, 193830,
                                225240, 258180, 294706 };

    CIFInventory* Inventory()
    {
        return g_pCGInterface->GetMainPopup()->GetInventory();
    }

    // The inventory item of the inventory slot a pane slot shows.
    CSOItem* ShownInventoryItem(CIFSlotWithHelp* pSlot)
    {
        return Inventory()->GetItemAt(pSlot->GetSourceSlot());
    }

    void ShowText(const wchar_t* pszKey)
    {
        g_pCGInterface->ShowSystemMessageByType(0, g_TextStringManager.GetText(pszKey)->c_str());
    }

    bool CodeNameIs(const SItemRecord* pRecord, const wchar_t* pszCodeName)
    {
        return pRecord->strCodeName == pszCodeName;
    }
}

// 0x7267F0
CIFAlchemyProcess::CIFAlchemyProcess()   // : CIFWnd() (0x654520), m_mapMaterials (0x724810 head)
    : m_nMode(MODE_NONE)
    , m_dwRemaining(0)
    , m_dwMaxCount(0)
    , m_dwRequested(0)
    , m_bProcessing(0)
    , m_bRequestPending(0)
    , m_ppSlots(NULL)
{
    // The slots, the slot table and the controls are set by OnCreate, as in the original.
}

// 0x726720 (scalar deleting 0x7268A0)
CIFAlchemyProcess::~CIFAlchemyProcess()
{
    // The material objects and the slot table are freed (the slot windows are children of the pane).
    // ~CIFWnd (0x653720) - implicit.
    ClearItemCache();
    ::operator delete(m_ppSlots);
    m_ppSlots = NULL;
}

// 0x7268C0
CIFAlchemyProcess* CIFAlchemyProcess::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFAlchemyProcess));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFAlchemyProcess();
}

// 0x723850
void CIFAlchemyProcess::DestroyObject(CIFAlchemyProcess* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFAlchemyProcess();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7267C0)
void* CIFAlchemyProcess::GetClassMetadataAddress()
{
    return &g_CIFAlchemyProcessRuntimeClass;
}

// slot 1 (0x7267E0): the dword at record+0x0C (0xEEB63C).
INT_PTR CIFAlchemyProcess::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFAlchemyProcessRuntimeClass.pParent;
}

// slot 3 (0x723870)
void* CIFAlchemyProcess::GetSharedDispatchMetadata()
{
    return &g_CIFAlchemyProcessMessageMap;
}

// 0x723880
void CIFAlchemyProcess::UpdatePageText(int /*nUnused*/)
{
    if ( !m_dwMaxCount )
        m_dwRequested = 0;
    wchar_t szText[64];
    swprintf_s(szText, 63, L"%d/%d", m_dwRequested, m_dwMaxCount);
    m_resource.FindValueByKey(CONTROL_QUANTITY, true)->SetText(szText);
}

// 0x723910
void CIFAlchemyProcess::UpdateProcessableCount()
{
    CSOItem* pRondo = ShownInventoryItem(m_ppSlots[0]);
    if ( !pRondo )
    {
        m_dwMaxCount = 0;
        return;
    }
    m_dwRemaining = pRondo->GetOverlapCount();
    m_dwMaxCount = 0;
    int nEntry = 0;
    while ( m_aSlots[nEntry].dwSlot == SAlchemyProcessSlot::NO_SLOT )
    {
        if ( ++nEntry >= SLOT_COUNT )
        {
            // Nothing in the pane: the refresh stops.
            KillTimer(TIMER_REFRESH);
            UpdatePageText(0);
            break;
        }
    }
    if ( m_nMode == MODE_DISSOLVE )
    {
        // Each material takes (price / 1000 + 1) tablets a piece; as many pieces as the tablets pay.
        for ( int i = 1; i < SLOT_COUNT; ++i )
        {
            if ( m_ppSlots[i]->HasNoIcon() )
                continue;
            CSOItem* pMaterial = ShownInventoryItem(m_ppSlots[i]);
            if ( !pMaterial )
                continue;
            SItemRecord* pRecord = pMaterial->GetRefObjData();
            SAlchemyProcessSlot& entry = m_aSlots[i];
            if ( entry.dwSlot == SAlchemyProcessSlot::NO_SLOT )
                continue;
            entry.dwPerOp = (DWORD)(pRecord->qwPrice / 1000 + 1);
            DWORD dwPieces = pMaterial->GetOverlapCount();
            entry.dwStack = dwPieces;
            if ( m_dwRemaining < dwPieces * entry.dwPerOp )
                dwPieces = m_dwRemaining / entry.dwPerOp;
            entry.dwUsed = dwPieces;
            m_dwRemaining -= entry.dwPerOp * entry.dwUsed;
            m_dwMaxCount += entry.dwUsed;
        }
        if ( m_dwRequested > m_dwMaxCount )
            m_dwRequested = m_dwMaxCount;
    }
    else if ( m_nMode == MODE_EQUIPMENT )
    {
        // One piece when the Rondo 02 stack pays (price / 20000 + 1).
        CSOItem* pPiece = ShownInventoryItem(m_ppSlots[1]);
        if ( pPiece )
        {
            const int nCost = (int)(pPiece->GetRefObjData()->qwPrice / 20000 + 1);
            if ( nCost <= (int)pRondo->GetOverlapCount() )
                m_dwMaxCount = 1;
        }
    }
    else if ( m_nMode == MODE_MANUFACTURE )
    {
        // One operation when all four materials are in and each makes at least one.
        m_byMinMaterialOps = 0xFF;
        int nSlot = 1;
        for ( ;; )
        {
            if ( m_ppSlots[nSlot]->HasNoIcon() )
            {
                m_dwMaxCount = 0;
                break;
            }
            const BYTE byOps = m_abyMaterialOps[nSlot - 1];
            if ( byOps <= m_byMinMaterialOps )
            {
                m_byMinMaterialOps = byOps;
                if ( !byOps )
                {
                    m_dwMaxCount = 0;
                    break;
                }
                m_dwMaxCount = 1;
            }
            if ( ++nSlot > MATERIAL_SLOT_COUNT )
                break;
        }
        CSOItem* pRecipe = ShownInventoryItem(m_ppSlots[0]);
        if ( m_dwMaxCount && pRecipe->GetOverlapCount() < m_dwMaxCount )
            m_dwMaxCount = pRecipe->GetOverlapCount();
    }
}

// 0x723BB0
void CIFAlchemyProcess::SetQuantityControlsVisible(BYTE bShow)
{
    CIFWnd* pStart = m_resource.FindValueByKey(CONTROL_START, true);
    if ( bShow )
    {
        pStart->SetVisible(0);
        m_resource.FindValueByKey(CONTROL_BUTTON_30, true)->SetVisible(1);
        m_resource.FindValueByKey(CONTROL_BUTTON_31, true)->SetVisible(1);
        static_cast<CIFEdit*>(m_resource.FindValueByKey(CONTROL_QUANTITY, true))->RemoveEditStyle(EDIT_STYLE_READONLY);
    }
    else
    {
        pStart->SetVisible(1);
        m_resource.FindValueByKey(CONTROL_BUTTON_30, true)->SetVisible(0);
        m_resource.FindValueByKey(CONTROL_BUTTON_31, true)->SetVisible(0);
        static_cast<CIFEdit*>(m_resource.FindValueByKey(CONTROL_QUANTITY, true))->AddEditStyle(EDIT_STYLE_READONLY);
    }
}

// 0x723C70
char CIFAlchemyProcess::OnKeyTabEnter(int nKey, int /*nArg2*/, int /*nArg3*/)
{
    if ( nKey == VK_TAB )
    {
        if ( !m_resource.FindValueByKey(CONTROL_QUANTITY, true)->IsFocus() )
        {
            m_resource.FindValueByKey(CONTROL_QUANTITY, true)->SetText(L"");
            m_resource.FindValueByKey(CONTROL_QUANTITY, true)->SetFocusWindow();
        }
    }
    else
    {
        if ( nKey != VK_RETURN )
            return 0;
        if ( m_resource.FindValueByKey(CONTROL_QUANTITY, true)->IsFocus() )
            m_resource.FindValueByKey(CONTROL_BUTTON_30, true)->SetFocusWindow();
    }
    return 1;
}

// 0x723EA0
void CIFAlchemyProcess::OnPrevPage()
{
    if ( m_bProcessing )
        return;
    if ( m_dwRequested )
        --m_dwRequested;
    UpdatePageText(0);
}

// 0x723ED0
void CIFAlchemyProcess::OnNextPage()
{
    if ( m_bProcessing )
        return;
    if ( ++m_dwRequested > m_dwMaxCount )
        m_dwRequested = m_dwMaxCount;
    UpdatePageText(0);
}

// 0x724080
bool CIFAlchemyProcess::CheckInventorySpace()
{
    if ( m_nMode != MODE_EQUIPMENT || m_ppSlots[1]->HasNoIcon() )
        return false;
    CIFInventory* pInventory = Inventory();
    CSOItem* pPiece = m_ppSlots[1]->GetSlotObject();
    SItemRecord* pRecord = pPiece->GetRefObjData();
    // The free slots the stones of the piece need: 4, plus up to 2 by the price and up to 2 by the
    // magic parameters, against the cost of its tier.
    const int nPrice = (int)(DWORD)pRecord->qwPrice;
    const DWORD dwParams = (DWORD)pPiece->GetMagicParams()->size();
    const BYTE byTier = (BYTE)((signed char)(pRecord->byExt1D0 - 1) / 3 + 1);
    const float fPrice = (float)nPrice;
    const float fTierCost = (float)kTierCost[byTier];
    int nByPrice = (int)(fPrice * 10.0 / 100.0 / fTierCost);
    if ( nByPrice > 2 )
        nByPrice = 2;
    int nByParams = (int)(10.0 * (fPrice * (double)dwParams) / 100.0 / fTierCost);
    if ( nByParams > 2 )
        nByParams = 2;
    const int nNeeded = nByParams + nByPrice + 4;
    if ( pInventory->CountEmptySlots() >= nNeeded )
        return true;
    wchar_t szText[128];
    swprintf_s(szText, 128, g_TextStringManager.GetText(L"UIIT_MSG_ALCHEMY_NOT_ENOUGH_SLOT")->c_str(), nNeeded);
    g_pCGInterface->ShowSystemMessageByType(0, szText);
    return false;
}

// 0x724420
void CIFAlchemyProcess::SendProcessRequest()
{
    if ( m_ppSlots[0]->HasNoIcon() )
        return;
    int nSlot = 1;
    for ( ; nSlot < SLOT_COUNT; ++nSlot )
    {
        if ( !m_ppSlots[nSlot]->HasNoIcon() )
            break;
    }
    if ( nSlot == SLOT_COUNT )
    {
        ShowText(L"UIIT_MSG_ENCHANTERR_HAVE_NO_DISSOLVABLE_ITEM");
        return;
    }
    BYTE byItemCount = 0;
    for ( int i = 0; i < SLOT_COUNT; ++i )
    {
        if ( m_aSlots[i].dwSlot != SAlchemyProcessSlot::NO_SLOT )
            ++byItemCount;
    }
    m_bRequestPending = 1;
    switch ( m_nMode )
    {
    case MODE_MANUFACTURE:
        m_dwSent = m_dwRequested;
        g_InterfaceNetSender.SendAlchemyManufacture(REQUEST_START, m_dwRequested, byItemCount, m_aSlots);
        break;
    case MODE_DISSOLVE:
        m_bProcessing = 1;
        m_dwSent = m_dwRequested;
        g_InterfaceNetSender.SendAccessoryDecomposition(REQUEST_START, m_dwRequested, byItemCount, m_aSlots);
        break;
    case MODE_EQUIPMENT:
    {
        if ( m_bProcessing )
            return;
        m_bProcessing = 1;
        for ( int i = 0; i < SLOT_COUNT; ++i )
            m_abySendSlots[i] = 0;
        m_abySendSlots[0] = (BYTE)m_ppSlots[0]->GetSourceSlot();
        const BYTE bySlotA = (BYTE)m_ppSlots[0]->GetSourceSlot();
        const BYTE bySlotB = (BYTE)m_ppSlots[1]->GetSourceSlot();
        BYTE byCount = 1;
        for ( int i = 1; i < SLOT_COUNT; ++i )
        {
            CIFSlotWithHelp* pSlot = m_ppSlots[i];
            if ( !pSlot->HasNoIcon() && pSlot->m_primaryTextureName.compare(s_szSlotClosed) != 0 )
                m_abySendSlots[byCount++] = (BYTE)pSlot->GetSourceSlot();
        }
        g_InterfaceNetSender.SendAlchemySlotPair(byCount, bySlotA, bySlotB);
        break;
    }
    }
    AddTimer(TIMER_START_ENABLE, START_DELAY_MS);
    static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_START, true))->SetEnabled(false);
}

// 0x724750
void CIFAlchemyProcess::OnProcessAllClicked()
{
    if ( m_bRequestPending )
        return;
    m_dwRequested = m_dwMaxCount;
    if ( !m_dwRequested || g_pCGInterface->m_bCountdownActive )
    {
        if ( !m_dwRequested )
            ShowText(L"UIIT_STT_NASRUN_ARCHEMY_MIXING_ERROR");
        return;
    }
    if ( m_nMode == MODE_EQUIPMENT && !CheckInventorySpace() )
        return;
    AddTimer(TIMER_REFRESH, REFRESH_MS);
    if ( m_nMode == MODE_DISSOLVE )
        SetQuantityControlsVisible(0);
    UpdatePageText(0);
    SendProcessRequest();
}

// slot 10 (0x724AC0)
char CIFAlchemyProcess::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_ppSlots = static_cast<CIFSlotWithHelp**>(::operator new(SLOT_COUNT * sizeof(CIFSlotWithHelp*)));
    for ( int i = 0; i < SLOT_COUNT; ++i )
    {
        CIFSlotWithHelp* pSlot = static_cast<CIFSlotWithHelp*>(m_resource.FindValueByKey(CONTROL_FIRST_SLOT + i, true));
        m_ppSlots[i] = pSlot;
        pSlot->SetSlotKind(SLOT_KIND_ALCHEMY);
        pSlot->m_bSlotEnabled = 1;
        pSlot->m_nSourceIndex = i;
        pSlot->SetSlotObject(NULL);
        pSlot->SetSlotState(1);
        pSlot->SetFlag64(1);
        m_aSlots[i].dwSlot = SAlchemyProcessSlot::NO_SLOT;
        m_aSlots[i].dwPerOp = 0;
        m_aSlots[i].dwStack = 0;
        m_aSlots[i].dwUsed = 0;
    }
    m_pEffect = static_cast<CIFDecoratedStatic*>(m_resource.FindValueByKey(CONTROL_EFFECT, true));
    m_pEffect->SetDecorationTexture(LString(s_szEffectPrepare));
    m_pEffect->SetBlendMode(1);
    m_pEffect->SetCellGrid(100);
    m_pEffect->SetFlag39D(1);
    m_pEffect->SetDecorationCellSize(64, 64);
    m_pEffect->SetFrameCount(16);
    m_pEffect->SetDecorationProgress(0);
    m_pEffect->SetFollowGeometry(1);
    m_pEffect->SetVisible(0);
    m_pButton30 = m_resource.FindValueByKey(CONTROL_BUTTON_30, true);
    static_cast<CIFEdit*>(m_resource.FindValueByKey(CONTROL_QUANTITY, true))->SetMaxLength(QUANTITY_MAX_LENGTH);
    static_cast<CIFEdit*>(m_resource.FindValueByKey(CONTROL_QUANTITY, true))->AddEditStyle(EDIT_STYLE_NUMBER);
    AddTimer(TIMER_EDIT_FOCUS, EDIT_POLL_MS);
    return 1;
}

// 0x724E60
void CIFAlchemyProcess::ReadProcessQuantity()
{
    const LWString strText(m_resource.FindValueByKey(CONTROL_QUANTITY, true)->GetText());
    DWORD dwCount = (DWORD)_wtol(strText.c_str());
    if ( dwCount > m_dwMaxCount )
        dwCount = m_dwMaxCount;
    m_dwRequested = dwCount;
    UpdatePageText(0);
}

// 0x724FC0
void CIFAlchemyProcess::RefreshItemSlots()
{
    for ( int i = 0; i < SLOT_COUNT; ++i )
    {
        CSOItem* pItem = ShownInventoryItem(m_ppSlots[i]);
        if ( pItem && !pItem->m_bValid )
        {
            m_ppSlots[i]->ClearSlot();
            m_aSlots[i].dwSlot = SAlchemyProcessSlot::NO_SLOT;
            m_aSlots[i].dwPerOp = 0;
            m_aSlots[i].dwStack = 0;
            m_aSlots[i].dwUsed = 0;
        }
        if ( m_ppSlots[0]->HasNoIcon() && i > 0 )
        {
            m_ppSlots[i]->ClearSlot();
            m_ppSlots[i]->SetPrimaryTextureName(LString(s_szSlotClosed), 0, 0);
            m_ppSlots[i]->SetFlag64(0);
        }
    }
}

// 0x7250B0
void CIFAlchemyProcess::OnStartClicked()
{
    if ( m_bRequestPending )
        return;
    ReadProcessQuantity();
    if ( !m_dwRequested || g_pCGInterface->m_bCountdownActive )
        return;
    if ( m_nMode == MODE_EQUIPMENT && !CheckInventorySpace() )
        return;
    AddTimer(TIMER_REFRESH, REFRESH_MS);
    if ( m_nMode == MODE_DISSOLVE )
    {
        UpdateProcessableCount();
        UpdatePageText(0);
        SetQuantityControlsVisible(0);
    }
    SendProcessRequest();
}

// slot 5 (0x725580)
void CIFAlchemyProcess::OnTimer(DWORD dwTimerId)
{
    switch ( dwTimerId )
    {
    case TIMER_EFFECT:
        // The effect plays "prepare" once, then "success" with its sound, then hides.
        m_pEffect->AdvanceFrame();
        if ( m_pEffect->GetCurrentFrame() )
            break;
        if ( *m_pEffect->GetDecorationTextureName() == s_szEffectPrepare )
        {
            m_pEffect->SetDecorationTexture(LString(s_szEffectSuccess));
            g_pSoundBody->PlayUiSound(L"snd_elixir_success");
        }
        else
        {
            KillTimer(TIMER_EFFECT);
            m_pEffect->SetVisible(0);
        }
        break;
    case TIMER_REFRESH:
        RefreshItemSlots();
        if ( m_nMode != MODE_EQUIPMENT )
        {
            UpdateProcessableCount();
            UpdatePageText(0);
        }
        break;
    case TIMER_EDIT_FOCUS:
        if ( !m_bProcessing && m_resource.FindValueByKey(CONTROL_QUANTITY, true)->IsFocus() )
        {
            m_resource.FindValueByKey(CONTROL_QUANTITY, true)->SetText(L"");
            KillTimer(TIMER_EDIT_FOCUS);
            KillTimer(TIMER_REFRESH);
            AddTimer(TIMER_EDIT_BLUR, EDIT_POLL_MS);
        }
        break;
    case TIMER_EDIT_BLUR:
        if ( !m_resource.FindValueByKey(CONTROL_QUANTITY, true)->IsFocus() )
        {
            KillTimer(TIMER_EDIT_BLUR);
            AddTimer(TIMER_EDIT_FOCUS, EDIT_POLL_MS);
            ReadProcessQuantity();
        }
        break;
    case TIMER_START_ENABLE:
        static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_START, true))->SetEnabled(true);
        KillTimer(TIMER_START_ENABLE);
        break;
    default:
        break;
    }
}

// slot 23 (0x725740)
int CIFAlchemyProcess::SetVisible(unsigned char bVisible)
{
    const int nResult = CIFWnd::SetVisible(bVisible);
    if ( bVisible )
    {
        m_resource.FindValueByKey(CONTROL_START, true)->SetVisible(0);
        m_ppSlots[0]->ClearSlot();
        RefreshItemSlots();
        m_dwRequested = 0;
        m_dwMaxCount = 0;
        UpdatePageText(0);
        AddTimer(TIMER_EDIT_FOCUS, EDIT_POLL_MS);
    }
    return nResult;
}

// 0x726130
void CIFAlchemyProcess::ClearItemCache()
{
    for ( MaterialMap::iterator it = m_mapMaterials.begin(); it != m_mapMaterials.end(); ++it )
    {
        if ( it->second )
            free(it->second);   // ::operator new maps to malloc in this CRT
    }
    m_mapMaterials.clear();
}

// 0x7263F0
void CIFAlchemyProcess::ResetProcess()
{
    if ( m_nMode == MODE_MANUFACTURE )
    {
        g_InterfaceNetSender.SendAlchemyManufacture(REQUEST_CANCEL, 0, 0, NULL);
        ClearItemCache();
    }
    else if ( m_nMode == MODE_DISSOLVE )
    {
        if ( m_bProcessing )
            ShowText(L"UIIT_MSG_ALCHEMY_CANCELED_COMPOUND");
        g_InterfaceNetSender.SendAccessoryDecomposition(REQUEST_CANCEL, 0, 0, NULL);
        SetQuantityControlsVisible(1);
    }
    else if ( m_nMode == MODE_EQUIPMENT )
    {
        g_InterfaceNetSender.SendAccessoryDecomposition(REQUEST_CANCEL, 0, 0, NULL);
    }
    m_bProcessing = 0;
    KillTimer(TIMER_EFFECT);
    m_pEffect->SetDecorationProgress(0);
    m_pEffect->SetVisible(0);
}

// 0x726650
void CIFAlchemyProcess::OnStopClicked()
{
    AddTimer(TIMER_REFRESH, REFRESH_MS);
    ResetProcess();
    SetQuantityControlsVisible(1);
}

// (inlined in DefaultReject)
void CIFAlchemyProcess::ResetSlotEntries()
{
    for ( int i = 0; i < SLOT_COUNT; ++i )
    {
        m_aSlots[i].dwSlot = SAlchemyProcessSlot::NO_SLOT;
        m_aSlots[i].dwPerOp = 0;
        m_aSlots[i].dwStack = 0;
        m_aSlots[i].dwUsed = 0;
    }
}

// (inlined in DefaultReject)
void CIFAlchemyProcess::FillMaterialTable(const SItemRecord* pRecord)
{
    for ( int i = 0; i < MATERIAL_SLOT_COUNT; ++i )
    {
        SAlchemyMaterial* pMaterial = static_cast<SAlchemyMaterial*>(::operator new(sizeof(SAlchemyMaterial)));
        pMaterial->dwRequired = pRecord->adwParamType[i];
        pMaterial->dwCount = 0;
        m_mapMaterials[pRecord->astrParam[i]] = pMaterial;
    }
}

// (inlined in DefaultReject)
void CIFAlchemyProcess::MoveIntoSlot(CIFSlotWithHelp* pTarget, CIFSlotWithHelp* pSource)
{
    CSOItem item;
    item = *pSource->GetSlotObject();
    item.SetQuantity(pSource->GetSlotObject()->GetOverlapCount());
    item.SetRefItemId(pSource->GetSlotObject()->GetRefItemId());
    pTarget->SetSlotObject(pSource->GetSlotObject());
    pTarget->m_slotItem = item;
    pTarget->m_slotItem.SetRefItemId(item.GetRefItemId());
    pTarget->SetSourceSlot(pSource->GetSourceIndex());
    pTarget->SetTooltipText(&pSource->m_wstrTooltip);
    pTarget->SetPrimaryTextureName(LString(pSource->m_primaryTextureName, 0, LString::npos), 0, 0);
    pTarget->SetSubKind(pSource->GetSlotKind());
    pTarget->SetHelpTarget(pSource->GetHelpTargetId());
    pTarget->SetHelpKind(pSource->GetHelpKind());
    pSource->SetAlpha(255);
    UpdateProcessableCount();
    UpdatePageText(0);
}

// slot 28 (0x726930)
char CIFAlchemyProcess::DefaultReject(CGWnd* pSourceWnd, INT_PTR /*arg2*/, int /*nDepth*/)
{
    if ( m_bProcessing )
        return 1;
    CIFSlotWithHelp* pSource = static_cast<CIFSlotWithHelp*>(pSourceWnd);
    CIFInventory* pInventory = Inventory();
    if ( pSource->GetSlotKind() != SLOT_KIND_INVENTORY )
    {
        pSource->SetAlpha(255);
        if ( pSource->GetSlotKind() == SLOT_KIND_44 )
            pSource->ClearSlot();
        return 1;
    }
    CSOItem* pItem = pInventory->GetItemAt(pSource->GetSourceIndex());
    SItemRecord* pRecord = pItem->GetRefObjData();
    const STypeID type(pRecord->wTypeBits);
    CIFSlotWithHelp* pTarget = NULL;

    if ( m_ppSlots[0]->HasNoIcon() )
    {
        // Slot 0 empty: only a Rondo or a recipe goes in.
        ResetSlotEntries();
        if ( type.IsTypeId_3_3_11_6() )
        {
            m_ppSlots[0]->m_bShowOverlapCount = 1;
            pTarget = m_ppSlots[0];
            m_aSlots[0].dwSlot = pSource->GetSourceIndex();
            m_dwRemaining = pItem->GetOverlapCount();
            if ( !CodeNameIs(pRecord, kRondo02) )
            {
                for ( int i = 1; i < SLOT_COUNT; ++i )
                {
                    m_ppSlots[i]->ClearSlot();
                    m_ppSlots[i]->SetFlag64(1);
                }
            }
            else
            {
                m_ppSlots[1]->ClearSlot();
                m_ppSlots[1]->SetFlag64(1);
            }
        }
        else if ( type.IsTypeId_3_3_11_3() )
        {
            m_ppSlots[0]->m_bShowOverlapCount = 0;
            ClearItemCache();
            FillMaterialTable(pRecord);
            pTarget = m_ppSlots[0];
            m_aSlots[0].dwSlot = pSource->GetSourceIndex();
            m_dwRemaining = pItem->GetOverlapCount();
            for ( int i = 1; i <= MATERIAL_SLOT_COUNT; ++i )
            {
                m_ppSlots[i]->ClearSlot();
                m_ppSlots[i]->SetFlag64(1);
            }
        }
        else if ( !type.Bionic() && type.GetTID1() == 3 && type.GetTID2() == 1 )
        {
            ShowText(L"UIIT_MSG_ENCHANT_LOAD_RONDO2_FIRST");
            return 1;
        }
        else
        {
            if ( type.IsTypeId_3_3_11_4() )
                ShowText(L"UIIT_MSG_ENCHANT_LOAD_RONDO1_FIRST");
            return 1;
        }
    }
    else
    {
        CSOItem* pRondo = ShownInventoryItem(m_ppSlots[0]);
        SItemRecord* pRondoRecord = pRondo->GetRefObjData();
        if ( type.IsTypeId_3_3_11_6() )
        {
            // Another Rondo replaces the one in slot 0.
            m_ppSlots[0]->m_bShowOverlapCount = 1;
            ResetSlotEntries();
            RefreshItemSlots();
            pTarget = m_ppSlots[0];
            m_aSlots[0].dwSlot = pSource->GetSourceIndex();
            m_dwRemaining = pItem->GetOverlapCount();
            if ( !CodeNameIs(pRecord, kRondo02) )
            {
                if ( CodeNameIs(pRecord, kRondo01) )
                {
                    for ( int i = 1; i < SLOT_COUNT; ++i )
                    {
                        m_ppSlots[i]->ClearSlot();
                        m_ppSlots[i]->SetFlag64(1);
                    }
                }
            }
            else
            {
                m_ppSlots[1]->ClearSlot();
                m_ppSlots[1]->SetFlag64(1);
                for ( int i = 2; i < SLOT_COUNT; ++i )
                {
                    m_ppSlots[i]->ClearSlot();
                    m_ppSlots[i]->SetFlag64(0);
                    m_ppSlots[i]->SetPrimaryTextureName(LString(s_szSlotClosed), 0, 0);
                }
            }
        }
        else if ( type.IsTypeId_3_3_11_3() )
        {
            // A recipe replaces the Rondo / the recipe in slot 0.
            m_ppSlots[0]->m_bShowOverlapCount = 0;
            ResetSlotEntries();
            for ( int i = 1; i < SLOT_COUNT; ++i )
            {
                m_ppSlots[i]->ClearSlot();
                m_ppSlots[i]->SetPrimaryTextureName(LString(s_szSlotClosed), 0, 0);
                m_ppSlots[i]->SetFlag64(0);
            }
            RefreshItemSlots();
            ClearItemCache();
            FillMaterialTable(pRecord);
            pTarget = m_ppSlots[0];
            m_aSlots[0].dwSlot = pSource->GetSourceIndex();
            m_dwRemaining = pItem->GetOverlapCount();
            for ( int i = 1; i <= MATERIAL_SLOT_COUNT; ++i )
            {
                m_ppSlots[i]->ClearSlot();
                m_ppSlots[i]->SetFlag64(1);
            }
        }
        else if ( CodeNameIs(pRondoRecord, kRondo01) )
        {
            // A material for the Rondo 01: the next free slot (no item twice).
            if ( !type.IsTypeId_3_3_11_4() )
            {
                ShowText(L"UIIT_MSG_ENCHANTERR_RONDO1_DISSOLVE_MATERIAL");
                return 1;
            }
            if ( !pRondo )
                return 1;
            m_nMode = MODE_DISSOLVE;
            int nFree = 1;
            while ( !m_ppSlots[nFree]->HasNoIcon() )
            {
                if ( m_ppSlots[nFree]->GetSourceSlot() == pSource->GetSourceIndex() )
                    return 1;   // "Same Item !!!"
                if ( ++nFree >= SLOT_COUNT )
                    return 1;
            }
            for ( int i = 1; i < SLOT_COUNT; ++i )
            {
                if ( m_ppSlots[i]->GetSourceSlot() == pSource->GetSourceIndex() )
                    return 1;   // "Same Item !!!"
            }
            pTarget = m_ppSlots[nFree];
            m_aSlots[nFree].dwSlot = pSource->GetSourceIndex();
        }
        else if ( CodeNameIs(pRondoRecord, kRondo02) )
        {
            // One equipment piece for the Rondo 02 (not a job suit / 3/1/13 / time-limited piece).
            if ( !pRecord->IsEquipment() || type.IsTypeId_3_1_7() || type.IsTypeId_3_1_13() || type.IsTypeId_3_1_14() )
            {
                ShowText(L"UIIT_MSG_ENCHANTERR_RONDO2_DISSOLVE_EQUIPITEM");
                return 1;
            }
            if ( !pRondo )
                return 1;
            if ( !pItem->IsRepairable() )
            {
                g_pCGInterface->ShowSystemMessage(SYSMSG_ALCHEMY, TEXT_NOT_DISSOLVABLE, kSystemMessageColor, 0, 1);
                return 1;
            }
            m_nMode = MODE_EQUIPMENT;
            pTarget = m_ppSlots[1];
        }
        else if ( STypeID(pRondoRecord->wTypeBits).IsTypeId_3_3_11_3() && type.IsTypeId_3_3_11_5() && pRondo )
        {
            // A material of the recipe: the next free slot 1 .. 4 (no material twice).
            MaterialMap::iterator itMaterial = m_mapMaterials.find(pRecord->strCodeName);
            if ( itMaterial == m_mapMaterials.end() )
            {
                g_pCGInterface->ShowSystemMessage(SYSMSG_ALCHEMY, TEXT_NOT_A_MATERIAL, kSystemMessageColor, 0, 1);
                return 1;
            }
            m_nMode = MODE_MANUFACTURE;
            LVector<LWString>::Type vecLoaded;
            for ( int i = 1; i <= MATERIAL_SLOT_COUNT; ++i )
            {
                if ( !m_ppSlots[i]->HasNoIcon() )
                    vecLoaded.push_back(LWString(m_ppSlots[i]->GetSlotObject()->GetRefObjData()->strCodeName, 0, LWString::npos));
            }
            for ( LVector<LWString>::Type::iterator it = vecLoaded.begin(); it != vecLoaded.end(); ++it )
            {
                if ( *it == pRecord->strCodeName )
                    return 1;   // "Same Item !!!"
            }
            for ( int i = 1; i <= MATERIAL_SLOT_COUNT; ++i )
            {
                if ( m_ppSlots[i]->HasNoIcon() )
                {
                    pTarget = m_ppSlots[i];
                    SAlchemyMaterial* pMaterial = itMaterial->second;
                    pMaterial->dwCount = pItem->GetOverlapCount();
                    m_abyMaterialOps[i - 1] = (BYTE)(pMaterial->dwCount / pMaterial->dwRequired);
                    m_aSlots[i].dwSlot = pSource->GetSourceIndex();
                    break;
                }
                if ( m_ppSlots[i]->GetSourceSlot() == pSource->GetSourceIndex() )
                    return 1;   // "Same Item !!!"
            }
        }
        else
        {
            return 1;
        }
    }

    if ( pTarget )
        MoveIntoSlot(pTarget, pSource);
    return 1;
}
