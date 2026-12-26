#include "CIFGhaCha.h"
#include "CIFSlotWithHelp.h"
#include "CIFSelectableArea.h"
#include "CIFSpinButtonCtrl.h"
#include "CIFDecoratedStatic.h"
#include "CIFButton.h"
#include "CIFStatic.h"
#include "CIFMainPopup.h"
#include "CIFInventory.h"
#include "CIF_NPCWindow.h"                      // the NPC of the window (GetNpcRefObjId / GetNpcUniqueId)
#include "CGInterface.h"                        // g_pCGInterface
#include "CGlobalDataManager.h"                 // g_GlobalDataManager: the gacha NPC rewards, the item data
#include "Data/CItemData.h"                     // SItemRecord, CItemData
#include "CSOItem.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CGFXMainFrame.h"                      // g_pMainFrame: GetFontHandle
#include "CGEffSoundBody.h"                     // g_pSoundBody: the interface sounds
#include "CGame.h"                              // BeginNetRequest / SendNetMessage
#include "MsgStreamBuffer.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // _snprintf_s, swprintf_s
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEB9B0 (registered at 0xD70060): "CIFGhaCha", sizeof 0x920, base CIFMainFrame.
SGWndRuntimeClass g_CIFGhaChaRuntimeClass("CIFGhaCha", CIFGhaCha::CreateObject, CIFGhaCha::DestroyObject,
                                          &g_CIFMainFrameRuntimeClass, sizeof(CIFGhaCha), 0);

// 0xDB47A8: the CIFGhaCha message map, walked by the dispatcher.
BEGIN_MSGMAP(CIFGhaCha, CIFMainFrame)
    MSGMAP_ENTRY(0x1, 0x0, 500, 500, MSGSIG_V, CIFGhaCha::OnInventoryTabClicked)             // 0x747E30
    MSGMAP_ENTRY(0x1, 0x0, 10, 10, MSGSIG_V, CIFGhaCha::OnPlayClicked)                       // 0x7459B0
    MSGMAP_ENTRY(0xC8, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CIFGhaCha::OnRewardSlotSelected)   // 0x747DD0
    MSGMAP_ENTRY(0x1, 0x0, 700, 700, MSGSIG_V, CIFGhaCha::OnRewardPageChanged)               // 0x749000
END_MSGMAP()

#include "TextUtil.h"   // FormatInt / FormatInt64Grouped / WStringLessNoCase

BYTE CIFGhaCha::s_bDrawing     = 0;    // 0x00EEB9AC
int  CIFGhaCha::s_nEffectTicks = 0;    // 0x00EEB9D0

namespace
{
    const char* const s_szLayout          = "resinfo\\ifghacha.txt";
    const char* const s_szSectionCreate   = "Create";
    const char* const s_szSectionInventory = "Inventory";
    const char* const s_szSectionPicker   = "GhachaSelect";
    const char* const s_szRollPrefix      = "interface\\game\\gacha_roll";
    const char* const s_szRollIdle        = "interface\\game\\gacha_roll_original.ddj";
    const char* const s_szEffectPrefix    = "interface\\game\\ga_effect_";
    const char* const s_szEffectFirst     = "interface\\game\\ga_effect_01.ddj";
    const char* const s_szEffectSuccess   = "interface\\game\\ga_effect_sucess.ddj";
    const char* const s_szResultPrepare   = "interface\\alchemy\\alcm_effect_prepare.ddj";
    const char* const s_szPictureExt      = ".ddj";
    const char* const s_szBlockedSlot     = "interface\\pet\\pt_block.ddj";
    const char* const s_szTabOff          = "interface\\ifcommon\\com_tab_off.ddj";
    const char* const s_szTabOn           = "interface\\ifcommon\\com_tab_on.ddj";

    const wchar_t* const s_szTextChoice   = L"UIIT_MSG_GACHA_CHOICE";           // pick a reward
    const wchar_t* const s_szTextClick    = L"UIIT_MSG_GACHA_BUTTON_CLICK";     // press play
    const wchar_t* const s_szTextEntry    = L"UIIT_MSG_GACHA_ENTRY";            // drop a coin
    const wchar_t* const s_szTextWin      = L"UIIT_MSG_GACHA_WIN";              // %s x %d won
    const wchar_t* const s_szTextLose     = L"UIIT_MSG_GACHA_LOSE";
    const wchar_t* const s_szTabFirst     = L"UIIT_CTL_BELOINGING";
    const wchar_t* const s_szTabExtension = L"UIIT_STT_INVENTORY_EXTENSION_TEB";

    const wchar_t* const s_szSoundMove    = L"snd_gacha_move";
    const wchar_t* const s_szSoundTurn    = L"snd_gacha_turn";
    const wchar_t* const s_szSoundWin     = L"snd_gacha_win";
    const wchar_t* const s_szSoundEnd     = L"snd_gacha_end";

    const WORD  OP_GHACHA_DRAW            = 0x7118;     // dwNpcUniqueId, dwRewardId, byInventoryPos
    const int   INVENTORY_POS_FIRST       = 13;         // the item position of inventory slot 0
    const BYTE  STATE_NPC_SERVICE         = 17;         // CGInterface::m_set4FC: an NPC service is open

    const DWORD ROLL_INTERVAL_MS          = 100;
    const DWORD DRAW_DELAY_MS             = 4000;
    const DWORD EFFECT_INTERVAL_MS        = 100;
    const DWORD RESULT_INTERVAL_MS        = 100;
    const int   ROLL_LAST_FRAME           = 20;
    const int   ROLL_FRAME_STEP           = 2;
    const int   EFFECT_LAST_TICK          = 40;
    const DWORD RESULT_LAST_FRAME         = 14;

    // The layouts {x, y, cx, cy}: the inventory tabs (62 pixels apart) and slots (36 apart).
    const int   TAB_X = 475, TAB_Y = 55, TAB_CX = 60, TAB_CY = 24, TAB_STEP = 62;
    const int   SLOT_X = 494, SLOT_Y = 91, SLOT_SIZE = 32, SLOT_STEP = 36;

    // A reward / inventory item: the deleting destructor (slot 2, flags 1): ~CSOItem, MemCacheFree.
    void DeleteItem(CSOItem* pItem)
    {
        pItem->~CSOItem();
        MemCacheFree(pItem);
    }

    CIFInventory* GetInventory()
    {
        return g_pCGInterface->GetMainPopup()->GetInventory();
    }
}

// 0x748100
CIFGhaCha::CIFGhaCha()   // : CIFMainFrame() (0x816F20)
    : m_dwSelectedRewardId(0)
    , m_pSelectedRewardSlot(NULL)
    , m_pCoinSlot(NULL)
    , m_pPlayButton(NULL)
    , m_pStatusText(NULL)
    , m_pRollLeft(NULL)
    , m_pRollRight(NULL)
    , m_pGoldText(NULL)
    , m_pEffectImage(NULL)
    , m_pResultAnimation(NULL)
    , m_pRewardPage(NULL)
    , m_byPlayState(PLAY_NO_REWARD)
    , m_nRollFrame(0)
    , m_nEffectFrame(1)
    , m_bWon(0)
    , m_byInventoryPage(0)
    , m_dwNpcRefObjId(0)
    , m_filterType(0)
    , m_byFilterDegree(0)
{
    // The original leaves the reward slots and the +0x7C0 block untouched; the controls are set by
    // InitializeControls.
    s_bDrawing = 0;
    for ( int i = 0; i < REWARD_SLOT_COUNT; ++i )
        m_apRewardItems[i] = NULL;
}

// 0x746350 (scalar deleting 0x7464D0, CTextBoard thunk 0x7464B0): the reward items are deleted, the
// vectors free themselves; then ~CIFMainFrame (0x816F60).
CIFGhaCha::~CIFGhaCha()
{
    s_bDrawing = 0;
    for ( int i = 0; i < REWARD_SLOT_COUNT; ++i )
    {
        if ( m_apRewardItems[i] )
        {
            DeleteItem(m_apRewardItems[i]);
            m_apRewardItems[i] = NULL;
        }
    }
}

// 0x7485C0
CIFGhaCha* CIFGhaCha::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFGhaCha));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFGhaCha();
}

// 0x7455C0
void CIFGhaCha::DestroyObject(CIFGhaCha* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFGhaCha();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7464A0)
void* CIFGhaCha::GetClassMetadataAddress()
{
    return &g_CIFGhaChaRuntimeClass;
}

// slot 1 (0x7464C0): the dword at record+0x0C (0xEEB9BC).
INT_PTR CIFGhaCha::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFGhaChaRuntimeClass.pParent;
}

// slot 3 (0x7455E0)
void* CIFGhaCha::GetSharedDispatchMetadata()
{
    return &g_CIFGhaChaMessageMap;
}

// slot 4 (0x745950)
int CIFGhaCha::ReturnMinusOneForArgument(void* pId)
{
    const unsigned int nId = (unsigned int)(UINT_PTR)pId;
    const unsigned int nTabs = (unsigned int)m_vecInventoryTabs.size();
    if ( nId >= CONTROL_INVENTORY_TAB && nId < CONTROL_INVENTORY_TAB + nTabs )
        return CONTROL_INVENTORY_TAB;
    return -1;
}

// slot 10 (0x746BE0)
char CIFGhaCha::OnCreate(int nParam)
{
    CIFMainFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString(s_szSectionCreate), this);
    m_resource.CreateControlsFromLayout(LString(s_szSectionInventory), this);
    ShowCategoryPicker(1);
    return 1;
}

// slot 43 (0x7481F0)
char CIFGhaCha::CloseWindow()
{
    if ( s_bDrawing )
        return 0;
    if ( g_pCGInterface->m_set4FC.find(STATE_NPC_SERVICE) != g_pCGInterface->m_set4FC.end() )
        g_pCGInterface->SendNpcCloseRequest();
    s_bDrawing = 0;
    g_pCGInterface->ToggleGhachaWindow(0);
    return 1;
}

// 0x745640
WORD CIFGhaCha::SetCategoryFilter(WORD wTypeBits, BYTE byDegree)
{
    m_filterType.wValue = wTypeBits;
    m_byFilterDegree = byDegree;
    return wTypeBits;
}

// 0x7455F0
bool CIFGhaCha::MatchesTypeFilter(const STypeID* pFilter, const SItemRecord* pRecord)
{
    return pFilter->GetTID1() == pRecord->GetTID1() && pFilter->GetTID2() == pRecord->GetTID2()
        && pFilter->GetTID3() == pRecord->GetTID3() && pFilter->GetTID4() == pRecord->GetTID4();
}

// 0x7464F0
void CIFGhaCha::ResetRewardSlots()
{
    for ( int i = 0; i < REWARD_SLOT_COUNT; ++i )
    {
        CIFSlotWithHelp* pSlot = static_cast<CIFSlotWithHelp*>(
            m_resource.FindValueByKey(CONTROL_REWARD_SLOT + i, true));
        m_apRewardSlots[i] = pSlot;
        pSlot->SetSlotKind(SLOT_KIND_GHACHA);
        pSlot->SetSubKind(SLOT_KIND_GHACHA);
        pSlot->m_bSlotEnabled = 1;
        pSlot->m_nSourceIndex = CONTROL_REWARD_SLOT + i;
        pSlot->SetSlotObject(NULL);
        pSlot->SetPrimaryTextureName(LString(""), 0, 0);
        pSlot->SetEffectAnimation(0);
        pSlot->SetSlotState(1);
        pSlot->SetFlag64(0);
        if ( m_apRewardItems[i] )
        {
            DeleteItem(m_apRewardItems[i]);
            m_apRewardItems[i] = NULL;
        }
    }
}

// 0x7465D0
void CIFGhaCha::ShowCategoryPicker(BYTE bShow)
{
    if ( !bShow )
    {
        m_resource.DestroyControlsFromLayout(LString(s_szSectionPicker));
        return;
    }
    if ( m_resource.FindValueByKey(CONTROL_SELECT_WINDOW, true) )
        return;
    m_resource.CreateControlsFromLayout(LString(s_szSectionPicker), g_pCGInterface);
    g_pCGInterface->CenterWndAndSavePosition(CONTROL_SELECT_WINDOW, NULL);
    m_resource.FindValueByKey(CONTROL_SELECT_WINDOW, true)->AddToTopLevelList();
}

// 0x7477C0
bool CIFGhaCha::UpdateSelectedReward()
{
    const int nFirst = m_pRewardPage->GetValue() * REWARD_SLOT_COUNT;
    bool bSelected = false;
    for ( int i = 0; i < REWARD_SLOT_COUNT; ++i )
    {
        if ( m_pSelectedRewardSlot == m_apRewardSlots[i] )
        {
            bSelected = true;
            m_dwSelectedRewardId = m_vecRewards.at(nFirst + i).dwValue14;
        }
        else
        {
            m_apRewardSlots[i]->m_b596 = 0;
        }
    }
    return bSelected;
}

// 0x7478C0
bool CIFGhaCha::CanDrop(CGWnd* pSource, CGWnd* pTarget)
{
    // Every inventory slot (the original checks only the first page of 32).
    for ( unsigned int i = 0; i < m_vecInventorySlots.size(); ++i )
    {
        if ( pSource == m_vecInventorySlots.at(i) && pTarget != m_pCoinSlot )
            return false;
    }
    return !m_vecRewards.empty();
}

// 0x747890
void CIFGhaCha::FlashInventorySlot(int nSlot)
{
    m_vecInventorySlots.at(nSlot)->StartFlash2();
}

// 0x747940
void CIFGhaCha::UpdatePlayButton()
{
    if ( UpdateSelectedReward() )
    {
        m_byPlayState = PLAY_NEED_COIN;
    }
    else
    {
        m_pStatusText->SetText(g_TextStringManager.GetText(s_szTextChoice)->c_str());
        m_byPlayState = PLAY_NO_REWARD;
    }
    if ( m_byPlayState != PLAY_NEED_COIN )
        return;

    CSOItem* pCoin = m_pCoinSlot->GetSlotObject();
    if ( pCoin && STypeID(pCoin->GetRefObjData()->wTypeBits).IsTypeId_3_3_14_1() )
    {
        m_pStatusText->SetText(g_TextStringManager.GetText(s_szTextClick)->c_str());
        m_byPlayState = PLAY_READY;
        m_pPlayButton->SetEnabled(true);
    }
    else
    {
        m_pStatusText->SetText(g_TextStringManager.GetText(s_szTextEntry)->c_str());
        m_pPlayButton->SetEnabled(false);
    }
}

// 0x747A40
void CIFGhaCha::SelectInventoryPage(BYTE byPage)
{
    m_vecInventoryTabs.at(m_byInventoryPage)->SetSelected(0);
    m_vecInventoryTabs.at(byPage)->SetSelected(1);
    m_byInventoryPage = byPage;

    const unsigned int nFirst = byPage * INVENTORY_SLOTS_PER_PAGE;
    for ( unsigned int i = 0; i < m_vecInventorySlots.size(); ++i )
    {
        const bool bOnPage = i >= nFirst && i < nFirst + INVENTORY_SLOTS_PER_PAGE;
        m_vecInventorySlots[i]->SetVisible(bOnPage ? 1 : 0);
    }
}

// 0x748790
void CIFGhaCha::CreateInventoryTabs()
{
    LWString strKey;
    const int nTabs = GetInventory()->GetTabCount();
    for ( int i = 0; i < nTabs; ++i )
    {
        RECT rcTab = { TAB_X + TAB_STEP * i, TAB_Y, TAB_CX, TAB_CY };
        CIFSelectableArea* pTab = static_cast<CIFSelectableArea*>(
            CGWnd::CreateWnd(this, &g_CIFSelectableAreaRuntimeClass, &rcTab, CONTROL_INVENTORY_TAB + i, 0));
        RECT rcMargins = { 0, 0, 0, 0 };
        pTab->SetClientMargins(&rcMargins);
        pTab->SetFontHandle(g_pMainFrame->GetFontHandle(0));
        pTab->SetFontOption(0);
        pTab->SetStateTextures(LString(s_szTabOn), LString(s_szTabOff), LString());
        if ( i )
        {
            strKey = s_szTabExtension;
            pTab->SetSelected(0);
        }
        else
        {
            strKey = s_szTabFirst;
            pTab->SetSelected(1);
        }
        pTab->SetLayoutValue1(1);
        pTab->SetLayoutValue2(1);
        pTab->SetText(g_TextStringManager.GetText(strKey)->c_str());
        m_vecInventoryTabs.push_back(pTab);
    }
}

// 0x748A30
void CIFGhaCha::RefreshRewardList()
{
    m_dwNpcRefObjId = static_cast<CIF_NPCWindow*>(g_pCGInterface->GetNpcWindow())->GetNpcRefObjId();
    LMap<DWORD, LList<SGhachaItemEntry>::Type>::Type& mapNpcItems = g_GlobalDataManager.m_mapGhachaNpcItems;
    LMap<DWORD, LList<SGhachaItemEntry>::Type>::Type::iterator itNpc = mapNpcItems.find(m_dwNpcRefObjId);

    // The shown reward items stay until ResetRewardSlots below deletes them (the original cleared the
    // pointers here first and leaked the items).
    m_vecRewards.clear();

    if ( itNpc != mapNpcItems.end() )
    {
        // The NPC's rewards of the category (the original walks a copy of the list).
        const LList<SGhachaItemEntry>::Type& listItems = itNpc->second;
        for ( LList<SGhachaItemEntry>::Type::const_iterator it = listItems.begin(); it != listItems.end(); ++it )
        {
            const SItemRecord* pRecord = g_GlobalDataManager.GetItemData(it->dwToken);
            // Equipment groups its item classes three to a degree.
            const int nDegree = pRecord->IsEquipment() ? (pRecord->byExt1D0 - 1) / 3 + 1 : pRecord->byExt1D0;
            if ( !MatchesTypeFilter(&m_filterType, pRecord) )
                continue;
            if ( m_byFilterDegree && m_byFilterDegree != nDegree )
                continue;
            m_vecRewards.push_back(*it);
        }

        ResetRewardSlots();
        const unsigned int nRewards = (unsigned int)m_vecRewards.size();
        if ( nRewards )
            m_pRewardPage->SetMaximum((nRewards - 1) / REWARD_SLOT_COUNT);     // the last page

        unsigned int nReward = m_pRewardPage->GetValue() * REWARD_SLOT_COUNT;
        for ( int i = 0; nReward < nRewards && i < REWARD_SLOT_COUNT; ++i, ++nReward )
        {
            const SGhachaItemEntry& entry = m_vecRewards.at(nReward);
            const SItemRecord* pRecord = g_GlobalDataManager.GetItemData(entry.dwToken);
            void* pMemory = MemCacheAlloc(sizeof(CSOItem));
            CSOItem* pItem = pMemory ? new (pMemory) CSOItem : NULL;
            m_apRewardItems[i] = pItem;
            pItem->SetRefItemId(entry.dwToken);
            pItem->AddObjectFlags(1);
            pItem->SetQuantity(entry.dwValue10);
            pItem->m_bValid = 1;

            CIFSlotWithHelp* pSlot = m_apRewardSlots[i];
            pSlot->SetFlag64(0);
            pSlot->SetSlotObject(pItem);
            pSlot->m_slotItem.SetRefItemId(entry.dwToken);
            pSlot->SetPrimaryTextureName(pRecord->strAssocFileIcon, 0, 0);
            pSlot->SetHelpTarget(pItem->GetRefItemId());
        }
    }

    g_pCGInterface->GetNpcWindow()->SetVisible(0);
}

// 0x749560
void CIFGhaCha::InitializeControls()
{
    m_pRewardPage = static_cast<CIFSpinButtonCtrl*>(m_resource.FindValueByKey(CONTROL_REWARD_PAGE, true));
    ResetRewardSlots();
    RefreshRewardList();

    m_pCoinSlot = static_cast<CIFSlotWithHelp*>(m_resource.FindValueByKey(CONTROL_COIN_SLOT, true));
    m_pCoinSlot->SetSlotKind(SLOT_KIND_GHACHA);
    m_pCoinSlot->m_nSourceIndex = CONTROL_COIN_SLOT;

    m_pStatusText      = m_resource.FindValueByKey(CONTROL_STATUS_TEXT, true);
    m_pRollLeft        = m_resource.FindValueByKey(CONTROL_ROLL_LEFT, true);
    m_pRollRight       = m_resource.FindValueByKey(CONTROL_ROLL_RIGHT, true);
    m_pGoldText        = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_GOLD_TEXT, true));
    m_pEffectImage     = m_resource.FindValueByKey(CONTROL_EFFECT_IMAGE, true);
    m_pPlayButton      = static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_PLAY_BUTTON, true));
    m_pPlayButton->SetEnabled(false);
    m_pStatusText->FontTexture().AddMaskSlot(CGFontTexture::SLOT_ALL, CGFontTexture::STYLE_BOLD);
    m_pStatusText->SetText(g_TextStringManager.GetText(s_szTextChoice)->c_str());

    CreateInventoryTabs();

    // The inventory slots, four to a row, 32 to a page; the slots past the usable ones are blocked.
    CIFInventory* pInventory = GetInventory();
    const int nSlots  = pInventory->GetSlotCount();
    const int nUsable = pInventory->GetItemListSize();
    int nColumn = 0;
    int nRow = 0;
    for ( int i = 0; i < nSlots; ++i )
    {
        if ( i % INVENTORY_SLOTS_PER_PAGE == 0 )
        {
            nColumn = 0;
            nRow = 0;
        }
        RECT rcSlot = { SLOT_X + SLOT_STEP * nColumn, SLOT_Y + SLOT_STEP * nRow, SLOT_SIZE, SLOT_SIZE };
        CIFSlotWithHelp* pSlot = static_cast<CIFSlotWithHelp*>(
            CGWnd::CreateWnd(this, &g_CIFSlotWithHelpRuntimeClass, &rcSlot, CONTROL_INVENTORY_SLOT + i, 0));
        RECT rcMargins = { 0, 0, 0, 0 };
        pSlot->SetClientMargins(&rcMargins);
        pSlot->m_nSourceIndex = i;
        m_vecInventorySlots.push_back(pSlot);
        if ( i < nUsable )
        {
            RefreshInventorySlot(i);
        }
        else
        {
            pSlot->SetPrimaryTextureName(LString(s_szBlockedSlot), 0, 0);
            pSlot->SetEnabled(0);
        }
        if ( ++nColumn == INVENTORY_SLOTS_PER_ROW )
        {
            ++nRow;
            nColumn = 0;
        }
    }
    SelectInventoryPage(0);

    // The success animation: 16 frames of 64 x 64, hidden.
    m_pResultAnimation = static_cast<CIFDecoratedStatic*>(m_resource.FindValueByKey(CONTROL_RESULT_ANIM, true));
    m_pResultAnimation->SetDecorationTexture(LString(s_szResultPrepare));
    m_pResultAnimation->SetBlendMode(1);
    m_pResultAnimation->SetCellGrid(100);
    m_pResultAnimation->SetFlag39D(1);
    m_pResultAnimation->SetDecorationCellSize(64, 64);
    m_pResultAnimation->SetFrameCount(16);
    m_pResultAnimation->SetDecorationProgress(0);
    m_pResultAnimation->SetFollowGeometry(1);
    m_pResultAnimation->SetVisible(0);

    m_resource.FindValueByKey(CONTROL_ROLL_FRAME, true)->SetUVRect(1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f);
    m_pRollLeft->SetPrimaryTextureName(LString(s_szRollIdle), 0, 0);
    m_pRollRight->SetPrimaryTextureName(LString(s_szRollIdle), 0, 0);
    m_pRollRight->SetUVRect(1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f);
}

// 0x749030
void CIFGhaCha::RefreshInventorySlot(int nSlot)
{
    CIFInventory* pInventory = GetInventory();
    CSOItem* pItem = pInventory->GetItemAt(nSlot);
    CIFSlotWithHelp* pInventorySlot = pInventory->GetSlotWnd(nSlot);
    CIFSlotWithHelp* pSlot = m_vecInventorySlots.at(nSlot);

    pSlot->SetSourceSlot(nSlot);
    pSlot->SetSubKind(pInventorySlot->GetSlotKind());
    pSlot->SetHelpTarget(pInventorySlot->GetHelpTargetId());
    pSlot->SetHelpKind(pInventorySlot->GetHelpKind());
    pSlot->SetSlotKind(SLOT_KIND_GHACHA);
    pSlot->SetSubKind(SLOT_SUBKIND_INVENTORY);

    if ( pItem->IsValid() )
    {
        // A copy of the inventory slot (its icon, item and tooltip).
        CSOItem item;
        item = *pItem;
        item.SetQuantity(pItem->GetOverlapCount());
        item.SetRefItemId(pItem->GetRefItemId());
        pSlot->SetPrimaryTextureName(pInventorySlot->m_primaryTextureName, 0, 0);
        pSlot->SetSlotObject(pInventorySlot->GetSlotObject());
        pSlot->m_slotItem = item;
        pSlot->m_slotItem.SetRefItemId(item.GetRefItemId());
        pSlot->SetTooltipText(&pInventorySlot->m_wstrTooltip);

        // The coin slot shows this slot: it is emptied unless its item is still an expendable 3/3/14/2.
        CSOItem* pCoin = m_pCoinSlot->GetSlotObject();
        if ( m_pCoinSlot->GetSourceSlot() == pSlot->GetSourceSlot() )
        {
            if ( !pCoin )
            {
                m_pCoinSlot->ClearSlot();
                m_pCoinSlot->SetSlotObject(NULL);
            }
            else if ( !STypeID(pCoin->GetRefObjData()->wTypeBits).IsTypeId_3_3_14_2() )
            {
                m_pCoinSlot->ClearSlot();
                m_pCoinSlot->SetSlotObject(NULL);
                UpdatePlayButton();
            }
        }
    }
    else
    {
        pSlot->SetPrimaryTextureName(LString(""), 0, 0);
        pSlot->SetSlotObject(NULL);
        if ( m_pCoinSlot->GetSourceSlot() == pSlot->GetSourceSlot() )
        {
            m_pCoinSlot->ClearSlot();
            m_pCoinSlot->SetSlotObject(NULL);
        }
    }

    LWString strGold;
    FormatInt64Grouped(&strGold, GetInventory()->m_n64Gold, 3, NULL);
    m_pGoldText->SetTextFormatted(L"%s", strGold.c_str());                       // 0xE18044
}

// 0x748270
void CIFGhaCha::ShowDrawResult(BYTE byResult)
{
    UpdatePlayButton();
    CSOItem* pItem = GetInventory()->GetItemAt(m_pCoinSlot->GetSourceSlot());
    if ( !pItem )
    {
        s_bDrawing = 0;
        return;
    }

    // The coin slot shows the inventory item again.
    m_pCoinSlot->SetPrimaryTextureName(pItem->GetRefObjData()->strAssocFileIcon, 0, 0);
    m_pCoinSlot->m_slotItem.SetRefItemId(pItem->GetRefItemId());

    if ( byResult == 1 )
    {
        // The won reward and its count are the parameters 0 and 1 of the coin item.
        m_bWon = 1;
        CSOItem::MagicParamMap* pParams = pItem->GetMagicParams();
        if ( pParams->size() != 2 )
        {
            s_bDrawing = 0;
            return;
        }
        const DWORD dwRewardRefId = pParams->find(0)->second;
        const DWORD dwCount       = pParams->find(1)->second;
        const LWString* pName = g_TextStringManager.GetText(
            g_GlobalDataManager.FindItemDataOnDemand(dwRewardRefId)->GetRecord()->strNameStrID);
        wchar_t szText[128];
        swprintf_s(szText, 128, g_TextStringManager.GetText(s_szTextWin)->c_str(), pName->c_str(), dwCount);
        m_pStatusText->SetText(szText);
        g_pSoundBody->PlayUiSound(s_szSoundWin);
    }
    else
    {
        m_bWon = 0;
        m_pStatusText->SetText(g_TextStringManager.GetText(s_szTextLose)->c_str());
        g_pSoundBody->PlayUiSound(s_szSoundEnd);
    }
    s_bDrawing = 0;
}

// slot 5 (0x746C70)
void CIFGhaCha::OnTimer(DWORD dwTimerId)
{
    switch ( dwTimerId )
    {
    case TIMER_ROLL:
    {
        // The next roll picture gacha_roll0000 .. 0020 on both rolls.
        LString strName(s_szRollPrefix);
        if ( m_nRollFrame > ROLL_LAST_FRAME )
            m_nRollFrame = 0;
        char szFrame[128];
        _snprintf_s(szFrame, sizeof(szFrame), _TRUNCATE, "%04d", m_nRollFrame);     // 0x49EBF0
        strName += szFrame;
        strName += s_szPictureExt;
        m_pRollLeft->SetPrimaryTextureName(strName, 0, 0);
        m_pRollRight->SetPrimaryTextureName(strName, 0, 0);
        m_nRollFrame += ROLL_FRAME_STEP;
        break;
    }

    case TIMER_DRAW:
    {
        // The rolls stop and the draw request goes out: the NPC, the reward, the coin's item position.
        const DWORD dwNpcId = static_cast<CIF_NPCWindow*>(g_pCGInterface->GetNpcWindow())->GetNpcUniqueId();
        const BYTE byCoinPos = (BYTE)(m_pCoinSlot->GetSourceSlot() + INVENTORY_POS_FIRST);
        if ( m_pCoinSlot && BeginNetRequest(OP_GHACHA_DRAW, FALSE) )
        {
            CMsgStreamBuffer msg(OP_GHACHA_DRAW);
            msg.BeginWrite();
            msg << dwNpcId << m_dwSelectedRewardId << byCoinPos;
            msg.BeginRead();
            SendNetMessage(&msg);
        }
        m_pRollLeft->SetPrimaryTextureName(LString(s_szRollIdle), 0, 0);
        m_pRollRight->SetPrimaryTextureName(LString(s_szRollIdle), 0, 0);
        KillTimer(TIMER_ROLL);
        KillTimer(TIMER_DRAW);
        break;
    }

    case TIMER_EFFECT:
    {
        // The effect picture ga_effect_NN (held on the ticks 7 .. 15 and 23 .. 35); after 40 ticks
        // it rests, and a won draw starts the success animation.
        LString strName(s_szEffectPrefix);
        char szFrame[128];
        _snprintf_s(szFrame, sizeof(szFrame), _TRUNCATE, "%02d", m_nEffectFrame);   // 0x49EBF0
        if ( (unsigned int)(s_nEffectTicks - 7) <= 8 || (unsigned int)(s_nEffectTicks - 23) <= 12 )
            --m_nEffectFrame;
        strName += szFrame;
        strName += s_szPictureExt;
        m_pEffectImage->SetPrimaryTextureName(strName, 0, 0);
        // (the original passes a copy of the name to a no-op debug print, nullsub 0x49D620)

        if ( s_nEffectTicks <= EFFECT_LAST_TICK )
        {
            ++m_nEffectFrame;
        }
        else
        {
            KillTimer(TIMER_EFFECT);
            m_nEffectFrame = 1;
            s_nEffectTicks = 0;
            m_pEffectImage->SetPrimaryTextureName(LString(s_szEffectFirst), 0, 0);
            m_pResultAnimation->SetVisible(0);
            if ( m_bWon )
            {
                m_pResultAnimation->SetDecorationTexture(LString(s_szEffectSuccess));
                m_pResultAnimation->SetDecorationCellSize(64, 81);
                m_pResultAnimation->SetFrameCount(15);
                m_pResultAnimation->SetDecorationProgress(1);
                m_pResultAnimation->SetVisible(1);
                AddTimer(TIMER_RESULT, RESULT_INTERVAL_MS);
                break;
            }
        }
        ++s_nEffectTicks;
        m_pResultAnimation->AdvanceFrame();
        break;
    }

    case TIMER_RESULT:
        // The success animation ends on frame 14 and goes back to the prepare picture.
        if ( m_pResultAnimation->GetCurrentFrame() == RESULT_LAST_FRAME )
        {
            KillTimer(TIMER_RESULT);
            m_pResultAnimation->SetVisible(0);
            m_pResultAnimation->SetDecorationTexture(LString(s_szResultPrepare));
            m_pResultAnimation->SetDecorationCellSize(64, 64);
            m_pResultAnimation->SetFrameCount(16);
            m_pResultAnimation->SetDecorationProgress(0);
        }
        else
        {
            m_pResultAnimation->AdvanceFrame();
        }
        break;
    }
}

// slot 28 (0x749A30)
char CIFGhaCha::DefaultReject(CGWnd* pSource, INT_PTR arg2, int /*nDepth*/)
{
    if ( s_bDrawing || m_byPlayState != PLAY_NEED_COIN || !CanDrop(pSource, reinterpret_cast<CGWnd*>(arg2)) )
        return 1;

    CIFSlotWithHelp* pSourceSlot = static_cast<CIFSlotWithHelp*>(pSource);
    CIFInventory* pInventory = GetInventory();
    if ( pSourceSlot->GetSlotKind() == SLOT_KIND_GHACHA )
    {
        const int nIndex = pSourceSlot->GetSourceIndex();
        if ( nIndex >= 0 && nIndex < pInventory->GetItemListSize() )
        {
            // An inventory slot: a gacha coin goes to the coin slot.
            CSOItem* pItem = m_vecInventorySlots.at(nIndex)->GetSlotObject();
            if ( !pItem )
                return 1;
            if ( STypeID(pItem->GetRefObjData()->wTypeBits).IsTypeId_3_3_14_1() )
            {
                CSOItem* pSourceItem = pSourceSlot->GetSlotObject();
                CSOItem item;
                item = *pSourceItem;
                item.SetQuantity(pSourceItem->GetOverlapCount());
                item.SetRefItemId(pSourceItem->GetRefItemId());
                m_pCoinSlot->SetSlotObject(pSourceSlot->GetSlotObject());
                m_pCoinSlot->m_slotItem = item;
                m_pCoinSlot->m_slotItem.SetRefItemId(item.GetRefItemId());
                m_pCoinSlot->SetSourceSlot(pSourceSlot->GetSourceIndex());
                m_pCoinSlot->SetTooltipText(&pSourceSlot->m_wstrTooltip);
                m_pCoinSlot->SetPrimaryTextureName(pSourceSlot->m_primaryTextureName, 0, 0);
                m_pCoinSlot->SetSubKind(pSourceSlot->GetSlotKind());
                m_pCoinSlot->SetHelpTarget(pSourceSlot->GetHelpTargetId());
                m_pCoinSlot->SetHelpKind(pSourceSlot->GetHelpKind());
                m_pCoinSlot->SetSlotKind(SLOT_KIND_GHACHA);
                m_pCoinSlot->SetSubKind(SLOT_KIND_GHACHA);
            }
        }
        else if ( nIndex == CONTROL_COIN_SLOT )
        {
            // The coin slot itself: emptied.
            m_pCoinSlot->ClearSlot();
            m_pCoinSlot->SetSlotObject(NULL);
        }
    }
    UpdatePlayButton();
    return 1;
}

// --- message-map handlers ---

// 0x747E30
void CIFGhaCha::OnInventoryTabClicked()
{
    const DWORD dwSenderId = (DWORD)CGWnd::GetMessageSenderId();
    for ( unsigned int i = 0; i < m_vecInventoryTabs.size(); ++i )
    {
        if ( dwSenderId == m_vecInventoryTabs.at(i)->GetWindowId() )
        {
            SelectInventoryPage((BYTE)i);
            return;
        }
    }
}

// 0x7459B0
void CIFGhaCha::OnPlayClicked()
{
    if ( s_bDrawing || m_pCoinSlot->HasNoIcon() )
        return;
    CIFSlotWithHelp* pInventorySlot = GetInventory()->GetSlotWnd(m_pCoinSlot->GetSourceSlot());
    if ( !pInventorySlot || !m_dwSelectedRewardId )
        return;

    CSOItem* pCoin = pInventorySlot->GetSlotObject();
    if ( pCoin->IsValid() && STypeID(pCoin->GetRefObjData()->wTypeBits).IsTypeId_3_3_14_1() )
    {
        s_bDrawing = 1;
        m_pResultAnimation->SetVisible(1);
        AddTimer(TIMER_ROLL, ROLL_INTERVAL_MS);
        g_pSoundBody->PlayUiSound(s_szSoundMove);
        AddTimer(TIMER_DRAW, DRAW_DELAY_MS);
        AddTimer(TIMER_EFFECT, EFFECT_INTERVAL_MS);
        g_pSoundBody->PlayUiSound(s_szSoundTurn);
    }
    else
    {
        m_pCoinSlot->ClearSlot();
        m_pCoinSlot->SetSlotObject(NULL);
    }
}

// 0x747DD0
int CIFGhaCha::OnRewardSlotSelected(CIFSlotWithHelp* pSlot, int /*nParam*/)
{
    if ( s_bDrawing )
        return 0;
    const int nIndex = pSlot->GetSourceIndex();
    if ( nIndex < CONTROL_REWARD_SLOT || nIndex >= CONTROL_COIN_SLOT || !pSlot->GetSlotObject() )
        return 0;
    m_pSelectedRewardSlot = pSlot;
    pSlot->SetEffectAnimation(1);
    UpdatePlayButton();
    return 1;
}

// 0x749000
void CIFGhaCha::OnRewardPageChanged()
{
    if ( m_pSelectedRewardSlot )
        m_pSelectedRewardSlot->SetEffectAnimation(0);
    m_pSelectedRewardSlot = NULL;
    UpdatePlayButton();
    RefreshRewardList();
}
